#pragma once

#include "Editor/UI/ViewportInputRegion.h"
#include "Runtime/Core/Time/FrameStats.h"
#include "Runtime/Render/Target/RenderTargetHandle.h"

#include <cstdint>
#include <memory>
#include <vector>

class FEditorViewportClient;
class FEditorViewportLayout;
class FRenderer;
class FScene;
class FViewport;

/**
 * Editor Viewport Window와 그 안의 Layout 수명을 소유한다.
 * 닫히면 Layout과 출력 Target을 해제하며 다시 열 때 기본 상태로 새로 생성한다.
 */
class FViewportPanel
{
public:
    FViewportPanel();
    ~FViewportPanel();

    FViewportPanel(const FViewportPanel&) = delete;
    FViewportPanel& operator=(const FViewportPanel&) = delete;

    bool Initialize(FRenderer& Renderer, const FScene* Scene);
    void Shutdown();

    /** 현재 ImGui 배치 결과를 OutRegions에 추가하고 이번 프레임 표시할 Viewport를 확정한다. */
    void Draw(std::vector<FViewportInputRegion>& OutRegions);

    /** Viewport Image 모서리에 겹쳐 표시할 값이다. FPS가 0이면 표시하지 않는다. */
    void SetFrameStats(const FFrameStatsSnapshot& Stats) noexcept;

    void SetOpen(bool bInOpen);
    [[nodiscard]] bool IsOpen() const noexcept;
    [[nodiscard]] FViewport* GetActiveViewport() const noexcept;
    /** Layout이 없으면(Panel이 닫혔거나 아직 그려지지 않음) nullptr이다. */
    [[nodiscard]] FEditorViewportClient* GetActiveViewportClient() const noexcept;
    bool SetActiveViewport(FViewport* Viewport) noexcept;
    [[nodiscard]] const std::vector<FViewport*>& GetVisibleViewports() const noexcept;

private:
    void DrawToolbar();
    bool EnsureLayout(std::uint32_t Width, std::uint32_t Height);
    void UpdateRenderSize(FViewport& Viewport, std::uint32_t Width, std::uint32_t Height);
    void ReleaseLayout();

    FRenderer* Renderer = nullptr;
    const FScene* Scene = nullptr;
    std::unique_ptr<FEditorViewportLayout> Layout;
    std::vector<FViewport*> VisibleViewports;
    FRenderTargetHandle RenderTarget;
    FFrameStatsSnapshot FrameStats;
    std::uint32_t PendingRenderWidth = 0;
    std::uint32_t PendingRenderHeight = 0;
    double LastRenderSizeChangeTime = 0.0;
    bool bOpen = true;
};
