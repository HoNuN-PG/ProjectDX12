#ifndef ___RENDERING_RESOURCE_H___
#define ___RENDERING_RESOURCE_H___

#include <memory>
#include <unordered_map>

#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/Pipeline/DescriptorHeap.h"
#include "System/Rendering/Texture/DepthStencil.h"
#include "System/Rendering/Texture/RenderTarget.h"

/**
* @class RenderingResource
* @brief 描画で共有するリソース（ディスクリプタヒープ・グローバル定数バッファ・グローバルテクスチャ・深度バッファ）の管理
*/
class RenderingResource
{
public:

	RenderingResource() = default;
	~RenderingResource() = default;
	RenderingResource(const RenderingResource&) = delete;
	RenderingResource& operator=(const RenderingResource&) = delete;
	void Init();

	// ====================
	// Utility
public:

	/// <summary>
	/// SRVのディスクリプタのコピー（リソースの中身はコピーしない）
	/// </summary>
	static void CopyTexture(D3D12_CPU_DESCRIPTOR_HANDLE src, D3D12_CPU_DESCRIPTOR_HANDLE dest);

	// ====================
	// 描画ヒープ
public:

	DescriptorHeap* GetStagingHeap() { return pStagingHeap.get(); }
	DescriptorHeap* GetHeap() { return pHeap.get(); }
	DescriptorHeap* GetRTVHeap() { return pRTVHeap.get(); }
	DescriptorHeap* GetDSVHeap() { return pDSVHeap.get(); }

private:

	std::unique_ptr<DescriptorHeap> pStagingHeap;
	std::unique_ptr<DescriptorHeap> pHeap;
	std::unique_ptr<DescriptorHeap>	pRTVHeap;
	std::unique_ptr<DescriptorHeap>	pDSVHeap;

	// ディスクリプタヒープの最大数
	static constexpr UINT STAGING_HEAP_SIZE	= 256;
	static constexpr UINT HEAP_SIZE			= 256;
	static constexpr UINT RTV_HEAP_SIZE		= 64;
	static constexpr UINT DSV_HEAP_SIZE		= 32;

	// ====================
	// グローバルリソース
public:

	// グローバル定数バッファ
	DescriptorHeap::Handle GetGlobalConstantBufferResource(UINT key);
	void WriteGlobalConstantBufferResource(UINT key, void* data);
	// グローバルテクスチャ
	RenderTarget* GetGlobalStagingRenderTarget(UINT key);
	DescriptorHeap::Handle GetGlobalTextureSRV(UINT key);
	DXGI_FORMAT GetGlobalTextureFormat(UINT key);
	void CopyGlobalTexture(D3D12_CPU_DESCRIPTOR_HANDLE dest, UINT key);

private:

	std::unordered_map<UINT, std::unique_ptr<ConstantBuffer>> GlobalConstantBuffer;
	std::unordered_map<UINT, std::unique_ptr<RenderTarget>> GlobalTextureStaging;
	std::unordered_map<UINT, DescriptorHeap::Handle> GlobalTextureSRV; // シェーダーから参照するSRV（ステージングのSRVをコピーしたもの）
	std::unordered_map<UINT, DXGI_FORMAT> GlobalTextureFormat;

	// ====================
	// 深度バッファ
public:

	DepthStencil* GetDSV() { return DSV.get(); }

private:

	std::unique_ptr<DepthStencil> DSV;

};

#endif
