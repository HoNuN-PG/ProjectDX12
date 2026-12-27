
#include "Material/Materials/M_DepthNormal.h"

void M_DepthNormal::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0); // WVP行列（b0）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_DepthNormal.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_DepthNormal.cso";
	pipeline.Blend = PipelineState::BlendMode::None;
	SetUp(pipeline);
}
