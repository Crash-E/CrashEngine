#pragma once

#include "Globals.h"

// Generic D3D12 tools. They only use their parameters, so any module can call them.

inline ComPtr<ID3D12DescriptorHeap> createDescriptorHeap(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type,
	UINT count, D3D12_DESCRIPTOR_HEAP_FLAGS flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE)
{
	D3D12_DESCRIPTOR_HEAP_DESC desc = {};
	desc.Type = type;
	desc.NumDescriptors = count;
	desc.Flags = flags;

	ComPtr<ID3D12DescriptorHeap> heap;
	device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap));
	return heap;
}

inline ComPtr<ID3D12Resource> createCommittedResource(ID3D12Device* device, D3D12_HEAP_TYPE heapType,
	const D3D12_RESOURCE_DESC& desc, D3D12_RESOURCE_STATES state, const D3D12_CLEAR_VALUE* clearValue = nullptr)
{
	CD3DX12_HEAP_PROPERTIES heapProps(heapType);

	ComPtr<ID3D12Resource> resource;
	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc, state, clearValue, IID_PPV_ARGS(&resource));
	return resource;
}

inline D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(ID3D12DescriptorHeap* heap, UINT index, UINT descriptorSize)
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

inline D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(ID3D12DescriptorHeap* heap, UINT index, UINT descriptorSize)
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

inline void transition(ID3D12GraphicsCommandList* commandList, ID3D12Resource* resource,
	D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to)
{
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(resource, from, to);
	commandList->ResourceBarrier(1, &barrier);
}