
#include <algorithm>

#include "Model/MaterialRegistry.h"
#include "System/GameObject/GameObject.h"
#include "System/Rendering/RenderingEngine.h"

MaterialRegistry::~MaterialRegistry()
{
	for (auto&& item = Materials.begin(); item != Materials.end(); ++item)
	{
		const std::vector<Material::MaterialInstanceData>& instances = item->second;
		for (int i = 0; i < instances.size(); ++i)
		{
			// マテリアルインスタンスの削除
			instances[i].first->RemoveMaterialInstance(instances[i].second);
		}
	}
}

void MaterialRegistry::SetUp(const SetupData& materials)
{
	for (auto&& item = materials.begin(); item != materials.end(); ++item)
	{
		for(int i = 0; i < item->second.size(); ++i)
		{ 
			// メッシュごとにマテリアルインスタンスを作成
			Material::MaterialInstanceData instance;
			instance.first = item->second[i]; // マテリアル
			instance.second = item->second[i]->AddMaterialInstance(); // マテリアルインスタンスインデックス
			Materials[item->first].push_back(instance); // メッシュごとに使用するマテリアルインスタンスを追加
		}
	}
}

void MaterialRegistry::Register2RenderingEngine(class GameObject* owner)
{
	// 描画先（タイミング・パス）ごとに登録済みのマテリアル
	std::vector<Material*> registered;

	for (auto&& item = Materials.begin(); item != Materials.end(); ++item)
	{
		for (const Material::MaterialInstanceData& instance : item->second)
		{
			Material* material = instance.first.get();
			const UINT timing = material->GetRenderTiming();
			const UINT passType = material->GetPassType();

			// すでに登録済みの描画先なら無効
			bool isRegistered = std::any_of(registered.begin(), registered.end(),
				[&](Material* other) { return IsRenderedIn(*other, timing, passType); });
			if (isRegistered)
			{
				continue;
			}
			// 登録
			registered.push_back(material);
			owner->Add2RenderingEngine(timing, passType);
		}
	}
}

bool MaterialRegistry::IsRenderedIn(Material& material, UINT timing, UINT passType)
{
	if (material.GetRenderTiming() != timing) // 描画タイミングが一致しない
	{
		return false;
	}
	
	// 描画タイミング・パスが一致するか？
	// ここに来る時点で描画タイミングは同じ
	// IsPassTypeUsed()がfalseならタイミングに対してパスが1つ=タイミングもパスも一致する
	return !RenderingEngine::IsPassTypeUsed(timing) || material.GetPassType() == passType;
}

std::vector<MaterialRegistry::MeshMaterialInfo> MaterialRegistry::GetRenderingMaterial(UINT timing, UINT passType)
{
	std::vector<MeshMaterialInfo> infos;

	for (auto&& item = Materials.begin(); item != Materials.end(); ++item)
	{
		const std::vector<Material::MaterialInstanceData>& instances = item->second;
		for (int i = 0; i < instances.size(); ++i)
		{
			// 描画タイミングやパスが異なれば無効
			if (!IsRenderedIn(*instances[i].first, timing, passType))
			{
				continue;
			}

			// 構造体に詰める
			MeshMaterialInfo info;
			info.meshIdx = item->first;
			info.material = instances[i].first;
			info.materialInstanceIdx = instances[i].second;
			infos.push_back(info);
		}
	}

	return infos;
}