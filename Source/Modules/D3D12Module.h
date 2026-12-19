#pragma once

#include "Module.h"
#include "D3D12helpers.h"

#include <memory>
#include <dxgi1_6.h>



class D3D12Module :public Module
{
public:
	D3D12Module(HWND);
	~D3D12Module();

	static const UINT BUFFER_COUNT = 2;
	bool init() override;
	void preRender() override;
	void postRender() override;
	bool cleanUp() override;

	void flush();
	void resize(UINT width, UINT height);

	HWND getHwnd() const { return hWnd; }
	IDXGIAdapter4* getAdapter() const { return adapter.Get(); }
	ID3D12Device5* getDevice() const { return device.Get(); }
	ID3D12CommandQueue* getQueue() const { return queue.Get(); }
	ID3D12GraphicsCommandList* getCommandList() const { return commandList.Get(); }
	UINT getWidth() const { return (UINT)backBuffers[currentIndex]->GetDesc().Width; }
	UINT getHeight() const { return backBuffers[currentIndex]->GetDesc().Height; }
	D3D12_CPU_DESCRIPTOR_HANDLE getBackBufferRTV() const { return getCPUHandle(rtvHeap.Get(), currentIndex, rtvDescriptorSize); }

	const char* getName() const override { return "Renderer"; }
	void drawEditor() override;

private:
	void createDepthBuffer();
	void createRenderTargets();

	HWND hWnd = nullptr;

	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12Device5> device;
	ComPtr<ID3D12CommandQueue> queue;

	ComPtr<IDXGISwapChain4> swapChain;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12Resource> backBuffers[BUFFER_COUNT];
	UINT rtvDescriptorSize = 0;
	UINT currentIndex = 0;

	ComPtr<ID3D12Resource> depthBuffer;
	ComPtr<ID3D12DescriptorHeap> dsvHeap;

	ComPtr<ID3D12CommandAllocator> allocators[BUFFER_COUNT];
	ComPtr<ID3D12GraphicsCommandList> commandList;

	ComPtr<ID3D12Fence> fence;
	HANDLE fenceEvent = nullptr;
	UINT64 fenceValue = 0;
	UINT64 fenceValues[BUFFER_COUNT] = {};

	float clearColor[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	bool vsync = true;

};