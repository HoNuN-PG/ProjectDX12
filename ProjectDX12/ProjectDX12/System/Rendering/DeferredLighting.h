#ifndef ___DEFERRED_LIGHTING_H___
#define ___DEFERRED_LIGHTING_H___

#include <memory>
#include <vector>

#include "Model/MeshBuffer.h"
#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/Pipeline/PipelineState.h"
#include "System/Rendering/Pipeline/RootSignature.h"

class RenderingResource;

/**
* @class DeferredLighting
* @brief GBufferを使ってライティングを行い、結果をMainTextureに描画する
*/
class DeferredLighting
{
public:

	DeferredLighting(RenderingResource& resource, MeshBuffer& screen);
	~DeferredLighting() = default;

	/// <summary>
	/// ライティングの描画
	/// </summary>
	/// <param name="normal">法線テクスチャのSRV（RenderingResourceの描画用ヒープ内）</param>
	/// <param name="depth">深度テクスチャのSRV（RenderingResourceの描画用ヒープ内）</param>
	/// <param name="vpInv">ビュープロジェクション行列の逆行列（転置していないもの）</param>
	void Draw(D3D12_GPU_DESCRIPTOR_HANDLE normal, D3D12_GPU_DESCRIPTOR_HANDLE depth, const DirectX::XMFLOAT4X4& vpInv);

private:

	void Load();

private:

	// RenderingEngineが所有しDeferredLightingより長生きする
	RenderingResource* pResource;
	MeshBuffer* pScreen; // 全画面描画用の四角形

	std::unique_ptr<RootSignature> pRootSignatureData;
	std::unique_ptr<PipelineState> pPipelineData;
	std::vector<std::unique_ptr<ConstantBuffer>> Params; // カメラ・ライト・VPINV

};

#endif
