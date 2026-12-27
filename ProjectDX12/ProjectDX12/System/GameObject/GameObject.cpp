
#include "Component/Rendering/RenderingComponent.h"
#include "System/GameObject/GameObject.h"
#include "System/Rendering/RenderingEngine.h"

void GameObject::InitBase(class RenderingEngine* engine)
{
	pEngine = engine;
	Init();
}

void GameObject::UninitBase()
{
	for (const std::shared_ptr<GameObject>& child : ChildGameObjects)
	{
		child->UninitBase();
	}
	for (const std::shared_ptr<Component>& component : Components)
	{
		component->Uninit();
	}
	Uninit();

	ChildGameObjects.clear();
	Components.clear();
}

void GameObject::UpdateBase()
{
	for (const std::shared_ptr<GameObject>& child : ChildGameObjects)
	{
		child->UpdateBase();
	}
	for (const std::shared_ptr<Component>& component : Components)
	{
		component->Update();
	}
	Update();
}

void GameObject::DrawBase(DirectX::XMFLOAT4X4 ParentMatrix)
{
	DirectX::XMMATRIX scale, rot, trans;
	scale	= DirectX::XMMatrixScaling(Scale.x, Scale.y, Scale.z);
	rot		= DirectX::XMMatrixRotationRollPitchYaw(Rotation.x,Rotation.y, Rotation.z);
	trans	= DirectX::XMMatrixTranslation(Position.x, Position.y,Position.z);
	DirectX::XMStoreFloat4x4(
		&fx4World,
		scale * rot * trans * DirectX::XMLoadFloat4x4(&ParentMatrix)
	);
	WorldPosition = { fx4World._41,fx4World._42,fx4World._43 };

	for (const std::shared_ptr<GameObject>& child : ChildGameObjects)
	{
		child->DrawBase(fx4World);
	}

	Draw();
	for (const std::shared_ptr<Component>& component : Components)
	{
		component->Draw();
	}
}

void GameObject::RenderingBase()
{
	Rendering();
	for (RenderingComponent* comp : RenderingComponents)
	{
		comp->Rendering(*pEngine);
	}
}

DirectX::XMFLOAT3 GameObject::GetForwardVector()
{
	DirectX::XMFLOAT4X4 rot;
	DirectX::XMStoreFloat4x4(&rot,
		DirectX::XMMatrixRotationRollPitchYaw(
			Rotation.x, Rotation.y, Rotation.z));

	DirectX::XMFLOAT3 forward;
	forward.x = rot._31;
	forward.y = rot._32;
	forward.z = rot._33;

	return forward;
}

bool GameObject::Destroy()
{
	if (bDestroy)
	{
		UninitBase();
		return true;
	}
	return false;
}

void GameObject::RemoveDestroyedObjects(std::list<std::shared_ptr<GameObject>>& objects)
{
	objects.remove_if(
		[](const std::shared_ptr<GameObject>& object)
		{
			// 削除するオブジェクトの子はUninitBaseでまとめて破棄される
			if (object->Destroy())
			{
				return true;
			}
			RemoveDestroyedObjects(object->ChildGameObjects);
			return false;
		}
	);
}

void GameObject::Add2RenderingEngine(UINT timing, UINT passType)
{
	pEngine->AddRenderObject(*this, timing, passType);
}
