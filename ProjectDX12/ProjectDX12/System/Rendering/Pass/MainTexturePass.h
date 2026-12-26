#ifndef ___MAIN_TEXTURE_PASS_H___
#define ___MAIN_TEXTURE_PASS_H___

#include "System/Rendering/Pass/RenderingPass.h"

/**
* @class MainTexturePass
* @brief 登録されたオブジェクトをMainTextureに直接描画するパスの共通処理
*/
class MainTexturePass : public RenderingPass
{
public:

	virtual ~MainTexturePass() = default;
	void Execute() override;

public:

	// MainTextureはRenderingResourceが管理しているため、パスで作成するリソースは無い
	virtual void Init(
		DescriptorHeap* rtvHeap,
		DescriptorHeap* stagingHeap,
		DescriptorHeap* srvHeap,
		DescriptorHeap* dsvHeap
	) override {}

protected:

	/// <param name="type">パスの種類</param>
	/// <param name="clear">描画前にMainTextureをクリアするか</param>
	/// <param name="depth">エンジンと共有の深度バッファを使うか</param>
	MainTexturePass(RenderingEngine& engine, RenderingPassType type, bool clear, bool depth);

private:

	bool IsClear;
	bool IsUseDepth;

};

#endif
