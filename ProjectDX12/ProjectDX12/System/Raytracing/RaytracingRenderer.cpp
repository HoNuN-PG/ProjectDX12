
#include "GameObject/Camera/CameraBase.h"
#include "GameObject/Light/LightBase.h"
#include "System/MyMath.h"
#include "System/Raytracing/RaytracingRenderer.h"
#include "System/Rendering/UploadBuffer.h"
#include "System/Rendering/Volume/Copy.h"

bool RaytracingRenderer::IsSupported()
{
	D3D12_FEATURE_DATA_D3D12_OPTIONS5 options = {};
	HRESULT hr = GetDevice()->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options));
	return SUCCEEDED(hr) && options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_0;
}

bool RaytracingRenderer::Init()
{
	if (!IsSupported()) { return false; }

	// 定数バッファのサイズは256バイトの倍数にする
	const UINT64 size = (sizeof(FrameConstant) + 255) & ~255ull;
	pFrameConstant = CreateUploadBuffer(size);

	return pFrameConstant && Pipeline.Init() && CreateOutput();
}

UINT RaytracingRenderer::AddMesh(const ModelLoader::Mesh& mesh)
{
	assert(CurrentState == State::NotBuilt);

	Mesh dest = {};
	dest.pVtx = CreateUploadBuffer(sizeof(ModelLoader::Vertex) * mesh.Vertices.size(), mesh.Vertices.data());
	dest.pIdx = CreateUploadBuffer(sizeof(uint32_t) * mesh.Indices.size(), mesh.Indices.data());
	assert(dest.pVtx && dest.pIdx);
	dest.Desc.vtx		= dest.pVtx->GetGPUVirtualAddress();
	dest.Desc.vtxSize	= sizeof(ModelLoader::Vertex);
	dest.Desc.vtxCount	= static_cast<UINT>(mesh.Vertices.size());
	dest.Desc.idx		= dest.pIdx->GetGPUVirtualAddress();
	dest.Desc.idxCount	= static_cast<UINT>(mesh.Indices.size());
	dest.pBLAS			= std::make_unique<BottomLevelAS>();
	Meshes.push_back(std::move(dest));
	return static_cast<UINT>(Meshes.size() - 1);
}

UINT RaytracingRenderer::AddInstance(UINT mesh, const DirectX::XMFLOAT4X4& world, const Material& material)
{
	assert(CurrentState == State::NotBuilt);
	assert(mesh < Meshes.size());

	Instances.push_back({ mesh, world, material });
	return static_cast<UINT>(Instances.size() - 1);
}

void RaytracingRenderer::Render(CameraBase& camera, LightBase& light, Copy& copy)
{
	switch (CurrentState)
	{
	case State::NotBuilt:
		CurrentState = Build() ? State::WaitScratch : State::Failed;
		break;
	case State::WaitScratch:
		// 前のフレームのGPU処理は完了しているため解放できる
		for (Mesh& mesh : Meshes) { mesh.pBLAS->ReleaseScratch(); }
		CurrentState = State::Ready;
		break;
	default:
		break;
	}
	if (CurrentState == State::Failed) { return; }

	// 物体の配置をTLASに反映
	std::vector<TopLevelAS::Instance> instances;
	instances.reserve(Instances.size());
	for (size_t i = 0; i < Instances.size(); ++i)
	{
		instances.push_back({ Instances[i].world, Meshes[Instances[i].mesh].pBLAS->GetAddress(), static_cast<UINT>(i) });
	}
	TLAS.Build(instances);

	WriteFrameConstant(camera, light);

	// 引数の設定（ローカルルートシグネチャの引数はシェーダーテーブルにあるため、ここではグローバルだけ）
	ID3D12GraphicsCommandList6* cmdList = GetCommandList();
	pHeap->Bind();
	Pipeline.Bind();
	cmdList->SetComputeRootDescriptorTable(RaytracingPipeline::Output, hOutputUAV.hGPU);
	cmdList->SetComputeRootShaderResourceView(RaytracingPipeline::Scene, TLAS.GetAddress());
	cmdList->SetComputeRootConstantBufferView(RaytracingPipeline::Frame, pFrameConstant->GetGPUVirtualAddress());

	// 1ピクセルにつき1回レイ生成シェーダーを実行
	D3D12_DISPATCH_RAYS_DESC desc = {};
	desc.RayGenerationShaderRecord	= pRayGenerationTable->GetFirstRecord();
	desc.MissShaderTable			= pMissTable->GetTable();
	desc.HitGroupTable				= pHitTable->GetTable();
	desc.Width	= WINDOW_WIDTH;
	desc.Height	= WINDOW_HEIGHT;
	desc.Depth	= 1;
	cmdList->DispatchRays(&desc);

	// バックバッファへコピー
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
		pOutput.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	cmdList->ResourceBarrier(1, &barrier);
	copy.ExecuteCopy2BBuffer(pHeap.get(), hOutputSRV.hGPU);
	barrier = CD3DX12_RESOURCE_BARRIER::Transition(
		pOutput.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	cmdList->ResourceBarrier(1, &barrier);
}

bool RaytracingRenderer::CreateOutput()
{
	const DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;
	const CD3DX12_HEAP_PROPERTIES heapProp(D3D12_HEAP_TYPE_DEFAULT);
	const CD3DX12_RESOURCE_DESC resDesc = CD3DX12_RESOURCE_DESC::Tex2D(
		format, WINDOW_WIDTH, WINDOW_HEIGHT, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
	HRESULT hr = GetDevice()->CreateCommittedResource(
		&heapProp,
		D3D12_HEAP_FLAG_NONE,
		&resDesc,
		D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
		nullptr,
		IID_PPV_ARGS(pOutput.GetAddressOf())
	);
	if (FAILED(hr)) { return false; }

	DescriptorHeap::Description desc = {};
	desc.heapType = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	desc.num = 2;
	pHeap = std::make_unique<DescriptorHeap>(desc);

	hOutputUAV = pHeap->Allocate();
	GetDevice()->CreateUnorderedAccessView(pOutput.Get(), nullptr, nullptr, hOutputUAV.hCPU);
	hOutputSRV = pHeap->Allocate();
	GetDevice()->CreateShaderResourceView(pOutput.Get(), nullptr, hOutputSRV.hCPU);
	return true;
}

bool RaytracingRenderer::Build()
{
	if (Instances.empty()) { return false; }

	for (Mesh& mesh : Meshes)
	{
		if (!mesh.pBLAS->Build(mesh.Desc)) { return false; }
	}
	return TLAS.Init(static_cast<UINT>(Instances.size())) && CreateShaderTables();
}

bool RaytracingRenderer::CreateShaderTables()
{
	pRayGenerationTable = std::make_unique<ShaderTable>();
	pRayGenerationTable->AddRecord(Pipeline.GetShaderIdentifier(RaytracingPipeline::RAY_GENERATION));

	// 並び順がTraceRayのMissShaderIndexになる
	pMissTable = std::make_unique<ShaderTable>();
	pMissTable->AddRecord(Pipeline.GetShaderIdentifier(RaytracingPipeline::MISS));
	pMissTable->AddRecord(Pipeline.GetShaderIdentifier(RaytracingPipeline::MISS_SHADOW));

	// シェーダーは全て同じだが、頂点バッファや色が違うためインスタンスごとにレコードを作る
	pHitTable = std::make_unique<ShaderTable>(static_cast<UINT>(sizeof(RaytracingPipeline::HitArgument)));
	for (const Instance& instance : Instances)
	{
		RaytracingPipeline::HitArgument argument = {};
		argument.vtx		= Meshes[instance.mesh].Desc.vtx;
		argument.idx		= Meshes[instance.mesh].Desc.idx;
		argument.color		= instance.material.color;
		argument.checker	= instance.material.checker ? 1 : 0;
		pHitTable->AddRecord(Pipeline.GetShaderIdentifier(RaytracingPipeline::HIT_GROUP), &argument);
	}

	return pRayGenerationTable->Create() && pMissTable->Create() && pHitTable->Create();
}

void RaytracingRenderer::WriteFrameConstant(CameraBase& camera, LightBase& light)
{
	// カメラから距離1の位置に置いた画面の、中心から端までの長さ
	const float halfHeight	= tanf(CameraBase::GetViewAngle() * 0.5f);
	const float halfWidth	= halfHeight * CameraBase::GetAspect();
	const DirectX::XMFLOAT4 color = light.GetColor();

	FrameConstant constant = {};
	constant.CameraPos		= camera.GetPosition();
	constant.CameraRight	= DXFL::Scale(camera.GetRight(), halfWidth);
	constant.CameraUp		= DXFL::Scale(camera.GetUp(), halfHeight);
	constant.CameraForward	= camera.GetForward();
	constant.LightDir		= DXFL::Normalize(light.GetDirection());
	constant.LightPower		= light.GetPower();
	constant.LightColor		= { color.x, color.y, color.z };
	constant.Ambient		= light.GetAmbient();

	void* dest = nullptr;
	const CD3DX12_RANGE readRange(0, 0); // CPUからは読み取らない
	if (FAILED(pFrameConstant->Map(0, &readRange, &dest))) { return; }
	memcpy(dest, &constant, sizeof(constant));
	pFrameConstant->Unmap(0, nullptr);
}
