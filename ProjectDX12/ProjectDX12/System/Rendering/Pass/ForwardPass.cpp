
#include "System/Rendering/Pass/ForwardPass.h"

ForwardPass::ForwardPass(RenderingEngine& engine)
	:
	MainTexturePass(engine, RenderingPassType::Forward, false, true)
{
}
