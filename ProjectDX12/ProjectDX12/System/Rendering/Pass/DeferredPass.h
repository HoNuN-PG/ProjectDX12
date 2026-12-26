#ifndef ___DEFERRED_PASS_H___
#define ___DEFERRED_PASS_H___

#include <memory>
#include <vector>

#include "Model/MeshBuffer.h"
#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/Pass/RenderingPass.h"
#include "System/Rendering/Pipeline/PipelineState.h"
#include "System/Rendering/Pipeline/RootSignature.h"

/**
* @class DeferredPass
* @brief ディファードレンダリングを行うパス
* オブジェクトをGBufferに描画し、その結果をライティングしてMainTextureに描画する
*/
class DeferredPass : public RenderingPass
{
public:

	/// <param name="screen">全画面描画用の四角形（RenderingEngineが所有する）</param>
	DeferredPass(RenderingEngine& engine, MeshBuffer& screen);
	~DeferredPass() = default;
	void Execute() override;

public:

	// GBufferはRenderingResourceが管理しているため、ライティングに使うものだけを作成する
	virtual void Init(
		DescriptorHeap* rtvHeap,
		DescriptorHeap* stagingHeap,
		DescriptorHeap* srvHeap,
		DescriptorHeap* dsvHeap
	) override;

private:

	// オブジェクトをGBufferに描画
	void DrawGBuffer();
	// GBufferを使ってライティングを行い、結果をMainTextureに描画
	void DrawLighting();

private:

	/// <summary>
	/// GBuffer
	/// </summary>
	enum GBuffer
	{
		Albedo = 0,	// アルベド

		MAX_GBUFFER
	};

	MeshBuffer* pScreen; // 全画面描画用の四角形（RenderingEngineが所有しDeferredPassより長生きする）

	// ライティング
	std::unique_ptr<RootSignature> pRootSignatureData;
	std::unique_ptr<PipelineState> pPipelineData;
	std::vector<std::unique_ptr<ConstantBuffer>> Params; // カメラ・ライト・VPINV

};

#endif
