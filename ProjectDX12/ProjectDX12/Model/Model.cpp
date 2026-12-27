
#include "Model/Model.h"
#include "Model/ModelLoader.h"

void Model::Create(const char* path, const MaterialRegistry::SetupData& materials)
{
	SetUpMaterials(materials);

	for (const ModelLoader::Mesh& mesh : ModelLoader::Load(path))
	{
		MeshBuffer::Description desc = {};
		desc.pVtx		= mesh.Vertices.data();
		desc.vtxSize	= sizeof(ModelLoader::Vertex);
		desc.vtxCount	= static_cast<UINT>(mesh.Vertices.size());
		desc.pIdx		= mesh.Indices.data();
		desc.idxSize	= DXGI_FORMAT_R32_UINT;
		desc.idxCount	= static_cast<UINT>(mesh.Indices.size());
		desc.topology	= D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
		pMesh.push_back(std::make_unique<MeshBuffer>(desc));
	}
}

void MeshletModel::Create(const char* path, const MaterialRegistry::SetupData& materials)
{
	SetUpMaterials(materials);

	for (const ModelLoader::Mesh& mesh : ModelLoader::Load(path))
	{
		MeshletBuffer::Description desc = {};
		desc.pVtx		= mesh.Vertices.data();
		desc.vtxSize	= sizeof(ModelLoader::Vertex);
		desc.vtxCount	= static_cast<UINT>(mesh.Vertices.size());
		desc.indices	= mesh.Indices;
		desc.positions.reserve(mesh.Vertices.size());
		for (const ModelLoader::Vertex& vertex : mesh.Vertices)
		{
			desc.positions.push_back(vertex.pos);
		}
		pMesh.push_back(std::make_unique<MeshletBuffer>(desc));
	}
}
