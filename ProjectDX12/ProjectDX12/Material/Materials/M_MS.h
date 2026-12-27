#ifndef ___M_MS_H___
#define ___M_MS_H___

#include "Material/Material.h"

#define LANE_COUNT (32)

/// <summary>
/// メッシュシェーダーを使用するマテリアルの基底
/// </summary>
class M_MSBase : public Material
{
public:
	virtual int GetAmpShaderSRVStartSlot() const override { return AmpShaderSRVStartSlot; }
	virtual int GetMeshShaderSRVStartSlot() const override { return MeshShaderSRVStartSlot; }

protected:
	/// <summary>
	/// 増幅シェーダーで使用するメッシュレットのバッファの追加
	/// t0：カリングデータ
	/// </summary>
	void AddAmpShaderSRVs();

	/// <summary>
	/// メッシュシェーダーで使用するメッシュレットのバッファの追加
	/// t0：頂点 t1：Meshlet t2：頂点インデックス t3：プリミティブインデックス
	/// </summary>
	void AddMeshShaderSRVs();

private:
	int AmpShaderSRVStartSlot = -1;
	int MeshShaderSRVStartSlot = -1;

};

class M_MS : public M_MSBase
{
protected:
	virtual void Initialize(Description desc) override;

};

class M_MSCulling : public M_MSBase
{
public:
	struct CULL_INFO
	{
		DirectX::XMFLOAT4 planes[6];
	};
	struct MESHLET_INFO
	{
		UINT meshletCount;
		DirectX::XMFLOAT3 pad1;
	};

public:
	virtual void Bind(UINT materialinstance) override;
	virtual void WriteMeshletCount(int count, UINT instance) override;

protected:
	virtual void Initialize(Description desc) override;
	virtual void OnCreateMaterialInstance() override;

private:
	std::unique_ptr<TypedConstantBuffer<CULL_INFO>> pCullInfo;						// フラスタム
	std::vector<std::unique_ptr<TypedConstantBuffer<MESHLET_INFO>>> MeshletInfos;	// メッシュレット数（メッシュごとに異なるためマテリアルインスタンスごとに持つ）
	UINT MeshletInfoParamIdx = 0;													// メッシュレット数を渡すルートパラメータの番号

};

#endif
