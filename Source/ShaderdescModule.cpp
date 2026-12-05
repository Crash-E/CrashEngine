#include "Globals.h"
#include "ShaderdescModule.h"
#include "Application.h"
#include "D3D12Module.h"

ShaderDescModule::ShaderDescModule()
{
}

ShaderDescModule::~ShaderDescModule()
{
}

bool ShaderDescModule::init()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.NumDescriptors = 256;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap));

	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	return true;
}

UINT ShaderDescModule::AllocateDescriptor()
{
	UINT slot = nextFreeSlot;
	nextFreeSlot++;
	return slot;
}	

UINT ShaderDescModule::CreateSRV(ID3D12Resource* resource) 
{
	ID3D12Device5* device = app->getD3D12()->getDevice();
	UINT slot = AllocateDescriptor();
	device->CreateShaderResourceView(resource, nullptr, GetCPUHandle(slot));
	return slot;
}

D3D12_CPU_DESCRIPTOR_HANDLE ShaderDescModule::GetCPUHandle(UINT index) const
{
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ShaderDescModule::GetGPUHandle(UINT index) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}