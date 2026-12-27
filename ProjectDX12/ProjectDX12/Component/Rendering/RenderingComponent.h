#ifndef ___RENDERING_COMPONENT_H___
#define ___RENDERING_COMPONENT_H___

#include <memory>
#include <vector>

#include "Model/MaterialRegistry.h"
#include "Model/MeshBuffer.h"
#include "System/Component/Component.h"

class RenderingEngine;

/// <summary>
/// 描画コンポーネント
/// </summary>
class RenderingComponent : public Component
{
public:

	using Component::Component;

	virtual ~RenderingComponent() {};

	virtual void Init() override {};
	virtual void Uninit() override {}
	virtual void Update() override {}
	/// <summary>
	/// レンダリングエンジンに描画登録
	/// </summary>
	virtual void Draw() override;

	/// <summary>
	/// 現在の描画タイミング・パスに対応するメッシュを描画（描画パスから呼ばれる）
	/// </summary>
	/// <param name="engine">描画中のレンダリングエンジン</param>
	virtual void Rendering(RenderingEngine& engine);

public:

	// メッシュのマテリアルインスタンスを取得
	virtual std::vector<Material::MaterialInstanceData> GetMeshMaterialInstances(UINT meshIdx) { return pMaterialRegistry->GetMaterialInstances(meshIdx); }

protected:

	/// <summary>
	/// メッシュに割り当てるマテリアルの設定
	/// </summary>
	void SetUpMaterials(const MaterialRegistry::SetupData& materials);

	/// <summary>
	/// メッシュの数
	/// </summary>
	virtual UINT GetMeshCount() const = 0;

	/// <summary>
	/// メッシュの描画（マテリアルは設定済み）
	/// </summary>
	/// <param name="meshIdx">メッシュインデックス</param>
	/// <param name="material">設定中のマテリアル</param>
	/// <param name="materialInstance">マテリアルインスタンスインデックス</param>
	virtual void DrawMesh(UINT meshIdx, Material& material, UINT materialInstance) = 0;

protected:

	// マテリアルデータ
	std::unique_ptr<MaterialRegistry> pMaterialRegistry;

};

/// <summary>
/// メッシュ描画コンポーネント
/// </summary>
class MRenderingComponent : public RenderingComponent
{
public:

	using RenderingComponent::RenderingComponent;

	virtual ~MRenderingComponent() {};

protected:

	virtual UINT GetMeshCount() const override { return static_cast<UINT>(pMesh.size()); }
	virtual void DrawMesh(UINT meshIdx, Material& material, UINT materialInstance) override;

protected:

	// メッシュデータ
	std::vector<std::unique_ptr<MeshBuffer>> pMesh;

};

/// <summary>
/// メッシュレット描画コンポーネント
/// </summary>
class MLRenderingComponent : public RenderingComponent
{
public:

	using RenderingComponent::RenderingComponent;

	virtual ~MLRenderingComponent() {};

protected:

	virtual UINT GetMeshCount() const override { return static_cast<UINT>(pMesh.size()); }
	virtual void DrawMesh(UINT meshIdx, Material& material, UINT materialInstance) override;

protected:

	// メッシュデータ
	std::vector<std::unique_ptr<MeshletBuffer>> pMesh;

};

#endif