#ifndef ___M_SIMPLE_LIT_H___
#define ___M_SIMPLE_LIT_H___

#include "Material/Material.h"

class M_SimpleLit : public Material
{
protected:
	virtual void Initialize(Description desc) override;

};

class M_OpaqueSimpleLit : public Material
{
protected:
	virtual void Initialize(Description desc) override;

private:
	std::unique_ptr<TypedConstantBuffer<CommonParam>> pCommon;

};

#endif
