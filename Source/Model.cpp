#include "Globals.h"
#include "Model.h"

#define TINYGLTF_NO_STB_IMAGE_WRITE
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_EXTERNAL_IMAGE
#define TINYGLTF_IMPLEMENTATION
#include "tiny_gltf.h"

#include <filesystem>

bool Model::load(const std::string& fileName)
{
	tinygltf::TinyGLTF loader;
	tinygltf::Model gltfModel;
	std::string error;
	std::string warning;

	if (!loader.LoadASCIIFromFile(&gltfModel, &error, &warning, fileName))
	{
		LOG("Could not load %s: %s\n", fileName.c_str(), error.c_str());

		return false;
	}

	for (const tinygltf::Mesh& gltfMesh : gltfModel.meshes)
	{
		for (const tinygltf::Primitive& primitive : gltfMesh.primitives)
		{
			Mesh mesh;
			if (primitive.mode == TINYGLTF_MODE_TRIANGLES && mesh.load(gltfModel, primitive)) meshes.push_back(std::move(mesh));
		}
	}

	if (meshes.empty())
	{
		LOG("%s has no meshes\n", fileName.c_str());

		return false;
	}

	if (!gltfModel.materials.empty())
	{
		int textureIndex = gltfModel.materials[0].pbrMetallicRoughness.baseColorTexture.index;
		if (textureIndex >= 0)
		{
			const tinygltf::Image& image = gltfModel.images[gltfModel.textures[textureIndex].source];
			textureFile = (std::filesystem::path(fileName).parent_path() / image.uri).string();
		}
	}

	Vector3 boundsMin = meshes[0].getMin();
	Vector3 boundsMax = meshes[0].getMax();

	for (const Mesh& mesh : meshes)
	{
		boundsMin = Vector3::Min(boundsMin, mesh.getMin());
		boundsMax = Vector3::Max(boundsMax, mesh.getMax());
	}

	center = (boundsMin + boundsMax) * 0.5f;
	radius = (boundsMax - boundsMin).Length() * 0.5f;

	LOG("Model loaded %s with %zu meshes\n", fileName.c_str(), meshes.size());
	
	return true;
}

void Model::draw(ID3D12GraphicsCommandList* commandList) const
{
	for (const Mesh& mesh : meshes) mesh.draw(commandList);
}