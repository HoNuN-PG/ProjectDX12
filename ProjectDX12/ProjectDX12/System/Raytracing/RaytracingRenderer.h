#ifndef ___RAYTRACING_RENDERER_H___
#define ___RAYTRACING_RENDERER_H___

#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <wrl/client.h>

#include "Model/ModelLoader.h"
#include "System/DirectX.h"
#include "System/Raytracing/AccelerationStructure.h"
#include "System/Raytracing/RaytracingPipeline.h"
#include "System/Raytracing/ShaderTable.h"
#include "System/Rendering/Pipeline/DescriptorHeap.h"

class CameraBase;
class Copy;
class LightBase;

/**
* @class RaytracingRenderer
* @brief DXRで画面全体を描画するレンダラー（ラスタライズのRenderingEngineとは独立している）
* 使い方：Init → AddMesh / AddInstance → 毎フレーム Render
*/
class RaytracingRenderer
{
public:

	struct Material
	{
		DirectX::XMFLOAT3	color	= { 1, 1, 1 };
		bool				checker	= false; // 市松模様にするか
	};

public:

	/// <summary>
	/// GPUがDXRに対応しているか
	/// </summary>
	static bool IsSupported();

	/// <returns>失敗したらfalse</returns>
	bool Init();

	/// <summary>
	/// メッシュの追加（最初のRenderより前に呼ぶ）
	/// </summary>
	/// <returns>AddInstanceに渡すメッシュ番号</returns>
	UINT AddMesh(const ModelLoader::Mesh& mesh);
	/// <summary>
	/// メッシュの配置（最初のRenderより前に呼ぶ。同じメッシュを何度でも配置できる）
	/// </summary>
	/// <returns>SetInstanceWorldに渡すインスタンス番号</returns>
	UINT AddInstance(UINT mesh, const DirectX::XMFLOAT4X4& world, const Material& material);
	/// <summary>
	/// 配置の変更（いつでも呼べる）
	/// </summary>
	void SetInstanceWorld(UINT instance, const DirectX::XMFLOAT4X4& world) { Instances[instance].world = world; }

	/// <summary>
	/// レイトレーシングで描画し、結果をバックバッファにコピー
	/// </summary>
	void Render(CameraBase& camera, LightBase& light, Copy& copy);

private:

	bool CreateOutput();
	// 初回のRenderで行う準備（BLASの構築にはコマンドリストが必要なためInitではできない）
	bool Build();
	bool CreateShaderTables();
	void WriteFrameConstant(CameraBase& camera, LightBase& light);

private:

	struct Mesh
	{
		ComPtr<ID3D12Resource>			pVtx;
		ComPtr<ID3D12Resource>			pIdx;
		BottomLevelAS::Description		Desc;
		std::unique_ptr<BottomLevelAS>	pBLAS;
	};

	struct Instance
	{
		UINT				mesh;
		DirectX::XMFLOAT4X4	world;
		Material			material;
	};

	/// <summary>
	/// フレームごとの定数（RT_Basic.hlslのFrameと一致させる）
	/// </summary>
	struct FrameConstant
	{
		DirectX::XMFLOAT3 CameraPos;		float pad0;
		DirectX::XMFLOAT3 CameraRight;		float pad1;	// 画面の右端までの長さを持つ
		DirectX::XMFLOAT3 CameraUp;			float pad2;	// 画面の上端までの長さを持つ
		DirectX::XMFLOAT3 CameraForward;	float pad3;
		DirectX::XMFLOAT3 LightDir;			float LightPower;
		DirectX::XMFLOAT3 LightColor;		float Ambient;
	};

	enum class State
	{
		NotBuilt,		// BLASを構築していない
		WaitScratch,	// 構築コマンドを積んだ（次のフレームで作業バッファを解放する）
		Ready,
		Failed,
	};

	State					CurrentState = State::NotBuilt;
	std::vector<Mesh>		Meshes;
	std::vector<Instance>	Instances;
	TopLevelAS				TLAS;
	RaytracingPipeline		Pipeline;

	// シェーダーテーブル
	std::unique_ptr<ShaderTable> pRayGenerationTable;
	std::unique_ptr<ShaderTable> pMissTable;
	std::unique_ptr<ShaderTable> pHitTable; // インスタンスと同じ順番で並ぶ

	ComPtr<ID3D12Resource> pFrameConstant;

	// 出力テクスチャ（レイトレーシングはレンダーターゲットに描けないためUAVに書き込む）
	std::unique_ptr<DescriptorHeap>	pHeap;
	ComPtr<ID3D12Resource>			pOutput;
	DescriptorHeap::Handle			hOutputUAV = {};
	DescriptorHeap::Handle			hOutputSRV = {};

};

#endif
