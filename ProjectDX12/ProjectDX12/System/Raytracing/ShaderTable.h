#ifndef ___SHADER_TABLE_H___
#define ___SHADER_TABLE_H___

#include <vector>
#include <wrl/client.h>

#include "System/DirectX.h"

/// <summary>
/// シェーダーテーブル
/// 「どのシェーダーを、どの引数で呼ぶか」を並べたGPU上の配列。1要素をレコードと呼ぶ
/// レコード = シェーダー識別子(32バイト) + ローカルルートシグネチャの引数
/// </summary>
class ShaderTable
{
public:

	/// <param name="argumentSize">1レコードの引数の最大サイズ（引数が無ければ0）</param>
	explicit ShaderTable(UINT argumentSize = 0);

	/// <summary>
	/// レコードの追加（追加した順番がレコードの番号になる）
	/// </summary>
	/// <param name="shaderIdentifier">ID3D12StateObjectPropertiesから取得したシェーダー識別子</param>
	/// <param name="argument">ローカルルートシグネチャの引数（コンストラクタで指定したサイズ分コピーする）</param>
	void AddRecord(const void* shaderIdentifier, const void* argument = nullptr);

	/// <summary>
	/// 追加したレコードからGPUバッファを作成
	/// </summary>
	/// <returns>失敗したらfalse</returns>
	bool Create();

public:

	/// <summary>
	/// テーブル全体の範囲（ミス・ヒットグループ用）
	/// </summary>
	D3D12_GPU_VIRTUAL_ADDRESS_RANGE_AND_STRIDE GetTable() const;
	/// <summary>
	/// 先頭のレコードの範囲（レイ生成用。レイ生成シェーダーは1回のDispatchRaysで1つだけ使う）
	/// </summary>
	D3D12_GPU_VIRTUAL_ADDRESS_RANGE GetFirstRecord() const;

private:

	UINT					ArgumentSize;
	UINT					Stride;		// １レコードのサイズ
	std::vector<BYTE>		Records;	// レコード
	ComPtr<ID3D12Resource>	pResource;

};

#endif
