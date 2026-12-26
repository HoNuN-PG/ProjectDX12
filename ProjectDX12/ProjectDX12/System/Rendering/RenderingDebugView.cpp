
#include "imgui/imguiImage.h"
#include "System/Rendering/Pass/CustomDepthNormalPass.h"
#include "System/Rendering/Pass/DepthNormalPass.h"
#include "System/Rendering/Pass/ShadowPass.h"
#include "System/Rendering/GlobalResourceKey.h"
#include "System/Rendering/RenderingDebugView.h"
#include "System/Rendering/RenderingResource.h"

RenderingDebugView::RenderingDebugView(RenderingResource& resource)
	: pResource(&resource)
{
}

void RenderingDebugView::Draw(RenderingPass& shadow, RenderingPass& depthNormal, RenderingPass* customDepthNormal)
{
	ViewShadowMaps(shadow);
	ViewDepthNormal(depthNormal);
	ViewGBuffers();
	ViewPasses(customDepthNormal);
}

void RenderingDebugView::ViewShadowMaps(RenderingPass& shadow)
{
	static const ImVec2 size = { 480,480 };

	ImGui::Begin("ShadowMaps");
	{
		ImGui::Text("ShadowMap1");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::Near).hGPU), size);
		ImGui::Text("ShadowMap2");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::Middle).hGPU), size);
		ImGui::Text("ShadowMap3");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::Far).hGPU), size);
		ImGui::Text("VSMShadowMap1");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::NearVSM).hGPU), size);
		ImGui::Text("VSMShadowMap2");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::MiddleVSM).hGPU), size);
		ImGui::Text("VSMShadowMap3");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			shadow.GetTextureSRV(ShadowPass::FarVSM).hGPU), size);
	}
	ImGui::End();
}

void RenderingDebugView::ViewDepthNormal(RenderingPass& depthNormal)
{
	ImGui::Begin("DepthNormal");
	{
		ImGui::Text("Depth");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			depthNormal.GetTexture(OpaqueDepthNormalPass::DepthTexture).get()), { 240,135 });
		ImGui::Text("Normal");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			depthNormal.GetTexture(OpaqueDepthNormalPass::NormalTexture).get()), { 240,135 });
	}
	ImGui::End();
}

void RenderingDebugView::ViewGBuffers()
{
	ImGui::Begin("GBuffers");
	{
		ImGui::Text("DeferredAlbedo");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(), 
			pResource->GetGlobalTextureSRV(GlobalTextureResourceKey::DeferredAlbedoTexture).hGPU), { 240,135 });
	}
	ImGui::End();
}

void RenderingDebugView::ViewPasses(RenderingPass* customDepthNormal)
{
	ImGui::Begin("Passes");
	if (customDepthNormal)
	{
		ImGui::Text("CustomDepthNormal");
		ImGui::Image(ImGUIImage::GetInstance()->GetImage(
			pResource->GetHeap(),
			customDepthNormal->GetTexture(CustomDepthNormalPass::DepthTexture).get()), { 240,135 });
	}
	ImGui::End();
}
