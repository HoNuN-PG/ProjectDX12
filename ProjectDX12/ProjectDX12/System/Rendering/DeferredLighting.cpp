
#include "System/Rendering/DeferredLighting.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingResource.h"
#include "System/DirectX.h"

DeferredLighting::DeferredLighting(RenderingResource& resource, MeshBuffer& screen)
	: pResource(&resource)
	, pScreen(&screen)
{
	Load();
}

void DeferredLighting::Load()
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
		std::vector<DXGI_FORMAT> formats = { pResource->GetGlobalTextureFormat(GlobalTextureResourceKey::DeferredAlbedoTexture) };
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
		desc.pHeap = pResource->GetHeap();
		// Params
		desc.size = sizeof(DirectX::XMFLOAT4X4);
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // カメラ
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // ライト
		Params.push_back(std::make_unique<ConstantBuffer>(desc)); // VPINV
	}
}

void DeferredLighting::Draw(D3D12_GPU_DESCRIPTOR_HANDLE normal, D3D12_GPU_DESCRIPTOR_HANDLE depth, const DirectX::XMFLOAT4X4& vpInv)
{
	// ターゲット化
	pResource->GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture)->SRV2RTV();

	// RTVの設定
	D3D12_CPU_DESCRIPTOR_HANDLE rtvs[] = 
	{
		pResource->GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture)->GetHandleRTV().hCPU,
	};
	SetRenderTarget(_countof(rtvs), rtvs);

	// 定数バッファ構築
	GetDevice()->CopyDescriptorsSimple(
		(UINT)2,
		Params[0]->GetHandle().hCPU,
		pResource->GetGlobalConstantBufferResource(GlobalConstantBufferResourceKey::Camera).hCPU,
		D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
	);
	// 定数バッファに渡す直前で転置する
	DirectX::XMFLOAT4X4 vpInvT;
	DirectX::XMStoreFloat4x4(&vpInvT, DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&vpInv)));
	Params[2]->Write(&vpInvT);

	// 各種オブジェクトをバインド
	ID3D12DescriptorHeap* heaps[] =
	{
		pResource->GetHeap()->Get(),
	};
	DescriptorHeap::Bind(heaps, 1);
	pPipelineData->Bind();

	// GBufferと定数バッファを設定
	D3D12_GPU_DESCRIPTOR_HANDLE desc[] = 
	{
		pResource->GetGlobalTextureSRV(GlobalTextureResourceKey::DeferredAlbedoTexture).hGPU,
		normal,
		depth,
		Params[0]->GetHandle().hGPU,
		Params[1]->GetHandle().hGPU,
		Params[2]->GetHandle().hGPU,
	};
	pRootSignatureData->Bind(desc, _countof(desc));

	// 描画
	pScreen->Draw();

	// リソース化
	pResource->GetGlobalStagingRenderTarget(GlobalTextureResourceKey::MainTexture)->RTV2SRV();
}
