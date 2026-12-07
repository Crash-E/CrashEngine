#pragma once

#include "Module.h"

class DebugDrawPass;

class TriangleModule : public Module
{
public:
	TriangleModule();
	~TriangleModule();

	bool init() override;
	void render() override;
	bool cleanUp() override;

	int getSamplerIndex() const { return samplerIndex; }
	void setSamplerIndex(int index) { samplerIndex = index; }
	const Vector3& getQuadPosition() const { return quadPosition; }
	float getQuadRadius() const { return quadRadius; }
private:

	ID3D12Device5* device = nullptr;
	DebugDrawPass* debugDraw = nullptr;
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView = {};
	ComPtr<ID3D12PipelineState> pso;
	ComPtr<ID3D12Resource> texture;
	UINT srvSlot = 0;
	CD3DX12_ROOT_PARAMETER rootParameters[2] = {};
	int samplerIndex = 0;
	Vector3 quadPosition = Vector3::Zero;
	float quadRadius = 1.4142f;
};