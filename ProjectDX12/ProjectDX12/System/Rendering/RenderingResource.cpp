
#include "Material/Materials/M_Shadow.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingResource.h"
#include "System/DirectX.h"

void RenderingResource::Init()
{
	// グローバル定数バッファディスクリプタヒープ
	{
		DescriptorHeap::Description desc = {};
		desc.heapType = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.staging = TRUE;
		desc.num = STAGING_HEAP_SIZE;
		pStagingHeap = std::make_unique<DescriptorHeap>(desc);
	}
	// グローバルディスクリプタヒープ
	{
		DescriptorHeap::Description desc = {};
		desc.heapType = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
		desc.num = HEAP_SIZE;
		pHeap = std::make_unique<DescriptorHeap>(desc);
	}
	// ディスクリプターヒープ(レンダーターゲット)
	{
		DescriptorHeap::Description desc = {};
		desc.heapType = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		desc.num = RTV_HEAP_SIZE;
		pRTVHeap = std::make_unique<DescriptorHeap>(desc);
	}
	// ディスクリプタヒープ（深度バッファ)
	{
		DescriptorHeap::Description desc = {};
		desc.heapType = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		desc.num = DSV_HEAP_SIZE;
		pDSVHeap = std::make_unique<DescriptorHeap>(desc);
	}
	// グローバル定数バッファリソース
	{
		ConstantBuffer::Description desc = {};
		desc.pHeap = pStagingHeap.get();
		desc.size = sizeof(DirectX::XMFLOAT4X4);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::Camera] = std::make_unique<ConstantBuffer>(desc);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::Light] = std::make_unique<ConstantBuffer>(desc);
		desc.size = sizeof(ShadowParam::ShadowMapsParam);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::ShadowMaps1] = std::make_unique<ConstantBuffer>(desc);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::ShadowMaps2] = std::make_unique<ConstantBuffer>(desc);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::ShadowMaps3] = std::make_unique<ConstantBuffer>(desc);
		desc.size = sizeof(ShadowParam::ShadowReceieverParam);
		GlobalConstantBuffer[GlobalConstantBufferResourceKey::ShadowReciever] = std::make_unique<ConstantBuffer>(desc);
	}
	// グローバルRTV
	{
		GlobalTextureFormat[GlobalTextureResourceKey::MainTexture] = DXGI_FORMAT_R16G16B16A16_FLOAT;
		GlobalTextureFormat[GlobalTextureResourceKey::DeferredAlbedoTexture] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	}
	{
		// Main
		{
			RenderTarget::Description desc = {};
			desc.width = WINDOW_WIDTH;
			desc.height = WINDOW_HEIGHT;
			desc.format = GlobalTextureFormat[GlobalTextureResourceKey::MainTexture];
			desc.pRTVHeap = pRTVHeap.get();
			desc.pSRVHeap = pStagingHeap.get();
			GlobalTextureStaging[GlobalTextureResourceKey::MainTexture] = std::make_unique<RenderTarget>(desc);
			// SRV（ステージングのリソースは作り直さないため初期化時に一度だけコピーする）
			GlobalTextureSRV[GlobalTextureResourceKey::MainTexture] = pHeap->Allocate();
			CopyTexture(GlobalTextureStaging[GlobalTextureResourceKey::MainTexture]->GetHandleSRV().hCPU, GlobalTextureSRV[GlobalTextureResourceKey::MainTexture].hCPU);
		}
		// GBuffer
		{
			RenderTarget::Description desc = {};
			desc.width = WINDOW_WIDTH;
			desc.height = WINDOW_HEIGHT;
			desc.format = GlobalTextureFormat[GlobalTextureResourceKey::DeferredAlbedoTexture];
			desc.pRTVHeap = pRTVHeap.get();
			desc.pSRVHeap = pStagingHeap.get();
			GlobalTextureStaging[GlobalTextureResourceKey::DeferredAlbedoTexture] = std::make_unique<RenderTarget>(desc);
			GlobalTextureSRV[GlobalTextureResourceKey::DeferredAlbedoTexture] = pHeap->Allocate();
			CopyTexture(GlobalTextureStaging[GlobalTextureResourceKey::DeferredAlbedoTexture]->GetHandleSRV().hCPU, GlobalTextureSRV[GlobalTextureResourceKey::DeferredAlbedoTexture].hCPU);
		}
	}
	// 深度バッファ
	{
		DepthStencil::Description desc = {};
		desc.width = WINDOW_WIDTH;
		desc.height = WINDOW_HEIGHT;
		desc.pDSVHeap = pDSVHeap.get();
		DSV = std::make_unique<DepthStencil>(desc);
	}
}

void RenderingResource::CopyTexture(D3D12_CPU_DESCRIPTOR_HANDLE src, D3D12_CPU_DESCRIPTOR_HANDLE dest)
{
	GetDevice()->CopyDescriptorsSimple(
		1,
		dest,
		src,
		D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV
	);
}

DescriptorHeap::Handle RenderingResource::GetGlobalConstantBufferResource(UINT key)
{
	if (!GlobalConstantBuffer.contains(key))
	{
		return DescriptorHeap::Handle();	
	}
	return GlobalConstantBuffer[key]->GetHandle();
}

void RenderingResource::WriteGlobalConstantBufferResource(UINT key, void* data)
{
	auto it = GlobalConstantBuffer.find(key);
	assert(it != GlobalConstantBuffer.end());
	it->second->Write(data);
}

RenderTarget* RenderingResource::GetGlobalStagingRenderTarget(UINT key)
{
	auto it = GlobalTextureStaging.find(key);
	return it != GlobalTextureStaging.end() ? it->second.get() : nullptr;
}

DescriptorHeap::Handle RenderingResource::GetGlobalTextureSRV(UINT key)
{
	auto it = GlobalTextureSRV.find(key);
	assert(it != GlobalTextureSRV.end());
	return it->second;
}

DXGI_FORMAT RenderingResource::GetGlobalTextureFormat(UINT key)
{
	auto it = GlobalTextureFormat.find(key);
	assert(it != GlobalTextureFormat.end());
	return it->second;
}

void RenderingResource::CopyGlobalTexture(D3D12_CPU_DESCRIPTOR_HANDLE dest, UINT key)
{
	RenderTarget* src = GetGlobalStagingRenderTarget(key);
	assert(src);
	CopyTexture(src->GetHandleSRV().hCPU, dest);
}