
#include "Component/Rendering/RenderingComponent.h"
#include "GameObject/Camera/CameraBase.h"
#include "GameObject/Light/LightBase.h"
#include "Scene/SceneBase.h"
#include "Scene/SceneManager.h"
#include "System/GameObject/GameObject.h"
#include "System/Rendering/ConstantBuffer/ConstantWVP.h"
#include "System/Rendering/Pass/CanvasPass.h"
#include "System/Rendering/Pass/DeferredPass.h"
#include "System/Rendering/Pass/DepthNormalPass.h"
#include "System/Rendering/Pass/EnvironmentPass.h"
#include "System/Rendering/Pass/ForwardPass.h"
#include "System/Rendering/Pass/ShadowPass.h"
#include "System/Rendering/Volume/Blur.h"
#include "System/Rendering/Volume/Copy.h"
#include "System/Rendering/Volume/volume.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingDebugView.h"
#include "System/Rendering/RenderingEngine.h"
#include "System/DirectX.h"
#include "System/Input.h"

// ShadowPassの完全な型が必要なためcpp側で定義する
RenderingEngine::RenderingEngine() = default;
RenderingEngine::~RenderingEngine() = default;

void RenderingEngine::Init()
{
	// ヒープとグローバルリソース
	Resource.Init();

	// 汎用クラス作成
	{
		// 全画面描画用の四角形
		ScreenVertex screenVtx[] =
		{
			{{-0.5f, 0.5f,0} ,{0,0}} ,
			{{ 0.5f, 0.5f,0} ,{1,0}} ,
			{{-0.5f,-0.5f,0} ,{0,1}} ,
			{{ 0.5f,-0.5f,0} ,{1,1}} ,
		};
		MeshBuffer::Description desc = {};
		desc.pVtx = screenVtx;
		desc.vtxSize = sizeof(ScreenVertex);
		desc.vtxCount = _countof(screenVtx);
		desc.topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
		pScreen = std::make_unique<MeshBuffer>(desc);
	}
	pCopy = std::make_unique<Copy>(*pScreen);
	pGauss = std::make_unique<Gauss>(*pCopy, *pScreen);

	// レンダリングパス
	ShadowMapsPass = std::make_unique<ShadowPass>(*this);
	InitPass(*ShadowMapsPass);
	ODepthNormalPass = std::make_unique<OpaqueDepthNormalPass>(*this);
	InitPass(*ODepthNormalPass);
	pEnvironmentPass = std::make_unique<EnvironmentPass>(*this);
	InitPass(*pEnvironmentPass);
	pDeferredPass = std::make_unique<DeferredPass>(*this, *pScreen);
	InitPass(*pDeferredPass);
	pForwardPass = std::make_unique<ForwardPass>(*this);
	InitPass(*pForwardPass);
	pCanvasPass = std::make_unique<CanvasPass>(*this);
	InitPass(*pCanvasPass);

	// ポストプロセス
	ObjectPostProcess = std::make_unique<PostProcess>(*pScreen);
	CanvasPostProcess = std::make_unique<PostProcess>(*pScreen);

	// デバッグ表示
	pDebugView = std::make_unique<RenderingDebugView>(Resource);
}

void RenderingEngine::Uninit()
{
	pDebugView.reset();
	RenderingPasses.clear();
	CanvasPostProcess.reset();
	ObjectPostProcess.reset();
	pCanvasPass.reset();
	pForwardPass.reset();
	pDeferredPass.reset();
	pEnvironmentPass.reset();
	ODepthNormalPass.reset();
	ShadowMapsPass.reset();
	pGauss.reset();
	pCopy.reset();
	pScreen.reset();
}

void RenderingEngine::Update()
{
	ObjectPostProcess->Update();
	CanvasPostProcess->Update();
}

void RenderingEngine::Draw()
{
	// 表示領域の設定
	SetViewPort(WINDOW_WIDTH,WINDOW_HEIGHT);

	// デプスクリア
	Resource.GetDSV()->Clear();

	// 環境情報の設定
	{
		assert(pRenderCamera && pLight);

		// カメラ
		pRenderCamera->DrawImGUI();
		DirectX::XMFLOAT4X4 camera = {};
		camera._11 = pRenderCamera->GetPosition().x;
		camera._12 = pRenderCamera->GetPosition().y;
		camera._13 = pRenderCamera->GetPosition().z;
		camera._14 = 0.0f;
		DirectX::XMFLOAT3 cameraForward = pRenderCamera->GetForward();
		camera._21 = cameraForward.x;
		camera._22 = cameraForward.y;
		camera._23 = cameraForward.z;
		camera._24 = 0.0f;
		Resource.WriteGlobalConstantBufferResource(GlobalConstantBufferResourceKey::Camera, &camera);

		// ライト
		DirectX::XMFLOAT4X4 light = {};
		light._11 = pLight->GetPosition().x;
		light._12 = pLight->GetPosition().y;
		light._13 = pLight->GetPosition().z;
		light._14 = 0;
		light._21 = pLight->GetDirection().x;
		light._22 = pLight->GetDirection().y;
		light._23 = pLight->GetDirection().z;
		light._24 = 0;
		light._31 = pLight->GetColor().x;
		light._32 = pLight->GetColor().y;
		light._33 = pLight->GetColor().z;
		light._34 = pLight->GetColor().w;
		light._41 = pLight->GetPower();
		light._42 = pLight->GetAmbient();
		Resource.WriteGlobalConstantBufferResource(GlobalConstantBufferResourceKey::Light, &light);
	}

	// シャドウマップ描画
	CurrentRenderingTiming = Material::RenderingTiming::Shadow;
	ShadowMapsRendering();
	// 不透明デプス描画
	CurrentRenderingTiming = Material::RenderingTiming::OpaqueDepthNormal;
	OpaqueDepthNormalRendering();
	// 不透明デプス描画後パス
	CurrentRenderingTiming = Material::RenderingTiming::AfterOpaqueDepthNormal;
	AfterOpaqueDepthNormalRendering();
	// 環境描画
	CurrentRenderingTiming = Material::Environment;
	EnvironmentRendering();
	// ディファード描画
	CurrentRenderingTiming = Material::Deferred;
	DeferredRendering();
	// フォワード描画
	CurrentRenderingTiming = Material::Forward;
	ForwardRendering();
	// 不透明デプス描画
	CurrentRenderingTiming = Material::RenderingTiming::TranslucentDepthNormal;
	TranslucentDepthNormalRendering();
	// オブジェクトに対するポストプロセス描画
	CurrentRenderingTiming = Material::RenderingTiming::Other;
	ObjectPostProcessRendering();
	// キャンバス描画
	CurrentRenderingTiming = Material::RenderingTiming::Canvas;
	CanvasRendering();
	// キャンバスまで含んだポストプロセス
	CurrentRenderingTiming = Material::RenderingTiming::Other;
	CanvasPostProcessRendering();
	// メインテクスチャへのコピー
	pCopy->ExecuteCopy2BBuffer(Resource.GetHeap(), Resource.GetGlobalTextureSRV(GlobalTextureResourceKey::MainTexture).hGPU);
	// デバッグ表示
	DebugViewRendering();

	// 最終的にバックバッファに描画
	auto hRTV = GetBBuffer();
	SetRenderTarget(1, &hRTV, Resource.GetDSV()->GetHandleDSV().hCPU);
}

void RenderingEngine::AddRenderObject(
	GameObject& obj,
	UINT timing,
	UINT passType
)
{
	if (RenderingPass* pass = FindPass(timing, passType))
	{
		pass->AddObj(obj);
	}
}

bool RenderingEngine::IsPassTypeUsed(UINT timing)
{
	switch (timing)
	{
	case Material::Shadow:
	case Material::OpaqueDepthNormal:
	case Material::Environment:
	case Material::Deferred:
	case Material::Forward:
	case Material::TranslucentDepthNormal:
	case Material::Canvas:
	case Material::Other:
		return false; // タイミングごとに1つのパスを処理
	default:
		return true; // タイミングで複数のパスを処理
	}
}

void RenderingEngine::InitPass(RenderingPass& pass)
{
	pass.Init(Resource.GetRTVHeap(), Resource.GetStagingHeap(), Resource.GetHeap(), Resource.GetDSVHeap());
}

RenderingPass* RenderingEngine::FindPass(UINT timing, UINT type)
{
	// タイミングごとに固定のパス（種類は見ない）
	switch (timing)
	{
	case Material::Shadow:
		return ShadowMapsPass.get();
	case Material::OpaqueDepthNormal:
		return ODepthNormalPass.get();
	case Material::Environment:
		return pEnvironmentPass.get();
	case Material::Deferred:
		return pDeferredPass.get();
	case Material::Forward:
		return pForwardPass.get();
	case Material::Canvas:
		return pCanvasPass.get();
	default:
		break;
	}

	auto passes = RenderingPasses.find(timing);
	if (passes == RenderingPasses.end())
	{
		return nullptr;	
	}
	auto pass = passes->second.find(type);
	return pass != passes->second.end() ? pass->second.get() : nullptr;
}

std::shared_ptr<RenderTarget> RenderingEngine::GetPassTextureStaging(UINT timing, UINT type, UINT idx)
{
	RenderingPass* pass = FindPass(timing, type);
	return pass ? pass->GetTextureStaging(idx) : nullptr;
}

std::shared_ptr<RenderTarget> RenderingEngine::GetPassTexture(UINT timing, UINT type, UINT idx)
{
	RenderingPass* pass = FindPass(timing, type);
	return pass ? pass->GetTexture(idx) : nullptr;
}

void RenderingEngine::CopyPassTexture(D3D12_CPU_DESCRIPTOR_HANDLE dest, UINT timing, UINT type, UINT idx)
{
	std::shared_ptr<RenderTarget> src = GetPassTextureStaging(timing, type, idx);
	assert(src);
	RenderingResource::CopyTexture(src->GetHandleSRV().hCPU, dest);
}

std::vector<DXGI_FORMAT> RenderingEngine::GetPassFormat(UINT timing, UINT type)
{
	if (RenderingPass* pass = FindPass(timing, type))
	{
		return pass->GetPassFormat();	
	}

	// パスを持たないタイミングはメインテクスチャに描画する
	switch (timing)
	{
	case Material::TranslucentDepthNormal:
	case Material::Other:
		return { Resource.GetGlobalTextureFormat(GlobalTextureResourceKey::MainTexture) };
	default:
		return {};
	}
}

void RenderingEngine::ShadowMapsRendering()
{
	ShadowMapsPass->Execute();
}

void RenderingEngine::OpaqueDepthNormalRendering()
{
	ODepthNormalPass->Execute();
}

void RenderingEngine::AfterOpaqueDepthNormalRendering()
{
	auto passes = RenderingPasses.find(Material::RenderingTiming::AfterOpaqueDepthNormal);
	if (passes == RenderingPasses.end())
	{
		return;	
	}
	for (auto& pass : passes->second)
	{
		CurrentRenderingPassType = pass.first;
		pass.second->Execute();
	}
	CurrentRenderingPassType = RenderingPass::None;
}

void RenderingEngine::EnvironmentRendering()
{
	pEnvironmentPass->Execute();
}

void RenderingEngine::DeferredRendering()
{
	pDeferredPass->Execute();
}

void RenderingEngine::ForwardRendering()
{
	pForwardPass->Execute();
}

void RenderingEngine::TranslucentDepthNormalRendering()
{

}

void RenderingEngine::ObjectPostProcessRendering()
{
	ObjectPostProcess->Draw();
}

void RenderingEngine::CanvasRendering()
{
	pCanvasPass->Execute();
}

void RenderingEngine::CanvasPostProcessRendering()
{
	CanvasPostProcess->Draw();
}

void RenderingEngine::DebugViewRendering()
{
	pDebugView->Draw(
		*ShadowMapsPass,
		*ODepthNormalPass,
		FindPass(Material::RenderingTiming::AfterOpaqueDepthNormal, RenderingPass::CustomDepthNormal)
	);
}
