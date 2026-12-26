
#include "System/GameObject/GameObject.h"
#include "System/Rendering/Pass/RenderingPass.h"
#include "System/Rendering/RenderingEngine.h"

RenderingPass::RenderingPass(RenderingEngine& engine)
	:
	pEngine(&engine)
{
}

void RenderingPass::AddObj(GameObject& obj)
{
	// “o˜^Ï‚Ý‚È‚ç–³Œø
	if (!RegisteredObjects.insert(&obj).second)
	{
		return;
	}
	RenderObjects.push_back(&obj);
}

void RenderingPass::DrawObjects()
{
	for (GameObject* obj : RenderObjects)
	{
		obj->RenderingBase();
	}
}

void RenderingPass::ClearObjects()
{
	RenderObjects.clear();
	RegisteredObjects.clear();
}
