#ifndef ___DEPTH_NORMAL_PASS_BASE_H___
#define ___DEPTH_NORMAL_PASS_BASE_H___

#include <memory>
#include <vector>

#include "System/Rendering/Pass/RenderingPass.h"
#include "System/Rendering/Pipeline/DescriptorHeap.h"
#include "System/Rendering/Texture/DepthStencil.h"
#include "System/Rendering/Texture/RenderTarget.h"
#include "System/Rendering/RenderingEngine.h"

/**
* @class DepthNormalPassBase
* @brief 登録されたオブジェクトの深度と法線をテクスチャに描画するパスの共通処理
* 使用する深度バッファは派生クラスが設定する
*/
class DepthNormalPassBase : public RenderingPass
{
public:

	enum TextureType
	{
		DepthTexture = 0,
		NormalTexture,

		MAX
	};

public:

	virtual ~DepthNormalPassBase() = default;
	void Execute() override;

public:

	virtual void Init(
		DescriptorHeap* rtvHeap,
		DescriptorHeap* stagingHeap,
		DescriptorHeap* srvHeap,
		DescriptorHeap* dsvHeap
	) override;

public:

	// 読み取り用の別リソースは持たないため、ステージングと通常のテクスチャは同じものを返す
	virtual std::shared_ptr<RenderTarget> GetTextureStaging(UINT idx) override;
	virtual std::shared_ptr<RenderTarget> GetTexture(UINT idx) override;
	virtual DescriptorHeap::Handle GetTextureStagingRTV(UINT idx) override;
	virtual DescriptorHeap::Handle GetTextureRTV(UINT idx) override;
	virtual DescriptorHeap::Handle GetTextureStagingSRV(UINT idx) override;
	virtual DescriptorHeap::Handle GetTextureSRV(UINT idx) override;

protected:

	/// <param name="type">パスの種類</param>
	/// <param name="depthFormat">深度テクスチャのフォーマット</param>
	DepthNormalPassBase(RenderingEngine& engine, RenderingPassType type, DXGI_FORMAT depthFormat);

protected:

	DepthStencil* pDSV = nullptr; // 描画に使う深度バッファ（派生クラスが設定する）

private:

	std::shared_ptr<RenderTarget> Textures[TextureType::MAX];

};

#endif
