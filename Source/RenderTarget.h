#pragma once

#include "Globals.h"

class RenderTarget
{
public:
	void init(ID3D12Device* device, D3D12_CPU_DESCRIPTOR_HANDLE srvCpu, D3D12_GPU_DESCRIPTOR_HANDLE srvGpu);
	bool resize(UINT newWidth, UINT newHeight);

	void begin(ID3D12GraphicsCommandList* commandList);
	void end(ID3D12GraphicsCommandList* commandList);

	UINT getWidth() const { return width; }
	UINT getHeight() const { return height; }
	D3D12_GPU_DESCRIPTOR_HANDLE getSrvGpuHandle() const { return srvGpu;  }

private:
	ID3D12Device* device = nullptr;

	ComPtr<ID3D12Resource> colour;
	ComPtr<ID3D12Resource> depth;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;

	D3D12_CPU_DESCRIPTOR_HANDLE srvCpu = {};
	D3D12_GPU_DESCRIPTOR_HANDLE srvGpu = {};

	UINT width = 0;
	UINT height = 0;

};