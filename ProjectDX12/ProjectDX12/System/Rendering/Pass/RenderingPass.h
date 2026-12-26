#ifndef ___RENDERING_PASS_H___
#define ___RENDERING_PASS_H___

#include <memory>
#include <stdio.h>
#include <unordered_set>
#include <vector>
#include <Windows.h>

#include "System/Rendering/Pipeline/DescriptorHeap.h"

class GameObject;
class RenderTarget;
class RenderingEngine;

/**
* @class RenderingPass
* @brief 描画パス
*/
class RenderingPass
{
	// パスの種類
public:

	enum RenderingPassType
	{
		None = 0,
		Shadow,
		OpaqueDepthNormal,
		CustomDepthNormal,
		Environment,
		Deferred,
		Forward,
		Canvas,

		MAX_RENDERING_PASS_TYPE
	};

public:

	RenderingPassType GetType() { return PassType; }

protected:

	RenderingPassType PassType;

public:

	explicit RenderingPass(RenderingEngine& engine);
	virtual ~RenderingPass() = default;
	virtual void Execute() {}

public:

	// 初期化
	virtual void Init(
		DescriptorHeap* rtvHeap,
		DescriptorHeap* stagingHeap,
		DescriptorHeap* srvHeap,
		DescriptorHeap* dsvHeap
	) = 0;

	// ====================
	// 描画オブジェクト
public:

	/// <summary>
	/// パスにオブジェクトを追加
	/// 描画はオブジェクト単位で全ての描画コンポーネントを処理するため、同じオブジェクトは１フレームに１回だけ登録する
	/// </summary>
	void AddObj(GameObject& obj);

protected:

	// 登録されたオブジェクトを登録順に描画
	void DrawObjects();
	// 登録されたオブジェクトをクリア（パスの描画が終わったら呼ぶ）
	void ClearObjects();

private:

	std::vector<GameObject*> RenderObjects;				// 描画するオブジェクト（登録順）
	std::unordered_set<GameObject*> RegisteredObjects;	// 重複チェック用

	// ====================
	// テクスチャ（パス固有のテクスチャを持たない場合は空を返す）
public:

	virtual std::shared_ptr<RenderTarget> GetTextureStaging(UINT idx) { return nullptr; }
	virtual std::shared_ptr<RenderTarget> GetTexture(UINT idx) { return nullptr; }
	virtual DescriptorHeap::Handle GetTextureStagingRTV(UINT idx) { return DescriptorHeap::Handle(); }
	virtual DescriptorHeap::Handle GetTextureRTV(UINT idx) { return DescriptorHeap::Handle(); }
	virtual DescriptorHeap::Handle GetTextureStagingSRV(UINT idx) { return DescriptorHeap::Handle(); }
	virtual DescriptorHeap::Handle GetTextureSRV(UINT idx) { return DescriptorHeap::Handle(); }
	std::vector<DXGI_FORMAT> GetPassFormat() { return PassFormats; }

protected:

	RenderingEngine* pEngine; // パスはRenderingEngineが所有しているため必ずRenderingEngineの参照が保証される
	std::vector<DXGI_FORMAT> PassFormats; // パスが描画するRTのフォーマット群

};

#endif
