
#include "imgui/imgui.h"
#include "Scene/SceneManager.h"
#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/Volume/Copy.h"
#include "System/Rendering/Volume/vignette.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingEngine.h"

void Vignette::Init()
{
	InitResources(3,1);

	// ルートシグネチャ
	{
		RootSignature::Parameter param[] = 
		{
			{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 0, 1, D3D12_SHADER_VISIBILITY_PIXEL},
		};
		RootSignature::Description rootsignature =
		{
			param,
			_countof(param)
		};
		pRootSignatureData = std::make_unique<RootSignature>(rootsignature);
	}
	// パイプライン
	{
		std::vector<DXGI_FORMAT> formats = { DXGI_FORMAT_R16G16B16A16_FLOAT };
		PipelineState::Description desc = {
			L"",
			L"",
			L"../game/assets/shader/VS_Sprite.cso",
			L"../game/assets/shader/PS_Vignette.cso",
			pRootSignatureData->Get(),
			PipelineState::IED_POS_TEX,
			PipelineState::IED_POS_TEX_COUNT,
			D3D12_CULL_MODE_BACK,
			formats,
			FALSE,
		};
		desc.Blend = PipelineState::BlendMode::None;
		pPipelineData.push_back(std::make_unique<PipelineState>(desc));
	}
	// MainTextureのSRV（ステージングは作り直されないので1回だけコピー）
	{
		MainTextureSRV = pHeap->Allocate();
		RenderingEngine* engine = SceneManager::GetRenderingEngine();
		assert(engine);
		engine->GetResource().CopyGlobalTexture(MainTextureSRV.hCPU, GlobalTextureResourceKey::MainTexture);
	}
	// パラメーター定数バッファ
	{
		ConstantBuffer::Description desc = {};
		desc.pHeap = pHeap.get();
		desc.size = sizeof(VignetteParams);
		Params = std::make_unique<ConstantBuffer>(desc);
	}

	// パラメーター書き込み
	VignetteParam.color = { 0,0,0,0 };
	VignetteParam.start = 0.5f;
	VignetteParam.range = 0.75f;
	Params->Write(&VignetteParam);
}

void Vignette::Draw()
{
	ImGui::Begin("Vignette");
	float color[4];
	memcpy(color, &VignetteParam.color, sizeof(DirectX::XMFLOAT4));
	{
		ImGui::ColorEdit4("color",color);
		ImGui::SliderFloat("start", &VignetteParam.start, 0.01f, 1.0f);
		ImGui::SliderFloat("range", &VignetteParam.range, 0.01f, 1.0f);
	}
	memcpy(&VignetteParam.color,color,sizeof(DirectX::XMFLOAT4));
	ImGui::End();

	// 描画
	std::vector<RenderTarget*> targets = { pPostProcessRTV.get() };
	Params->Write(&VignetteParam);
	D3D12_GPU_DESCRIPTOR_HANDLE handle[] =
	{
		MainTextureSRV.hGPU,
		Params.get()->GetHandle().hGPU,
	};
	ScreenDraw(targets, pHeap->Get(), handle, _countof(handle), pRootSignatureData.get(), pPipelineData[0].get(), pScreen);

	// MainTextureに張り付け
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);
	engine->GetCopy()->ExecuteCopy(pHeap.get(), pPostProcessRTV.get()->GetHandleSRV().hGPU, engine->GetResource().GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture));
}
