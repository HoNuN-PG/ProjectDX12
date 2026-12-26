#ifndef ___TEXTURE_H___
#define ___TEXTURE_H___

#include "System/Rendering/Pipeline/DescriptorHeap.h"
#include "TextureLoad.h"

class Texture
{
public:

	struct Description
	{
		const char*		fileName;
		DescriptorHeap*	pHeap;
	};

public:

	Texture(Description desc);
	~Texture();

public:

	DescriptorHeap::Handle GetHandle() { return Handle; }

private:

	/// <summary>
	/// 読み込み失敗時の処理（シェーダーから参照されても安全なnullのSRVを作成する）
	/// </summary>
	void CreateNullTexture(const Description& desc);

private:

	ComPtr<ID3D12Resource>	Resource;	// テクスチャリソース
	DescriptorHeap::Handle	Handle;

};

#endif
