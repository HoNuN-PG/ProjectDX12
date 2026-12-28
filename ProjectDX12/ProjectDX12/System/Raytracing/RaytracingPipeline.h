#ifndef ___RAYTRACING_PIPELINE_H___
#define ___RAYTRACING_PIPELINE_H___

#include <DirectXMath.h>
#include <wrl/client.h>

#include "System/DirectX.h"

/// <summary>
/// レイトレーシングパイプライン（ステートオブジェクトとルートシグネチャ）
/// ラスタライズのPSOと違い、レイがどれに当たるか事前に分からないため、使う可能性のある全シェーダーを1つにまとめる
/// </summary>
class RaytracingPipeline
{
public:

	/// <summary>
	/// グローバルルートシグネチャのパラメータ番号（全シェーダー共通の引数）
	/// </summary>
	enum GlobalRootParameter
	{
		Output = 0,	// u0 出力テクスチャ（ディスクリプタテーブル）
		Scene,		// t0 TLAS（ルートSRV）
		Frame,		// b0 フレームごとの定数（ルートCBV）

		MAX_GLOBAL_ROOT_PARAMETER
	};

	/// <summary>
	/// ヒットグループのローカルルートシグネチャの引数（物体ごとの引数）
	/// シェーダーテーブルにこの並びのまま書き込むため、CreateRootSignaturesのパラメータの順番と一致させる
	/// </summary>
	struct HitArgument
	{
		D3D12_GPU_VIRTUAL_ADDRESS	vtx;		// t0, space1
		D3D12_GPU_VIRTUAL_ADDRESS	idx;		// t1, space1
		DirectX::XMFLOAT3			color;		// b0, space1
		UINT						checker;	// 市松模様にするか
	};

	// シェーダーの関数名（RT_Basic.hlslと一致させる）
	static constexpr const wchar_t* RAY_GENERATION	= L"RayGeneration";
	static constexpr const wchar_t* MISS			= L"Miss";
	static constexpr const wchar_t* MISS_SHADOW		= L"MissShadow";
	static constexpr const wchar_t* CLOSEST_HIT		= L"ClosestHit";
	static constexpr const wchar_t* HIT_GROUP		= L"HitGroup";

public:

	/// <returns>失敗したらfalse</returns>
	bool Init();

	/// <summary>
	/// コマンドリストに設定
	/// </summary>
	void Bind();

	/// <summary>
	/// シェーダーテーブルに書き込むシェーダー識別子の取得
	/// </summary>
	const void* GetShaderIdentifier(const wchar_t* name) const { return pProperties->GetShaderIdentifier(name); }

private:

	bool CreateRootSignatures();
	bool CreateStateObject();

private:

	ComPtr<ID3D12RootSignature>			pGlobalRootSignature;
	ComPtr<ID3D12RootSignature>			pLocalRootSignature;
	ComPtr<ID3D12StateObject>			pStateObject; // ステートオブジェクト（使用するシェーダー一式と設定（PipelineStateのようなもの））
	ComPtr<ID3D12StateObjectProperties>	pProperties;

};

#endif
