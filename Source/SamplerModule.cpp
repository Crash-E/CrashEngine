#include "Globals.h"
#include "SamplerModule.h"
#include "Application.h"
#include "D3D12Module.h"

SamplerModule::SamplerModule()
{
}

SamplerModule::~SamplerModule()
{
}

bool SamplerModule::init()
{
	ID3D12Device5* device = app->getD3D12()->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
	heapDesc.NumDescriptors = 4;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap));
	samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);

	CreateDefaultSamplers(device);

	return true;
}

void SamplerModule::CreateDefaultSamplers(ID3D12Device* device)
{
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplerHeap->GetCPUDescriptorHandleForHeapStart();

	D3D12_SAMPLER_DESC samplers[] =
	{
		{   
			D3D12_FILTER_MIN_MAG_MIP_LINEAR,
			D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
			0.0f, 1, 	D3D12_COMPARISON_FUNC_NEVER,{ 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
		},
		{   
			D3D12_FILTER_MIN_MAG_MIP_LINEAR,
			D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
			0.0f, 1, 	D3D12_COMPARISON_FUNC_NEVER,{ 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
		},
		{   
			D3D12_FILTER_MIN_MAG_MIP_POINT,
			D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
			0.0f, 1, 	D3D12_COMPARISON_FUNC_NEVER,{ 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
		},
		{   
			D3D12_FILTER_MIN_MAG_MIP_POINT,
			D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
			0.0f, 1, 	D3D12_COMPARISON_FUNC_NEVER,{ 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
		}
	};

	for (size_t i = 0; i < std::size(samplers); ++i)
	{
		device->CreateSampler(&samplers[i], cpuHandle);
		cpuHandle.ptr += samplerDescriptorSize;
	}
}

D3D12_GPU_DESCRIPTOR_HANDLE SamplerModule::GetGPUHandle(UINT index) const
{
	return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
}