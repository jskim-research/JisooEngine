#include "Framework/TestRunner.h"

#include "Runtime/Engine/Viewport/SceneView.h"
#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Renderer.h"
#include "Runtime/Render/Scene/PrimitiveSceneProxy.h"
#include "Runtime/Render/Scene/Scene.h"

#include <Windows.h>

#include <d3d12sdklayers.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace
{
using Microsoft::WRL::ComPtr;

/** Identity View·Projection에서 NDC 좌표를 그대로 쓰는 화면 중앙을 덮는 단색 삼각형이다. */
class FSolidTriangleTestProxy final : public FPrimitiveSceneProxy
{
public:
    /** 기본은 화면에서 시계 방향(앞면)이며 bCounterClockwise이면 정점 순서를 뒤집어 뒷면으로 만든다. */
    FSolidTriangleTestProxy(float NdcDepth, const FLinearColor& Color, bool bCounterClockwise = false)
        : FPrimitiveSceneProxy(FPrimitiveSceneDescription{})
        , Vertices{
            FMeshVertex{{-0.9f, -0.9f, NdcDepth}},
            bCounterClockwise ? FMeshVertex{{0.9f, -0.9f, NdcDepth}} : FMeshVertex{{0.0f, 0.9f, NdcDepth}},
            bCounterClockwise ? FMeshVertex{{0.0f, 0.9f, NdcDepth}} : FMeshVertex{{0.9f, -0.9f, NdcDepth}}}
    {
        Material.BlendMode = EMeshBlendMode::Opaque;
        Material.BaseColor = Color;
    }

    void GatherMeshBatches(FMeshBatchCollector& Collector) const override
    {
        FMeshBatch MeshBatch;
        MeshBatch.Vertices = Vertices;
        MeshBatch.LocalToWorld = GetLocalToWorld();
        MeshBatch.Material = Material;
        Collector.AddMesh(MeshBatch);
    }

private:
    std::array<FMeshVertex, 3> Vertices;
    FMeshMaterialData Material;
};

/**
 * 앞쪽을 면적이 0인 삼각형으로 채우고 마지막 삼각형만 화면 중앙을 덮는다.
 * 중앙 색이 보이면 GPU가 Upload 영역의 끝까지 올바른 주소에서 읽었다는 뜻이다.
 */
class FPaddedTriangleTestProxy final : public FPrimitiveSceneProxy
{
public:
    FPaddedTriangleTestProxy(std::size_t PaddingTriangleCount, float NdcDepth, const FLinearColor& Color)
        : FPrimitiveSceneProxy(FPrimitiveSceneDescription{})
        , Vertices(PaddingTriangleCount * 3, FMeshVertex{{0.0f, 0.0f, NdcDepth}})
    {
        Vertices.push_back(FMeshVertex{{-0.9f, -0.9f, NdcDepth}});
        Vertices.push_back(FMeshVertex{{0.0f, 0.9f, NdcDepth}});
        Vertices.push_back(FMeshVertex{{0.9f, -0.9f, NdcDepth}});
        Material.BlendMode = EMeshBlendMode::Opaque;
        Material.BaseColor = Color;
    }

    void GatherMeshBatches(FMeshBatchCollector& Collector) const override
    {
        FMeshBatch MeshBatch;
        MeshBatch.Vertices = Vertices;
        MeshBatch.LocalToWorld = GetLocalToWorld();
        MeshBatch.Material = Material;
        Collector.AddMesh(MeshBatch);
    }

    [[nodiscard]] std::size_t GetVertexDataSize() const
    {
        return Vertices.size() * sizeof(FMeshVertex);
    }

private:
    std::vector<FMeshVertex> Vertices;
    FMeshMaterialData Material;
};

/**
 * 64x64 Target의 32번째 pixel 행 중심(NDC Y = -1/64)을 가로지르는 수평 선분 정점이다.
 * 선이 pixel 중심을 지나므로 aliased line 규칙에서 그 행의 pixel이 확실히 칠해진다.
 */
std::array<FMeshVertex, 2> MakeRow32LineVertices(float NdcDepth)
{
    constexpr float Row32CenterNdcY = -1.0f / 64.0f;
    return {
        FMeshVertex{{-0.99f, Row32CenterNdcY, NdcDepth}},
        FMeshVertex{{0.99f, Row32CenterNdcY, NdcDepth}}};
}

FMeshBatch MakeLineBatch(std::span<const FMeshVertex> Vertices, const FLinearColor& Color)
{
    FMeshBatch MeshBatch;
    MeshBatch.Vertices = Vertices;
    MeshBatch.Material.BlendMode = EMeshBlendMode::Opaque;
    MeshBatch.Material.BaseColor = Color;
    MeshBatch.PrimitiveTopology = EMeshPrimitiveTopology::LineList;
    return MeshBatch;
}

/** Scene 경로로 LineList Batch를 제출하는 Proxy다. Family 경로와 같은 Line Pass로 분류되는지 확인한다. */
class FRow32LineTestProxy final : public FPrimitiveSceneProxy
{
public:
    FRow32LineTestProxy(float NdcDepth, const FLinearColor& InColor)
        : FPrimitiveSceneProxy(FPrimitiveSceneDescription{})
        , Vertices(MakeRow32LineVertices(NdcDepth))
        , Color(InColor)
    {
    }

    void GatherMeshBatches(FMeshBatchCollector& Collector) const override
    {
        Collector.AddMesh(MakeLineBatch(Vertices, Color));
    }

private:
    std::array<FMeshVertex, 2> Vertices;
    FLinearColor Color;
};

struct FPixelRgba8
{
    std::uint8_t R = 0;
    std::uint8_t G = 0;
    std::uint8_t B = 0;
    std::uint8_t A = 0;
};

/** Debug Layer가 켜진 Device에서만 InfoQueue를 반환한다. Release 구성에서는 nullptr이다. */
ComPtr<ID3D12InfoQueue> GetDebugInfoQueue(ID3D12Device* Device)
{
    ComPtr<ID3D12InfoQueue> InfoQueue;
    if (Device != nullptr)
    {
        Device->QueryInterface(IID_PPV_ARGS(&InfoQueue));
    }
    return InfoQueue;
}

void ExpectNoDebugLayerWarnings(FTestContext& Test, ID3D12InfoQueue* InfoQueue)
{
    if (InfoQueue == nullptr)
    {
        return;
    }

    std::size_t ProblemCount = 0;
    const UINT64 MessageCount = InfoQueue->GetNumStoredMessages();
    for (UINT64 MessageIndex = 0; MessageIndex < MessageCount; ++MessageIndex)
    {
        SIZE_T MessageSize = 0;
        if (FAILED(InfoQueue->GetMessage(MessageIndex, nullptr, &MessageSize)) || MessageSize == 0)
        {
            continue;
        }

        std::vector<std::byte> Storage(MessageSize);
        auto* Message = reinterpret_cast<D3D12_MESSAGE*>(Storage.data());
        if (FAILED(InfoQueue->GetMessage(MessageIndex, Message, &MessageSize)) ||
            Message->Severity > D3D12_MESSAGE_SEVERITY_WARNING)
        {
            continue;
        }

        ++ProblemCount;
        std::cerr << "    [D3D12] " << Message->pDescription << '\n';
    }
    InfoQueue->ClearStoredMessages();
    Test.Expect(ProblemCount == 0, "Renderer 경로에서 D3D12 Debug Layer 오류·경고가 없어야 한다.");
}

/**
 * Renderer Queue의 제출 순서를 이용해 ResidentState에 있는 Texture의 한 texel을 읽는다.
 * 복사 동안만 COPY_SOURCE로 바꾸고 원래 상태로 되돌린다.
 */
bool ReadTexel(
    FRenderer& Renderer,
    ID3D12Resource* Texture,
    D3D12_RESOURCE_STATES ResidentState,
    std::uint32_t X,
    std::uint32_t Y,
    void* OutTexel,
    std::size_t TexelSize)
{
    ID3D12Device* Device = Renderer.GetD3D12Device();
    ID3D12CommandQueue* Queue = Renderer.GetD3D12CommandQueue();
    if (Device == nullptr || Queue == nullptr || Texture == nullptr)
    {
        return false;
    }

    const D3D12_RESOURCE_DESC TextureDescription = Texture->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT Footprint{};
    UINT64 TotalBytes = 0;
    Device->GetCopyableFootprints(&TextureDescription, 0, 1, 0, &Footprint, nullptr, nullptr, &TotalBytes);

    D3D12_HEAP_PROPERTIES ReadbackHeap{};
    ReadbackHeap.Type = D3D12_HEAP_TYPE_READBACK;
    D3D12_RESOURCE_DESC BufferDescription{};
    BufferDescription.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    BufferDescription.Width = TotalBytes;
    BufferDescription.Height = 1;
    BufferDescription.DepthOrArraySize = 1;
    BufferDescription.MipLevels = 1;
    BufferDescription.SampleDesc.Count = 1;
    BufferDescription.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    ComPtr<ID3D12Resource> ReadbackBuffer;
    ComPtr<ID3D12CommandAllocator> Allocator;
    ComPtr<ID3D12GraphicsCommandList> CommandList;
    ComPtr<ID3D12Fence> Fence;
    if (FAILED(Device->CreateCommittedResource(
            &ReadbackHeap,
            D3D12_HEAP_FLAG_NONE,
            &BufferDescription,
            D3D12_RESOURCE_STATE_COPY_DEST,
            nullptr,
            IID_PPV_ARGS(&ReadbackBuffer))) ||
        FAILED(Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&Allocator))) ||
        FAILED(Device->CreateCommandList(
            0,
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            Allocator.Get(),
            nullptr,
            IID_PPV_ARGS(&CommandList))) ||
        FAILED(Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&Fence))))
    {
        return false;
    }

    D3D12_RESOURCE_BARRIER Barrier{};
    Barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    Barrier.Transition.pResource = Texture;
    Barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    Barrier.Transition.StateBefore = ResidentState;
    Barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    CommandList->ResourceBarrier(1, &Barrier);

    D3D12_TEXTURE_COPY_LOCATION Destination{};
    Destination.pResource = ReadbackBuffer.Get();
    Destination.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    Destination.PlacedFootprint = Footprint;
    D3D12_TEXTURE_COPY_LOCATION Source{};
    Source.pResource = Texture;
    Source.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    Source.SubresourceIndex = 0;
    CommandList->CopyTextureRegion(&Destination, 0, 0, 0, &Source, nullptr);

    std::swap(Barrier.Transition.StateBefore, Barrier.Transition.StateAfter);
    CommandList->ResourceBarrier(1, &Barrier);
    if (FAILED(CommandList->Close()))
    {
        return false;
    }

    ID3D12CommandList* CommandLists[] = {CommandList.Get()};
    Queue->ExecuteCommandLists(1, CommandLists);
    HANDLE FenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (FenceEvent == nullptr)
    {
        return false;
    }
    const bool bCompleted =
        SUCCEEDED(Queue->Signal(Fence.Get(), 1)) &&
        SUCCEEDED(Fence->SetEventOnCompletion(1, FenceEvent)) &&
        WaitForSingleObject(FenceEvent, 5000) == WAIT_OBJECT_0;
    CloseHandle(FenceEvent);
    if (!bCompleted)
    {
        return false;
    }

    void* MappedData = nullptr;
    const D3D12_RANGE ReadRange{0, static_cast<SIZE_T>(TotalBytes)};
    if (FAILED(ReadbackBuffer->Map(0, &ReadRange, &MappedData)))
    {
        return false;
    }
    const auto* Bytes = static_cast<const std::uint8_t*>(MappedData) + Footprint.Offset +
        static_cast<std::size_t>(Y) * Footprint.Footprint.RowPitch + static_cast<std::size_t>(X) * TexelSize;
    std::memcpy(OutTexel, Bytes, TexelSize);
    const D3D12_RANGE WrittenRange{0, 0};
    ReadbackBuffer->Unmap(0, &WrittenRange);
    return true;
}

/** sampling 상태인 R8G8B8A8 Color Target의 한 pixel을 읽는다. */
bool ReadTexturePixel(
    FRenderer& Renderer,
    ID3D12Resource* Texture,
    std::uint32_t X,
    std::uint32_t Y,
    FPixelRgba8& OutPixel)
{
    return ReadTexel(
        Renderer,
        Texture,
        D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
        X,
        Y,
        &OutPixel,
        sizeof(OutPixel));
}

/** 항상 DEPTH_WRITE 상태인 D32_FLOAT Depth Target의 한 texel을 읽는다. */
bool ReadDepthTexel(
    FRenderer& Renderer,
    ID3D12Resource* Depth,
    std::uint32_t X,
    std::uint32_t Y,
    float& OutDepth)
{
    return ReadTexel(
        Renderer,
        Depth,
        D3D12_RESOURCE_STATE_DEPTH_WRITE,
        X,
        Y,
        &OutDepth,
        sizeof(OutDepth));
}

FSceneViewFamily MakeIdentityViewFamily(
    const FScene& Scene,
    FRenderTargetHandle Target,
    std::uint32_t Width,
    std::uint32_t Height)
{
    FSceneViewFamily ViewFamily;
    ViewFamily.Scene = &Scene;
    ViewFamily.Output = {Target, Width, Height};
    FSceneView View;
    View.ViewRect = {0, 0, Width, Height};
    ViewFamily.Views.push_back(View);
    return ViewFamily;
}

/** 다른 참조가 없을 때 Renderer가 자원 참조를 놓았는지 확인하기 위해 마지막 참조를 해제한다. */
[[nodiscard]] ULONG ReleaseObservedReference(ID3D12Resource* Resource)
{
    return Resource != nullptr ? Resource->Release() : 0;
}

bool IsDepthDescription(ID3D12Resource* Depth, std::uint32_t Width, std::uint32_t Height)
{
    if (Depth == nullptr)
    {
        return false;
    }
    const D3D12_RESOURCE_DESC Description = Depth->GetDesc();
    return Description.Width == Width && Description.Height == Height &&
        Description.Format == DXGI_FORMAT_D32_FLOAT &&
        (Description.Flags & D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL) != 0;
}
class FHiddenTestWindow
{
public:
    FHiddenTestWindow()
    {
        WindowHandle = CreateWindowExW(
            0,
            L"STATIC",
            L"JisooEngine Renderer Test",
            WS_OVERLAPPEDWINDOW,
            0,
            0,
            64,
            64,
            nullptr,
            nullptr,
            GetModuleHandleW(nullptr),
            nullptr);
    }

    ~FHiddenTestWindow()
    {
        if (WindowHandle != nullptr)
        {
            DestroyWindow(WindowHandle);
        }
    }

    [[nodiscard]] HWND GetHandle() const noexcept
    {
        return WindowHandle;
    }

private:
    HWND WindowHandle = nullptr;
};

void RecordTrackingOverlay(ID3D12GraphicsCommandList* CommandList, void* UserData)
{
    auto* bRecorded = static_cast<bool*>(UserData);
    *bRecorded = CommandList != nullptr;
}
}

void RegisterRendererTests(FTestRunner& Runner)
{
    Runner.Add(
        "Renderer.RenderTargetHandleRejectsReleasedGeneration",
        [](FTestContext& Test)
        {
            FHiddenTestWindow Window;
            Test.Expect(Window.GetHandle() != nullptr, "Renderer 통합 테스트용 Window를 생성해야 한다.");
            if (Window.GetHandle() == nullptr)
            {
                return;
            }

            FRenderer Renderer;
            Test.Expect(Renderer.Initialize(Window.GetHandle(), 64, 64), "RenderTarget 수명 검증을 위해 Renderer를 초기화해야 한다.");
            if (Renderer.GetMainRenderTargetHandle().IsSet() == false)
            {
                return;
            }

            const FRenderTargetHandle MainTarget = Renderer.GetMainRenderTargetHandle();
            Test.Expect(!Renderer.ReleaseRenderTarget(MainTarget), "Main RenderTarget은 일반 Target 해제 API로 반환할 수 없어야 한다.");

            const FRenderTargetHandle First = Renderer.CreateTextureRenderTarget(32, 32);
            Test.Expect(First.IsSet(), "첫 Texture RenderTarget Handle을 발급해야 한다.");
            Test.Expect(Renderer.GetRenderTargetShaderResourceView(First).ptr != 0, "생성된 Target은 유효한 SRV를 제공해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(First), "첫 Texture RenderTarget을 해제해야 한다.");
            Test.Expect(Renderer.GetRenderTargetShaderResourceView(First).ptr == 0, "해제된 Handle은 SRV를 해석하지 못해야 한다.");
            Test.Expect(!Renderer.ResizeRenderTarget(First, 48, 48), "해제된 Handle의 Resize를 거부해야 한다.");
            Test.Expect(!Renderer.ReleaseRenderTarget(First), "동일 Handle의 이중 해제를 거부해야 한다.");

            const FRenderTargetHandle Second = Renderer.CreateTextureRenderTarget(48, 48);
            Test.Expect(Second.IsSet(), "해제 Slot에 두 번째 Texture RenderTarget을 생성해야 한다.");
            Test.Expect(Second.Index == First.Index, "해제된 RenderTarget Slot을 재사용해야 한다.");
            Test.Expect(Second.Generation != First.Generation, "재사용된 Slot은 새로운 Generation을 받아야 한다.");
            Test.Expect(Renderer.GetRenderTargetShaderResourceView(First).ptr == 0, "이전 Generation은 새 Target의 SRV를 해석하지 못해야 한다.");
            Test.Expect(Renderer.GetRenderTargetShaderResourceView(Second).ptr != 0, "새 Generation Handle은 새 Target을 해석해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(Second), "두 번째 Texture RenderTarget을 정상 해제해야 한다.");
        });

    Runner.Add(
        "Renderer.EndFrameRecordsFinalOverlayBeforePresent",
        [](FTestContext& Test)
        {
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), 64, 64))
            {
                Test.Expect(false, "최종 Overlay 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }

            bool bOverlayRecorded = false;
            Test.Expect(Renderer.BeginFrame(), "최종 Overlay를 기록할 Renderer Frame을 시작해야 한다.");
            Test.Expect(
                Renderer.EndFrame(&RecordTrackingOverlay, &bOverlayRecorded),
                "최종 Overlay 기록 뒤 명령 제출과 Present를 완료해야 한다.");
            Test.Expect(bOverlayRecorded, "EndFrame이 Present 전에 최종 Overlay Recorder를 호출해야 한다.");
        });

    Runner.Add(
        "Renderer.TargetSlotOwnsDepthUntilRelease",
        [](FTestContext& Test)
        {
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), 64, 64))
            {
                Test.Expect(false, "Depth 수명 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            const FRenderTargetHandle MainTarget = Renderer.GetMainRenderTargetHandle();
            Test.Expect(
                IsDepthDescription(Renderer.GetRenderTargetDepthResource(MainTarget), 64, 64),
                "Main Target은 초기화 크기와 같은 D32 Depth를 소유해야 한다.");

            const FRenderTargetHandle First = Renderer.CreateTextureRenderTarget(32, 24);
            ID3D12Resource* FirstDepth = Renderer.GetRenderTargetDepthResource(First);
            Test.Expect(IsDepthDescription(FirstDepth, 32, 24), "off-screen Target은 Color와 같은 크기의 Depth를 함께 생성해야 한다.");
            if (FirstDepth == nullptr)
            {
                return;
            }

            // Depth를 사용한 Frame 직후 해제한다. GPU가 아직 실행 중일 때 Fence 대기가 빠지면 Debug Layer가
            // 사용 중 객체 해제 오류를 보고하지만, 작업이 작아 GPU가 먼저 끝나면 재현되지 않을 수 있다.
            FScene Scene;
            (void)Scene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, FLinearColor{1.0f, 0.0f, 0.0f, 1.0f}));
            Test.Expect(Renderer.BeginFrame(), "Depth를 사용할 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(Scene, First, 32, 24));
            Test.Expect(Renderer.EndFrame(), "Depth를 사용한 Frame을 제출해야 한다.");

            FirstDepth->AddRef();
            Test.Expect(Renderer.ReleaseRenderTarget(First), "사용 직후의 Target도 GPU 완료 뒤 해제해야 한다.");
            Test.Expect(Renderer.GetRenderTargetDepthResource(First) == nullptr, "해제된 Handle은 Depth를 해석하지 못해야 한다.");
            Test.Expect(ReleaseObservedReference(FirstDepth) == 0, "Target 해제가 Renderer의 Depth 참조를 반환해야 한다.");

            const FRenderTargetHandle Second = Renderer.CreateTextureRenderTarget(40, 40);
            Test.Expect(Second.IsSet() && Second.Index == First.Index, "해제된 Slot을 재사용해야 한다.");
            Test.Expect(Renderer.GetRenderTargetDepthResource(First) == nullptr, "이전 Generation은 재사용 Slot의 Depth를 해석하지 못해야 한다.");
            Test.Expect(
                IsDepthDescription(Renderer.GetRenderTargetDepthResource(Second), 40, 40),
                "재사용 Slot은 새 크기의 Depth를 새로 생성해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(Second), "두 번째 Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });

    Runner.Add(
        "Renderer.TargetResizeRecreatesDepthWithHandle",
        [](FTestContext& Test)
        {
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), 64, 64))
            {
                Test.Expect(false, "Depth Resize 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            FScene Scene;
            (void)Scene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, FLinearColor{1.0f, 0.0f, 0.0f, 1.0f}));

            const FRenderTargetHandle Target = Renderer.CreateTextureRenderTarget(32, 32);
            ID3D12Resource* OldDepth = Renderer.GetRenderTargetDepthResource(Target);
            if (!Target.IsSet() || OldDepth == nullptr)
            {
                Test.Expect(false, "Resize할 Texture Target과 Depth를 생성해야 한다.");
                return;
            }

            Test.Expect(Renderer.ResizeRenderTarget(Target, 32, 32), "같은 크기 Resize는 성공해야 한다.");
            Test.Expect(Renderer.GetRenderTargetDepthResource(Target) == OldDepth, "같은 크기 Resize는 Depth를 다시 만들지 않아야 한다.");

            Test.Expect(Renderer.BeginFrame(), "Resize 전 Depth를 사용할 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(Scene, Target, 32, 32));
            Test.Expect(Renderer.EndFrame(), "Resize 전 Frame을 제출해야 한다.");

            OldDepth->AddRef();
            Test.Expect(Renderer.ResizeRenderTarget(Target, 48, 20), "사용 직후의 Target을 GPU 완료 뒤 Resize해야 한다.");
            Test.Expect(IsDepthDescription(Renderer.GetRenderTargetDepthResource(Target), 48, 20), "Resize는 같은 Handle의 Depth를 새 크기로 다시 생성해야 한다.");
            Test.Expect(ReleaseObservedReference(OldDepth) == 0, "Resize가 이전 Depth 참조를 반환해야 한다.");
            Test.Expect(!Renderer.ResizeRenderTarget(Target, 0, 20), "0 크기 Resize를 거부해야 한다.");
            Test.Expect(IsDepthDescription(Renderer.GetRenderTargetDepthResource(Target), 48, 20), "거부된 Resize는 기존 Depth를 유지해야 한다.");

            Test.Expect(Renderer.BeginFrame(), "Resize 뒤 새 Depth를 사용할 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(Scene, Target, 48, 20));
            Test.Expect(Renderer.EndFrame(), "Resize 뒤 Frame을 제출해야 한다.");

            const FRenderTargetHandle MainTarget = Renderer.GetMainRenderTargetHandle();
            Test.Expect(!Renderer.ResizeRenderTarget(MainTarget, 80, 72), "Main Target은 Texture Target Resize API로 바꿀 수 없어야 한다.");
            ID3D12Resource* OldMainDepth = Renderer.GetRenderTargetDepthResource(MainTarget);
            if (OldMainDepth != nullptr)
            {
                OldMainDepth->AddRef();
            }
            Test.Expect(Renderer.Resize(80, 72), "SwapChain Resize가 성공해야 한다.");
            Test.Expect(
                IsDepthDescription(Renderer.GetRenderTargetDepthResource(MainTarget), 80, 72),
                "SwapChain Resize는 Main Target Depth도 같은 크기로 다시 생성해야 한다.");
            Test.Expect(ReleaseObservedReference(OldMainDepth) == 0, "SwapChain Resize가 이전 Main Depth 참조를 반환해야 한다.");

            Test.Expect(Renderer.BeginFrame(), "Main Resize 뒤 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(Scene, MainTarget, 80, 72));
            Test.Expect(Renderer.EndFrame(), "Main Resize 뒤 Main Target 렌더를 제출해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(Target), "Texture Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });

    Runner.Add(
        "Renderer.DepthTestOccludesRegardlessOfDrawOrder",
        [](FTestContext& Test)
        {
            constexpr std::uint32_t Size = 64;
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), Size, Size))
            {
                Test.Expect(false, "깊이 가림 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            const FLinearColor NearColor{1.0f, 0.0f, 0.0f, 1.0f};
            const FLinearColor FarColor{0.0f, 1.0f, 0.0f, 1.0f};

            // Scene 등록 순서가 같은 SortKey의 그리기 순서이므로 두 Scene은 서로 반대 순서로 그린다.
            FScene NearFirstScene;
            (void)NearFirstScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.25f, NearColor));
            (void)NearFirstScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.75f, FarColor));
            FScene FarFirstScene;
            (void)FarFirstScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.75f, FarColor));
            (void)FarFirstScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.25f, NearColor));
            FScene FarOnlyScene;
            (void)FarOnlyScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.75f, FarColor));

            const FRenderTargetHandle NearFirstTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            const FRenderTargetHandle FarFirstTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            if (!NearFirstTarget.IsSet() || !FarFirstTarget.IsSet())
            {
                Test.Expect(false, "깊이 가림을 읽어 올 Texture Target을 생성해야 한다.");
                return;
            }

            Test.Expect(Renderer.BeginFrame(), "깊이 가림 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(NearFirstScene, NearFirstTarget, Size, Size));
            Renderer.RenderViewFamily(MakeIdentityViewFamily(FarFirstScene, FarFirstTarget, Size, Size));
            Renderer.RenderViewFamily(MakeIdentityViewFamily(FarFirstScene, Renderer.GetMainRenderTargetHandle(), Size, Size));
            Test.Expect(Renderer.EndFrame(), "깊이 가림 Frame을 제출해야 한다.");

            const auto IsColor = [](const FPixelRgba8& Pixel, bool bRed)
            {
                return bRed ? Pixel.R > 200 && Pixel.G < 50 : Pixel.G > 200 && Pixel.R < 50;
            };

            FPixelRgba8 Pixel;
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(NearFirstTarget), Size / 2, Size / 2, Pixel) &&
                    IsColor(Pixel, true),
                "가까운 삼각형을 먼저 그려도 뒤에 그린 먼 삼각형에 가려지지 않아야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(FarFirstTarget), Size / 2, Size / 2, Pixel) &&
                    IsColor(Pixel, true),
                "먼 삼각형을 먼저 그려도 뒤에 그린 가까운 삼각형이 보여야 한다.");

            // 다음 Frame에서 Depth가 다시 Clear되지 않으면 이전 Frame의 가까운 깊이가 먼 삼각형을 가린다.
            Test.Expect(Renderer.BeginFrame(), "Depth Clear 검증 Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(FarOnlyScene, NearFirstTarget, Size, Size));
            Test.Expect(Renderer.EndFrame(), "Depth Clear 검증 Frame을 제출해야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(NearFirstTarget), Size / 2, Size / 2, Pixel) &&
                    IsColor(Pixel, false),
                "Target의 Depth는 Frame마다 처음 사용할 때 Clear되어야 한다.");

            Test.Expect(Renderer.WaitForGpu(), "Target 해제 전 GPU 작업을 완료해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(NearFirstTarget), "첫 Texture Target을 해제해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(FarFirstTarget), "두 번째 Texture Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });

    Runner.Add(
        "Renderer.OpaquePassCullsBackFaces",
        [](FTestContext& Test)
        {
            constexpr std::uint32_t Size = 64;
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), Size, Size))
            {
                Test.Expect(false, "Cull Mode 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }

            const FLinearColor Red{1.0f, 0.0f, 0.0f, 1.0f};
            FScene FrontScene;
            (void)FrontScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, Red, false));
            FScene BackScene;
            (void)BackScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, Red, true));

            const FRenderTargetHandle FrontTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            const FRenderTargetHandle BackTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            if (!FrontTarget.IsSet() || !BackTarget.IsSet())
            {
                Test.Expect(false, "Cull Mode를 읽어 올 Texture Target을 생성해야 한다.");
                return;
            }

            Test.Expect(Renderer.BeginFrame(), "Cull Mode Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(FrontScene, FrontTarget, Size, Size));
            Renderer.RenderViewFamily(MakeIdentityViewFamily(BackScene, BackTarget, Size, Size));
            Renderer.RenderViewFamily(MakeIdentityViewFamily(BackScene, Renderer.GetMainRenderTargetHandle(), Size, Size));
            Test.Expect(Renderer.EndFrame(), "Cull Mode Frame을 제출해야 한다.");

            FPixelRgba8 Pixel;
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(FrontTarget), Size / 2, Size / 2, Pixel) &&
                    Pixel.R > 200 && Pixel.G < 50,
                "화면에서 시계 방향인 앞면 삼각형은 그려져야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(BackTarget), Size / 2, Size / 2, Pixel) &&
                    Pixel.R < 50,
                "화면에서 반시계 방향인 뒷면 삼각형은 Back Cull로 그려지지 않아야 한다.");

            Test.Expect(Renderer.WaitForGpu(), "Target 해제 전 GPU 작업을 완료해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(FrontTarget), "앞면 Target을 해제해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(BackTarget), "뒷면 Target을 해제해야 한다.");
        });

    Runner.Add(
        "Renderer.DynamicUploadSpansPagesAndDedicatedPage",
        [](FTestContext& Test)
        {
            constexpr std::uint32_t Size = 64;
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), Size, Size))
            {
                Test.Expect(false, "Upload page 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            const FLinearColor NearColor{1.0f, 0.0f, 0.0f, 1.0f};
            const FLinearColor FarColor{0.0f, 1.0f, 0.0f, 1.0f};

            // 먼 삼각형들이 기본 page 하나를 넘기고, 마지막에 등록한 가까운 삼각형은 같은 크기라
            // 첫 page의 남은 공간에 들어가지 못하고 다음 page에 놓인다.
            FScene ManyBatchScene;
            std::size_t FillerDataSize = 0;
            for (int FillerIndex = 0; FillerIndex < 12; ++FillerIndex)
            {
                auto Filler = std::make_unique<FPaddedTriangleTestProxy>(200, 0.75f, FarColor);
                FillerDataSize += Filler->GetVertexDataSize();
                (void)ManyBatchScene.AddPrimitive(std::move(Filler));
            }
            (void)ManyBatchScene.AddPrimitive(std::make_unique<FPaddedTriangleTestProxy>(200, 0.25f, NearColor));
            Test.Expect(FillerDataSize > FFrameResource::DynamicUploadPageSize, "앞선 정점 데이터가 기본 page 크기를 넘어야 한다.");

            // 한 Batch의 정점 데이터가 기본 page보다 커서 전용 page를 받는다.
            FScene LargeBatchScene;
            auto LargeProxy = std::make_unique<FPaddedTriangleTestProxy>(6000, 0.25f, NearColor);
            Test.Expect(LargeProxy->GetVertexDataSize() > FFrameResource::DynamicUploadPageSize, "단일 Batch가 기본 page 크기를 넘어야 한다.");
            (void)LargeBatchScene.AddPrimitive(std::move(LargeProxy));

            const FRenderTargetHandle ManyBatchTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            const FRenderTargetHandle LargeBatchTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            if (!ManyBatchTarget.IsSet() || !LargeBatchTarget.IsSet())
            {
                Test.Expect(false, "Upload page 결과를 읽어 올 Texture Target을 생성해야 한다.");
                return;
            }

            // Frame Slot 수보다 많이 반복해 Fence 완료 뒤 page 재사용 경로도 거친다.
            for (int FrameIndex = 0; FrameIndex < 6; ++FrameIndex)
            {
                Test.Expect(Renderer.BeginFrame(), "Upload page Frame을 시작해야 한다.");
                Renderer.RenderViewFamily(MakeIdentityViewFamily(ManyBatchScene, ManyBatchTarget, Size, Size));
                Renderer.RenderViewFamily(MakeIdentityViewFamily(LargeBatchScene, LargeBatchTarget, Size, Size));
                Test.Expect(Renderer.EndFrame(), "Upload page Frame을 제출해야 한다.");
            }

            FPixelRgba8 Pixel;
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(ManyBatchTarget), Size / 2, Size / 2, Pixel) &&
                    Pixel.R > 200 && Pixel.G < 50,
                "기본 page를 넘긴 뒤 다음 page에 올린 Batch도 그려져야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(LargeBatchTarget), Size / 2, Size / 2, Pixel) &&
                    Pixel.R > 200 && Pixel.G < 50,
                "기본 page보다 큰 Batch는 전용 page로 끝까지 업로드되어 그려져야 한다.");

            Test.Expect(Renderer.ReleaseRenderTarget(ManyBatchTarget), "첫 Texture Target을 해제해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(LargeBatchTarget), "두 번째 Texture Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });

    Runner.Add(
        "Renderer.LinePassIsOccludedByOpaqueDepth",
        [](FTestContext& Test)
        {
            constexpr std::uint32_t Size = 64;
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), Size, Size))
            {
                Test.Expect(false, "Line Pass 가림 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            const FLinearColor TriangleColor{1.0f, 0.0f, 0.0f, 1.0f};
            const FLinearColor BehindLineColor{0.0f, 1.0f, 0.0f, 1.0f};
            const FLinearColor FrontLineColor{0.0f, 0.0f, 1.0f, 1.0f};

            // 뒤쪽 선은 Scene Proxy로, 앞쪽 선은 Family의 DynamicMeshBatches로 제출해 두 경로를 모두 지난다.
            FScene BehindScene;
            (void)BehindScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, TriangleColor));
            (void)BehindScene.AddPrimitive(std::make_unique<FRow32LineTestProxy>(0.75f, BehindLineColor));
            FScene TriangleScene;
            (void)TriangleScene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, TriangleColor));
            const std::array<FMeshVertex, 2> FrontLine = MakeRow32LineVertices(0.25f);

            const FRenderTargetHandle BehindTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            const FRenderTargetHandle FrontTarget = Renderer.CreateTextureRenderTarget(Size, Size);
            if (!BehindTarget.IsSet() || !FrontTarget.IsSet())
            {
                Test.Expect(false, "Line Pass 결과를 읽어 올 Texture Target을 생성해야 한다.");
                return;
            }

            FSceneViewFamily FrontFamily = MakeIdentityViewFamily(TriangleScene, FrontTarget, Size, Size);
            FrontFamily.DynamicMeshBatches.push_back(MakeLineBatch(FrontLine, FrontLineColor));

            Test.Expect(Renderer.BeginFrame(), "Line Pass Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(MakeIdentityViewFamily(BehindScene, BehindTarget, Size, Size));
            Renderer.RenderViewFamily(FrontFamily);
            Test.Expect(Renderer.EndFrame(), "Line Pass Frame을 제출해야 한다.");

            // (32, 32)는 삼각형 안, (4, 32)는 같은 행이지만 삼각형 밖, (4, 20)은 선 밖이다.
            FPixelRgba8 Pixel;
            ID3D12Resource* BehindColor = Renderer.GetRenderTargetColorResource(BehindTarget);
            ID3D12Resource* FrontColor = Renderer.GetRenderTargetColorResource(FrontTarget);
            Test.Expect(
                ReadTexturePixel(Renderer, BehindColor, Size / 2, 32, Pixel) && Pixel.R > 200 && Pixel.G < 50,
                "삼각형보다 먼 선은 Opaque Depth에 가려져야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, BehindColor, 4, 32, Pixel) && Pixel.G > 200 && Pixel.R < 50,
                "가리는 물체가 없는 곳에서는 Scene Proxy가 제출한 선이 그려져야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, BehindColor, 4, 20, Pixel) && Pixel.G < 50,
                "선이 지나지 않는 pixel은 칠하지 않아야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, FrontColor, Size / 2, 32, Pixel) && Pixel.B > 200 && Pixel.R < 50,
                "삼각형보다 가까운 Family 선은 삼각형 위에 그려져야 한다.");
            Test.Expect(
                ReadTexturePixel(Renderer, FrontColor, 4, 32, Pixel) && Pixel.B > 200,
                "Family 선은 삼각형 밖에서도 그려져야 한다.");

            Test.Expect(Renderer.ReleaseRenderTarget(BehindTarget), "첫 Texture Target을 해제해야 한다.");
            Test.Expect(Renderer.ReleaseRenderTarget(FrontTarget), "두 번째 Texture Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });

    Runner.Add(
        "Renderer.LinePassDoesNotWriteDepth",
        [](FTestContext& Test)
        {
            constexpr std::uint32_t Size = 64;
            FHiddenTestWindow Window;
            FRenderer Renderer;
            if (Window.GetHandle() == nullptr || !Renderer.Initialize(Window.GetHandle(), Size, Size))
            {
                Test.Expect(false, "Line Pass Depth 검증을 위해 Renderer를 초기화해야 한다.");
                return;
            }
            const ComPtr<ID3D12InfoQueue> InfoQueue = GetDebugInfoQueue(Renderer.GetD3D12Device());
            if (InfoQueue != nullptr)
            {
                InfoQueue->ClearStoredMessages();
            }

            FScene Scene;
            (void)Scene.AddPrimitive(std::make_unique<FSolidTriangleTestProxy>(0.5f, FLinearColor{1.0f, 0.0f, 0.0f, 1.0f}));
            const std::array<FMeshVertex, 2> FrontLine = MakeRow32LineVertices(0.25f);

            const FRenderTargetHandle Target = Renderer.CreateTextureRenderTarget(Size, Size);
            if (!Target.IsSet())
            {
                Test.Expect(false, "Depth를 읽어 올 Texture Target을 생성해야 한다.");
                return;
            }

            FSceneViewFamily Family = MakeIdentityViewFamily(Scene, Target, Size, Size);
            Family.DynamicMeshBatches.push_back(MakeLineBatch(FrontLine, FLinearColor{0.0f, 0.0f, 1.0f, 1.0f}));
            Test.Expect(Renderer.BeginFrame(), "Line Depth Frame을 시작해야 한다.");
            Renderer.RenderViewFamily(Family);
            Test.Expect(Renderer.EndFrame(), "Line Depth Frame을 제출해야 한다.");

            ID3D12Resource* Depth = Renderer.GetRenderTargetDepthResource(Target);
            FPixelRgba8 Pixel;
            float DepthValue = 0.0f;
            Test.Expect(
                ReadTexturePixel(Renderer, Renderer.GetRenderTargetColorResource(Target), Size / 2, 32, Pixel) && Pixel.B > 200,
                "Depth 검사 전에 선이 실제로 그려졌어야 한다.");
            Test.Expect(
                ReadDepthTexel(Renderer, Depth, Size / 2, 32, DepthValue) && std::abs(DepthValue - 0.5f) < 0.001f,
                "선이 지나간 삼각형 pixel의 Depth는 선(0.25)이 아니라 삼각형(0.5) 값이어야 한다.");
            Test.Expect(
                ReadDepthTexel(Renderer, Depth, 4, 32, DepthValue) && DepthValue == 1.0f,
                "선만 지나간 pixel의 Depth는 Clear 값 1.0으로 남아야 한다.");

            Test.Expect(Renderer.ReleaseRenderTarget(Target), "Texture Target을 해제해야 한다.");
            ExpectNoDebugLayerWarnings(Test, InfoQueue.Get());
        });
}
