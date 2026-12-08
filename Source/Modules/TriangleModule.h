#pragma once

#include "Module.h"
#include <string>

class DebugDrawPass;

class TriangleModule : public Module
{
public:
	TriangleModule();
	~TriangleModule();

	bool init() override;
	void render() override;
	bool cleanUp() override;

	const Vector3& getQuadPosition() const { return quadPosition; }
	float getQuadRadius() const
	{
		float biggest = std::max({ quadScale.x, quadScale.y, quadScale.z });
		return quadRadius * biggest;
	}

	const char* getName() const override { return "Quad"; }
	void drawEditor() override;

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

	bool showGrid = true;
	bool showAxis = true;
	Vector3 quadRotation = Vector3::Zero;
	Vector3 quadScale = Vector3::One;
	Matrix getModelMatrix() const;
	std::wstring texturePath;                 
	char textureName[128] = "dog.dds";        

	bool loadTexture(const char* fileName);

	Vector4 tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f);    // white = unchanged
	Vector2 uvTiling = Vector2(1.0f, 1.0f);             // 1 = image once
	Vector2 uvOffset = Vector2(0.0f, 0.0f);
};