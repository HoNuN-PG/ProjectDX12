
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include "Model/ModelLoader.h"
#include "System/DirectX.h"

namespace
{
	/// <summary>
	/// Assimpのメッシュを変換
	/// </summary>
	ModelLoader::Mesh ConvertMesh(const aiMesh& src)
	{
		ModelLoader::Mesh dest;

		// 頂点データ作成
		dest.Vertices.resize(src.mNumVertices);
		for (unsigned int i = 0; i < src.mNumVertices; ++i)
		{
			// データ吸出し
			const aiVector3D pos	= src.mVertices[i];
			const aiVector3D normal	= src.HasNormals() ? src.mNormals[i] : aiVector3D(0.0f, 0.0f, 0.0f);
			const aiVector3D uv		= src.HasTextureCoords(0) ? src.mTextureCoords[0][i] : aiVector3D(0.0f, 0.0f, 0.0f);
			// 読み出したデータを設定
			dest.Vertices[i] =
			{
				DirectX::XMFLOAT3(pos.x, pos.y, pos.z),
				DirectX::XMFLOAT3(normal.x, normal.y, normal.z),
				DirectX::XMFLOAT2(uv.x, uv.y),
				DirectX::XMFLOAT4(1, 1, 1, 1),
			};
		}

		// インデックスデータ作成
		dest.Indices.resize(static_cast<size_t>(src.mNumFaces) * 3);
		for (unsigned int i = 0; i < src.mNumFaces; ++i)
		{
			const aiFace& face = src.mFaces[i];
			dest.Indices[i * 3 + 0] = face.mIndices[0];
			dest.Indices[i * 3 + 1] = face.mIndices[1];
			dest.Indices[i * 3 + 2] = face.mIndices[2];
		}

		return dest;
	}
}

std::vector<ModelLoader::Mesh> ModelLoader::Load(const char* path)
{
	Assimp::Importer importer;
	unsigned int flag = 0;
	flag |= aiProcess_Triangulate;
	flag |= aiProcess_PreTransformVertices;
	flag |= aiProcess_CalcTangentSpace;
	flag |= aiProcess_GenSmoothNormals;
	flag |= aiProcess_GenUVCoords;
	flag |= aiProcess_RemoveRedundantMaterials;
	flag |= aiProcess_OptimizeMeshes;
	flag |= aiProcess_FlipUVs;
	const aiScene* pScene = importer.ReadFile(path, flag);
	if (!pScene)
	{
		MessageBox(nullptr, importer.GetErrorString(), "Assimp Error", MB_OK);
		return {};
	}

	std::vector<Mesh> meshes;
	meshes.reserve(pScene->mNumMeshes);
	for (unsigned int i = 0; i < pScene->mNumMeshes; ++i)
	{
		meshes.push_back(ConvertMesh(*pScene->mMeshes[i]));
	}
	return meshes;
}
