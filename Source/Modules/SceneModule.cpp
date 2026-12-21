#include "Globals.h"
#include "SceneModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ResourceModule.h"
#include "ReadData.h"
#include "DebugDrawPass.h"
#include "ShaderDescModule.h"
#include "SamplerModule.h"
#include "CameraModule.h"
#include <filesystem>
#include "ImGuizmo.h"


SceneModule::SceneModule()
{
}

SceneModule::~SceneModule()
{
}

bool SceneModule::init()
{
	device = app->getD3D12()->getDevice();

	srvSlot = app->getShaderDescModule()->AllocateDescriptor();
	
	if (!model.load("Assets/Models/Duck/Duck.gltf"))
		return false;

	strcpy_s(textureName, model.getTextureFile().c_str());
	
	if (!loadTexture(textureName))
		return false;

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};

	CD3DX12_DESCRIPTOR_RANGE srvRange;
	CD3DX12_DESCRIPTOR_RANGE sampRange;
	sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);
	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);

	CD3DX12_ROOT_PARAMETER rootParameters[5] = {};
	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[3].InitAsConstants(4, 1, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[4].InitAsConstants(4, 2, 0, D3D12_SHADER_VISIBILITY_PIXEL);

	rootSignatureDesc.Init(5, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
		return false;

	if (FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
		return false;


	auto dataVS = DX::ReadData(L"QuadVS.cso");
	auto dataPS = DX::ReadData(L"QuadPS.cso");

	D3D12_INPUT_ELEMENT_DESC inputLayout[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };
	psoDesc.InputLayout = { inputLayout, _countof(inputLayout) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1, 0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.RasterizerState.FrontCounterClockwise = TRUE;
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

	if (FAILED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso))))
		return false;

	debugDraw = std::make_unique<DebugDrawPass>(device, app->getD3D12()->getQueue());

	ShaderDescModule* descriptors = app->getShaderDescModule();
	UINT sceneSlot = descriptors->AllocateDescriptor();
	renderTarget.init(device, descriptors->GetCPUHandle(sceneSlot), descriptors->GetGPUHandle(sceneSlot));
	 

	return true;
}

void SceneModule::preRender()
{
	if (viewportWidth != renderTarget.getWidth() || viewportHeight != renderTarget.getHeight())
	{
		app->getD3D12()->flush();
		renderTarget.resize(viewportWidth, viewportHeight);
	}
}

void SceneModule::render()
{
	D3D12Module* d3d12 = app->getD3D12();
	ShaderDescModule* descriptors = app->getShaderDescModule();
	SamplerModule* samplers = app->getSamplerModule();

	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	UINT width = renderTarget.getWidth();
	UINT height = renderTarget.getHeight();
	renderTarget.begin(commandList);

	commandList->SetPipelineState(pso.Get());
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	Matrix world = getModelMatrix();

	CameraModule* camera = app->getCameraModule();
	Matrix view = camera->getViewMatrix();
	Matrix proj = camera->getProjectionMatrix();

	Matrix mvp = (world * view * proj).Transpose();
	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

	float uvTransform[4] = { uvTiling.x, uvTiling.y, uvOffset.x, uvOffset.y };

	ID3D12DescriptorHeap* heaps[] = { descriptors->GetHeap(), samplers->GetHeap() };
	commandList->SetDescriptorHeaps(2, heaps);
	commandList->SetGraphicsRootDescriptorTable(1, descriptors->GetGPUHandle(srvSlot));
	commandList->SetGraphicsRootDescriptorTable(2, samplers->GetGPUHandle(samplerIndex));
	commandList->SetGraphicsRoot32BitConstants(3, 4, uvTransform, 0);
	commandList->SetGraphicsRoot32BitConstants(4, 4, &tint, 0);

	D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
	D3D12_RECT scissor{ 0, 0, LONG(width), LONG(height) };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	model.draw(commandList);

	if (showGrid) dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
	if (showAxis) dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);

	debugDraw->record(commandList, width, height, view, proj);
	renderTarget.end(commandList);
}

bool SceneModule::cleanUp()
{
	app->getD3D12()->flush();
	debugDraw.reset();
	return true;
}

void SceneModule::drawSceneWindow()
{
	ImGui::SetNextWindowSize(ImVec2(960.0f, 540.0f), ImGuiCond_FirstUseEver);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
	bool open = ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
	ImGui::PopStyleVar();

	sceneHovered = false;
	sceneFocused = false;

	if (open)
	{
		ImVec2 size = ImGui::GetContentRegionAvail();
		viewportWidth = std::max(1u, UINT(size.x));
		viewportHeight = std::max(1u, UINT(size.y));

		ImVec2 cursor = ImGui::GetCursorPos();
		ImGui::Image((ImTextureID)renderTarget.getSrvGpuHandle().ptr, size);

		if (size.x > 0.0f && size.y > 0.0f)
		{
			ImVec2 imageTopLeft = ImGui::GetItemRectMin();
			ImGuizmo::SetOrthographic(false);
			ImGuizmo::SetDrawlist();
			ImGuizmo::SetRect(imageTopLeft.x, imageTopLeft.y, size.x, size.y);

			bool keysForGizmo = (sceneHovered || ImGui::IsWindowFocused()) && !ImGui::GetIO().WantTextInput && !ImGui::IsMouseDown(ImGuiMouseButton_Right);
			if (keysForGizmo)
			{
				if (ImGui::IsKeyPressed(ImGuiKey_W)) gizmoOperation = ImGuizmo::TRANSLATE;
				if (ImGui::IsKeyPressed(ImGuiKey_E)) gizmoOperation = ImGuizmo::ROTATE;
				if (ImGui::IsKeyPressed(ImGuiKey_R)) gizmoOperation = ImGuizmo::SCALE;
			}

			CameraModule* camera = app->getCameraModule();
			Matrix view = camera->getViewMatrix();
			Matrix proj = camera->getProjectionMatrix();
			Matrix world = getModelMatrix();

			if (ImGuizmo::Manipulate(&view._11, &proj._11, gizmoOperation, gizmoMode, &world._11))
			{
				Quaternion rotation;
				world.Decompose(modelScale, rotation, modelPosition);
				Vector3 euler = rotation.ToEuler();
				modelRotation = Vector3(XMConvertToDegrees(euler.x), XMConvertToDegrees(euler.y), XMConvertToDegrees(euler.z));
			}

			if (!ImGuizmo::IsOver() && !ImGuizmo::IsUsing())
			{
				ImGui::SetCursorPos(cursor);
				ImGui::InvisibleButton("##sceneInput", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
				sceneHovered = ImGui::IsItemHovered(ImGuiHoveredFlags_NoNavOverride | ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
			}
		}
		sceneFocused = ImGui::IsWindowFocused();
	}
	ImGui::End();

}


Matrix SceneModule::getModelMatrix() const
{
	Matrix scale = Matrix::CreateScale(modelScale);
	Matrix rotation = Matrix::CreateFromYawPitchRoll(
		XMConvertToRadians(modelRotation.y),
		XMConvertToRadians(modelRotation.x),
		XMConvertToRadians(modelRotation.z));
	Matrix translation = Matrix::CreateTranslation(modelPosition);

	return scale * rotation * translation;
}

bool SceneModule::loadTexture(const char* fileName)
{
	std::filesystem::path path = fileName;

	if (!std::filesystem::exists(path))
	{
		LOG("Texture not found: %s\n", path.string().c_str());
		return false;
	}

	app->getD3D12()->flush();

	ComPtr<ID3D12Resource> newTexture = app->getResourceModule()->CreateTextureFromFile(path.wstring());
	if (!newTexture)
		return false;

	texture = newTexture;
	device->CreateShaderResourceView(texture.Get(), nullptr, app->getShaderDescModule()->GetCPUHandle(srvSlot));
	texturePath = path.wstring();
	return true;
}

void SceneModule::drawEditor()
{
	if (ImGui::CollapsingHeader("Texture", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("texture"))
	{
		settingLabel("File");
		if (ImGui::InputText("##file", textureName, sizeof(textureName), ImGuiInputTextFlags_EnterReturnsTrue))
			loadTexture(textureName);

		settingLabel("");
		if (ImGui::Button("Load"))
			loadTexture(textureName);
		ImGui::SameLine();
		if (ImGui::Button("Duck")) { strcpy_s(textureName, model.getTextureFile().c_str()); loadTexture(textureName); }
		ImGui::SameLine();
		if (ImGui::Button("Dog")) { strcpy_s(textureName, "Assets/dog.dds");  loadTexture(textureName); }
		ImGui::SameLine();
		if (ImGui::Button("Test")) { strcpy_s(textureName, "Assets/test.jpg"); loadTexture(textureName); }

		D3D12_RESOURCE_DESC desc = texture->GetDesc();
		settingText("Loaded", "%ls", texturePath.c_str());
		settingText("Size", "%llu x %u", desc.Width, desc.Height);
		settingText("Mips", "%u", desc.MipLevels);

		const char* samplerNames[] = { "Wrap + Bilinear", "Clamp + Bilinear", "Wrap + Point", "Clamp + Point" };
		settingLabel("Sampler");
		ImGui::Combo("##sampler", &samplerIndex, samplerNames, IM_ARRAYSIZE(samplerNames));
		ImGui::EndTable();
	}
	if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("transform"))
	{
		settingVector3("Position", modelPosition);
		settingVector3("Rotation", modelRotation, "%.1f");
		settingVector3("Scale", modelScale);

		settingLabel("Gizmo");
		if (ImGui::RadioButton("Move", gizmoOperation == ImGuizmo::TRANSLATE)) gizmoOperation = ImGuizmo::TRANSLATE;
		ImGui::SameLine();
		if (ImGui::RadioButton("Rotate", gizmoOperation == ImGuizmo::ROTATE)) gizmoOperation = ImGuizmo::ROTATE;
		ImGui::SameLine();
		if (ImGui::RadioButton("Scale", gizmoOperation == ImGuizmo::SCALE)) gizmoOperation = ImGuizmo::SCALE;

		settingLabel("Space");
		if (ImGui::RadioButton("World", gizmoMode == ImGuizmo::WORLD)) gizmoMode = ImGuizmo::WORLD;
		ImGui::SameLine();
		if (ImGui::RadioButton("Local", gizmoMode == ImGuizmo::LOCAL)) gizmoMode = ImGuizmo::LOCAL;
		ImGui::EndTable();

		if (ImGui::Button("Reset transform"))
		{
			modelPosition = Vector3::Zero;
			modelRotation = Vector3::Zero;
			modelScale = Vector3(0.01f, 0.01f, 0.01f);

		}
	}
	if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("material"))
	{
		settingLabel("Tint");
		ImGui::ColorEdit4("##tint", &tint.x, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);

		settingLabel("Tiling");
		ImGui::InputFloat2("##tiling", &uvTiling.x, "%.2f");

		settingLabel("Offset");
		ImGui::InputFloat2("##offset", &uvOffset.x, "%.2f");
		ImGui::EndTable();

		if (ImGui::Button("Reset material"))
		{
			tint = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
			uvTiling = Vector2(1.0f, 1.0f);
			uvOffset = Vector2(0.0f, 0.0f);
		}
	}
	if (ImGui::CollapsingHeader("Debug draw", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("debug"))
	{
		settingBool("Grid", showGrid);
		settingBool("Axis", showAxis);
		ImGui::EndTable();
	}
}