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
	device = app->getD3D12()->getDevice();
	heap = createDescriptorHeap(device, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 256,
		D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE);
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

	UINT slot = AllocateDescriptor();
	device->CreateShaderResourceView(resource, nullptr, GetCPUHandle(slot));
	return slot;
}

D3D12_CPU_DESCRIPTOR_HANDLE ShaderDescModule::GetCPUHandle(UINT index) const
{
	return getCPUHandle(heap.Get(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ShaderDescModule::GetGPUHandle(UINT index) const
{
	return getGPUHandle(heap.Get(), index, descriptorSize);
}