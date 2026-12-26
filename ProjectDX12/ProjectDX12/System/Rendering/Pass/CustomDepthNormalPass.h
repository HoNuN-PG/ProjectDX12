#ifndef ___CUSTOM_DEPTH_PASS_H___
#define ___CUSTOM_DEPTH_PASS_H___

#include "System/Rendering/Pass/DepthNormalPassBase.h"

/**
* @class CustomDepthNormalPass
* @brief 任意のオブジェクトの深度と法線のみを描画するパス
* 専用の深度バッファを使うため、登録していないオブジェクトには遮蔽されない
*/
class CustomDepthNormalPass : public DepthNormalPassBase
{
public:

	explicit CustomDepthNormalPass(RenderingEngine& engine);
	void Execute() override;

public:

	virtual void Init(
		DescriptorHeap* rtvHeap,
		DescriptorHeap* stagingHeap,
		DescriptorHeap* srvHeap,
		DescriptorHeap* dsvHeap
	) override;

private:

	std::unique_ptr<DepthStencil> CustomDSV; // このパス専用の深度バッファ

};

#endif
