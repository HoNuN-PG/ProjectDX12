
#include "GameObject/Camera/CameraBase.h"
#include "System/Rendering/Pass/DeferredPass.h"
#include "System/Rendering/Pass/DepthNormalPass.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingEngine.h"
#include "System/DirectX.h"

DeferredPass::DeferredPass(RenderingEngine& engine, MeshBuffer& screen)
	:
	RenderingPass(engine),
	pScreen(&screen)
{
	PassType = RenderingPassType::Deferred;

	// オブジェクトの描画先はGBuffer
	for (UINT i = 0; i < MAX_GBUFFER; ++i)
	{
		PassFormats.push_back(engine.GetResource().GetGlobalTextureFormat(GlobalTextureResourceKey::DeferredAlbedoTexture + i));
	}
}

void DeferredPass::Init(
	DescriptorHeap* rtvHeap,
	DescriptorHeap* stagingHeap,
	DescriptorHeap* srvHeap,
	DescriptorHeap* dsvHeap
)
{
	// ルートシグネチャ
	{
		RootSignature::Parameter param[] =
		{
			{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 0, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 0, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 1, 1, D3D12_SHADER_VISIBILITY_PIXEL},
			{D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 2, 1, D3D12_SHADER_VISIBILITY_PIXEL},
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
		std::vector<DXGI_FORMAT> formats = { pEngine->GetResource().GetGlobalTextureFormat(GlobalTextureResourceKey::MainTexture) };
		PipelineState::Description desc = {
			L"",
			L"",
			L"../game/assets/shader/VS_Sprite.cso",
			L"../game/assets/shader/PS_DeferredLighting.cso",
			pRootSignatureData->Get(),
			PipelineState::IED_POS_TEX,
			PipelineState::IED_POS_TEX_COUNT,
			D3D12_CULL_MODE_BACK,
			formats,
			FALSE,
		};

		pPipelineData = std::make_unique<PipelineState>(desc);
	}
	// パラメーター定数バッファ
	{
		ConstantBuffer::Description desc = {};
		desc.pHeap = srvHeap;
		// Params
		desc.size = sizeof(DirectX::XMFLOAT4X4);
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // カメラ
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // ライト
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // VPINV
	}
}

void DeferredPass::Execute()
{
	DrawGBuffer();
	DrawLighting();
}

void DeferredPass::DrawGBuffer()
{
	static const float clearColor[4] = { 0, 0, 0, 0 };

	RenderingResource& resource = pEngine->GetResource();

	// ターゲット化
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[MAX_GBUFFER];
	for (UINT i = 0; i < MAX_GBUFFER; ++i)
	{
		RenderTarget* texture = resource.GetGlobalStagingRenderTarget(GlobalTextureResourceKey::DeferredAlbedoTexture + i);
		texture->SRV2RTV();
		texture->Clear(clearColor);
		rtvs[i] = texture->GetHandleRTV().hCPU;
	}

	// RTVの設定
	SetRenderTarget(_countof(rtvs), rtvs, resource.GetDSV()->GetHandleDSV().hCPU);

	// オブジェクト描画
	DrawObjects();
	ClearObjects();

	// リソース化
	for (UINT i = 0; i < MAX_GBUFFER; ++i)
	{
		resource.GetGlobalStagingRenderTarget(GlobalTextureResourceKey::DeferredAlbedoTexture + i)->RTV2SRV();
	}
}

void DeferredPass::DrawLighting()
{
	// 不透明深度法線パスの結果を使う
	OpaqueDepthNormalPass* depthNormal = pEngine->GetRenderingPass<OpaqueDepthNormalPass>(
		Material::RenderingTiming::OpaqueDepthNormal, RenderingPassType::OpaqueDepthNormal);
	assert(depthNormal);

	RenderingResource& resource = pEngine->GetResource();
	RenderTarget* mainTexture = resource.GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture);

	// ターゲット化
	mainTexture->SRV2RTV();

	// RTVの設定
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[] = 
	{
		mainTexture->GetHandleRTV().hCPU,
	};
	SetRenderTarget(_countof(rtvs), rtvs);

	// 定数バッファ構築
	GetDevice()->CopyDescriptorsSimple(
		(UINT)2,
		Params[0]->GetHandle().hCPU,
		resource.GetGlobalConstantBufferResource(GlobalConstantBufferResourceKey::Camera).hCPU,
		D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
	);
	// 定数バッファに渡す直前で転置する
	DirectX::XMFLOAT4X4 vpInv = pEngine->GetCamera()->GetViewProjectionInvMatrix();
	DirectX::XMFLOAT4X4 vpInvT;
	DirectX::XMStoreFloat4x4(&vpInvT, DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&vpInv)));
	Params[2]->Write(&vpInvT);

	// 各種オブジェクトをバインド
	ID3D12DescriptorHeap* heaps[] =
	{
		resource.GetHeap()->Get(),
	};
	DescriptorHeap::Bind(heaps, 1);
	pPipelineData->Bind();

	// GBufferと定数バッファを設定
	D3D12_GPU_DESCRIPTOR_HANDLE desc[] = 
	{
		resource.GetGlobalTextureSRV(GlobalTextureResourceKey::DeferredAlbedoTexture).hGPU,
		depthNormal->GetTextureSRV(OpaqueDepthNormalPass::NormalTexture).hGPU,
		depthNormal->GetTextureSRV(OpaqueDepthNormalPass::DepthTexture).hGPU,
		Params[0]->GetHandle().hGPU,
		Params[1]->GetHandle().hGPU,
		Params[2]->GetHandle().hGPU,
	};
	pRootSignatureData->Bind(desc, _countof(desc));

	// 描画
	pScreen->Draw();

	// リソース化
	mainTexture->RTV2SRV();
}
