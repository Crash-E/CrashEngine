#include "Globals.h"
#include "TriangleModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "ResourceModule.h"
#include "ReadData.h"
#include "DebugDrawPass.h"

struct Vertex
{
	float x, y, z;
};

TriangleModule::TriangleModule()
{
}

TriangleModule::~TriangleModule()
{
}

bool TriangleModule::init()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
	
	CD3DX12_ROOT_PARAMETER rootParameter;
	rootParameter.InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0);

	rootSignatureDesc.Init(1, &rootParameter, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
		return false;

	if (FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
		return false;

	Vertex vertices[3] =
	{
		{ -1.0f, -1.0f, 0.0f },
		{ 0.0f,  1.0f, 0.0f },
		{ 1.0f, -1.0f, 0.0f }
	};

	vertexBuffer = app->getResourceModule()->CreateDefaultBuffer(vertices, sizeof(vertices));

	vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vbView.SizeInBytes = sizeof(vertices);
	vbView.StrideInBytes = sizeof(Vertex);


	auto dataVS = DX::ReadData(L"TriangleVS.cso");
	auto dataPS = DX::ReadData(L"TrianglePS.cso");

	D3D12_INPUT_ELEMENT_DESC inputLayout[] =
	{
		{ "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
		  D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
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
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

	if (FAILED(device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso))))
		return false;

	debugDraw = new DebugDrawPass(device, app->getD3D12()->getQueue());

	return true;
}

void TriangleModule::render()
{

	ID3D12GraphicsCommandList* commandList = app->getD3D12()->getCommandList();
	UINT width = app->getD3D12()->getWidth();
	UINT height = app->getD3D12()->getHeight();

	commandList->SetPipelineState(pso.Get());
	commandList->SetGraphicsRootSignature(rootSignature.Get());
	Matrix model = Matrix::Identity;

	Matrix view = Matrix::CreateLookAt(Vector3(0.0f, 10.0f, 10.0f), Vector3::Zero, Vector3::Up);
	float aspect = float(width) / float(height);

	Matrix proj = Matrix::CreatePerspectiveFieldOfView(XM_PIDIV4, aspect, 0.1f, 1000.0f);

	Matrix mvp = (model * view * proj).Transpose();
	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

	D3D12_VIEWPORT viewport{ 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
	D3D12_RECT scissor{ 0, 0, LONG(width), LONG(height) };
	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	commandList->IASetVertexBuffers(0, 1, &vbView);

	commandList->DrawInstanced(3, 1, 0, 0);

	dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
	dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);

	debugDraw->record(commandList, width, height, view, proj);

}

bool TriangleModule::cleanUp()
{
	app->getD3D12()->flush();
	delete debugDraw;
	debugDraw = nullptr;
	return true;
}