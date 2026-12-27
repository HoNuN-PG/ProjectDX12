
#include "Model/primitive.h"

void Primitive::Create(const MaterialRegistry::SetupData& materials)
{
	CreatePrimitive(0);
	SetUpMaterials(materials);
}
