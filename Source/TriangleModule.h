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

private:
	DebugDrawPass* debugDraw = nullptr;
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView = {};
	ComPtr<ID3D12PipelineState> pso;
};