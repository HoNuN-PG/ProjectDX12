
#include "System/Rendering/Pass/DepthNormalPass.h"

OpaqueDepthNormalPass::OpaqueDepthNormalPass(RenderingEngine& engine)
	:
	DepthNormalPassBase(engine, RenderingPassType::OpaqueDepthNormal, DXGI_FORMAT_R32G32_FLOAT)
{
	pDSV = pEngine->GetResource().GetDSV(); // RenderingEngine‚ªŠ—L‚µ‚Ä‚¢‚é‚½‚ßQÆ‚ª•ÛØ‚³‚ê‚Ä‚¢‚é
}
