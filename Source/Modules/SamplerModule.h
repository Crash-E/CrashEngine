#pragma once

#include "D3D12helpers.h"
#include "Module.h"

class SamplerModule : public Module
{
public:
	SamplerModule();
	~SamplerModule();

	bool init() override;
	
	D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(UINT index) const;
	ID3D12DescriptorHeap* GetHeap() const { return samplerHeap.Get(); }

private:
	ID3D12Device5* device = nullptr;
	void CreateDefaultSamplers(ID3D12Device* device);
	ComPtr<ID3D12DescriptorHeap> samplerHeap;
	UINT samplerDescriptorSize = 0;
};