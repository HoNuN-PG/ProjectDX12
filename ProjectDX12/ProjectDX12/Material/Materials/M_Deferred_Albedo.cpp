
#include "Material/Materials/M_Deferred_Albedo.h"

void M_Deferred_Albedo::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0); // WVP行列（b0）
	AddTextureSRV(D3D12_SHADER_VISIBILITY_PIXEL, 0, 0); // アルベドテクスチャ（t0）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_Object.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_Deferred.cso";
	SetUp(pipeline);
}
