
#include "System/Rendering/Pass/CanvasPass.h"

CanvasPass::CanvasPass(RenderingEngine& engine)
	:
	MainTexturePass(engine, RenderingPassType::Canvas, false, true)
{
}
