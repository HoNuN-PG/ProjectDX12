#ifndef ___ACCELERATION_STRUCTURE_H___
#define ___ACCELERATION_STRUCTURE_H___

#include <DirectXMath.h>
#include <vector>
#include <wrl/client.h>

#include "System/DirectX.h"

/*
* レイトレーシングで交差判定に使うデータ（アクセラレーション構造）
* ・BLAS（Bottom Level）：メッシュ1つ分の三角形のBVH。頂点が変わらなければ構築は1回だけでよい
* ・TLAS（Top Level）　 ：BLASをワールドのどこに置くか（インスタンス）のBVH。物体が動くなら毎フレーム作り直す
*/

/// <summary>
/// メッシュ1つ分のアクセラレーション構造
/// </summary>
class BottomLevelAS
{
public:

	struct Description
	{
		D3D12_GPU_VIRTUAL_ADDRESS	vtx;		// 頂点バッファ（先頭がfloat3の座標）
		UINT						vtxSize;	// 1頂点のサイズ
		UINT						vtxCount;
		D3D12_GPU_VIRTUAL_ADDRESS	idx;		// インデックスバッファ（32bit、三角形リスト）
		UINT						idxCount;
	};

public:

	/// <summary>
	/// 構築コマンドを積む（コマンドリストが開いている間に呼ぶ）
	/// </summary>
	/// <returns>バッファの作成に失敗したらfalse</returns>
	bool Build(const Description& desc);

	/// <summary>
	/// 構築用の作業バッファを解放（GPUの構築完了後に呼ぶ）
	/// </summary>
	void ReleaseScratch() { pScratch.Reset(); }

public:

	D3D12_GPU_VIRTUAL_ADDRESS GetAddress() const { return pResult->GetGPUVirtualAddress(); }

private:

	ComPtr<ID3D12Resource> pResult;		// 構築結果
	ComPtr<ID3D12Resource> pScratch;	// 構築中だけ使う作業バッファ

};

/// <summary>
/// シーン全体のアクセラレーション構造
/// </summary>
class TopLevelAS
{
public:

	struct Instance
	{
		DirectX::XMFLOAT4X4			world;		// ワールド行列（転置していないもの）
		D3D12_GPU_VIRTUAL_ADDRESS	blas;		// 配置するBLAS
		UINT						hitRecord;	// ヒットグループのシェーダーテーブルで使うレコードの番号
	};

public:

	/// <summary>
	/// インスタンスの最大数に合わせてバッファを作成
	/// </summary>
	/// <returns>バッファの作成に失敗したらfalse</returns>
	bool Init(UINT maxInstance);

	/// <summary>
	/// 構築コマンドを積む（毎フレーム呼んでよい）
	/// </summary>
	void Build(const std::vector<Instance>& instances);

public:

	D3D12_GPU_VIRTUAL_ADDRESS GetAddress() const { return pResult->GetGPUVirtualAddress(); }

private:

	UINT					MaxInstance = 0;
	ComPtr<ID3D12Resource>	pResult;
	ComPtr<ID3D12Resource>	pScratch;	// 毎フレーム構築するため保持し続ける
	ComPtr<ID3D12Resource>	pInstances;	// D3D12_RAYTRACING_INSTANCE_DESCの配列（アップロードヒープ）

};

#endif
