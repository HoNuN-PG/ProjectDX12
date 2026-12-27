#ifndef ___MODEL_H___
#define ___MODEL_H___

#include "Component/Rendering/RenderingComponent.h"

/// <summary>
/// モデル（頂点シェーダーで描画）
/// </summary>
class Model : public MRenderingComponent
{
public:

	using MRenderingComponent::MRenderingComponent;

	virtual ~Model() {}

public:

	void Create(const char* path, const MaterialRegistry::SetupData& materials);

};

/// <summary>
/// メッシュレットに分割したモデル（メッシュシェーダーで描画）
/// </summary>
class MeshletModel : public MLRenderingComponent
{
public:

	using MLRenderingComponent::MLRenderingComponent;

	virtual ~MeshletModel() {}

public:

	void Create(const char* path, const MaterialRegistry::SetupData& materials);

};

#endif
