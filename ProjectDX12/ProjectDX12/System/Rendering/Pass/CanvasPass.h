#ifndef ___CANVAS_PASS_H___
#define ___CANVAS_PASS_H___

#include "System/Rendering/Pass/MainTexturePass.h"

/**
* @class CanvasPass
* @brief キャンバス（UI等）を描画するパス
* オブジェクトのポストプロセス後のMainTextureに重ねて描画する
*/
class CanvasPass : public MainTexturePass
{
public:

	explicit CanvasPass(RenderingEngine& engine);

};

#endif
