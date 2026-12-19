#pragma once

#include "Globals.h"

namespace tinygltf { class Model; struct Primitive; }

struct Vertex
{
	Vector3 position;
	Vector2 uv;
};

class Mesh
{
public:
	bool load(const tinygltf::Model& model, const tinygltf::Primitive& primitive);
	void draw(ID3D12GraphicsCommandList* commandList) const;

	const Vector3& getMin() const { return boundsMin; }
	const Vector3& getMax() const { return boundsMax; }

private:
	ComPtr<ID3D12Resource> vertexBuffer;
	ComPtr<ID3D12Resource> indexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
	D3D12_INDEX_BUFFER_VIEW indexBufferView = {};

	UINT vertexCount	= 0;
	UINT indexCount		= 0;

	Vector3 boundsMin = Vector3::Zero;
	Vector3 boundsMax = Vector3::Zero;
};