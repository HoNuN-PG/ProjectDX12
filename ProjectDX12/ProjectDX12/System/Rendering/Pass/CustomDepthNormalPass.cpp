
#include "System/Rendering/Pass/CustomDepthNormalPass.h"

CustomDepthNormalPass::CustomDepthNormalPass(RenderingEngine& engine)
	:
	DepthNormalPassBase(engine, RenderingPassType::CustomDepthNormal, DXGI_FORMAT_R16G16_FLOAT)
{
}

void CustomDepthNormalPass::Execute()
{
	// 専用の深度バッファなので毎回クリアする
	CustomDSV->Clear();

	DepthNormalPassBase::Execute();
}

void CustomDepthNormalPass::Init(
	DescriptorHeap* rtvHeap, 
	DescriptorHeap* stagingHeap,
	DescriptorHeap* srvHeap, 
	DescriptorHeap* dsvHeap
)
{
	DepthNormalPassBase::Init(rtvHeap, stagingHeap, srvHeap, dsvHeap);

	// DSV
	{
		DepthStencil::Description desc = {};
		desc.width		= WINDOW_WIDTH;
		desc.height		= WINDOW_HEIGHT;
		desc.pDSVHeap	= dsvHeap;
		CustomDSV		= std::make_unique<DepthStencil>(desc);
		pDSV			= CustomDSV.get();
	}
}
