
#include "Material/Material.h"
#include "Scene/SceneManager.h"
#include "System/Rendering/RenderingEngine.h"

Material::Material()
	:
	MaterialInstanceCount(0),
	Timing(RenderingTiming::Forward),
	PassType(RenderingPass::RenderingPassType::None),
	pHeap(nullptr)
{
}

void Material::Initialize(std::shared_ptr<Material> material, Description desc)
{
	assert(desc.pHeap);
	assert(material->RootParameters.empty()); // 初期化は一度だけ

	material->Timing = desc.Timing;
	material->PassType = desc.PassType;
	material->pHeap = desc.pHeap;
	material->Initialize(desc);
}

UINT Material::AddWVP(D3D12_SHADER_VISIBILITY shader, UINT slot)
{
	const UINT idx = AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE_CBV, shader, slot, {}, TRUE);
	WVPParameters.push_back(idx);
	return idx;
}

UINT Material::AddCBV(D3D12_SHADER_VISIBILITY shader, UINT slot, DescriptorHeap::Handle handle)
{
	return AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE_CBV, shader, slot, handle.hGPU, TRUE);
}

UINT Material::AddSRV(D3D12_SHADER_VISIBILITY shader, UINT slot, DescriptorHeap::Handle handle)
{
	return AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, shader, slot, handle.hGPU, TRUE);
}

UINT Material::AddTextureSRV(D3D12_SHADER_VISIBILITY shader, UINT slot, UINT textureIdx)
{
	const UINT idx = AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, shader, slot, {}, TRUE);
	TextureParameters.push_back({ idx, textureIdx });
	return idx;
}

UINT Material::AddMeshletSRV(D3D12_SHADER_VISIBILITY shader, UINT slot)
{
	// RootSignatureは増幅/メッシュシェーダーのSRVをルートSRVとして作成する
	assert(shader == D3D12_SHADER_VISIBILITY_AMPLIFICATION || shader == D3D12_SHADER_VISIBILITY_MESH);
	return AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, shader, slot, {}, FALSE);
}

UINT Material::AddParameter(D3D12_DESCRIPTOR_RANGE_TYPE type, D3D12_SHADER_VISIBILITY shader, UINT slot, D3D12_GPU_DESCRIPTOR_HANDLE handle, BOOL bUseDescriptorTable)
{
	assert(!pRootSignatureData); // SetUpの後に追加しても反映されない

	RootParameters.push_back({ type, slot, 1, shader });
	BindSettings.push_back({ handle, bUseDescriptorTable });
	return static_cast<UINT>(RootParameters.size()) - 1;
}

void Material::SetHandle(UINT paramIdx, DescriptorHeap::Handle handle)
{
	assert(paramIdx < BindSettings.size());
	BindSettings[paramIdx].handle = handle.hGPU;
}

DescriptorHeap::Handle Material::CopyGlobalConstantBuffer(UINT key)
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);

	const DescriptorHeap::Handle src = engine->GetResource().GetGlobalConstantBufferResource(key);
	assert(src.hCPU.ptr != 0);
	const DescriptorHeap::Handle dest = pHeap->Allocate();
	GetDevice()->CopyDescriptorsSimple(1, dest.hCPU, src.hCPU, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	return dest;
}

PipelineState::Description Material::CreatePipelineDesc(const Description& desc) const
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);

	PipelineState::Description pipeline = {};
	pipeline.pInputLayout = PipelineState::IED_POS_NOR_TEX_COLOR; // メッシュシェーダーでは使用されない
	pipeline.InputLayoutNum = PipelineState::IED_POS_NOR_TEX_COLOR_COUNT;
	pipeline.CullMode = desc.CullMode;
	pipeline.RenderTargetFormat = engine->GetPassFormat(Timing, PassType);
	pipeline.DepthTest = desc.DepthTest;
	pipeline.DepthWrite = desc.DepthWrite;
	return pipeline;
}

void Material::SetUp(PipelineState::Description pipeline, D3D12_TEXTURE_ADDRESS_MODE sample)
{
	// ルートシグネチャ
	RootSignature::Description rootsignature(RootParameters.data(), static_cast<UINT>(RootParameters.size()), sample);
	pRootSignatureData = std::make_unique<RootSignature>(rootsignature);

	// パイプライン
	pipeline.pRootSignature = pRootSignatureData->Get();
	pPipelineData = std::make_unique<PipelineState>(pipeline);
}

UINT Material::AddMaterialInstance()
{
	// 未使用のマテリアルインスタンスがあれば使用
	for (UINT i = 0; i < MaterialInstanceCount; ++i)
	{
		if (!MaterialInstanceList[i])
		{
			MaterialInstanceList[i] = true;
			return i;
		}
	}

	// 空きが無ければ新たに確保
	MaterialInstanceList.push_back(true);
	WVP.push_back(std::make_unique<TypedConstantBuffer<ConstantWVP>>(pHeap));
	OnCreateMaterialInstance();
	return MaterialInstanceCount++;
}

void Material::RemoveMaterialInstance(UINT instance)
{
	if(instance < MaterialInstanceList.size())
	{
		MaterialInstanceList[instance] = false;
	}
}

void Material::AddTexture(const char* path)
{
	Texture::Description desc = {};
	desc.fileName = path;
	desc.pHeap = pHeap;
	Textures.push_back(std::make_unique<Texture>(desc));
}

void Material::WriteWVP(const ConstantWVP& data, UINT instance)
{
	// WVP書き込み
	WVP[instance]->Write(data);
}

void Material::Bind(UINT materialinstance)
{
	// マテリアルインスタンスのWVP
	for (UINT paramIdx : WVPParameters)
	{
		SetHandle(paramIdx, WVP[materialinstance]->GetHandle());
	}
	// テクスチャ（初期化の後に追加されるためここで設定する）
	for (const TextureParameter& param : TextureParameters)
	{
		assert(param.textureIdx < Textures.size());
		SetHandle(param.paramIdx, Textures[param.textureIdx]->GetHandle());
	}
	// ディスクリプタの設定漏れチェック
	for (const RootSignature::BindSetting& setting : BindSettings)
	{
		assert(!setting.bUseDescriptorTable || setting.handle.ptr != 0);
	}

	pHeap->Bind();
	pRootSignatureData->Bind(BindSettings.data(), static_cast<UINT>(BindSettings.size()));
	pPipelineData->Bind();
}
