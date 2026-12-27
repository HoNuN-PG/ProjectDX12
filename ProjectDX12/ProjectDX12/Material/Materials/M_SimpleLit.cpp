
#include "Material/Materials/M_SimpleLit.h"
#include "System/Rendering/GlobalResourceKey.h"

void M_SimpleLit::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0); // WVP行列（b0）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 0, CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Camera)); // カメラの位置と向き（b0）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 1, CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Light)); // ライトの位置・向き・色・強さ（b1）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_Object.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_SimpleLit.cso";
	SetUp(pipeline);
}

void M_OpaqueSimpleLit::Initialize(Description desc)
{
	// 定数バッファ
	pCommon = std::make_unique<TypedConstantBuffer<CommonParam>>(pHeap);
	pCommon->Write({ 0.2f });

	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0); // WVP行列（b0）
	AddTextureSRV(D3D12_SHADER_VISIBILITY_PIXEL, 0, 0); // アルベドテクスチャ（t0）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 0, CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Camera)); // カメラの位置と向き（b0）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 1, CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Light)); // ライトの位置・向き・色・強さ（b1）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 2, pCommon->GetHandle()); // アルファカットのしきい値（b2）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_Object.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_OpaqueSimpleLit.cso";
	SetUp(pipeline);
}
