
#include "System/Rendering/Pass/MainTexturePass.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingEngine.h"
#include "System/DirectX.h"

MainTexturePass::MainTexturePass(RenderingEngine& engine, RenderingPassType type, bool clear, bool depth)
	:
	RenderingPass(engine),
	IsClear(clear),
	IsUseDepth(depth)
{
	PassType = type;
	PassFormats.push_back(engine.GetResource().GetGlobalTextureFormat(GlobalTextureResourceKey::MainTexture));
}

void MainTexturePass::Execute()
{
	static const float clearColor[4] = { 0, 0, 0, 0 };

	RenderingResource& resource = pEngine->GetResource();
	RenderTarget* mainTexture = resource.GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture);

	// ターゲット化
	mainTexture->SRV2RTV();

	// RTVの設定
	if (IsClear)
	{
		mainTexture->Clear(clearColor);
	}
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[] =
	{
		mainTexture->GetHandleRTV().hCPU,
	};
	if (IsUseDepth)
	{
		SetRenderTarget(_countof(rtvs), rtvs, resource.GetDSV()->GetHandleDSV().hCPU);
	}
	else
	{
		SetRenderTarget(_countof(rtvs), rtvs);
	}

	// オブジェクト描画
	DrawObjects();
	ClearObjects();

	// リソース化
	mainTexture->RTV2SRV();
}
