#ifndef ___ENVIRONMENT_PASS_H___
#define ___ENVIRONMENT_PASS_H___

#include "System/Rendering/Pass/MainTexturePass.h"

/**
* @class EnvironmentPass
* @brief 環境（スカイボックス等）を描画するパス
* 最初にMainTextureへ描画するためここでクリアする。深度バッファは使わない
*/
class EnvironmentPass : public MainTexturePass
{
public:

	explicit EnvironmentPass(RenderingEngine& engine);

};

#endif
