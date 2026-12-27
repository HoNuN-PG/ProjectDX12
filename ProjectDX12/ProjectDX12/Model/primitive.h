#ifndef ___PRIMITIVE_H___
#define ___PRIMITIVE_H___

#include <memory>

#include "Component/Rendering/RenderingComponent.h"

class Primitive : public MRenderingComponent
{
public:

	struct Vertex 
	{
		float pos[3];
		float normal[3];
		float uv[2];
		float color[4];
	};

public:

	using MRenderingComponent::MRenderingComponent;

	virtual ~Primitive() {}

public:

	void Create(const MaterialRegistry::SetupData& materials);

protected:

	virtual void CreatePrimitive(unsigned int instanced) = 0;

};

#endif