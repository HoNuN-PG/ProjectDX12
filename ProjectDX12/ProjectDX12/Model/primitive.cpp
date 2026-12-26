
#include "Model/primitive.h"
#include "Scene/SceneManager.h"
#include "System/GameObject/GameObject.h"
#include "System/Rendering/ConstantBuffer/ConstantWVP.h"
#include "System/Rendering/RenderingEngine.h"

void Primitive::Draw()
{
	pMaterialRegistry->Register2RenderingEngine(Owner);
}

void Primitive::Rendering()
{
	RenderingEngine* engine = SceneManager::GetRenderingEngine();
	assert(engine);
	Material::RenderingTiming current = engine->GetCurrentRenderingTiming();
	std::vector<MaterialRegistry::MeshMaterialInfo> infos = pMaterialRegistry->GetRenderingMaterial(current, engine->GetCurrentRenderingPassType());
	
	for (auto&& info : infos)
	{
		// モデルに無いメッシュは描画しない
		if (info.meshIdx >= pMesh.size())
		{
			continue;
		}

		// マテリアル設定
		info.material->WriteWVP(CalcConstantWVP::Calc3DMatrix(Owner->GetWorldMatrix()), info.materialInstanceIdx);
		info.material->Bind(info.materialInstanceIdx);
		// 描画
		pMesh[info.meshIdx]->Draw();
	}
}
