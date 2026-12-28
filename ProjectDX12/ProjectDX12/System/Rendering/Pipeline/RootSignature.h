#ifndef ___ROOT_SIGNATURE_H___
#define ___ROOT_SIGNATURE_H___

#include <vector>

#include "System/DirectX.h"

/**
* @class RootSignature
* @brief シェーダーに渡す引数
*/
class RootSignature
{
public:

	struct Parameter
	{
		D3D12_DESCRIPTOR_RANGE_TYPE type;	// ディスクリプタの種類
		UINT						slot;	// スロット番号
		UINT						num;	// ディスクリプタの数
		D3D12_SHADER_VISIBILITY		shader;	// シェーダーの種類
	};

	struct Description
	{
		Parameter*					pParam;
		UINT						paramNum;
		D3D12_TEXTURE_ADDRESS_MODE	sample;
		D3D12_FILTER				filter;

		Description() :
			pParam(nullptr),
			paramNum(0),
			sample(D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
			filter(D3D12_FILTER_MIN_MAG_MIP_LINEAR)
		{}
		Description(Parameter* _pParam, UINT _num) :
			pParam(_pParam),
			paramNum(_num),
			sample(D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
			filter(D3D12_FILTER_MIN_MAG_MIP_LINEAR)
		{
		}
		Description(Parameter* _pParam, UINT _num, D3D12_TEXTURE_ADDRESS_MODE _sample) :
			pParam(_pParam),
			paramNum(_num),
			sample(_sample),
			filter(D3D12_FILTER_MIN_MAG_MIP_LINEAR)
		{
		}
		Description(Parameter* _pParam, UINT _num, D3D12_FILTER _filter) :
			pParam(_pParam),
			paramNum(_num),
			sample(D3D12_TEXTURE_ADDRESS_MODE_CLAMP),
			filter(_filter)
		{
		}
	};

	struct BindSetting
	{
		D3D12_GPU_DESCRIPTOR_HANDLE handle;
		BOOL bUseDescriptorTable; // ディスクリプタテーブルで指定するか
	};

public:

	RootSignature(Description desc);
	~RootSignature();

private:

	/// <summary>
	/// セットアップ
	/// </summary>
	/// <param name="param"></param>
	/// <param name="sample"></param>
	/// <param name="filter"></param>
	/// <param name="num"></param>
	void SetUp(const std::vector<D3D12_ROOT_PARAMETER>& param, UINT num, D3D12_TEXTURE_ADDRESS_MODE sample, D3D12_FILTER filter, BOOL bMeshShader);

public:

	/// <summary>
	/// １つのディスクリプタヒープ内のディスクリプタをディスクリプタテーブルと紐づけ
	/// ディスクリプタテーブル=ディスクリプタヒープの特定の位置から特定の個数のディスクリプタを使用するという指定
	/// </summary>
	/// <param name="handle"></param>
	/// <param name="num"></param>
	void Bind(D3D12_GPU_DESCRIPTOR_HANDLE* handle, UINT num);
	void Bind(BindSetting* setting, UINT num);

public:

	ID3D12RootSignature* Get() { return RootSignatureData.Get(); }

private:

	ComPtr<ID3D12RootSignature> RootSignatureData;

};

#endif
