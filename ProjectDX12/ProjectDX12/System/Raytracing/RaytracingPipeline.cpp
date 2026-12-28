
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")

#include "System/Raytracing/RaytracingPipeline.h"

namespace
{
	// レイの再帰の深さ（カメラからのレイ→影のレイ）。深いほど遅くなるため必要最小限にする
	constexpr UINT MAX_RECURSION = 2;
	// ペイロードの最大サイズ（シェーダーのRadiancePayload：float3）
	constexpr UINT MAX_PAYLOAD_SIZE = sizeof(float) * 3;
	// 三角形の交差情報のサイズ（BuiltInTriangleIntersectionAttributes：float2）
	constexpr UINT MAX_ATTRIBUTE_SIZE = sizeof(float) * 2;

	ComPtr<ID3D12RootSignature> CreateRootSignature(const D3D12_ROOT_SIGNATURE_DESC& desc)
	{
		ComPtr<ID3DBlob> blob;
		ComPtr<ID3DBlob> error;
		if (FAILED(D3D12SerializeRootSignature(&desc, D3D_ROOT_SIGNATURE_VERSION_1_0, blob.GetAddressOf(), error.GetAddressOf())))
		{
			if (error) { OutputDebugStringA(static_cast<const char*>(error->GetBufferPointer())); }
			return nullptr;
		}

		ComPtr<ID3D12RootSignature> rootSignature;
		HRESULT hr = GetDevice()->CreateRootSignature(
			0,
			blob->GetBufferPointer(),
			blob->GetBufferSize(),
			IID_PPV_ARGS(rootSignature.GetAddressOf())
		);
		return SUCCEEDED(hr) ? rootSignature : nullptr;
	}
}

bool RaytracingPipeline::Init()
{
	return CreateRootSignatures() && CreateStateObject();
}

void RaytracingPipeline::Bind()
{
	// レイトレーシングはコンピュート側のルートシグネチャを使う
	GetCommandList()->SetComputeRootSignature(pGlobalRootSignature.Get());
	// PSOと違いSetPipelineState1で設定する
	GetCommandList()->SetPipelineState1(pStateObject.Get());
}

bool RaytracingPipeline::CreateRootSignatures()
{
	// グローバル：全シェーダーから見える引数。コマンドリストで設定する
	{
		CD3DX12_DESCRIPTOR_RANGE output;
		output.Init(D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0); // UAVのディスクリプタ1つをu0に対応させる

		CD3DX12_ROOT_PARAMETER param[MAX_GLOBAL_ROOT_PARAMETER]; // ルートパラメーターを3つ用意
		param[Output].InitAsDescriptorTable(1, &output); // UAV
		param[Scene].InitAsShaderResourceView(0); // TLAS(SRV)
		param[Frame].InitAsConstantBufferView(0); // フレーム情報(CBV)

		const CD3DX12_ROOT_SIGNATURE_DESC desc(_countof(param), param);
		pGlobalRootSignature = CreateRootSignature(desc);
	}
	// ローカル：レコードごとに変わる引数。シェーダーテーブルに直接書き込む
	{
		CD3DX12_ROOT_PARAMETER param[3];
		param[0].InitAsShaderResourceView(0, 1); // HitArgument::vtx
		param[1].InitAsShaderResourceView(1, 1); // HitArgument::idx
		param[2].InitAsConstants(4, 0, 1);	// HitArgument::color, checker(ビュー(アドレス)じゃなくて直接値を渡す)

		CD3DX12_ROOT_SIGNATURE_DESC desc(_countof(param), param);
		desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_LOCAL_ROOT_SIGNATURE;
		pLocalRootSignature = CreateRootSignature(desc);
	}
	return pGlobalRootSignature && pLocalRootSignature;
}

bool RaytracingPipeline::CreateStateObject()
{
	ComPtr<ID3DBlob> shader;
	if (FAILED(D3DReadFileToBlob(L"../game/assets/shader/RT_Basic.cso", shader.GetAddressOf())))
	{
		return false;
	}

	// ステートオブジェクトは、部品（サブオブジェクト）の一覧として作成する
	// サブオブジェクト=ステートオブジェクトを構成する設定の1項目(何の設定かとその内容が入っている)
	CD3DX12_STATE_OBJECT_DESC desc(D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE);

	// シェーダー本体（1ファイルに複数の関数が入っている。関数を指定しなければ全て使う）
	auto library = desc.CreateSubobject<CD3DX12_DXIL_LIBRARY_SUBOBJECT>();
	const CD3DX12_SHADER_BYTECODE bytecode(shader.Get());
	library->SetDXILLibrary(&bytecode);

	// ヒットグループ（物体に当たったときに使うシェーダーの組。Any HitとIntersectionは省略できる）
	auto hitGroup = desc.CreateSubobject<CD3DX12_HIT_GROUP_SUBOBJECT>();
	hitGroup->SetHitGroupType(D3D12_HIT_GROUP_TYPE_TRIANGLES);
	hitGroup->SetClosestHitShaderImport(CLOSEST_HIT);
	hitGroup->SetHitGroupExport(HIT_GROUP);

	// レイが運ぶデータのサイズ
	auto shaderConfig = desc.CreateSubobject<CD3DX12_RAYTRACING_SHADER_CONFIG_SUBOBJECT>();
	shaderConfig->Config(MAX_PAYLOAD_SIZE, MAX_ATTRIBUTE_SIZE);

	// ローカルルートシグネチャと、それを使うヒットグループの関連付け
	auto local = desc.CreateSubobject<CD3DX12_LOCAL_ROOT_SIGNATURE_SUBOBJECT>();
	local->SetRootSignature(pLocalRootSignature.Get());
	auto association = desc.CreateSubobject<CD3DX12_SUBOBJECT_TO_EXPORTS_ASSOCIATION_SUBOBJECT>();
	association->SetSubobjectToAssociate(*local);
	association->AddExport(HIT_GROUP);

	// グローバルルートシグネチャ
	auto global = desc.CreateSubobject<CD3DX12_GLOBAL_ROOT_SIGNATURE_SUBOBJECT>();
	global->SetRootSignature(pGlobalRootSignature.Get());

	// 再帰の深さ
	auto pipelineConfig = desc.CreateSubobject<CD3DX12_RAYTRACING_PIPELINE_CONFIG_SUBOBJECT>();
	pipelineConfig->Config(MAX_RECURSION);

	if (FAILED(GetDevice()->CreateStateObject(desc, IID_PPV_ARGS(pStateObject.GetAddressOf()))))
	{
		return false;
	}
	return SUCCEEDED(pStateObject.As(&pProperties));
}
