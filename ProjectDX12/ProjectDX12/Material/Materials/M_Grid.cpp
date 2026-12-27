
#include "Material/Materials/M_Grid.h"

DescriptorHeap::Handle GridParamHolder::CreateGridBuffer(DescriptorHeap* heap)
{
	pGridBuffer = std::make_unique<TypedConstantBuffer<Grid::GridParam>>(heap);
	return pGridBuffer->GetHandle();
}

void M_Grid::Initialize(Description desc)
{
	// ルートパラメータ
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0); // WVP行列（b0）
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 0, CreateGridBuffer(pHeap)); // グリッドの間隔と線の太さ（b0）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_WorldObject.cso";
	pipeline.PSFile = L"../game/assets/shader/PS_Grid.cso";
	SetUp(pipeline);
}

void M_Grid::Bind(UINT materialinstance)
{
	WriteGridParam();
	Material::Bind(materialinstance);
}

void M_GridShadow::Initialize(Description desc)
{
	// ルートパラメータ
	AddShadowRecieverParameters(); // WVP行列・カメラ・ライト・影の行列・シャドウマップ
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 3, CreateGridBuffer(pHeap)); // グリッドの間隔と線の太さ（b3）

	// パイプライン
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_ShadowReciever.cso";
	pipeline.PSFile = bVSM ? L"../game/assets/shader/PS_GridShadowVSM.cso" : L"../game/assets/shader/PS_GridShadow.cso";
	SetUp(pipeline);
}

void M_GridShadow::Bind(UINT materialinstance)
{
	WriteGridParam();
	Material::Bind(materialinstance);
}
