#ifndef ___FORWARD_PASS_H___
#define ___FORWARD_PASS_H___

#include "System/Rendering/Pass/MainTexturePass.h"

/**
* @class ForwardPass
* @brief フォワードライティングのオブジェクトを描画するパス
* ディファードの結果に重ねて描画する
*/
class ForwardPass : public MainTexturePass
{
public:

	explicit ForwardPass(RenderingEngine& engine);

};

#endif
