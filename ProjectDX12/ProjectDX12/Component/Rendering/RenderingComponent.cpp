
#include "Component/Rendering/RenderingComponent.h"
#include "Scene/SceneManager.h"
#include "System/GameObject/GameObject.h"
#include "System/Rendering/ConstantBuffer/ConstantWVP.h"
#include "System/Rendering/RenderingEngine.h"

void RenderingComponent::SetUpMaterials(const MaterialRegistry::SetupData& materials)
{
	pMaterialRegistry = std::make_unique<MaterialRegistry>();
	pMaterialRegistry->SetUp(materials);
}

void RenderingComponent::Draw()
{
	pMaterialRegistry->Register2RenderingEngine(Owner);
}

void RenderingComponent::Rendering()
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);

	// 現在の描画タイミング・パスで描画するマテリアルを取得
	const std::vector<MaterialRegistry::MeshMaterialInfo> infos =
		pMaterialRegistry->GetRenderingMaterial(engine->GetCurrentRenderingTiming(), engine->GetCurrentRenderingPassType());
	if (infos.empty()) { return; }

	const ConstantWVP wvp = CalcConstantWVP::Calc3DMatrix(Owner->GetWorldMatrix());
	for (const MaterialRegistry::MeshMaterialInfo& info : infos)
	{
		// 読み込みに失敗した、またはモデルに無いメッシュは描画しない
		if (info.meshIdx >= GetMeshCount())
		{
			continue;
		}

		// マテリアル設定
		info.material->WriteWVP(wvp, info.materialInstanceIdx);
		info.material->Bind(info.materialInstanceIdx);
		// 描画
		DrawMesh(info.meshIdx, *info.material, info.materialInstanceIdx);
	}
}

void MRenderingComponent::DrawMesh(UINT meshIdx, Material& material, UINT materialInstance)
{
	pMesh[meshIdx]->Draw();
}

void MLRenderingComponent::DrawMesh(UINT meshIdx, Material& material, UINT materialInstance)
{
	MeshletBuffer& mesh = *pMesh[meshIdx];
	material.WriteMeshletCount(mesh.GetMeshletCount(), materialInstance);
	mesh.Draw(material.GetAmpShaderSRVStartSlot(), material.GetMeshShaderSRVStartSlot());
}
