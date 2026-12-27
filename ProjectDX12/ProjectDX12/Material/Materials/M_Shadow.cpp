
#include "Material/Materials/M_Shadow.h"
#include "Scene/SceneManager.h"
#include "System/Rendering/Pass/ShadowPass.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingEngine.h"

void M_ShadowMapsBase::AddShadowMapsParameters()
{
	for (UINT i = 0; i < ShadowParam::CASCADE_COUNT; ++i)
	{
		CascadeCBVs[i] = CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::ShadowMaps1 + i);
	}

	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0);
	AddCBV(D3D12_SHADER_VISIBILITY_VERTEX, 1, CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Light));
	CascadeParamIdx = AddCBV(D3D12_SHADER_VISIBILITY_VERTEX, 2); // 描画中のカスケードに合わせてBindで設定する
}

PipelineState::Description M_ShadowMapsBase::CreateShadowMapsPipelineDesc(const Description& desc) const
{
	PipelineState::Description pipeline = CreatePipelineDesc(desc);
	pipeline.VSFile = L"../game/assets/shader/VS_ShadowMap.cso";
	pipeline.DepthClip = FALSE;	// 範囲外のキャスターも深度をクランプして描く
	pipeline.Blend = PipelineState::BlendMode::None;
	return pipeline;
}

void M_ShadowMapsBase::Bind(UINT materialinstance)
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);

	// 描画中のカスケード番号はシャドウパスが持っている
	ShadowPass* pass = engine->GetRenderingPass<ShadowPass>(Timing, PassType);
	assert(pass);
	SetHandle(CascadeParamIdx, CascadeCBVs[pass->GetCurrentCascade()]);

	Material::Bind(materialinstance);
}

void M_SimpleShadowMaps::Initialize(Description desc)
{
	// ルートパラメータ
	AddShadowMapsParameters();

	// パイプライン
	PipelineState::Description pipeline = CreateShadowMapsPipelineDesc(desc);
	pipeline.PSFile = L"../game/assets/shader/PS_SimpleShadowMap.cso";
	SetUp(pipeline, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
}

void M_OpaqueSimpleShadowMaps::Initialize(Description desc)
{
	// 定数バッファ
	pCommon = std::make_unique<TypedConstantBuffer<CommonParam>>(pHeap);
	pCommon->Write({ 0.2f });

	// ルートパラメータ
	AddShadowMapsParameters();
	AddTextureSRV(D3D12_SHADER_VISIBILITY_PIXEL, 0, 0); // アルベド
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 0, pCommon->GetHandle());

	// パイプライン
	PipelineState::Description pipeline = CreateShadowMapsPipelineDesc(desc);
	pipeline.PSFile = L"../game/assets/shader/PS_OpaqueSimpleShadowMap.cso";
	SetUp(pipeline, D3D12_TEXTURE_ADDRESS_MODE_WRAP);
}

void M_ShadowRecieverBase::AddShadowRecieverParameters()
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);

	const DescriptorHeap::Handle camera = CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Camera);
	const DescriptorHeap::Handle light = CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::Light);
	const DescriptorHeap::Handle reciever = CopyGlobalConstantBuffer(GlobalConstantBufferResourceKey::ShadowReciever);

	// 頂点シェーダー
	AddWVP(D3D12_SHADER_VISIBILITY_VERTEX, 0);
	AddCBV(D3D12_SHADER_VISIBILITY_VERTEX, 1, light);
	AddCBV(D3D12_SHADER_VISIBILITY_VERTEX, 2, reciever);

	// ピクセルシェーダー
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 0, camera);
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 1, light);
	AddCBV(D3D12_SHADER_VISIBILITY_PIXEL, 2, reciever);

	// シャドウマップ（パスのテクスチャは作り直されないため、SRVのコピーは初期化時の一度だけでよい）
	const UINT firstTexture = bVSM ? ShadowPass::NearVSM : ShadowPass::Near;
	for (UINT i = 0; i < ShadowParam::CASCADE_COUNT; ++i)
	{
		const DescriptorHeap::Handle srv = pHeap->Allocate();
		engine->CopyPassTexture(srv.hCPU, Material::Shadow, 0, firstTexture + i);
		AddSRV(D3D12_SHADER_VISIBILITY_PIXEL, 10 + i, srv);
	}
}
