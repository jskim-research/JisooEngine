#include "Runtime/Render/D3D12/D3D12UploadBuffer.h"

#include <Windows.h>

#include <cstdio>
#include <limits>
#include <utility>

namespace
{
const char* GetFailureName(EUploadAllocationFailure Failure)
{
    switch (Failure)
    {
    case EUploadAllocationFailure::InvalidRequest:
        return "InvalidRequest";
    case EUploadAllocationFailure::PageCreationFailed:
        return "PageCreationFailed";
    case EUploadAllocationFailure::None:
        break;
    }
    return "None";
}
}

FD3D12UploadBuffer::~FD3D12UploadBuffer()
{
    Shutdown();
}

bool FD3D12UploadBuffer::Initialize(
    ID3D12Device* InDevice,
    std::size_t DefaultPageSizeInBytes)
{
    if (Device != nullptr)
    {
        return true;
    }

    if (InDevice == nullptr)
    {
        return false;
    }

    Device = InDevice;
    if (!PageAllocator.Initialize(
            DefaultPageSizeInBytes,
            [this](std::uint32_t PageIndex, std::size_t SizeInBytes)
            {
                return CreatePage(PageIndex, SizeInBytes);
            },
            [this](std::uint32_t PageIndex)
            {
                ReleasePage(PageIndex);
            }))
    {
        Device.Reset();
        return false;
    }
    return true;
}

void FD3D12UploadBuffer::Shutdown()
{
    PageAllocator.Shutdown();
    PageResources.clear();
    Device.Reset();
}

void FD3D12UploadBuffer::BeginFrame(std::uint64_t CompletedFenceValue)
{
    PageAllocator.BeginFrame(CompletedFenceValue);
}

FD3D12UploadAllocation FD3D12UploadBuffer::Allocate(
    std::size_t SizeInBytes,
    std::size_t Alignment)
{
    const FUploadPageAllocation PageAllocation = PageAllocator.Allocate(SizeInBytes, Alignment);
    if (!PageAllocation.IsValid())
    {
        // 호출자는 실패한 Draw를 건너뛰므로 화면에서 사라진 원인을 여기서 드러낸다.
        char Message[256]{};
        std::snprintf(
            Message,
            sizeof(Message),
            "[JisooEngine] Upload allocation failed: %s (Size=%zu, Alignment=%zu, Pages=%zu, Failures=%zu)\n",
            GetFailureName(PageAllocator.GetLastFailure()),
            SizeInBytes,
            Alignment,
            PageAllocator.GetPageCount(),
            PageAllocator.GetFailedAllocationCount());
        OutputDebugStringA(Message);
        return {};
    }

    const FPageResource& Page = PageResources[PageAllocation.PageIndex];
    FD3D12UploadAllocation Allocation;
    Allocation.CpuAddress = Page.MappedAddress + PageAllocation.Offset;
    Allocation.GpuAddress = Page.Resource->GetGPUVirtualAddress() + PageAllocation.Offset;
    Allocation.SizeInBytes = PageAllocation.SizeInBytes;
    return Allocation;
}

void FD3D12UploadBuffer::Retire(std::uint64_t FenceValue)
{
    PageAllocator.Retire(FenceValue);
}

const FUploadPageAllocator& FD3D12UploadBuffer::GetPageAllocator() const noexcept
{
    return PageAllocator;
}

bool FD3D12UploadBuffer::CreatePage(
    std::uint32_t PageIndex,
    std::size_t SizeInBytes)
{
    if (Device == nullptr || SizeInBytes == 0 ||
        SizeInBytes > (std::numeric_limits<UINT64>::max)())
    {
        return false;
    }

    D3D12_HEAP_PROPERTIES HeapProperties{};
    HeapProperties.Type = D3D12_HEAP_TYPE_UPLOAD;
    HeapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    HeapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    HeapProperties.CreationNodeMask = 1;
    HeapProperties.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC ResourceDescription{};
    ResourceDescription.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    ResourceDescription.Alignment = 0;
    ResourceDescription.Width = static_cast<UINT64>(SizeInBytes);
    ResourceDescription.Height = 1;
    ResourceDescription.DepthOrArraySize = 1;
    ResourceDescription.MipLevels = 1;
    ResourceDescription.Format = DXGI_FORMAT_UNKNOWN;
    ResourceDescription.SampleDesc.Count = 1;
    ResourceDescription.SampleDesc.Quality = 0;
    ResourceDescription.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ResourceDescription.Flags = D3D12_RESOURCE_FLAG_NONE;

    FPageResource Page;
    if (FAILED(Device->CreateCommittedResource(
            &HeapProperties,
            D3D12_HEAP_FLAG_NONE,
            &ResourceDescription,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&Page.Resource))))
    {
        return false;
    }

    // Upload Heap은 CPU가 읽지 않으므로 빈 ReadRange로 Map해 page 수명 동안 유지한다.
    D3D12_RANGE ReadRange{0, 0};
    if (FAILED(Page.Resource->Map(
            0,
            &ReadRange,
            reinterpret_cast<void**>(&Page.MappedAddress))))
    {
        return false;
    }

    if (PageIndex >= PageResources.size())
    {
        PageResources.resize(static_cast<std::size_t>(PageIndex) + 1);
    }
    PageResources[PageIndex] = std::move(Page);
    return true;
}

void FD3D12UploadBuffer::ReleasePage(std::uint32_t PageIndex)
{
    if (PageIndex >= PageResources.size())
    {
        return;
    }

    FPageResource& Page = PageResources[PageIndex];
    if (Page.Resource != nullptr && Page.MappedAddress != nullptr)
    {
        Page.Resource->Unmap(0, nullptr);
    }
    Page = {};
}
