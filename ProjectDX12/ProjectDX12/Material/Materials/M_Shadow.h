#ifndef ___M_SHADOW_MAPS_H___
#define ___M_SHADOW_MAPS_H___

#include "Material/Material.h"

namespace ShadowParam
{
	// シャドウマップのカスケード数（シェーダー側の配列数と合わせる）
	constexpr UINT CASCADE_COUNT = 3;

	struct ShadowMapsParam
	{
		DirectX::XMFLOAT4X4 LVP;
	};
	struct ShadowReceieverParam
	{
		DirectX::XMFLOAT4X4 LVP[CASCADE_COUNT];
		DirectX::XMFLOAT4 CascadeAreas;
	};
}

/// <summary>
/// シャドウマップを描画するマテリアルの基底
/// </summary>
class M_ShadowMapsBase : public Material
{
public:
	virtual void Bind(UINT materialinstance) override;

protected:
	/// <summary>
	/// VS_ShadowMapで使用するルートパラメータの追加
	/// </summary>
	void AddShadowMapsParameters();

	/// <summary>
	/// シャドウマップ描画用のパイプライン設定の作成
	/// ピクセルシェーダーは呼び出し側で指定する
	/// </summary>
	PipelineState::Description CreateShadowMapsPipelineDesc(const Description& desc) const;

private:
	DescriptorHeap::Handle CascadeCBVs[ShadowParam::CASCADE_COUNT] = {};	// カスケードごとのライト行列
	UINT CascadeParamIdx = 0;												// ライト行列を渡すルートパラメータの番号

};

class M_SimpleShadowMaps : public M_ShadowMapsBase
{
protected:
	virtual void Initialize(Description desc) override;

};

class M_OpaqueSimpleShadowMaps : public M_ShadowMapsBase
{
protected:
	virtual void Initialize(Description desc) override;

private:
	std::unique_ptr<TypedConstantBuffer<CommonParam>> pCommon;

};

/// <summary>
/// 影を受けるマテリアルの基底
/// </summary>
class M_ShadowRecieverBase : public Material
{
protected:
	/// <param name="vsm">TRUEならぼかしたシャドウマップ（VSM）を使用する</param>
	explicit M_ShadowRecieverBase(bool vsm) : bVSM(vsm) {}

	/// <summary>
	/// VS_ShadowRecieverとピクセルシェーダーの影の計算で使用するルートパラメータの追加
	/// VS：b0～b2、PS：b0～b2・t10～t12を使用する
	/// </summary>
	void AddShadowRecieverParameters();

protected:
	const bool bVSM;

};

#endif
