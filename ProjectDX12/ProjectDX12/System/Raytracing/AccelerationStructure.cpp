
#include "System/Raytracing/AccelerationStructure.h"
#include "System/Rendering/UploadBuffer.h"

namespace
{
	/// <summary>
	/// GPUだけが読み書きするバッファの作成
	/// </summary>
	ComPtr<ID3D12Resource> CreateUAVBuffer(UINT64 size, D3D12_RESOURCE_STATES state)
	{
		const CD3DX12_HEAP_PROPERTIES heapProp(D3D12_HEAP_TYPE_DEFAULT);
		const CD3DX12_RESOURCE_DESC resDesc = CD3DX12_RESOURCE_DESC::Buffer(size, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);

		ComPtr<ID3D12Resource> resource;
		HRESULT hr = GetDevice()->CreateCommittedResource(
			&heapProp,
			D3D12_HEAP_FLAG_NONE,
			&resDesc,
			state,
			nullptr,
			IID_PPV_ARGS(resource.GetAddressOf())
		);
		return SUCCEEDED(hr) ? resource : nullptr;
	}

	/// <summary>
	/// 構築結果と作業バッファを、ドライバが見積もったサイズで作成
	/// </summary>
	bool CreateBuffers(
		const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs,
		ComPtr<ID3D12Resource>& result,
		ComPtr<ID3D12Resource>& scratch
	)
	{
		D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info = {};
		GetDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &info);
		if (info.ResultDataMaxSizeInBytes == 0) { return false; }

		// 構築結果は専用のステートで作成し、以降は遷移させない（同期はUAVバリアで行う）
		result = CreateUAVBuffer(info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE);
		// バッファは初期ステートを指定してもCOMMONで作成され、使用時にUAVへ自動で遷移する
		scratch = CreateUAVBuffer(info.ScratchDataSizeInBytes, D3D12_RESOURCE_STATE_COMMON);
		return result && scratch;
	}

	/// <summary>
	/// 構築コマンドを積み、完了を待つバリアを張る
	/// </summary>
	void ExecuteBuild(
		const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs,
		ID3D12Resource* result,
		ID3D12Resource* scratch
	)
	{
		D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC desc = {};
		desc.Inputs								= inputs;
		desc.DestAccelerationStructureData		= result->GetGPUVirtualAddress();
		desc.ScratchAccelerationStructureData	= scratch->GetGPUVirtualAddress();
		GetCommandList()->BuildRaytracingAccelerationStructure(&desc, 0, nullptr);

		// 構築が終わる前に参照されないようにする（BLAS→TLAS→DispatchRaysの順に依存する）
		const CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::UAV(result);
		GetCommandList()->ResourceBarrier(1, &barrier);
	}
}

bool BottomLevelAS::Build(const Description& desc)
{
	// 形状の設定
	D3D12_RAYTRACING_GEOMETRY_DESC geometry = {};
	geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
	// 不透明ならAny Hitシェーダーを呼ばないため速い（アルファ抜きをするメッシュでは外す）
	geometry.Flags = D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
	geometry.Triangles.VertexBuffer.StartAddress	= desc.vtx;
	geometry.Triangles.VertexBuffer.StrideInBytes	= desc.vtxSize;
	geometry.Triangles.VertexCount					= desc.vtxCount;
	geometry.Triangles.VertexFormat					= DXGI_FORMAT_R32G32B32_FLOAT;
	geometry.Triangles.IndexBuffer					= desc.idx;
	geometry.Triangles.IndexCount					= desc.idxCount;
	geometry.Triangles.IndexFormat					= DXGI_FORMAT_R32_UINT;

	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs = {};
	inputs.Type				= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
	inputs.DescsLayout		= D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.NumDescs			= 1;
	inputs.pGeometryDescs	= &geometry;
	// 1回しか構築しないので、構築の速さよりレイを飛ばす速さを優先する
	inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;

	if (!CreateBuffers(inputs, pResult, pScratch)) { return false; }
	ExecuteBuild(inputs, pResult.Get(), pScratch.Get());
	return true;
}

bool TopLevelAS::Init(UINT maxInstance)
{
	MaxInstance = maxInstance;

	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs = {};
	inputs.Type			= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
	inputs.DescsLayout	= D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.NumDescs		= maxInstance;
	inputs.Flags		= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;

	pInstances = CreateUploadBuffer(sizeof(D3D12_RAYTRACING_INSTANCE_DESC) * maxInstance);
	return pInstances && CreateBuffers(inputs, pResult, pScratch);
}

void TopLevelAS::Build(const std::vector<Instance>& instances)
{
	assert(instances.size() <= MaxInstance);

	// インスタンスの配置を書き込む
	// （毎フレームGPUの完了を待っているため、バッファは1つで上書きしてよい）
	D3D12_RAYTRACING_INSTANCE_DESC* dest = nullptr;
	const CD3DX12_RANGE readRange(0, 0); // CPUからは読み取らない
	if (FAILED(pInstances->Map(0, &readRange, reinterpret_cast<void**>(&dest)))) { return; }
	for (size_t i = 0; i < instances.size(); ++i)
	{
		D3D12_RAYTRACING_INSTANCE_DESC desc = {};
		// DXRは列ベクトル用の3x4行列を要求する（XMStoreFloat3x4は転置して書き込む）
		DirectX::XMStoreFloat3x4(
			reinterpret_cast<DirectX::XMFLOAT3X4*>(desc.Transform),
			DirectX::XMLoadFloat4x4(&instances[i].world)
		);
		desc.InstanceMask							= 0xFF;	// TraceRayのマスクとのANDが0なら無視される
		desc.InstanceContributionToHitGroupIndex	= instances[i].hitRecord;
		desc.AccelerationStructure					= instances[i].blas;
		dest[i] = desc;
	}
	pInstances->Unmap(0, nullptr);

	D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs = {};
	inputs.Type				= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
	inputs.DescsLayout		= D3D12_ELEMENTS_LAYOUT_ARRAY;
	inputs.NumDescs			= static_cast<UINT>(instances.size());
	inputs.InstanceDescs	= pInstances->GetGPUVirtualAddress();
	inputs.Flags			= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
	ExecuteBuild(inputs, pResult.Get(), pScratch.Get());
}
