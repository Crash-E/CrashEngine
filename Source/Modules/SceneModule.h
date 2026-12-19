#pragma once

#include "Module.h"
#include "RenderTarget.h"
#include <string>

class DebugDrawPass;

class SceneModule : public Module
{
public:
	SceneModule();
	~SceneModule();

	bool init() override;
	void preRender() override;
	void render() override;
	bool cleanUp() override;

	const Vector3& getModelPosition() const { return modelPosition; }
	float getModelRadius() const
	{
		float biggest = std::max({ modelScale.x, modelScale.y, modelScale.z });
		return modelRadius * biggest;
	}
	void drawSceneWindow();
	bool isSceneHovered() const { return sceneHovered; }
	bool isSceneFocused() const { return sceneFocused; }
	float getAspectRatio() const { return float(viewportWidth) / float(viewportHeight); }

	const char* getName() const override { return "Geometry Viewer Options"; }
	void drawEditor() override;



private:
	ID3D12Device5* device = nullptr;

	Matrix getModelMatrix() const;
	bool loadTexture(const char* fileName);

	ComPtr<ID3D12PipelineState> pso;
	ComPtr<ID3D12RootSignature> rootSignature;

	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView = {};

	std::wstring texturePath;
	ComPtr<ID3D12Resource> texture;
	UINT srvSlot = 0;
	char textureName[128] = "dog.dds";
	int samplerIndex = 0;

	Vector4 tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
	Vector2 uvTiling = Vector2(1.0f, 1.0f);
	Vector2 uvOffset = Vector2(0.0f, 0.0f);

	Vector3 modelRotation = Vector3::Zero;
	Vector3 modelScale = Vector3::One;
	Vector3 modelPosition = Vector3::Zero;
	float modelRadius = 1.4142f;

	bool showGrid = true;
	bool showAxis = true;
	std::unique_ptr<DebugDrawPass> debugDraw;

	RenderTarget renderTarget;
	UINT viewportWidth = 1;
	UINT viewportHeight = 1;
	bool sceneHovered = false;
	bool sceneFocused = false;
};