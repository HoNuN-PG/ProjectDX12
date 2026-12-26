#ifndef ___RENDERING_DEBUG_VIEW_H___
#define ___RENDERING_DEBUG_VIEW_H___

class RenderingPass;
class RenderingResource;

/**
* @class RenderingDebugView
* @brief 描画の途中結果（シャドウマップ・深度法線・GBufferなど）をImGuiで表示する
*/
class RenderingDebugView
{
public:

	explicit RenderingDebugView(RenderingResource& resource);
	~RenderingDebugView() = default;

	/// <summary>
	/// デバッグ表示の描画
	/// </summary>
	/// <param name="shadow">シャドウマップパス</param>
	/// <param name="depthNormal">不透明深度法線パス</param>
	/// <param name="customDepthNormal">カスタム深度法線パス（追加されていなければnullptr）</param>
	void Draw(RenderingPass& shadow, RenderingPass& depthNormal, RenderingPass* customDepthNormal);

private:

	void ViewShadowMaps(RenderingPass& shadow);
	void ViewDepthNormal(RenderingPass& depthNormal);
	void ViewGBuffers();
	void ViewPasses(RenderingPass* customDepthNormal);

private:

	RenderingResource* pResource; // RenderingEngineが所有しRenderingDebugViewより長生きする

};

#endif
