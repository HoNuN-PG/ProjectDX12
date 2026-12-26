
#include "System/Rendering/Pass/EnvironmentPass.h"

EnvironmentPass::EnvironmentPass(RenderingEngine& engine)
	:
	MainTexturePass(engine, RenderingPassType::Environment, true, false)
{
}
