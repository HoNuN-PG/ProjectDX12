#ifndef ___RENDERING_ENGINE_H___
#define ___RENDERING_ENGINE_H___

#include <list>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Material/Material.h"
#include "Material/Materials/M_Shadow.h"

#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/Pass/RenderingPass.h"
#include "System/Rendering/Pipeline/DescriptorHeap.h"
#include "System/Rendering/Texture/DepthStencil.h"
#include "System/Rendering/Texture/RenderTarget.h"
#include "System/Rendering/RenderingResource.h"
#include "System/Rendering/Volume/PostProcess.h"

class GameObject;
class CameraBase;
class LightBase;
class Copy;
class Gauss;
class DeferredLighting;
class RenderingDebugView;

class RenderingEngine
{
public:

	RenderingEngine();
	~RenderingEngine();
	void Init();
	void Uninit();
	void Update();
	void Draw();

	// ====================
	// リソース（実体はRenderingResourceが管理する）
public:

	RenderingResource& GetResource() { return Resource; }

private:

	RenderingResource Resource;	// 他のメンバがヒープを参照するため先頭で宣言する（最後に破棄される）

	// ====================
	// Utillity
public:

	Copy* GetCopy() { return pCopy.get(); }
	Gauss* GetGauss() { return pGauss.get(); }

private:

	std::unique_ptr<MeshBuffer>	pScreen; // 全画面描画用の四角形（Copy・Gauss・ポストプロセスで共有するため先に宣言する）
	std::unique_ptr<Copy> pCopy; // テクスチャのコピー処理
	std::unique_ptr<Gauss> pGauss;	// ガウスぼかし処理（Copyクラスを使用する）

	// ====================
	// 環境オブジェクト
public:

	/// <summary>
	/// カメラの設定（カメラはシーンが所有する）
	/// </summary>
	/// <param name="main">カリングや影の基準になるカメラ</param>
	/// <param name="render">描画に使うカメラ（デバッグで視錐台を確認するときだけmainと異なる）</param>
	void SetCamera(CameraBase* main, CameraBase* render) { pMainCamera = main; pRenderCamera = render; }
	/// <summary>
	/// ライトの設定（ライトはシーンが所有する）
	/// </summary>
	void SetLight(LightBase* light) { pLight = light; }

	CameraBase* GetMainCamera() { return pMainCamera; }
	CameraBase* GetCamera() { return pRenderCamera; }
	LightBase* GetLight() { return pLight; }

private:

	// シーンが所有しエンジンより長生きする
	CameraBase* pMainCamera = nullptr;
	CameraBase* pRenderCamera = nullptr;
	LightBase* pLight = nullptr;

	// ====================
	// DeferredRendering
private:

	/// <summary>
	/// GBuffer
	/// </summary>
	enum GBuffer
	{
		Albedo = 0,	// アルベド

		MAX_GBUFFER
	};

	std::unique_ptr<DeferredLighting> pDeferredLighting;	// GBufferを使ったライティング処理
	
	// ====================
	// レンダリングオブジェクト
public:

	// 描画するゲームオブジェクト
	struct RenderingInfo
	{
		GameObject& obj;
	};

public:

	// オブジェクトの描画登録
	void AddRenderObject(GameObject& obj, UINT timing, UINT passType);
	// ポストプロセスの追加や取得
	template <typename T>
	T* AddVolume()
	{
		return ObjectPostProcess->AddVolume<T>();
	}
	template <typename T>
	T* GetVolume()
	{
		return ObjectPostProcess->GetVolume<T>();
	}
	template <typename T>
	T* AddCanvasVolume()
	{
		return CanvasPostProcess->AddVolume<T>();
	}
	template <typename T>
	T* GetCanvasVolume()
	{
		return CanvasPostProcess->GetVolume<T>();
	}

private:

	std::vector<RenderingInfo> EnvironmentObjects;	// 環境描画オブジェクト
	std::vector<RenderingInfo> DeferredObjects;		// ディファードライティングオブジェクト
	std::vector<RenderingInfo> ForwardObjects;		// フォワードライティングオブジェクト
	std::unique_ptr<PostProcess> ObjectPostProcess;	// オブジェクト描画後のポストプロセス
	std::vector<RenderingInfo> CanvasObjects;		// キャンバスオブジェクト
	std::unique_ptr<PostProcess> CanvasPostProcess;	// キャンバス描画後のポストプロセス

	// ====================
	// レンダリングパス
public:

	// 描画パス群:key=パスの種類,value=パス
	using PASSES = std::unordered_map<UINT, std::unique_ptr<RenderingPass>>;

public:

	template<typename T>
	void AddRenderingPass(UINT timing,UINT passType)
	{
		if (RenderingPasses[timing].contains(passType)) 
			return;
		RenderingPasses[timing][passType] = std::make_unique<T>(*this);
		RenderingPasses[timing][passType]->Init(Resource.GetRTVHeap(), Resource.GetStagingHeap(), Resource.GetHeap(), Resource.GetDSVHeap());
	}

	template<typename T>
	T* GetRenderingPass(UINT timing, UINT passType)
	{
		return static_cast<T*>(FindPass(timing, passType));
	}

	/// <summary>
	/// パスのテクスチャの取得
	/// </summary>
	/// <param name="timing">描画タイミング</param>
	/// <param name="type">パスの種類</param>
	/// <param name="idx">パス内のテクスチャインデックス</param>
	/// <returns></returns>
	std::shared_ptr<RenderTarget> GetPassTextureStaging(UINT timing, UINT type, UINT idx);
	std::shared_ptr<RenderTarget> GetPassTexture(UINT timing, UINT type, UINT idx);

	/// <summary>
	/// パスのテクスチャのコピー
	/// </summary>
	/// <param name="dest">コピー先</param>
	/// <param name="timing">描画タイミング</param>
	/// <param name="type">パスの種類</param>
	/// <param name="idx">パス内のテクスチャインデックス</param>
	void CopyPassTexture(D3D12_CPU_DESCRIPTOR_HANDLE dest, UINT timing, UINT type, UINT idx);

	/// <summary>
	/// パスのテクスチャのフォーマットの取得
	/// </summary>
	/// <param name="timing"></param>
	/// <param name="type"></param>
	/// <param name="idx"></param>
	/// <returns></returns>
	std::vector<DXGI_FORMAT> GetPassFormat(UINT timing, UINT type);

	/// <summary>
	/// 描画先をパスの種類で区別するタイミングか
	/// falseのタイミングは描画先が１つに決まっているためパスの種類は見ない
	/// </summary>
	static bool IsPassTypeUsed(UINT timing);

private:

	// 描画タイミングとパスの種類からパスを検索（見つからなければnullptr）
	RenderingPass* FindPass(UINT timing, UINT type);

	std::unique_ptr<class ShadowPass> ShadowMapsPass; // シャドウマップパス
	std::unique_ptr<RenderingPass> ODepthNormalPass; // 不透明深度法線パス
	std::unordered_map<UINT, PASSES> RenderingPasses; // key=描画タイミング,value=描画パス群

	// ====================
	// デバッグ表示
private:

	std::unique_ptr<RenderingDebugView> pDebugView;	// 各バッファのImGui表示

	// ====================
	// レンダリング関数
public:

	Material::RenderingTiming GetCurrentRenderingTiming() { return CurrentRenderingTiming; }
	// 描画中のパスの種類（IsPassTypeUsedがtrueのタイミングでのみ有効）
	UINT GetCurrentRenderingPassType() { return CurrentRenderingPassType; }

private:

	Material::RenderingTiming CurrentRenderingTiming;
	UINT CurrentRenderingPassType = RenderingPass::None;

private:

	void ShadowMapsRendering();
	void OpaqueDepthNormalRendering();
	void AfterOpaqueDepthNormalRendering();
	void EnvironmentRendering();
	void DeferredRendering();
	void DeferredLightingRendering();
	void ForwardRendering();
	void TranslucentDepthNormalRendering();
	void ObjectPostProcessRendering();
	void CanvasRendering();
	void CanvasPostProcessRendering();
	void DebugViewRendering();

};

#endif