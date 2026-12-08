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
	device = app->getD3D12()->getDevice();
	if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator))))
		return false;
	if (FAILED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList))))
		return false;
	return true;
}

ComPtr<ID3D12Resource> ResourceModule::CreateUploadBuffer(const void* data, size_t size)
{
	ComPtr<ID3D12Resource> buffer = createCommittedResource(device,
		D3D12_HEAP_TYPE_UPLOAD, CD3DX12_RESOURCE_DESC::Buffer(size), D3D12_RESOURCE_STATE_GENERIC_READ);
	if (!buffer)	
		return nullptr;

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	if (FAILED(buffer->Map(0, &readRange, reinterpret_cast<void**>(&pData))))
		return nullptr;
	memcpy(pData, data, size);
	buffer->Unmap(0, nullptr);

	return buffer;
}

ComPtr<ID3D12Resource> ResourceModule::CreateDefaultBuffer(const void* data, size_t size)
{
	ComPtr<ID3D12Resource> buffer = createCommittedResource(device,
		D3D12_HEAP_TYPE_DEFAULT, CD3DX12_RESOURCE_DESC::Buffer(size), D3D12_RESOURCE_STATE_COMMON);
	if (!buffer)
		return nullptr;

	ComPtr<ID3D12Resource> staging = CreateUploadBuffer(data, size);
	if (!staging)
		return nullptr;

	BeginCommands();
	commandList->CopyResource(buffer.Get(), staging.Get());
	SubmitAndWait();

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

	const DirectX::TexMetadata& metaData = image.GetMetadata();

	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width),
		UINT(metaData.height), UINT16(metaData.arraySize), UINT16(metaData.mipLevels));

	ComPtr<ID3D12Resource> texture = createCommittedResource(device,
		D3D12_HEAP_TYPE_DEFAULT, desc, D3D12_RESOURCE_STATE_COPY_DEST);
	if (!texture)
		return nullptr;

	UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
	ComPtr<ID3D12Resource> stagingBuffer = createCommittedResource(device,
		D3D12_HEAP_TYPE_UPLOAD, CD3DX12_RESOURCE_DESC::Buffer(size), D3D12_RESOURCE_STATE_GENERIC_READ);
	if (!stagingBuffer)
		return nullptr;

	std::vector<D3D12_SUBRESOURCE_DATA> subData;
	for (size_t item = 0; item < metaData.arraySize; ++item)
		for (size_t level = 0; level < metaData.mipLevels; ++level)
		{
			const DirectX::Image* subImg = image.GetImage(level, item, 0);
			D3D12_SUBRESOURCE_DATA data = { subImg->pixels,
			static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
			subData.push_back(data);
		}

	BeginCommands();
	UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(),
		0,
		0,
		UINT(image.GetImageCount()),
		subData.data());

	transition(commandList.Get(), texture.Get(),
		D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	SubmitAndWait();

	LOG("Texture: %zu x %zu, %zu mips\n", metaData.width, metaData.height, metaData.mipLevels);
	return texture;
}

void ResourceModule::BeginCommands()
{
	allocator->Reset();
	commandList->Reset(allocator.Get(), nullptr);
}

void ResourceModule::SubmitAndWait()
{
	commandList->Close();
	ID3D12CommandList* lists[] = { commandList.Get() };
	app->getD3D12()->getQueue()->ExecuteCommandLists(1, lists);
	app->getD3D12()->flush();
}