#include "Editor/UI/ViewportPanel.h"

#include "Editor/Viewport/EditorViewportClient.h"
#include "Editor/Viewport/EditorViewportLayout.h"
#include "Runtime/Engine/Viewport/Viewport.h"
#include "Runtime/Render/Renderer.h"

#include "imgui.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
// Item을 만들지 않고 DrawList에만 그려 Image의 Hover와 입력 영역에 영향을 주지 않는다.
void DrawFrameStatsOverlay(
    const FFrameStatsSnapshot& Stats,
    const ImVec2& ImageMin,
    const ImVec2& ImageMax)
{
    if (Stats.FramesPerSecond <= 0.0)
    {
        return;
    }

    char Text[128];
    std::snprintf(
        Text,
        sizeof(Text),
        "FPS %.0f\nAvg %.2f ms\nMax %.2f ms",
        Stats.FramesPerSecond,
        Stats.AverageFrameMilliseconds,
        Stats.MaxFrameMilliseconds);

    constexpr float Margin = 8.0f;
    constexpr float Padding = 4.0f;
    const ImVec2 TextSize = ImGui::CalcTextSize(Text);
    const ImVec2 TextMin(
        ImageMax.x - Margin - Padding - TextSize.x,
        ImageMin.y + Margin + Padding);

    ImDrawList* DrawList = ImGui::GetWindowDrawList();
    DrawList->PushClipRect(ImageMin, ImageMax, true);
    DrawList->AddRectFilled(
        ImVec2(TextMin.x - Padding, TextMin.y - Padding),
        ImVec2(TextMin.x + TextSize.x + Padding, TextMin.y + TextSize.y + Padding),
        IM_COL32(0, 0, 0, 160));
    DrawList->AddText(TextMin, IM_COL32(255, 255, 255, 255), Text);
    DrawList->PopClipRect();
}
}

FViewportPanel::FViewportPanel() = default;

FViewportPanel::~FViewportPanel()
{
    Shutdown();
}

bool FViewportPanel::Initialize(FRenderer& InRenderer, const FScene* InScene)
{
    if (Renderer != nullptr)
    {
        return true;
    }
    if (InScene == nullptr)
    {
        return false;
    }

    Renderer = &InRenderer;
    Scene = InScene;
    bOpen = true;
    return true;
}

void FViewportPanel::Shutdown()
{
    ReleaseLayout();
    Renderer = nullptr;
    Scene = nullptr;
    bOpen = false;
}

void FViewportPanel::Draw(std::vector<FViewportInputRegion>& OutRegions)
{
    VisibleViewports.clear();
    if (!bOpen)
    {
        ReleaseLayout();
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    // 휠은 카메라 속도에 쓰므로 창이 작아져도 내용이 스크롤되지 않게 한다.
    const bool bDrawContents = ImGui::Begin(
        "Viewport",
        &bOpen,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    if (bDrawContents && bOpen && Renderer != nullptr)
    {
        // Image 크기와 입력 영역이 툴바 아래만 가리키도록 남은 영역을 재기 전에 그린다.
        DrawToolbar();
        const ImVec2 AvailableSize = ImGui::GetContentRegionAvail();
        if (AvailableSize.x >= 1.0f && AvailableSize.y >= 1.0f)
        {
            const auto Width = static_cast<std::uint32_t>(std::floor(AvailableSize.x));
            const auto Height = static_cast<std::uint32_t>(std::floor(AvailableSize.y));
            if (EnsureLayout(Width, Height))
            {
                FViewport* Viewport = Layout->GetVisibleViewports().front();
                UpdateRenderSize(*Viewport, Width, Height);

                const D3D12_GPU_DESCRIPTOR_HANDLE Texture =
                    Renderer->GetRenderTargetShaderResourceView(RenderTarget);
                if (Texture.ptr != 0)
                {
                    ImGui::Image(
                        ImTextureRef(static_cast<ImTextureID>(Texture.ptr)),
                        AvailableSize);

                    const ImVec2 ItemMin = ImGui::GetItemRectMin();
                    const ImVec2 ItemMax = ImGui::GetItemRectMax();
                    const bool bHovered = ImGui::IsItemHovered();
                    OutRegions.push_back({
                        Viewport,
                        ItemMin.x,
                        ItemMin.y,
                        ItemMax.x,
                        ItemMax.y,
                        bHovered
                    });
                    VisibleViewports.push_back(Viewport);
                    DrawFrameStatsOverlay(FrameStats, ItemMin, ItemMax);
                }
            }
        }
    }
    ImGui::End();
    ImGui::PopStyleVar();

    if (!bOpen)
    {
        VisibleViewports.clear();
        ReleaseLayout();
    }
}

void FViewportPanel::SetFrameStats(const FFrameStatsSnapshot& Stats) noexcept
{
    FrameStats = Stats;
}

void FViewportPanel::SetOpen(bool bInOpen)
{
    bOpen = bInOpen;
    if (!bOpen)
    {
        ReleaseLayout();
    }
}

bool FViewportPanel::IsOpen() const noexcept
{
    return bOpen;
}

FViewport* FViewportPanel::GetActiveViewport() const noexcept
{
    return Layout != nullptr ? Layout->GetActiveViewport() : nullptr;
}

FEditorViewportClient* FViewportPanel::GetActiveViewportClient() const noexcept
{
    return Layout != nullptr ? Layout->GetActiveViewportClient() : nullptr;
}

bool FViewportPanel::SetActiveViewport(FViewport* Viewport) noexcept
{
    return Layout != nullptr && Layout->SetActiveViewport(Viewport);
}

const std::vector<FViewport*>& FViewportPanel::GetVisibleViewports() const noexcept
{
    return VisibleViewports;
}

void FViewportPanel::DrawToolbar()
{
    // Layout 생성 전에도 같은 높이를 차지해야 첫 RenderTarget 크기가 어긋나지 않는다.
    FEditorViewportClient* Client =
        Layout != nullptr ? Layout->GetActiveViewportClient() : nullptr;
    float Speed = Client != nullptr
        ? Client->GetMovementSpeed()
        : FEditorViewportClient::DefaultMovementSpeed;

    const ImVec2 Spacing = ImGui::GetStyle().ItemSpacing;
    const ImVec2 Cursor = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(Cursor.x + Spacing.x, Cursor.y + Spacing.y));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Camera Speed");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(160.0f);
    if (ImGui::SliderFloat(
            "##CameraSpeed",
            &Speed,
            FEditorViewportClient::MinMovementSpeed,
            FEditorViewportClient::MaxMovementSpeed,
            "%.0f cm/s",
            ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp) &&
        Client != nullptr)
    {
        Client->SetMovementSpeed(Speed);
    }
}

bool FViewportPanel::EnsureLayout(std::uint32_t Width, std::uint32_t Height)
{
    if (Layout != nullptr)
    {
        return true;
    }
    if (Renderer == nullptr || Scene == nullptr || Width == 0 || Height == 0)
    {
        return false;
    }

    RenderTarget = Renderer->CreateTextureRenderTarget(Width, Height);
    if (!RenderTarget.IsSet())
    {
        return false;
    }

    auto NewLayout = std::make_unique<FEditorViewportLayout>();
    if (!NewLayout->Initialize(Scene, RenderTarget, Width, Height))
    {
        Renderer->ReleaseRenderTarget(RenderTarget);
        RenderTarget = {};
        return false;
    }

    Layout = std::move(NewLayout);
    return true;
}

void FViewportPanel::UpdateRenderSize(
    FViewport& Viewport,
    std::uint32_t Width,
    std::uint32_t Height)
{
    const FViewportOutput& Output = Viewport.GetOutput();
    if (Output.Width == Width && Output.Height == Height)
    {
        PendingRenderWidth = 0;
        PendingRenderHeight = 0;
        return;
    }

    const double CurrentTime = ImGui::GetTime();
    if (PendingRenderWidth != Width || PendingRenderHeight != Height)
    {
        PendingRenderWidth = Width;
        PendingRenderHeight = Height;
        LastRenderSizeChangeTime = CurrentTime;
    }

    constexpr double ResizeSettleSeconds = 0.1;
    if (ImGui::IsMouseDown(ImGuiMouseButton_Left) ||
        CurrentTime - LastRenderSizeChangeTime < ResizeSettleSeconds)
    {
        return;
    }

    if (Renderer->ResizeRenderTarget(RenderTarget, PendingRenderWidth, PendingRenderHeight))
    {
        Viewport.Resize(PendingRenderWidth, PendingRenderHeight);
        PendingRenderWidth = 0;
        PendingRenderHeight = 0;
        return;
    }

    LastRenderSizeChangeTime = CurrentTime;
}

void FViewportPanel::ReleaseLayout()
{
    VisibleViewports.clear();
    Layout.reset();
    if (Renderer != nullptr && RenderTarget.IsSet())
    {
        Renderer->ReleaseRenderTarget(RenderTarget);
    }
    RenderTarget = {};
    PendingRenderWidth = 0;
    PendingRenderHeight = 0;
    LastRenderSizeChangeTime = 0.0;
}
