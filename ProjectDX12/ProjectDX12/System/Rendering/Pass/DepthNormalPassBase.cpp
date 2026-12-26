
#include "System/Rendering/Pass/DepthNormalPassBase.h"

DepthNormalPassBase::DepthNormalPassBase(RenderingEngine& engine, RenderingPassType type, DXGI_FORMAT depthFormat)
	:
	RenderingPass(engine)
{
	PassType = type;

	PassFormats.resize(TextureType::MAX);
	PassFormats[TextureType::DepthTexture] = depthFormat;
	PassFormats[TextureType::NormalTexture] = DXGI_FORMAT_R8G8B8A8_UNORM;
}

void DepthNormalPassBase::Execute()
{
	static const float clearColor[4] = { 0, 0, 0, 0 };

	assert(pDSV);

	// ターゲット化
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[TextureType::MAX];
	for (int i = 0; i < TextureType::MAX; ++i)
	{
		Textures[i]->SRV2RTV();
		Textures[i]->Clear(clearColor);
		rtvs[i] = Textures[i]->GetHandleRTV().hCPU;
	}

	// RTVの設定
	SetRenderTarget(_countof(rtvs), rtvs, pDSV->GetHandleDSV().hCPU);

	// DepthNormal
	DrawObjects();
	ClearObjects();

	// リソース化
	for (const std::unique_ptr<RenderTarget>& texture : Textures)
	{
		texture->RTV2SRV();
	}
}

void DepthNormalPassBase::Init(
	DescriptorHeap* rtvHeap, 
	DescriptorHeap* stagingHeap,
	DescriptorHeap* srvHeap, 
	DescriptorHeap* dsvHeap
)
{
	// RTV
	for (int i = 0; i < TextureType::MAX; ++i)
	{
		RenderTarget::Description desc = {};
		desc.width		= WINDOW_WIDTH;
		desc.height		= WINDOW_HEIGHT;
		desc.format		= PassFormats[i];
		desc.pRTVHeap	= rtvHeap;
		desc.pSRVHeap	= srvHeap;
		Textures[i]		= std::make_unique<RenderTarget>(desc);
	}
}

RenderTarget* DepthNormalPassBase::GetTexture(UINT idx)
{
	return idx < TextureType::MAX ? Textures[idx].get() : nullptr;
}

DescriptorHeap::Handle DepthNormalPassBase::GetTextureSRV(UINT idx)
{
	// シェーダー可視ヒープに直接作成しているため、テクスチャのSRVをそのまま使う
	return idx < TextureType::MAX ? Textures[idx]->GetHandleSRV() : DescriptorHeap::Handle();
}
