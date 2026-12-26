#ifndef ___MESH_MATERIAL_MANAGER_H___
#define ___MESH_MATERIAL_MANAGER_H___

#include <memory>
#include <vector>

#include "Material/Material.h"

/**
* @class MaterialRegistry
* @brief メッシュのマテリアルを所有/管理する
* @note RenderingComponentが所有している
*/
class MaterialRegistry
{
public:

	// メッシュインデックス/メッシュに割り当てるマテリアル
	using SetupData = std::unordered_map<UINT, std::vector<std::shared_ptr<Material>>>;

	// メッシュインデックス/メッシュに割り当てるマテリアルインスタンス
	using MeshMaterialData = std::unordered_map<UINT, std::vector<Material::MaterialInstanceData>>;

public:

	// メッシュのマテリアルの情報
	struct MeshMaterialInfo
	{
		UINT meshIdx;						// メッシュインデックス
		std::shared_ptr<Material> material; // マテリアルインスタンス
		UINT materialInstanceIdx;			// マテリアルインスタンスインデックス
	};

public:

	MaterialRegistry() {}
	~MaterialRegistry();

public:

	/// <summary>
	/// セットアップ
	/// １つのメッシュに対して同じ描画タイミング・パスのマテリアルを複数設定することはできない（描画タイミング・パスで描画対象を特定するため）
	/// </summary>
	/// <param name="materials"></param>
	void SetUp(const SetupData& materials);

	/// <summary>
	/// レンダリングエンジンにオブジェクトを描画登録
	/// </summary>
	/// <param name="owner"></param>
	void Register2RenderingEngine(class GameObject* owner);

private:

	/// <summary>
	/// マテリアルの描画先が指定したタイミング・パスと一致するかチェック
	/// パスの種類を区別しないタイミングではタイミングだけを比較する
	/// </summary>
	/// <param name="material"></param>
	/// <param name="timing">描画タイミング</param>
	/// <param name="passType">パスの種類</param>
	/// <returns></returns>
	static bool IsRenderedIn(Material& material, UINT timing, UINT passType);

public:

	/// <summary>
	/// メッシュが使用しているマテリアルインスタンスを取得
	/// </summary>
	/// <param name="mesh">メッシュインデックス</param>
	/// <returns></returns>
	std::vector<Material::MaterialInstanceData> GetMaterialInstances(UINT mesh) { return Materials.contains(mesh) ? Materials[mesh] : std::vector<Material::MaterialInstanceData>(); }

	/// <summary>
	/// 指定したタイミング・パスで描画されるマテリアルインスタンスを取得
	/// </summary>
	/// <param name="timing">描画タイミング</param>
	/// <param name="passType">パスの種類</param>
	/// <returns></returns>
	std::vector<MeshMaterialInfo> GetRenderingMaterial(UINT timing, UINT passType);

private:

	MeshMaterialData Materials;

};

#endif