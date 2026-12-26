#ifndef ___DEPTH_NORMAL_PASS_H___
#define ___DEPTH_NORMAL_PASS_H___

#include "System/Rendering/Pass/DepthNormalPassBase.h"

/**
* @class OpaqueDepthNormalPass
* @brief 不透明オブジェクトの深度と法線を描画するパス
* 深度バッファはエンジンと共有し、後の描画の深度テストにも使われる
*/
class OpaqueDepthNormalPass : public DepthNormalPassBase
{
public:

	explicit OpaqueDepthNormalPass(RenderingEngine& engine);

};

#endif
