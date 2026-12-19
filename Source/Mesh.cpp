#include "Globals.h"
#include "Mesh.h"
#include "Application.h"
#include "ResourceModule.h"

#include "tiny_gltf.h"

namespace
{
	bool loadAccessor(uint8_t* data, size_t elemSize, size_t stride, size_t count, const tinygltf::Model& model, int accessorIndex)
	{
		const tinygltf::Accessor& accessor = model.accessors[accessorIndex];
		size_t accessorSize = size_t(tinygltf::GetComponentSizeInBytes(accessor.componentType) * tinygltf::GetNumComponentsInType(accessor.type));
		

		if (accessor.count != count || accessorSize != elemSize || accessor.bufferView < 0)
		{
			return false;
		}


		const tinygltf::BufferView& view = model.bufferViews[accessor.bufferView];
		const tinygltf::Buffer& buffer = model.buffers[view.buffer];
		int sourceStride = accessor.ByteStride(view);
		
		if (sourceStride <= 0)
		{
			return false;
		}
		
		const uint8_t* source = buffer.data.data() + view.byteOffset + accessor.byteOffset;
		
		for (size_t i = 0; i < count; ++i)
		{
			memcpy(data + i * stride, source + i * sourceStride, elemSize);

			return true;
		}
	}

	bool loadAttribute(uint8_t* data, size_t elemSize, size_t stride, size_t count, const tinygltf::Model& model, const tinygltf::Primitive& primitive, const char* name)
	{
		auto it = primitive.attributes.find(name);

		if (it == primitive.attributes.end())
		{
			return false;
		}

		return loadAccessor(data, elemSize, stride, count, model, it->second);
	}
}
bool Mesh::load(const tinygltf::Model& model, const tinygltf::Primitive& primitive)
{
	auto positionIt = primitive.attributes.find("POSITION");

	if (positionIt == primitive.attributes.end())
	{
		return false;
	}

	vertexCount = UINT(model.accessors[positionIt->second].count);
	if (vertexCount == 0)
	{ 
		return false;
	}

	std::vector<Vertex> vertices(vertexCount);
	uint8_t* vertexData = reinterpret_cast<uint8_t*>(vertices.data());
	if (!loadAttribute(vertexData + offsetof(Vertex, position), sizeof(Vector3), sizeof(Vertex), vertexCount, model, primitive, "POSITION"))
	{
		return false;
	}

	loadAttribute(vertexData + offsetof(Vertex, uv), sizeof(Vector2), sizeof(Vertex), vertexCount, model, primitive, "TEXCOORD_0");
	boundsMin = boundsMax = vertices[0].position;
	

	for (const Vertex& vertex : vertices)
	{
		boundsMin = Vector3::Min(boundsMin, vertex.position);
		boundsMax = Vector3::Max(boundsMax, vertex.position);
	}


	ResourceModule* resources = app->getResourceModule();
	UINT vertexBytes = UINT(vertices.size() * sizeof(Vertex));
	vertexBuffer = resources->CreateDefaultBuffer(vertices.data(), vertexBytes);
	
	
	if (!vertexBuffer)
	{
		return false;
	}

	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.SizeInBytes = vertexBytes;
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	
	if (primitive.indices >= 0)
	{
		const tinygltf::Accessor& accessor = model.accessors[primitive.indices];
		size_t indexSize = size_t(tinygltf::GetComponentSizeInBytes(accessor.componentType));
		if (indexSize != 2 && indexSize != 4)
			return false;
		indexCount = UINT(accessor.count);
		std::vector<uint8_t> indices(indexCount * indexSize);
		if (!loadAccessor(indices.data(), indexSize, indexSize, indexCount, model, primitive.indices))
			return false;
		indexBuffer = resources->CreateDefaultBuffer(indices.data(), indices.size());
		if (!indexBuffer)
			return false;
		indexBufferView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
		indexBufferView.SizeInBytes = UINT(indices.size());
		indexBufferView.Format = indexSize == 4 ? DXGI_FORMAT_R32_UINT : DXGI_FORMAT_R16_UINT;
	}
	return true;
}


void Mesh::draw(ID3D12GraphicsCommandList* commandList) const
{
	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);
	if (indexBuffer)
	{
		commandList->IASetIndexBuffer(&indexBufferView);
		commandList->DrawIndexedInstanced(indexCount, 1, 0, 0, 0);
	}
	else
	{
		commandList->DrawInstanced(vertexCount, 1, 0, 0);
	}
}
