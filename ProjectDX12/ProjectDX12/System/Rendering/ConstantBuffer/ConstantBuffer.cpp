
#include "System/Rendering/ConstantBuffer/ConstantBuffer.h"
#include "System/Rendering/UploadBuffer.h"

ConstantBuffer::ConstantBuffer(Description desc)
	:
	Handle{},
	Size(0),
	pResource(nullptr),
	CBV{},
	ptr(nullptr)
{
	// リソース生成
	const UINT alignedSize = (desc.size + 0xff) & ~0xff; // 256バイトアライメント
	pResource = CreateUploadBuffer(alignedSize);
	if (!pResource) { return; }

	// 定数バッファビュー生成
	CBV.BufferLocation	= pResource->GetGPUVirtualAddress();
	CBV.SizeInBytes		= alignedSize; // 256アライメントでないとGPUアクセスエラー
	Handle				= desc.pHeap->Allocate();
	GetDevice()->CreateConstantBufferView(&CBV, Handle.hCPU);

	// データ初期化
	// アップロードヒープは永続マップで使用する（Unmapはデストラクタで行う）
	HRESULT hr = pResource->Map(0, nullptr, &ptr);
	if (FAILED(hr)) { return; }
	ZeroMemory(ptr, desc.size);
	Size = desc.size;
}

ConstantBuffer::~ConstantBuffer()
{
	if (pResource && ptr)
	{
		pResource->Unmap(0, nullptr);
		ptr = nullptr;
	}
}
