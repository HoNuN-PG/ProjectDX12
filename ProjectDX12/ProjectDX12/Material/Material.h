#ifndef ___MATERIAL_H___
#define ___MATERIAL_H___

#include <DirectXMath.h>
#include <memory>
#include <string>
#include <vector>

#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/ConstantBuffer/ConstantWVP.h"
#include "System/Rendering/Pass/RenderingPass.h"
#include "System/Rendering/Pipeline/DescriptorHeap.h"
#include "System/Rendering/Pipeline/PipelineState.h"
#include "System/Rendering/Pipeline/RootSignature.h"
#include "System/Rendering/Texture/Texture.h"

class RenderingEngine;

/**
* @class Material
* @brief マテリアルの基底クラス
* @note 派生クラスは Initialize で次の順に設定する
*       1. AddWVP/AddCBV/AddSRV などでルートパラメータと、そこに渡すディスクリプタを追加する
*       2. CreatePipelineDesc で取得した設定にシェーダーを指定して SetUp を呼ぶ
*       描画のたびに変わる値があるときだけ Bind をオーバーライドし、最後に Material::Bind を呼ぶ
*/
class Material
{
public:

	// マテリアル/マテリアルインスタンスインデックス
	using MaterialInstanceData = std::pair<std::shared_ptr<Material>, UINT>;

public:

	/// <summary>
	/// 描画タイミング
	/// </summary>
	enum RenderingTiming
	{
		Shadow = 0,					// シャドウ
		OpaqueDepthNormal,			// 不透明深度法線
		AfterOpaqueDepthNormal,		// 不透明深度法線描画後（複数パス）
		Environment,				// 環境（スカイボックス等）
		Deferred,					// ディファード
		Forward,					// フォワード
		TranslucentDepthNormal,		// 透明深度法線
		Canvas,						// キャンバス
		Other,						// その他

		MAX_RENDERING_PASS_TYPE
	};

public:

	/// <summary>
	/// 初期化デスク
	/// </summary>
	struct Description
	{
		RenderingEngine* pEngine = nullptr;
		DescriptorHeap* pHeap = nullptr;
		D3D12_CULL_MODE CullMode = D3D12_CULL_MODE_BACK;
		BOOL DepthTest = TRUE;
		BOOL DepthWrite = TRUE;
		RenderingTiming Timing = RenderingTiming::Forward;
		RenderingPass::RenderingPassType PassType = RenderingPass::RenderingPassType::MAX_RENDERING_PASS_TYPE;
	};

public:

	/// <summary>
	/// マテリアル共通パラメータ
	/// </summary>
	struct CommonParam
	{
		float AlphaCut;
		DirectX::XMFLOAT3 pad1;
	};

public:

	Material();
	virtual ~Material() {};

	// =============================================
	// 初期化
public:

	static void Initialize(std::shared_ptr<Material> material, Description desc);

protected:

	virtual void Initialize(Description desc) = 0;

	// =============================================
	// ルートパラメータ
	// 追加した順番がルートパラメータの番号になる（戻り値はその番号）
protected:

	/// <summary>
	/// WVPの追加（マテリアルインスタンスごとのWVPが設定される）
	/// </summary>
	/// <param name="shader">使用先のシェーダー</param>
	/// <param name="slot">レジスタ番号（b）</param>
	UINT AddWVP(D3D12_SHADER_VISIBILITY shader, UINT slot);

	/// <summary>
	/// 定数バッファの追加
	/// </summary>
	/// <param name="shader">使用先のシェーダー</param>
	/// <param name="slot">レジスタ番号（b）</param>
	/// <param name="handle">渡すディスクリプタ（描画のたびに変わる場合は省略し、BindでSetHandleを呼ぶ）</param>
	UINT AddCBV(D3D12_SHADER_VISIBILITY shader, UINT slot, DescriptorHeap::Handle handle = {});

	/// <summary>
	/// テクスチャ以外から取得したSRVの追加（パスのテクスチャなど）
	/// </summary>
	/// <param name="shader">使用先のシェーダー</param>
	/// <param name="slot">レジスタ番号（t）</param>
	/// <param name="handle">渡すディスクリプタ</param>
	UINT AddSRV(D3D12_SHADER_VISIBILITY shader, UINT slot, DescriptorHeap::Handle handle);

	/// <summary>
	/// AddTextureで追加するテクスチャのSRVの追加
	/// </summary>
	/// <param name="shader">使用先のシェーダー</param>
	/// <param name="slot">レジスタ番号（t）</param>
	/// <param name="textureIdx">テクスチャの番号（AddTextureを呼んだ順番）</param>
	UINT AddTextureSRV(D3D12_SHADER_VISIBILITY shader, UINT slot, UINT textureIdx);

	/// <summary>
	/// メッシュレットのバッファの追加（増幅/メッシュシェーダー用。中身はMeshletBufferが描画時に設定する）
	/// </summary>
	/// <param name="shader">使用先のシェーダー</param>
	/// <param name="slot">レジスタ番号（t）</param>
	UINT AddMeshletSRV(D3D12_SHADER_VISIBILITY shader, UINT slot);

	/// <summary>
	/// ルートパラメータに渡すディスクリプタの変更
	/// </summary>
	/// <param name="paramIdx">ルートパラメータの番号</param>
	/// <param name="handle">渡すディスクリプタ</param>
	void SetHandle(UINT paramIdx, DescriptorHeap::Handle handle);

	/// <summary>
	/// グローバル定数バッファのディスクリプタをマテリアルのヒープにコピー
	/// リソースは作り直されないため、初期化時に一度だけ呼べばよい
	/// </summary>
	/// <param name="key">GlobalConstantBufferResourceKey</param>
	DescriptorHeap::Handle CopyGlobalConstantBuffer(UINT key);

private:

	UINT AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE type, D3D12_SHADER_VISIBILITY shader, UINT slot, D3D12_GPU_DESCRIPTOR_HANDLE handle, BOOL bUseDescriptorTable);

private:

	// テクスチャを渡すルートパラメータ
	struct TextureParameter
	{
		UINT paramIdx;		// ルートパラメータの番号
		UINT textureIdx;	// テクスチャの番号
	};

	std::vector<RootSignature::Parameter>	RootParameters;		// ルートパラメータの宣言
	std::vector<RootSignature::BindSetting>	BindSettings;		// ルートパラメータに渡すディスクリプタ（RootParametersと同じ順番）
	std::vector<UINT>						WVPParameters;		// WVPを渡すルートパラメータの番号
	std::vector<TextureParameter>			TextureParameters;	// テクスチャを渡すルートパラメータ

	// =============================================
	// セットアップ
protected:

	/// <summary>
	/// 初期化デスクの内容を反映したパイプライン設定の作成
	/// シェーダーは呼び出し側で指定する
	/// </summary>
	PipelineState::Description CreatePipelineDesc(const Description& desc) const;

	/// <summary>
	/// ルートシグネチャとパイプラインの作成（ルートパラメータをすべて追加した後に呼ぶ）
	/// </summary>
	void SetUp(PipelineState::Description pipeline, D3D12_TEXTURE_ADDRESS_MODE sample = D3D12_TEXTURE_ADDRESS_MODE_CLAMP);

	// =============================================
	// マテリアルインスタンス
public:

	/// <summary>
	/// マテリアルインスタンスの追加
	/// </summary>
	UINT AddMaterialInstance();

	/// <summary>
	/// マテリアルインスタンスの削除
	/// </summary>
	/// <param name="instance"></param>
	void RemoveMaterialInstance(UINT instance);

protected:

	/// <summary>
	/// マテリアルインスタンスを新たに確保したときの処理
	/// WVP以外にインスタンスごとのパラメータを持つ場合はここで作成する
	/// </summary>
	virtual void OnCreateMaterialInstance() {}

protected:

	unsigned int		MaterialInstanceCount;	// マテリアルインスタンスの総数
	std::vector<bool>	MaterialInstanceList;	// マテリアルインスタンスの使用状況

	// =============================================
	// マテリアルパラメータ
public:

	/// <summary>
	/// テクスチャ追加
	/// </summary>
	/// <param name="path"></param>
	void AddTexture(const char* path);

	/// <summary>
	/// WVPの書き込み
	/// マテリアルインスタンスに書き込まれる
	/// </summary>
	/// <param name="data"></param>
	void WriteWVP(const ConstantWVP& data, UINT instance);

private:

	std::vector<std::unique_ptr<Texture>> Textures;
	std::vector<std::unique_ptr<TypedConstantBuffer<ConstantWVP>>> WVP;

	// =============================================
	// 描画タイミングとパスの種類
public:

	RenderingTiming GetRenderTiming() { return Timing; };
	RenderingPass::RenderingPassType GetPassType() { return PassType; }

protected:

	RenderingTiming	Timing;
	RenderingPass::RenderingPassType PassType;

	// =============================================
	// バインド
public:

	/// <summary>
	/// WVPとテクスチャ（共通部分）はここで設定する
	/// ヒープ・ルートシグネチャ・ディスクリプタ・パイプラインをコマンドリストに設定
	/// </summary>
	/// <param name="materialinstance"></param>
	virtual void Bind(UINT materialinstance);

	// =============================================
	// 描画パイプライン
protected:

	RenderingEngine* pEngine; // マテリアルを使用するゲームオブジェクトと同じシーンが所有し、描画中は参照が保証されている
	DescriptorHeap*	pHeap;

private:

	std::unique_ptr<RootSignature> pRootSignatureData;
	std::unique_ptr<PipelineState> pPipelineData;

	// =============================================
	// メッシュシェーダー処理
public:

	virtual int GetAmpShaderSRVStartSlot() const { return -1; }
	virtual int GetMeshShaderSRVStartSlot() const { return -1; }
	virtual void WriteMeshletCount(int count, UINT instance) {}

};

#endif
