
#include "GameObject/Camera/CameraBase.h"
#include "imgui/imgui.h"
#include "System/GameObject/GameObject.h"

DirectX::XMFLOAT3	CameraBase::m_MainPosition;
DirectX::XMFLOAT3	CameraBase::m_MainUp;
DirectX::XMFLOAT3	CameraBase::m_MainTarget;
DirectX::XMFLOAT4X4	CameraBase::m_MainViewMatrix;
DirectX::XMFLOAT4X4	CameraBase::m_MainProjMatrix;
float CameraBase::m_MoveSpeed = 1.0f;
float CameraBase::m_MouseSpeed = 1.0f;

CameraBase::CameraBase()
{
}

void CameraBase::SetMainParam()
{
	if (!m_IsMain) return;

	m_MainPosition = m_Position;
	m_MainTarget = m_Target;
	m_MainUp = m_Up;
	m_MainViewMatrix = m_ViewMatrix;
	m_MainProjMatrix = m_ProjMatrix;
}

DirectX::XMFLOAT4X4 CameraBase::GetMainViewProjectionInvMatrix()
{
	DirectX::XMMATRIX vpInv;
	DirectX::XMMATRIX vM = DirectX::XMLoadFloat4x4(&m_MainViewMatrix);
	DirectX::XMMATRIX pM = DirectX::XMLoadFloat4x4(&m_MainProjMatrix);
	vpInv = DirectX::XMMatrixMultiply(vM, pM);
	vpInv = DirectX::XMMatrixInverse(nullptr, vpInv);

	DirectX::XMFLOAT4X4 vpInv4x4;
	DirectX::XMStoreFloat4x4(&vpInv4x4, vpInv);

	return vpInv4x4;
}

std::vector<DirectX::XMFLOAT4> CameraBase::GetMainFrustumPlanes()
{
	// フラスタムの平面の計算
	// 平面の方程式については https://manabitimes.jp/math/679 を参照
	// 上下左右に関しては点（0,0,0)を通るのでD=0でよい（パラメータ的に正規化もされている）
	// 前奥に関しては点（0,0,CAM_NEAR)と点（0,0,CAM_FAR)を通るのでD=-CAM_NEARとD=CAM_FARになる
	DirectX::XMFLOAT4 frustum[6];
	float fov = GetViewAngle();
	frustum[0] = { 0,-cosf(fov / 2.0f),sinf(fov / 2.0f),0 };				// 上
	frustum[1] = { 0, cosf(fov / 2.0f),sinf(fov / 2.0f),0 };				// 下
	frustum[2] = { cosf(fov / 2.0f),0,GetAspect() * sinf(fov / 2.0f),0 };	// 左 // 正規化する必要がある
	frustum[3] = { -cosf(fov / 2.0f),0,GetAspect() * sinf(fov / 2.0f),0 };	// 右 // 正規化する必要がある
	frustum[4] = { 0,0, 1,-CAM_NEAR }; // 前
	frustum[5] = { 0,0,-1 ,CAM_FAR };  // 奥

	DirectX::XMVECTOR vFrustum[6];
	for (int i = 0; i < 6; ++i)
	{
		vFrustum[i] = DirectX::XMLoadFloat4(&frustum[i]);
	}

	// カメラ空間の平面をワールド空間の平面へ変換
	// ワールドの点 p_w はビュー行列でカメラ空間に移る（p_c = p_w * View）ので、
	// P_c・p_c = P_c・(p_w * View) = (P_c * transpose(View))・p_w となり、ワールド空間の平面は P_w = P_c * transpose(View)
	// m_MainViewMatrix はシェーダー用に転置済み（= transpose(View)）で保持しているので、そのまま XMPlaneTransform に渡せる
	// ==========
	// ・P_c(平面）=vFrustum（変換前）
	// ・p_c=p_w(ワールド空間の点)*View
	// ・transpose(View)=mPlaneToWorld
	// ・P_w=vFrustum(変換後）
	// ・距離はどの空間でも変わらない
	// ・平面と点の4次元の内積は平面からの符号付距離
	// ==========
	DirectX::XMMATRIX mPlaneToWorld = DirectX::XMLoadFloat4x4(&m_MainViewMatrix);
	for (int i = 0; i < 6; ++i)
	{
		vFrustum[i] = DirectX::XMPlaneTransform(vFrustum[i], mPlaneToWorld);
	}

	std::vector<DirectX::XMFLOAT4> planes;
	for (int i = 0; i < 6; ++i)
	{
		DirectX::XMFLOAT4 plane;
		DirectX::XMStoreFloat4(&plane, vFrustum[i]);
		planes.push_back(plane);
	}

	return planes;
}

void CameraBase::DrawImGUI()
{
	ImGui::Begin("Camera");
	{
		ImGui::SliderFloat("Camera_MoveSpeed", &m_MoveSpeed, 0.0f, 5.0f);
		ImGui::SliderFloat("Camera_MouseSpeed", &m_MouseSpeed, 0.0f, 5.0f);
	}
	ImGui::End();
}
