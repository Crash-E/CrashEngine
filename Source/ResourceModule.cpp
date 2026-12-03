#include "Globals.h"
#include "ResourceModule.h"
#include "Application.h"
#include "D3D12Module.h"

ResourceModule::ResourceModule()
{
}

ResourceModule::~ResourceModule()
{
}

bool ResourceModule::init()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator));
	device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList));

	return true;
}

ComPtr<ID3D12Resource> ResourceModule::CreateUploadBuffer(const void* data, size_t size)
{
	ID3D12Device5* device = app->getD3D12()->getDevice();
	ComPtr<ID3D12Resource> buffer;

	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);

	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));


	BYTE * pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);                      
	buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	memcpy(pData, data, size);
	buffer->Unmap(0, nullptr);

	return buffer;
}

ComPtr<ID3D12Resource> ResourceModule::CreateDefaultBuffer(const void* data, size_t size)
{
	ID3D12Device5* device = app->getD3D12()->getDevice();
	ComPtr<ID3D12Resource> buffer;

	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);

	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));

	ComPtr<ID3D12Resource> staging = CreateUploadBuffer(data, size);

	allocator->Reset();
	commandList->Reset(allocator.Get(), nullptr);
	commandList->CopyResource(buffer.Get(), staging.Get());
	commandList->Close();

	ID3D12CommandList* lists[] = { commandList.Get() };
	app->getD3D12()->getQueue()->ExecuteCommandLists(1, lists);

	app->getD3D12()->flush();

	return buffer;
}