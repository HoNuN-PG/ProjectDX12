
#include "Material/Materials/M_SkyBox.h"

void M_SkyBox::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0);
	AddTextureSRV(D3D12_SHADER_VISIBILITY_PIXEL, 0, 0); // スカイボックス

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_Object.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_UnLit.cso";
	SetUp(pipeline);
}
