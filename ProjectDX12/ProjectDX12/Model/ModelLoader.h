#ifndef ___MODEL_LOADER_H___
#define ___MODEL_LOADER_H___

#include <DirectXMath.h>
#include <cstdint>
#include <vector>

/// <summary>
/// モデルファイルの読み込み
/// </summary>
namespace ModelLoader
{
	struct Vertex
	{
		DirectX::XMFLOAT3 pos;
		DirectX::XMFLOAT3 normal;
		DirectX::XMFLOAT2 uv;
		DirectX::XMFLOAT4 color;
	};

	struct Mesh
	{
		std::vector<Vertex>		Vertices;
		std::vector<uint32_t>	Indices;
	};

	/// <summary>
	/// モデルファイルからメッシュを読み込む
	/// </summary>
	/// <param name="path">モデルファイルのパス</param>
	/// <returns>メッシュの一覧（失敗した場合はメッセージを表示して空を返す）</returns>
	std::vector<Mesh> Load(const char* path);
}

#endif
