#include "Globals.h"
#include "D3D12Module.h"
#include "ImGuiPass.h"

// Save the window handle so init() can attach the swap chain to it.
D3D12Module::D3D12Module(HWND hwnd)
{
	hWnd = hwnd;
}

D3D12Module::~D3D12Module()
{
}

bool D3D12Module::init()
{
	// ── 1. DEBUG LAYER ──────────────────────────────────────────────
	// Turns on DirectX error checking. Must come before any other D3D12 object.
#if defined(_DEBUG)
	ComPtr<ID3D12Debug> debugInterface;
	D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface));
	debugInterface->EnableDebugLayer();
#endif

	// ── 2. FACTORY ──────────────────────────────────────────────────
	// Lists the GPUs in the computer, and later creates the swap chain.
#if defined(_DEBUG)
	CreateDXGIFactory2(DXGI_CREATE_FACTORY_DEBUG, IID_PPV_ARGS(&factory));
#else
	CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
#endif

	// ── 3. ADAPTER ──────────────────────────────────────────────────
	// Picks the fastest GPU from the factory's list.
	factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));

	// ── 4. DEVICE ───────────────────────────────────────────────────
	// Your connection to that GPU. Everything below is created from it.
	HRESULT hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));
	if (FAILED(hr))
		return false;

	// ── 5. INFO QUEUE ───────────────────────────────────────────────
	// Debug only: makes Visual Studio stop on the exact line that caused a DirectX problem.
#if defined(_DEBUG)
	ComPtr<ID3D12InfoQueue> infoQueue;
	device.As(&infoQueue);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
	infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
#endif

	// ── 6. COMMAND QUEUE ────────────────────────────────────────────
	// The door into the GPU: command lists go in here and run in order.
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;            // accepts every kind of command
	queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
	device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue));

	// ── 7. WINDOW SIZE ──────────────────────────────────────────────
	// The inside area of the window, so the images match it.
	RECT rect;
	GetClientRect(hWnd, &rect);
	UINT width = rect.right - rect.left;
	UINT height = rect.bottom - rect.top;

	// ── 8. SWAP CHAIN ───────────────────────────────────────────────
	// 2 images: one shown on screen, one being drawn. Present() swaps them.
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = width;
	swapChainDesc.Height = height;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;          // 8 bits per R, G, B, A
	swapChainDesc.SampleDesc = { 1, 0 };                         // no anti-aliasing
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; // we draw into them
	swapChainDesc.BufferCount = BUFFER_COUNT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	ComPtr<IDXGISwapChain1> swapChain1;
	HRESULT hrSwap = factory->CreateSwapChainForHwnd(queue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
	if (FAILED(hrSwap))
		return false;

	// Upgrade to version 4, which has GetCurrentBackBufferIndex.
	swapChain1.As(&swapChain);

	// ── 9. RTV HEAP + RTVs ──────────────────────────────────────────
	// A "label" (RTV) for each swap chain image, so commands can draw into it.
	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
	rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	rtvHeapDesc.NumDescriptors = BUFFER_COUNT;                   // one label per image
	rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;         // CPU-side
	device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&rtvHeap));

	rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	createRenderTargets();
	
	// ── 10. DSV HEAP + DEPTH BUFFER ─────────────────── NEW ─────────
	// A third image that stores distances, and its "label" (DSV),
	// so closer things hide things behind them.
	D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
	dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
	dsvHeapDesc.NumDescriptors = 1;                              // one depth buffer
	dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;         // CPU-side
	device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap));

	createDepthBuffer();                                         // creates the image + writes its label

	// ── 11. ALLOCATORS + COMMAND LIST ───────────────────────────────
	// Paper (one allocator per image) and the pen (command list) for writing commands.
	for (UINT i = 0; i < BUFFER_COUNT; ++i)
	{
		device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocators[i]));
	}

	device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList));

	// ── 12. FENCE + EVENT ───────────────────────────────────────────
	// A way to ask "is the GPU done yet?", and to sleep until it is.
	device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);

	// ── 13. IMGUI ───────────────────────────────────────────────────
	// The editor UI, drawn on top of everything.
	imguiPass = new ImGuiPass(device.Get(), hWnd);
	ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	return true;
}

void D3D12Module::update(double dt)
{
	imguiPass->startFrame();
}


bool D3D12Module::cleanUp()
{
	flush();
	delete imguiPass;
	CloseHandle(fenceEvent);

	return true;
}


void D3D12Module::preRender()
{
	currentIndex = swapChain->GetCurrentBackBufferIndex();

	if (fence->GetCompletedValue() < fenceValues[currentIndex])
	{
		fence->SetEventOnCompletion(fenceValues[currentIndex], fenceEvent);   // set the alarm
		WaitForSingleObject(fenceEvent, INFINITE);                           // sleep until it rings
	}

	allocators[currentIndex]->Reset();

	commandList->Reset(allocators[currentIndex].Get(), nullptr);

	CD3DX12_RESOURCE_BARRIER toRenderTarget = CD3DX12_RESOURCE_BARRIER::Transition(
		backBuffers[currentIndex].Get(),
		D3D12_RESOURCE_STATE_PRESENT,
		D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &toRenderTarget);

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtv(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentIndex, rtvDescriptorSize);
	D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvHeap->GetCPUDescriptorHandleForHeapStart();

	commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
}

void D3D12Module::postRender()
{

	CD3DX12_CPU_DESCRIPTOR_HANDLE rtv(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentIndex, rtvDescriptorSize);
	commandList->OMSetRenderTargets(1, &rtv, FALSE, nullptr);

	imguiPass->record(commandList.Get());

	CD3DX12_RESOURCE_BARRIER toPresent = CD3DX12_RESOURCE_BARRIER::Transition(
		backBuffers[currentIndex].Get(),
		D3D12_RESOURCE_STATE_RENDER_TARGET,
		D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &toPresent);

	commandList->Close();

	ID3D12CommandList* lists[] = { commandList.Get() };
	queue->ExecuteCommandLists(1, lists);
	swapChain->Present(1, 0);

	++fenceValue;
	queue->Signal(fence.Get(), fenceValue);

	fenceValues[currentIndex] = fenceValue;
}

void D3D12Module::createDepthBuffer()
{
	D3D12_RESOURCE_DESC bbDesc = backBuffers[0]->GetDesc();

	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);

	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT,
		bbDesc.Width, bbDesc.Height, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthBuffer));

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

void D3D12Module::createRenderTargets()
{
	CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart());

	for (UINT i = 0; i < BUFFER_COUNT; ++i)
	{
		swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]));               // get buffer i
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle); // write its RTV here
		rtvHandle.Offset(1, rtvDescriptorSize);                                // move to the next slot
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