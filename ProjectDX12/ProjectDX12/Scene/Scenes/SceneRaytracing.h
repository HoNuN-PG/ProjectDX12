#ifndef __SCENE_RAYTRACING_H__
#define __SCENE_RAYTRACING_H__

#include <memory>
#include <vector>

#include "Scene/SceneBase.h"
#include "System/Raytracing/RaytracingRenderer.h"

/// <summary>
/// DXRの学習用シーン（RenderingEngineの描画パスは使わず、RaytracingRendererで描画する）
/// </summary>
class SceneRaytracing : public SceneBase
{
public:

	HRESULT Init() override;
	void Uninit() override;
	void Update() override;
	void Draw() override;

protected:

	void Rendering() override;

private:

	/// <summary>
	/// 床に置いた物体（複数のメッシュで構成される場合がある）
	/// </summary>
	struct Object
	{
		std::vector<UINT>	instances;
		DirectX::XMFLOAT4X4	base;		// 大きさを揃えて、足元の中心を原点に合わせる行列
		DirectX::XMFLOAT3	position;
	};

	/// <summary>
	/// 読み込んだモデル
	/// </summary>
	struct LoadedModel
	{
		std::vector<UINT>	meshes;
		DirectX::XMFLOAT3	boundsMin;
		DirectX::XMFLOAT3	boundsMax;
	};

	LoadedModel LoadModel(const char* path);
	Object AddObject(const LoadedModel& model, float height, DirectX::XMFLOAT3 position, DirectX::XMFLOAT3 color);
	void AddFloor(float size);
	void SetRotation(const Object& object, float angle);

private:

	std::unique_ptr<RaytracingRenderer>	pRenderer; // DXR非対応・初期化失敗のときはnullptr
	Object	RotatingObject;
	float	Angle = 0.0f;
	bool	bRotate = true;

};

#endif
