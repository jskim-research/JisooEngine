#pragma once

#include "Runtime/Render/D3D12/UploadPageAllocator.h"

#include <d3d12.h>
#include <wrl/client.h>

#include <cstddef>
#include <cstdint>
#include <vector>

struct FD3D12UploadAllocation
{
    void* CpuAddress = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS GpuAddress = 0;
    std::size_t SizeInBytes = 0;

    [[nodiscard]] bool IsValid() const
    {
        return CpuAddress != nullptr && GpuAddress != 0 && SizeInBytes > 0;
    }
};

/**
 * 한 FrameResource가 CPU에서 순차 기록하는 Persistently Mapped Upload Heap page 묶음이다.
 * page 선택과 재사용 시점은 FUploadPageAllocator 규칙을 따르고, 이 클래스는 page마다
 * Upload Heap Buffer를 만들고 Map한 주소를 Allocation으로 변환한다.
 *
 * 프레임마다 BeginFrame(완료 Fence 값) → Allocate… → Retire(Signal한 Fence 값) 순서로 호출한다.
 */
class FD3D12UploadBuffer
{
public:
    FD3D12UploadBuffer() = default;
    ~FD3D12UploadBuffer();

    FD3D12UploadBuffer(const FD3D12UploadBuffer&) = delete;
    FD3D12UploadBuffer& operator=(const FD3D12UploadBuffer&) = delete;

    /**
     * Device와 기본 page 크기를 설정한다. page 자원은 첫 Allocate에서 만든다.
     * Device는 Shutdown까지 참조를 유지한다.
     */
    bool Initialize(ID3D12Device* Device, std::size_t DefaultPageSizeInBytes);

    /** 모든 page 자원을 해제한다. 호출자는 그 전에 page를 참조하는 GPU 작업을 모두 끝내야 한다. */
    void Shutdown();

    /** CompletedFenceValue까지 완료된 page만 회수하고 새 프레임의 할당을 시작한다. */
    void BeginFrame(std::uint64_t CompletedFenceValue);

    /**
     * 지정한 Alignment에 맞춘 연속 영역을 할당한다. 기본 page보다 큰 요청은 전용 page를 받는다.
     * 실패하면 원인을 진단 로그(OutputDebugString)로 남기고 빈 Allocation을 반환한다.
     */
    [[nodiscard]] FD3D12UploadAllocation Allocate(
        std::size_t SizeInBytes,
        std::size_t Alignment);

    /** 이번 프레임에 쓴 page를 Queue에 Signal한 FenceValue가 완료될 때까지 재사용하지 않게 한다. */
    void Retire(std::uint64_t FenceValue);

    [[nodiscard]] const FUploadPageAllocator& GetPageAllocator() const noexcept;

private:
    struct FPageResource
    {
        Microsoft::WRL::ComPtr<ID3D12Resource> Resource;
        std::byte* MappedAddress = nullptr;
    };

    bool CreatePage(std::uint32_t PageIndex, std::size_t SizeInBytes);
    void ReleasePage(std::uint32_t PageIndex);

    Microsoft::WRL::ComPtr<ID3D12Device> Device;
    std::vector<FPageResource> PageResources;
    FUploadPageAllocator PageAllocator;
};
