#include "Globals.h"
#include "D3D12Module.h"
#include "ImGuiPass.h"

D3D12Module::D3D12Module(HWND hwnd)
{
	hWnd = hwnd;
}

D3D12Module::~D3D12Module()
{
}

bool D3D12Module::init()
{
#if defined(_DEBUG)
	ComPtr<ID3D12Debug> debugInterface;
	D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
	debugInterface->EnableDebugLayer();

	if (FAILED(CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&factory))))
		return false;
#else
	if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory))))
		return false;
#endif

	if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))
		return false;

	HRESULT hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));
	if (FAILED(hr))
		return false;

#if defined(_DEBUG)
	ComPtr<ID3D12InfoQueue> infoQueue;
	device.As(&infoQueue);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
#endif

	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	if (FAILED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue))))
		return false;

	RECT rect;
	GetClientRect(hWnd, &rect);
	UINT width = rect.right - rect.left;
	UINT height = rect.bottom - rect.top;

	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = width;
	swapChainDesc.Height = height;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.SampleDesc = { 1, 0 };
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = BUFFER_COUNT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	ComPtr<IDXGISwapChain1> swapChain1;
	HRESULT hrSwap = factory->CreateSwapChainForHwnd(queue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
	if (FAILED(hrSwap))
		return false;

	swapChain1.As(&swapChain);

	rtvHeap = createDescriptorHeap(device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_RTV, BUFFER_COUNT);

	rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	createRenderTargets();

	dsvHeap = createDescriptorHeap(device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 1);

	createDepthBuffer();

	for (UINT i = 0; i < BUFFER_COUNT; ++i)
	{
		if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocators[i]))))
			return false;
	}

	if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
		return false;

	if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
		return false;
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

	imguiPass = std::make_unique<ImGuiPass>(device.Get(), hWnd);
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	return true;
}

void D3D12Module::update(double dt)
{
	imguiPass->startFrame();
}

void D3D12Module::preRender()
{
	currentIndex = swapChain->GetCurrentBackBufferIndex();

	if (fence->GetCompletedValue() < fenceValues[currentIndex])
	{
		fence->SetEventOnCompletion(fenceValues[currentIndex], fenceEvent);
		WaitForSingleObject(fenceEvent, INFINITE);
	}

	allocators[currentIndex]->Reset();

	commandList->Reset(allocators[currentIndex].Get(), nullptr);

	transition(commandList.Get(), backBuffers[currentIndex].Get(),
		D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);

	D3D12_CPU_DESCRIPTOR_HANDLE rtv = getCPUHandle(rtvHeap.Get(), currentIndex, rtvDescriptorSize);
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvHeap->GetCPUDescriptorHandleForHeapStart();

	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
}

void D3D12Module::postRender()
{
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = getCPUHandle(rtvHeap.Get(), currentIndex, rtvDescriptorSize);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

	imguiPass->record(commandList.Get());

	transition(commandList.Get(), backBuffers[currentIndex].Get(),
		D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);

	commandList->Close();

	ID3D12CommandList* lists[] = { commandList.Get() };
	queue->ExecuteCommandLists(1, lists);
	swapChain->Present(vsync ? 1 : 0, 0);

	++fenceValue;
	queue->Signal(fence.Get(), fenceValue);

	fenceValues[currentIndex] = fenceValue;
}

bool D3D12Module::cleanUp()
{
	flush();
	imguiPass.reset();
	CloseHandle(fenceEvent);

	return true;
}

void D3D12Module::createRenderTargets()
{
	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart());

	for (UINT i = 0; i < BUFFER_COUNT; ++i)
	{
		swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
		rtvHandle.Offset(1, rtvDescriptorSize);
	}
}

void D3D12Module::createDepthBuffer()
{
	D3D12_RESOURCE_DESC bbDesc = backBuffers[0]->GetDesc();

	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT,
		bbDesc.Width, bbDesc.Height, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	depthBuffer = createCommittedResource(device.Get(), D3D12_HEAP_TYPE_DEFAULT, desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue);

	device->CreateDepthStencilView(depthBuffer.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
}

void D3D12Module::flush()
{
	++fenceValue;
	queue->Signal(fence.Get(), fenceValue);

	if (fence->GetCompletedValue() < fenceValue)
	{
		fence->SetEventOnCompletion(fenceValue, fenceEvent);
		WaitForSingleObject(fenceEvent, INFINITE);
	}
}

void D3D12Module::resize(UINT width, UINT height)
{
	if (width == 0 || height == 0)
		return;

	flush();

	for (UINT i = 0; i < BUFFER_COUNT; ++i)
		backBuffers[i].Reset();

	swapChain->ResizeBuffers(BUFFER_COUNT, width, height, DXGI_FORMAT_UNKNOWN, 0);

	createRenderTargets();

	depthBuffer.Reset();
	createDepthBuffer();
}

void D3D12Module::drawEditor()
{
	if (ImGui::CollapsingHeader("Background", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("background"))
	{
		settingLabel("Colour");
		ImGui::ColorEdit4("##colour", clearColor);
		ImGui::EndTable();
	}

	if (ImGui::CollapsingHeader("Display", ImGuiTreeNodeFlags_DefaultOpen) && beginSettings("display"))
	{
		settingBool("VSync", vsync);
		settingText("Back buffers", "%u x %u x %u", BUFFER_COUNT, getWidth(), getHeight());
		ImGui::EndTable();
	}
}