#ifndef ___M_GRID_H___
#define ___M_GRID_H___

#include "Material/Materials/M_Shadow.h"
#include "Material/Material.h"

namespace Grid 
{
	struct GridParam
	{
		float GridSize;
		float SubGridSize;
		float GridWidth;
		float pad1;
	};
}

/// <summary>
/// グリッドのパラメータ（グリッドを描画するマテリアルで共通）
/// </summary>
class GridParamHolder
{
public:
	void SetGridSize(float size) { GridParam.GridSize = size; }
	void SetSubGridSize(float size) { GridParam.SubGridSize = size; }
	void SetGridWidth(float width) { GridParam.GridWidth = width; }

protected:
	/// <summary>
	/// 定数バッファの作成
	/// </summary>
	DescriptorHeap::Handle CreateGridBuffer(DescriptorHeap* heap);

	/// <summary>
	/// 現在の設定を定数バッファに書き込む
	/// </summary>
	void WriteGridParam() { pGridBuffer->Write(GridParam); }

private:
	Grid::GridParam GridParam = { 1.0f, 1.0f, 0.05f, 0.0f };
	std::unique_ptr<TypedConstantBuffer<Grid::GridParam>> pGridBuffer;

};

class M_Grid : public Material, public GridParamHolder
{
public:
	virtual void Bind(UINT materialinstance) override;

protected:
	virtual void Initialize(Description desc) override;

};

class M_GridShadow : public M_ShadowRecieverBase, public GridParamHolder
{
public:
	M_GridShadow() : M_GridShadow(false) {}
	virtual void Bind(UINT materialinstance) override;

protected:
	explicit M_GridShadow(bool vsm) : M_ShadowRecieverBase(vsm) {}
	virtual void Initialize(Description desc) override;

};

class M_GridShadowVSM : public M_GridShadow
{
public:
	M_GridShadowVSM() : M_GridShadow(true) {}

};

#endif
