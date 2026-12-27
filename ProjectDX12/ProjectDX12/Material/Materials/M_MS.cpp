
#include <algorithm>

#include "GameObject/Camera/CameraBase.h"
#include "Material/Materials/M_MS.h"

void M_MSBase::AddAmpShaderSRVs()
{
	AmpShaderSRVStartSlot = AddMeshletSRV(D3D12_SHADER_VISIBILITY_AMPLIFICATION, 0); // メッシュレットごとのカリングデータ（t0）
}

void M_MSBase::AddMeshShaderSRVs()
{
	MeshShaderSRVStartSlot = AddMeshletSRV(D3D12_SHADER_VISIBILITY_MESH, 0); // 頂点（t0）
	AddMeshletSRV(D3D12_SHADER_VISIBILITY_MESH, 1); // メッシュレット（t1）
	AddMeshletSRV(D3D12_SHADER_VISIBILITY_MESH, 2); // 頂点インデックス（t2）
	AddMeshletSRV(D3D12_SHADER_VISIBILITY_MESH, 3); // プリミティブインデックス（t3）
}

void M_MS::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_MESH, 0); // WVP行列（b0）
	AddMeshShaderSRVs(); // 頂点・メッシュレット・頂点インデックス・プリミティブインデックス

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.MSFile = L"../game/assets/shader/MS_Object.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_MS.cso";
	SetUp(pipeline);
}

void M_MSCulling::Initialize(Description desc)
{
	// 定数バッファ
	pCullInfo = std::make_unique<TypedConstantBuffer<CULL_INFO>>(pHeap);

	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_AMPLIFICATION, 0); // WVP行列（b0）
	AddCBV(D3D12_SHADER_VISIBILITY_AMPLIFICATION, 1, pCullInfo->GetHandle()); // カリング用の視錐台の6平面（b1）
	MeshletInfoParamIdx = AddCBV(D3D12_SHADER_VISIBILITY_AMPLIFICATION, 2); // メッシュレット数（b2）。マテリアルインスタンスに合わせてBindで設定する
	AddAmpShaderSRVs(); // カリングデータ
	AddWVP(D3D12_SHADER_VISIBILITY_MESH, 0); // WVP行列（b0）
	AddMeshShaderSRVs(); // 頂点・メッシュレット・頂点インデックス・プリミティブインデックス

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.ASFile = L"../game/assets/shader/AS_CullingObject.cso";
	pipeline.MSFile = L"../game/assets/shader/MS_CullingObject.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_MS.cso";
	SetUp(pipeline);
}

void M_MSCulling::OnCreateMaterialInstance()
{
	MeshletInfos.push_back(std::make_unique<TypedConstantBuffer<MESHLET_INFO>>(pHeap));
}

void M_MSCulling::Bind(UINT materialinstance)
{
	// フラスタム
	const std::vector<DirectX::XMFLOAT4> planes = CameraBase::GetMainFrustumPlanes();
	CULL_INFO info = {};
	assert(planes.size() == _countof(info.planes));
	std::copy(planes.begin(), planes.end(), info.planes);
	pCullInfo->Write(info);

	// メッシュレット数
	SetHandle(MeshletInfoParamIdx, MeshletInfos[materialinstance]->GetHandle());

	Material::Bind(materialinstance);
}

void M_MSCulling::WriteMeshletCount(int count, UINT instance)
{
	MESHLET_INFO info = {};
	info.meshletCount = static_cast<UINT>(count);
	MeshletInfos[instance]->Write(info);
}
