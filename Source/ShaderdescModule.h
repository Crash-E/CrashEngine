#pragma once

#include "Module.h"

class ShaderDescModule : public Module
{
public:
	ShaderDescModule();
	~ShaderDescModule();

	bool init() override;

	UINT CreateSRV(ID3D12Resource* resource);
	UINT AllocateDescriptor();
	D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(UINT index) const;
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT index) const;
	void Reset() { nextFreeSlot = 0; }
	ID3D12DescriptorHeap* GetHeap() const { return heap.Get(); }

private:
	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
	UINT nextFreeSlot = 0;
};

