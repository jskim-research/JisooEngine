#pragma once

#include "Runtime/Render/D3D12/D3D12CommandContext.h"
#include "Runtime/Render/D3D12/D3D12Device.h"
#include "Runtime/Render/D3D12/DXGISwapChain.h"
#include "Runtime/Render/D3D12/FrameResource.h"
#include "Runtime/Render/Mesh/MeshPassPipeline.h"
#include "Runtime/Render/Target/RenderTargetHandle.h"

#include <array>
#include <cstdint>
#include <vector>

class FScene;
struct FSceneViewFamily;

/**
 * D3D12 렌더링 하위 객체, RenderTarget 슬롯과 MeshPassPipeline의 생애주기를 조정한다.
 * ViewFamily의 Target Handle을 실제 GPU 출력 자원으로 해석하고 프레임 제출 순서를 관리한다.
 * Main·off-screen Target 슬롯은 같은 크기의 Depth 자원을 함께 소유하며, Color와 Depth는
 * 같은 생성·Resize·해제 시점을 따른다. 기존 자원은 GPU 작업 완료를 기다린 뒤에만 해제한다.
 */
class FRenderer
{
public:
    using FFinalOverlayPassRecorder = void(*)(
        ID3D12GraphicsCommandList* CommandList,
        void* UserData);

    FRenderer() = default;
    ~FRenderer();

    FRenderer(const FRenderer&) = delete;
    FRenderer& operator=(const FRenderer&) = delete;

    /**
     * Native Window에 연결된 D3D12 Device, Command Context와 SwapChain을 생성한다.
     * 초기화가 완료된 뒤 다시 호출하면 현재 상태를 유지하고 성공을 반환한다.
     */
    bool Initialize(
        void* NativeWindowHandle,
        std::uint32_t Width,
        std::uint32_t Height);

    /** Initialize 이후 생성된 Window SwapChain 출력의 안정적인 논리 Handle을 반환한다. */
    [[nodiscard]] FRenderTargetHandle GetMainRenderTargetHandle() const noexcept;

    /**
     * Shader Resource로 표시할 수 있는 Renderer 소유 Color Target과 같은 크기의 Depth Target을 생성한다.
     * 둘 중 하나라도 생성에 실패하면 Slot을 반환하고 빈 Handle을 반환한다. 프레임 기록 중에는 거부한다.
     */
    [[nodiscard]] FRenderTargetHandle CreateTextureRenderTarget(
        std::uint32_t Width,
        std::uint32_t Height);

    /** GPU 사용을 완료한 뒤 Target의 Color·Depth 자원과 Descriptor를 반환하며 Main Target은 해제하지 않는다. */
    bool ReleaseRenderTarget(FRenderTargetHandle Handle);

    /**
     * GPU 사용을 완료한 뒤 기존 Handle을 유지하면서 Texture Target의 Color·Depth를 새 크기로 다시 생성한다.
     * 실패하면 기존 크기의 자원을 그대로 유지한다. Main Target은 Resize로만 크기를 바꾼다.
     */
    bool ResizeRenderTarget(
        FRenderTargetHandle Handle,
        std::uint32_t Width,
        std::uint32_t Height);

    [[nodiscard]] D3D12_GPU_DESCRIPTOR_HANDLE GetRenderTargetShaderResourceView(
        FRenderTargetHandle Handle) const noexcept;

    /**
     * 진단·검증용으로 Target의 현재 Color 자원을 반환한다. Main Target은 마지막 BeginFrame이 연결한
     * BackBuffer이다. 소유권을 넘기지 않으며 다음 BeginFrame·Resize·Release·Shutdown 전까지만 유효하다.
     */
    [[nodiscard]] ID3D12Resource* GetRenderTargetColorResource(
        FRenderTargetHandle Handle) const noexcept;

    /**
     * 진단·검증용으로 Target의 Depth 자원을 반환한다. 소유권을 넘기지 않으며 다음 Resize·Release·Shutdown
     * 전까지만 유효하다. Depth 자원은 항상 DEPTH_WRITE 상태이고 Shader에서 sampling하지 않는다.
     */
    [[nodiscard]] ID3D12Resource* GetRenderTargetDepthResource(
        FRenderTargetHandle Handle) const noexcept;

    /**
     * 현재 BackBuffer용 FrameResource를 확보하고 명령 기록을 시작한다.
     * 성공한 호출은 RenderViewFamily를 0회 이상 호출한 뒤 EndFrame으로 닫아야 한다.
     */
    bool BeginFrame();

    /**
     * 프레임 로컬 ViewFamily를 현재 CommandList에 기록한다. View마다 Scene의 Visible Batch와 Family의
     * DynamicMeshBatches를 함께 Pass로 분류한다. BeginFrame과 EndFrame 사이에서만 호출하며
     * Family, Scene과 Batch 정점은 반환할 때까지 유효해야 한다(정점은 반환 전에 Upload 영역으로 복사된다).
     */
    void RenderViewFamily(const FSceneViewFamily& ViewFamily);

    /**
     * 사용한 off-screen Target을 sampling 상태로 전환한 뒤 선택적인 최종 Overlay를 Main Target에 기록하고
     * 명령 제출·Present·Fence 기록을 수행한다. Overlay 뒤에는 다른 Render Pass를 기록할 수 없다.
     */
    bool EndFrame(
        FFinalOverlayPassRecorder FinalOverlayRecorder = nullptr,
        void* UserData = nullptr);

    /**
     * 제출된 GPU 작업을 완료한 뒤 SwapChain BackBuffer와 Main Target Depth를 새 크기로 다시 생성한다.
     * Width와 Height가 0인 최소화 상태는 처리하지 않는다.
     */
    bool Resize(std::uint32_t Width, std::uint32_t Height);

    /** 현재까지 제출한 Renderer 작업이 끝날 때까지 현재 Thread를 block한다. */
    bool WaitForGpu();

    [[nodiscard]] ID3D12Device* GetD3D12Device() const noexcept;
    [[nodiscard]] ID3D12CommandQueue* GetD3D12CommandQueue() const noexcept;
    [[nodiscard]] ID3D12DescriptorHeap* GetShaderResourceViewHeap() const noexcept;

    /** Editor Backend용 Shader-visible Descriptor 한 칸을 할당한다. */
    bool AllocateShaderResourceDescriptor(
        D3D12_CPU_DESCRIPTOR_HANDLE& OutCpuHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE& OutGpuHandle);

    /** AllocateShaderResourceDescriptor로 받은 Descriptor를 반환한다. */
    void FreeShaderResourceDescriptor(
        D3D12_CPU_DESCRIPTOR_HANDLE CpuHandle,
        D3D12_GPU_DESCRIPTOR_HANDLE GpuHandle);

    /** 제출된 GPU 작업을 완료한 뒤 렌더링 자원을 의존 관계의 역순으로 해제한다. */
    void Shutdown();

private:
    static constexpr std::uint32_t MaxRenderTargetCount = 8;
    static constexpr std::uint32_t MaxShaderResourceDescriptorCount = 64;
    static constexpr DXGI_FORMAT ColorTargetFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
    static constexpr DXGI_FORMAT DepthTargetFormat = DXGI_FORMAT_D32_FLOAT;

    struct FRenderTargetSlot
    {
        Microsoft::WRL::ComPtr<ID3D12Resource> OwnedResource;
        Microsoft::WRL::ComPtr<ID3D12Resource> DepthResource;
        ID3D12Resource* Resource = nullptr;
        D3D12_CPU_DESCRIPTOR_HANDLE RenderTargetView{};
        D3D12_CPU_DESCRIPTOR_HANDLE DepthStencilView{};
        D3D12_CPU_DESCRIPTOR_HANDLE ShaderResourceViewCpu{};
        D3D12_GPU_DESCRIPTOR_HANDLE ShaderResourceViewGpu{};
        D3D12_RESOURCE_STATES CurrentState = D3D12_RESOURCE_STATE_COMMON;
        D3D12_RESOURCE_STATES FinalState = D3D12_RESOURCE_STATE_COMMON;
        std::uint32_t Width = 0;
        std::uint32_t Height = 0;
        std::uint32_t Generation = 0;
        bool bAllocated = false;
        bool bUsedThisFrame = false;
    };

    [[nodiscard]] FRenderTargetHandle RegisterRenderTarget(
        std::uint32_t Width,
        std::uint32_t Height,
        D3D12_RESOURCE_STATES FinalState);
    [[nodiscard]] FRenderTargetSlot* ResolveRenderTarget(FRenderTargetHandle Handle);
    [[nodiscard]] const FRenderTargetSlot* ResolveRenderTarget(
        FRenderTargetHandle Handle) const;
    bool CreateOwnedRenderTargetResource(FRenderTargetSlot& Target, std::uint32_t SlotIndex);
    [[nodiscard]] Microsoft::WRL::ComPtr<ID3D12Resource> CreateDepthTargetResource(
        std::uint32_t Width,
        std::uint32_t Height) const;
    void BindDepthTargetResource(
        FRenderTargetSlot& Target,
        std::uint32_t SlotIndex,
        Microsoft::WRL::ComPtr<ID3D12Resource> DepthResource);
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE GetOwnedRenderTargetView(
        std::uint32_t SlotIndex) const noexcept;
    [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE GetOwnedDepthStencilView(
        std::uint32_t SlotIndex) const noexcept;
    bool PrepareRenderTarget(FRenderTargetSlot& Target);

    FD3D12Device Device;
    FD3D12CommandContext CommandContext;
    FDXGISwapChain SwapChain;
    std::array<FFrameResource, FDXGISwapChain::BufferCount> FrameResources;
    FMeshPassPipeline MeshPassPipeline;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> OwnedRenderTargetViewHeap;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> DepthStencilViewHeap;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> ShaderResourceViewHeap;
    std::vector<FRenderTargetSlot> RenderTargetSlots;
    std::vector<std::uint32_t> FreeShaderResourceDescriptorIndices;
    std::array<bool, MaxShaderResourceDescriptorCount> AllocatedShaderResourceDescriptors{};
    FRenderTargetHandle MainRenderTargetHandle;
    FFrameResource* ActiveFrameResource = nullptr;
    std::uint32_t RenderTargetViewDescriptorSize = 0;
    std::uint32_t DepthStencilViewDescriptorSize = 0;
    std::uint32_t ShaderResourceViewDescriptorSize = 0;
    std::uint32_t NextRenderTargetGeneration = 0;
    bool bInitialized = false;
};
