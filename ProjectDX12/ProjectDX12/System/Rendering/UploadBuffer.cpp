
#include "System/Rendering/UploadBuffer.h"

Microsoft::WRL::ComPtr<ID3D12Resource> CreateUploadBuffer(UINT64 size, const void* data)
{
	const CD3DX12_HEAP_PROPERTIES heapProp(D3D12_HEAP_TYPE_UPLOAD); // CPUが書き込んでGPUが読み取る
	const CD3DX12_RESOURCE_DESC resDesc = CD3DX12_RESOURCE_DESC::Buffer(size);

	// リソースの生成
	Microsoft::WRL::ComPtr<ID3D12Resource> resource;
	HRESULT hr = GetDevice()->CreateCommittedResource(
		&heapProp,
		D3D12_HEAP_FLAG_NONE,
		&resDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(resource.GetAddressOf())
	);
	if (FAILED(hr)) { return nullptr; }

	// 初期値設定
	if (data)
	{
		const CD3DX12_RANGE readRange(0, 0); // CPUからは読み取らない
		void* ptr = nullptr;
		hr = resource->Map(0, &readRange, &ptr);
		if (FAILED(hr)) { return nullptr; }
		memcpy(ptr, data, static_cast<size_t>(size));
		resource->Unmap(0, nullptr);
	}

	return resource;
}
