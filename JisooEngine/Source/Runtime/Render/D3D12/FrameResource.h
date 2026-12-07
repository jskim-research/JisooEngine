#pragma once

#include "Runtime/Render/D3D12/D3D12UploadBuffer.h"

#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>

/**
 * 한 Frame Slot에서 재사용하는 CommandAllocator, Dynamic Upload page와 마지막 제출 Fence 값을 함께 보관한다.
 * Allocator는 저장된 Fence 값이 완료된 뒤에만 Reset할 수 있다.
 */
class FFrameResource
{
public:
    /** Dynamic Upload의 기본 page 크기이다. 이보다 큰 단일 요청은 전용 page를 받는다. */
    static constexpr std::size_t DynamicUploadPageSize = 64 * 1024;

    FFrameResource() = default;
    ~FFrameResource();

    FFrameResource(const FFrameResource&) = delete;
    FFrameResource& operator=(const FFrameResource&) = delete;

    bool Initialize(ID3D12Device* Device);
    void Shutdown();

    ID3D12CommandAllocator* GetCommandAllocator() const noexcept;
    FD3D12UploadBuffer& GetDynamicUploadBuffer();
    std::uint64_t GetFenceValue() const noexcept;
    void SetFenceValue(std::uint64_t Value) noexcept;

    /**
     * Queue Fence가 완료한 값을 받아 그 값까지 끝난 Upload page만 회수하고 새 프레임의 할당을 시작한다.
     * 아직 완료되지 않은 page는 이 Slot의 Fence 대기가 빠져도 재사용하지 않는다.
     */
    void BeginDynamicUpload(std::uint64_t CompletedFenceValue);

    /** 이번 프레임에 쓴 Upload page를 Queue에 Signal한 FenceValue로 보호한다. Signal 직후 호출한다. */
    void RetireDynamicUpload(std::uint64_t FenceValue);

private:
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> CommandAllocator;
    FD3D12UploadBuffer DynamicUploadBuffer;
    std::uint64_t FenceValue = 0;
};
