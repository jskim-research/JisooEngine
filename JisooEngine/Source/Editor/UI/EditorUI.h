#pragma once

#include "Editor/UI/ViewportInputRegion.h"

#include <cstdint>
#include <memory>
#include <span>
#include <vector>

class FEditorViewportClient;
class FInputFrame;
struct FEditorContext;
class FRenderer;
class FScene;
class FViewport;
class FDetailsPanel;
class FViewportPanel;
class FWorldOutlinerPanel;
class UWorld;
struct FFrameStatsSnapshot;
struct ID3D12GraphicsCommandList;

/**
 * Editor 전용 ImGui Context와 DX12 Backend를 소유하고 Panel 구성 결과를 Engine에 제공한다.
 * UI 명령 생성은 입력 라우팅 전에 수행하고 실제 GPU 명령 기록은 Scene 렌더 뒤에 수행한다.
 */
class FEditorUI
{
public:
    /** Context는 Panel에 참조로 전달하므로 이 객체보다 오래 살아야 한다. */
    explicit FEditorUI(FEditorContext& InContext);
    ~FEditorUI();

    FEditorUI(const FEditorUI&) = delete;
    FEditorUI& operator=(const FEditorUI&) = delete;

    bool Initialize(
        FRenderer& Renderer,
        const FScene* Scene,
        UWorld* World,
        std::uint32_t DisplayWidth,
        std::uint32_t DisplayHeight);
    void Shutdown();

    /** 입력을 ImGui에 전달하고 모든 Panel을 구성해 이번 프레임 Region과 DrawData를 확정한다. */
    void BuildFrame(const FInputFrame& InputFrame, float DeltaSeconds);

    /** Window Client Area와 ImGui Main Viewport의 논리 pixel 크기를 동기화한다. */
    void SetDisplaySize(std::uint32_t Width, std::uint32_t Height);

    /** Viewport에 겹쳐 표시할 프레임 통계를 갱신한다. */
    void SetFrameStats(const FFrameStatsSnapshot& Stats) noexcept;

    /** Renderer가 EndFrame의 최종 Overlay 단계에서 동기 호출하는 ImGui DrawData 기록 함수다. */
    static void RecordFinalOverlay(ID3D12GraphicsCommandList* CommandList, void* UserData);

    [[nodiscard]] std::span<const FViewportInputRegion> GetViewportInputRegions() const noexcept;
    [[nodiscard]] std::span<FViewport* const> GetVisibleViewports() const noexcept;
    [[nodiscard]] FViewport* GetActiveViewport() const noexcept;
    bool SetActiveViewport(FViewport* Viewport) noexcept;
    /** Viewport Panel이 닫혔거나 아직 그려지지 않았으면 nullptr이다. */
    [[nodiscard]] FEditorViewportClient* GetActiveViewportClient() const noexcept;
    [[nodiscard]] bool WantsKeyboardCapture() const noexcept;

private:
    void FeedInput(const FInputFrame& InputFrame);
    void BuildMainMenu();
    void BuildDockSpace();
    void RecordFinalOverlay(ID3D12GraphicsCommandList* CommandList);

    FEditorContext& Context;
    FRenderer* Renderer = nullptr;
    UWorld* World = nullptr;
    std::unique_ptr<FViewportPanel> ViewportPanel;
    std::unique_ptr<FWorldOutlinerPanel> WorldOutlinerPanel;
    std::unique_ptr<FDetailsPanel> DetailsPanel;
    std::vector<FViewportInputRegion> ViewportInputRegions;
    bool bWantsKeyboardCapture = false;
    bool bLastWindowFocused = false;
    bool bInitialized = false;
    bool bFrameBuilt = false;
};
