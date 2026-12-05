#pragma once

#include "Module.h"

class ResourceModule:public Module
{
public:
	ResourceModule();
	~ResourceModule();

	bool init() override;
	bool cleanUp() override { return true; };

	ComPtr<ID3D12Resource> CreateUploadBuffer(const void* data, size_t size);
	ComPtr<ID3D12Resource> CreateDefaultBuffer(const void* data, size_t size);
	ComPtr<ID3D12Resource> CreateTextureFromFile(const std::wstring& filePath);

private:

	ComPtr<ID3D12CommandAllocator> allocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
	
};

