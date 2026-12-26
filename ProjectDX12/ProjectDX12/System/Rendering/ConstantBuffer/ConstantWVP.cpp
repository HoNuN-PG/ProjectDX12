
#include <DirectXMath.h>

#include "GameObject/Camera/CameraBase.h"
#include "Scene/SceneManager.h"
#include "System/Rendering/ConstantBuffer/ConstantWVP.h"
#include "System/DirectX.h"

ConstantWVP CalcConstantWVP::Calc3DMatrix(DirectX::XMFLOAT3 Pos, DirectX::XMFLOAT3 Rot, DirectX::XMFLOAT3 Scale)
{
	// ワールドマトリクス計算
	DirectX::XMMATRIX scale, rot, trans;
	scale = DirectX::XMMatrixScaling(Scale.x, Scale.y, Scale.z);
	rot = DirectX::XMMatrixRotationRollPitchYaw(Rot.x, Rot.y, Rot.z);
	trans = DirectX::XMMatrixTranslation(Pos.x, Pos.y, Pos.z);
	DirectX::XMFLOAT4X4 world;
	DirectX::XMStoreFloat4x4(&world, scale * rot * trans);

	return Calc3DMatrix(world);
}

ConstantWVP CalcConstantWVP::Calc3DMatrix(const DirectX::XMFLOAT4X4& World)
{
	ConstantWVP wvp;

	// ワールドマトリクス設定
	DirectX::XMStoreFloat4x4(&(wvp.world), DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&World)));

	// ビュー・プロジェクションマトリクス設定
	// CPUは行優先・HLSLは列優先なので、定数バッファに渡す直前で転置して元に戻るようにしておく（ワールドマトリクスも同様）
	// =========
	// ・行優先の場合はmul(v,M)
	// ・列優先の場合はmul(M,v)
	// =========
	CameraBase* camera = SceneManager::GetCamera();
	DirectX::XMStoreFloat4x4(&(wvp.view), DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&camera->GetViewMatrix())));
	DirectX::XMStoreFloat4x4(&(wvp.proj), DirectX::XMMatrixTranspose(DirectX::XMLoadFloat4x4(&camera->GetProjMatrix())));

	return wvp;
}

ConstantWVP CalcConstantWVP::Calc2DMatrix(DirectX::XMFLOAT3 Pos, DirectX::XMFLOAT3 Rot, DirectX::XMFLOAT3 Scale)
{
	ConstantWVP wvp;

	DirectX::XMMATRIX scale, rot, trans;
	scale = DirectX::XMMatrixScaling(Scale.x, Scale.y, 0);
	rot = DirectX::XMMatrixRotationRollPitchYaw(Rot.x, Rot.y, Rot.z);
	trans = DirectX::XMMatrixTranslation(Pos.x, Pos.y, 0);
	DirectX::XMMATRIX world = scale * rot * trans;
	world = DirectX::XMMatrixTranspose(world);

	DirectX::XMStoreFloat4x4(&(wvp.world), world);

	DirectX::XMMATRIX view = DirectX::XMMatrixIdentity();
	view = DirectX::XMMatrixTranspose(view);

	DirectX::XMStoreFloat4x4(&(wvp.view), view);

	DirectX::XMMATRIX proj = DirectX::XMMatrixOrthographicOffCenterLH(
		0.0f, 
		WINDOW_WIDTH, 
		-WINDOW_HEIGHT, 
		0.0f, 
		-1.0f, 
		1.0f
	);
	proj = DirectX::XMMatrixTranspose(proj);

	DirectX::XMStoreFloat4x4(&(wvp.proj), proj);

	return wvp;
}
