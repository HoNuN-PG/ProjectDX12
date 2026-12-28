
#include "System/Raytracing/ShaderTable.h"
#include "System/Rendering/UploadBuffer.h"

ShaderTable::ShaderTable(UINT argumentSize)
	:
	ArgumentSize(argumentSize),
	Stride(0)
{
	// レコードの間隔は32バイトの倍数にする決まり
	// 以下が１レコード
	// StrintStart           +32                   +ArgumentSize      +StrideEnd
	// |シェーダー識別子        │ ローカルルート引数     │ 余白（パディング）  │
	const UINT size = D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES + argumentSize;
	const UINT align = D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT; // 区切り32バイト
	Stride = (size + align - 1) / align * align; // レコード先頭から次のレコードの先頭までのバイト数(32バイトの倍数)
}

void ShaderTable::AddRecord(const void* shaderIdentifier , const void* argument)
{
	assert(shaderIdentifier); // シェーダー名の間違い
	assert(ArgumentSize == 0 || argument); // 引数が必要ならargumentが渡されているはず

	const size_t offset = Records.size();
	Records.resize(offset + Stride); // レコード追加
	memcpy(&Records[offset], shaderIdentifier, D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES); // シェーダー識別子のコピー
	if (ArgumentSize > 0)
	{
		memcpy(&Records[offset + D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES], argument, ArgumentSize); // 引数のコピー
	}
}

bool ShaderTable::Create()
{
	// テーブルの先頭は64バイト境界に置く決まりだが、バッファは64KB境界に作成されるため必ず満たす
	// CreateCommittedResource()が64KB境界に配置される
	pResource = CreateUploadBuffer(Records.size(), Records.data());
	return pResource != nullptr;
}

D3D12_GPU_VIRTUAL_ADDRESS_RANGE_AND_STRIDE ShaderTable::GetTable() const
{
	return { pResource->GetGPUVirtualAddress(), Records.size(), Stride };
}

D3D12_GPU_VIRTUAL_ADDRESS_RANGE ShaderTable::GetFirstRecord() const
{
	return { pResource->GetGPUVirtualAddress(), Stride };
}
