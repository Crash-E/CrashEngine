#include "Globals.h"
#include "RenderTarget.h"
#include "D3D12helpers.h"

namespace
{
	const float CLEAR_COLOUR[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
}

void RenderTarget::init(ID3D12Device* d3dDevice, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE gpu)
{
	device = d3dDevice;
	srvCpu = cpu;
	srvGpu = gpu;

	rtvHeap = createDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1);
	dsvHeap = createDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1);

}

bool RenderTarget::resize(UINT newWidth, UINT newHeight)
{
	if (newWidth == 0 || newHeight == 0)
	{
		return false;
	}

	width = newWidth;
	height = newHeight;
	
	colour.Reset();
	depth.Reset();

	CD3DX12_RESOURCE_DESC colourDesc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_R8G8B8A8_UNORM, width, height, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET);
	CD3DX12_CLEAR_VALUE colourClear(DXGI_FORMAT_R8G8B8A8_UNORM, CLEAR_COLOUR);
	colour = createCommittedResource(device, D3D12_HEAP_TYPE_DEFAULT, colourDesc, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &colourClear);
	colour->SetName(L"Scene colour");

	CD3DX12_RESOURCE_DESC depthDesc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, width, height, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
	D3D12_CLEAR_VALUE depthClear = {};
	depthClear.Format = DXGI_FORMAT_D32_FLOAT;
	depthClear.DepthStencil.Depth = 1.0f;
	depth = createCommittedResource(device, D3D12_HEAP_TYPE_DEFAULT, depthDesc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClear);
	depth->SetName(L"Scene depth");

	device->CreateRenderTargetView(colour.Get(), nullptr, rtvHeap->GetCPUDescriptorHandleForHeapStart());
	device->CreateDepthStencilView(depth.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
	device->CreateShaderResourceView(colour.Get(), nullptr, srvCpu);

	return true;
}

void RenderTarget::begin(ID3D12GraphicsCommandList* commandList)
{
	transition(commandList, colour.Get(), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_RENDER_TARGET);

	D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvHeap->GetCPUDescriptorHandleForHeapStart();

	commandList->ClearRenderTargetView(rtv, CLEAR_COLOUR, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
}

void RenderTarget::end(ID3D12GraphicsCommandList* commandList)
{
	transition(commandList, colour.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET,D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

}