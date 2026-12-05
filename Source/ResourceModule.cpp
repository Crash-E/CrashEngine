#include "Globals.h"
#include "ResourceModule.h"
#include "Application.h"
#include "D3D12Module.h"
#include "DirectXTex.h"
#include <filesystem>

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


	BYTE* pData = nullptr;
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

ComPtr<ID3D12Resource> ResourceModule::CreateTextureFromFile(const std::wstring& filePath)
{
	DirectX::ScratchImage image;

	std::wstring ext = std::filesystem::path(filePath).extension();
	HRESULT hr;

	if (_wcsicmp(ext.c_str(), L".dds") == 0)
		hr = DirectX::LoadFromDDSFile(filePath.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image);
	else if (_wcsicmp(ext.c_str(), L".tga") == 0)
		hr = DirectX::LoadFromTGAFile(filePath.c_str(), nullptr, image);
	else
		hr = DirectX::LoadFromWICFile(filePath.c_str(), DirectX::WIC_FLAGS_NONE, nullptr, image);

	if (FAILED(hr))
	{
		LOG("Failed to load texture: %ls\n", filePath.c_str());
		return nullptr;
	}

	if (image.GetMetadata().mipLevels == 1 && !DirectX::IsCompressed(image.GetMetadata().format))
	{
		DirectX::ScratchImage mipChain;
		if (SUCCEEDED(DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(),
			image.GetMetadata(), DirectX::TEX_FILTER_DEFAULT, 0, mipChain)))
		{
			image = std::move(mipChain);
		}
	}

	ID3D12Device5* device = app->getD3D12()->getDevice();
	const DirectX::TexMetadata& metaData = image.GetMetadata();

	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width),
		UINT(metaData.height), UINT16(metaData.arraySize), UINT16(metaData.mipLevels));

	ComPtr<ID3D12Resource> texture;
	CD3DX12_HEAP_PROPERTIES heapTexture(D3D12_HEAP_TYPE_DEFAULT);
	device->CreateCommittedResource(&heapTexture, D3D12_HEAP_FLAG_NONE, &desc,
		D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture));

	UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
	ComPtr<ID3D12Resource> stagingBuffer;
	CD3DX12_HEAP_PROPERTIES heapbuff(D3D12_HEAP_TYPE_UPLOAD);
	D3D12_RESOURCE_DESC descbuff = CD3DX12_RESOURCE_DESC::Buffer(size);
	device->CreateCommittedResource(&heapbuff, D3D12_HEAP_FLAG_NONE, &descbuff,
		D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer));


	std::vector<D3D12_SUBRESOURCE_DATA> subData;
	for (size_t item = 0; item < metaData.arraySize; ++item)          // outer loop
		for (size_t level = 0; level < metaData.mipLevels; ++level)    // inner loop
		{
			const DirectX::Image* subImg = image.GetImage(level, item, 0);
			D3D12_SUBRESOURCE_DATA data = { subImg->pixels,
			static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
			subData.push_back(data);
		}


	allocator->Reset();
	commandList->Reset(allocator.Get(), nullptr);
	UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(),
		0,
		0,
		UINT(image.GetImageCount()),
		subData.data());

	CD3DX12_RESOURCE_BARRIER toShaderResource = CD3DX12_RESOURCE_BARRIER::Transition(
		texture.Get(),
		D3D12_RESOURCE_STATE_COPY_DEST,
		D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	commandList->ResourceBarrier(1, &toShaderResource);
	commandList->Close();

	ID3D12CommandList* lists[] = { commandList.Get() };
	app->getD3D12()->getQueue()->ExecuteCommandLists(1, lists);
	app->getD3D12()->flush();

	LOG("Texture: %zu x %zu, %zu mips\n", metaData.width, metaData.height, metaData.mipLevels);
	return texture;
}