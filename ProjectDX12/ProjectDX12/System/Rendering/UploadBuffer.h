#ifndef ___UPLOAD_BUFFER_H___
#define ___UPLOAD_BUFFER_H___

#include <wrl/client.h>

#include "System/DirectX.h"

/// <summary>
/// アップロードヒープにバッファを作成
/// </summary>
/// <param name="size">バッファのサイズ（バイト）</param>
/// <param name="data">初期値（sizeバイト分コピーする。nullptrなら書き込まない）</param>
/// <returns>作成したバッファ（失敗した場合はnullptr）</returns>
Microsoft::WRL::ComPtr<ID3D12Resource> CreateUploadBuffer(UINT64 size, const void* data = nullptr);

#endif
