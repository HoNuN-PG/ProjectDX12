
#include <algorithm>
#include <cfloat>
#include <imgui/imgui.h>

#include "GameObject/Camera/CameraBase.h"
#include "GameObject/Light/LightBase.h"
#include "Model/ModelLoader.h"
#include "Scene/Scenes/SceneRaytracing.h"

HRESULT SceneRaytracing::Init()
{
	pRenderer = std::make_unique<RaytracingRenderer>();
	if (!pRenderer->Init())
	{
		// 他のシーンに戻れるように、シーンの初期化自体は成功として扱う
		pRenderer.reset();
		return S_OK;
	}

	AddFloor(100.0f);

	// 同じBLASを、配置と色を変えて使い回す
	const LoadedModel spot = LoadModel("../game/assets/model/spot/spot.fbx");
	RotatingObject = AddObject(spot, 3.0f, { 0, 0, 0 }, { 0.9f, 0.9f, 0.9f });
	AddObject(spot, 2.0f, { -4, 0, 1 }, { 0.9f, 0.35f, 0.3f });
	AddObject(spot, 2.0f, { 4, 0, 1 }, { 0.3f, 0.5f, 0.9f });

	const LoadedModel statue = LoadModel("../game/assets/model/castles/staue/Staue01a.fbx");
	AddObject(statue, 6.0f, { 0, 0, 7 }, { 0.8f, 0.65f, 0.4f });

	return S_OK;
}

void SceneRaytracing::Uninit()
{
	pRenderer.reset();
}

void SceneRaytracing::Update()
{
	if (!pRenderer) { return; }

	// 行列を変えるだけで、TLASの再構築により影も含めて動く
	if (bRotate)
	{
		Angle += DirectX::XMConvertToRadians(0.5f);
		SetRotation(RotatingObject, Angle);
	}
}

void SceneRaytracing::Draw()
{
	ImGui::SetNextWindowPos({ 560, 20 }, ImGuiCond_FirstUseEver); // 左側のパネルと重ならない位置
	ImGui::Begin("Raytracing");
	if (pRenderer)
	{
		ImGui::Checkbox("Rotate", &bRotate);
	}
	else
	{
		ImGui::Text("DXR is not supported or failed to initialize.");
	}
	ImGui::End();
}

void SceneRaytracing::Rendering()
{
	if (!pRenderer) { return; }

	CameraBase* camera = GetRenderingEngine()->GetCamera();
	camera->DrawImGUI();
	pRenderer->Render(*camera, *GetLight(), *GetRenderingEngine()->GetCopy());
}

SceneRaytracing::LoadedModel SceneRaytracing::LoadModel(const char* path)
{
	LoadedModel model = {};
	model.boundsMin = { FLT_MAX, FLT_MAX, FLT_MAX };
	model.boundsMax = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
	DirectX::XMVECTOR vMin = DirectX::XMLoadFloat3(&model.boundsMin);
	DirectX::XMVECTOR vMax = DirectX::XMLoadFloat3(&model.boundsMax);
	for (const ModelLoader::Mesh& mesh : ModelLoader::Load(path))
	{
		if (mesh.Indices.empty()) { continue; }
		model.meshes.push_back(pRenderer->AddMesh(mesh));
		for (const ModelLoader::Vertex& vertex : mesh.Vertices)
		{
			const DirectX::XMVECTOR pos = DirectX::XMLoadFloat3(&vertex.pos);
			vMin = DirectX::XMVectorMin(vMin, pos);
			vMax = DirectX::XMVectorMax(vMax, pos);
		}
	}
	DirectX::XMStoreFloat3(&model.boundsMin, vMin);
	DirectX::XMStoreFloat3(&model.boundsMax, vMax);
	return model;
}

SceneRaytracing::Object SceneRaytracing::AddObject(const LoadedModel& model, float height, DirectX::XMFLOAT3 position, DirectX::XMFLOAT3 color)
{
	Object object = {};
	object.position = position;
	DirectX::XMStoreFloat4x4(&object.base, DirectX::XMMatrixIdentity());
	if (model.meshes.empty()) { return object; }

	// モデルごとに元の大きさが違うため、指定した高さに揃える
	const float scale = height / (std::max)(model.boundsMax.y - model.boundsMin.y, 0.0001f);
	DirectX::XMStoreFloat4x4(&object.base,
		DirectX::XMMatrixTranslation(
			-(model.boundsMin.x + model.boundsMax.x) * 0.5f,
			-model.boundsMin.y,
			-(model.boundsMin.z + model.boundsMax.z) * 0.5f) *
		DirectX::XMMatrixScaling(scale, scale, scale)
	);

	RaytracingRenderer::Material material;
	material.color = color;
	for (UINT mesh : model.meshes)
	{
		object.instances.push_back(pRenderer->AddInstance(mesh, object.base, material));
	}
	SetRotation(object, 0.0f);
	return object;
}

void SceneRaytracing::AddFloor(float size)
{
	const float half = size * 0.5f;
	const DirectX::XMFLOAT3 up = { 0, 1, 0 };
	const DirectX::XMFLOAT4 white = { 1, 1, 1, 1 };
	ModelLoader::Mesh mesh;
	mesh.Vertices =
	{
		{ { -half, 0,  half }, up, { 0, 0 }, white },
		{ {  half, 0,  half }, up, { 1, 0 }, white },
		{ { -half, 0, -half }, up, { 0, 1 }, white },
		{ {  half, 0, -half }, up, { 1, 1 }, white },
	};
	mesh.Indices = { 0, 1, 2, 2, 1, 3 };

	RaytracingRenderer::Material material;
	material.color = { 0.8f, 0.8f, 0.8f };
	material.checker = true;
	DirectX::XMFLOAT4X4 world;
	DirectX::XMStoreFloat4x4(&world, DirectX::XMMatrixIdentity());
	pRenderer->AddInstance(pRenderer->AddMesh(mesh), world, material);
}

void SceneRaytracing::SetRotation(const Object& object, float angle)
{
	DirectX::XMFLOAT4X4 world;
	DirectX::XMStoreFloat4x4(&world,
		DirectX::XMLoadFloat4x4(&object.base) *
		DirectX::XMMatrixRotationY(angle) *
		DirectX::XMMatrixTranslation(object.position.x, object.position.y, object.position.z)
	);
	for (UINT instance : object.instances)
	{
		pRenderer->SetInstanceWorld(instance, world);
	}
}
