
#include "Material/Materials/M_MS.h"
#include "Model/MeshBuffer.h"
#include "System/Rendering/UploadBuffer.h"

MeshBuffer::MeshBuffer(Description desc)
	: 
	Desc(desc), 
	Vtx(nullptr), 
	Vbv{}, 
	Idx(nullptr), 
	Ibv{}
{
	// 頂点バッファの生成
	const UINT vtxBufferSize = desc.vtxSize * desc.vtxCount;
	Vtx = CreateUploadBuffer(vtxBufferSize, desc.pVtx);
	if (!Vtx) { return; }

	// 頂点バッファビューの設定
	Vbv.BufferLocation	= Vtx->GetGPUVirtualAddress();
	Vbv.SizeInBytes		= vtxBufferSize;
	Vbv.StrideInBytes	= desc.vtxSize;
	if (desc.pIdx == nullptr) { return; }

	// インデックスのサイズ
	UINT idxSize = 0;
	switch (desc.idxSize)
	{
	case DXGI_FORMAT_R8_UINT: idxSize = 1; break;
	case DXGI_FORMAT_R16_UINT:idxSize = 2; break;
	case DXGI_FORMAT_R32_UINT:idxSize = 4; break;
	}

	// インデックスバッファの生成
	const UINT idxBufferSize = idxSize * desc.idxCount;
	Idx = CreateUploadBuffer(idxBufferSize, desc.pIdx);
	if (!Idx) { return; }

	// インデックスバッファビューの設定
	Ibv.BufferLocation	= Idx->GetGPUVirtualAddress();
	Ibv.Format			= desc.idxSize;
	Ibv.SizeInBytes		= idxBufferSize;
}

MeshBuffer::~MeshBuffer()
{
}

void MeshBuffer::Draw()
{
	GetCommandList()->IASetPrimitiveTopology(Desc.topology);
	GetCommandList()->IASetVertexBuffers(0, 1, &Vbv);
	if (Idx)
	{
		GetCommandList()->IASetIndexBuffer(&Ibv);
		GetCommandList()->DrawIndexedInstanced(Desc.idxCount, 1, 0, 0, 0);
	}
	else 
	{
		GetCommandList()->DrawInstanced(Desc.vtxCount, 1, 0, 0);
	}
}

MeshletBuffer::MeshletBuffer(Description desc)
	:
	Vtx(nullptr),
	pMeshlets(nullptr),
	pUniqueVertexIndices(nullptr),
	pPrimitiveIndices(nullptr)
{
	// 頂点バッファの生成
	Vtx = CreateUploadBuffer(static_cast<UINT64>(desc.vtxSize) * desc.vtxCount, desc.pVtx);
	if (!Vtx) { return; }

	// Meshletの生成
	HRESULT hr = DirectX::ComputeMeshlets(
		desc.indices.data(), // 4バイトバッファ
		desc.indices.size() / 3,
		desc.positions.data(),
		desc.positions.size(),
		nullptr,
		meshlets,
		uniqueVertexIndices, // バイトバッファ
		primitiveIndices
	);
	if (FAILED(hr)){ return; }

	// メッシュレットバッファの生成
	pMeshlets = CreateUploadBuffer(sizeof(DirectX::Meshlet) * meshlets.size(), meshlets.data());
	if (!pMeshlets) { return; }

	// 頂点インデックスバッファの生成（ComputeMeshletsがバイト列で返すためサイズはそのままバイト数になる）
	pUniqueVertexIndices = CreateUploadBuffer(uniqueVertexIndices.size(), uniqueVertexIndices.data());
	if (!pUniqueVertexIndices) { return; }

	// プリミティブインデックスバッファの生成
	pPrimitiveIndices = CreateUploadBuffer(sizeof(DirectX::MeshletTriangle) * primitiveIndices.size(), primitiveIndices.data());
	if (!pPrimitiveIndices) { return; }

	// CullDataの生成
	cullDatas.resize(meshlets.size());
	hr = DirectX::ComputeCullData(
		desc.positions.data(), desc.positions.size(),
		meshlets.data(), meshlets.size(),
		reinterpret_cast<const uint32_t*>(uniqueVertexIndices.data()), uniqueVertexIndices.size() / sizeof(uint32_t), // バイト列なので要素数（頂点数）に直す
		primitiveIndices.data(), primitiveIndices.size(),
		cullDatas.data()
	);
	if (FAILED(hr)) { return; }

	// カリングデータバッファの生成
	pCullDatas = CreateUploadBuffer(sizeof(DirectX::CullData) * cullDatas.size(), cullDatas.data());
}

MeshletBuffer::~MeshletBuffer()
{
}

void MeshletBuffer::Draw(int AmpShaderResourceStartSlot, int MeshShaderResourceStartSlot)
{
	UINT num = meshlets.size();
	if (AmpShaderResourceStartSlot != -1)
	{
		// カリングデータの作成に失敗していたら描画しない
		if (!pCullDatas) { return; }
		GetCommandList()->SetGraphicsRootShaderResourceView((UINT)AmpShaderResourceStartSlot, pCullDatas->GetGPUVirtualAddress());
		num = (num + LANE_COUNT - 1) / LANE_COUNT; // メッシュレット数に対応するWAVE数を割り出す（1WAVEでLANE_COUNT(32)個のメッシュレットを処理する）
	}
	GetCommandList()->SetGraphicsRootShaderResourceView((UINT)MeshShaderResourceStartSlot, Vtx->GetGPUVirtualAddress());
	GetCommandList()->SetGraphicsRootShaderResourceView((UINT)MeshShaderResourceStartSlot + 1, pMeshlets->GetGPUVirtualAddress());
	GetCommandList()->SetGraphicsRootShaderResourceView((UINT)MeshShaderResourceStartSlot + 2, pUniqueVertexIndices->GetGPUVirtualAddress());
	GetCommandList()->SetGraphicsRootShaderResourceView((UINT)MeshShaderResourceStartSlot + 3, pPrimitiveIndices->GetGPUVirtualAddress());
	GetCommandList()->DispatchMesh(num, 1, 1);
}
