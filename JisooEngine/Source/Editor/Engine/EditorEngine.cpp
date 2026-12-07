#include "Editor/Engine/EditorEngine.h"

#include "Editor/UI/EditorUI.h"
#include "Editor/UI/ViewportInputRegion.h"
#include "Editor/Viewport/EditorViewportClient.h"
#include "Runtime/Engine/Viewport/Viewport.h"
#include "Runtime/Engine/Viewport/ViewportClient.h"
#include "Runtime/Engine/World.h"
#include "Runtime/Input/InputTypes.h"
#include "Runtime/Render/Renderer.h"

FEditorEngine::FEditorEngine() = default;

FEditorEngine::~FEditorEngine()
{
    Shutdown();
}

bool FEditorEngine::Initialize(const FEngineInitParams& InitParams)
{
    if (EditorUI != nullptr)
    {
        return true;
    }

    if (!FEngine::Initialize(InitParams))
    {
        return false;
    }

    const std::vector<UWorld*> ActiveWorlds = GetWorlds();
    FRenderer* FrameRenderer = GetRenderer();
    auto NewEditorUI = std::make_unique<FEditorUI>(EditorContext);
    if (ActiveWorlds.empty() || FrameRenderer == nullptr || !NewEditorUI->Initialize(
            *FrameRenderer,
            ActiveWorlds.front()->GetScene(),
            ActiveWorlds.front(),
            InitParams.ClientWidth,
            InitParams.ClientHeight))
    {
        FEngine::Shutdown();
        return false;
    }

    EditorUI = std::move(NewEditorUI);
    return true;
}

void FEditorEngine::Shutdown()
{
    ViewportInputRouting.Reset();
    EditorUI.reset();
    FEngine::Shutdown();
}

bool FEditorEngine::DisplayFrameStats(const FFrameStatsSnapshot& Stats)
{
    if (EditorUI != nullptr)
    {
        EditorUI->SetFrameStats(Stats);
    }
    return true;
}

FInputRouteContext FEditorEngine::BuildInputRouteContext(
    const FInputFrame& InputFrame,
    float DeltaSeconds)
{
    FInputRouteContext RouteContext;
    if (EditorUI == nullptr)
    {
        ViewportInputRouting.Reset();
        return RouteContext;
    }

    EditorUI->BuildFrame(InputFrame, DeltaSeconds);

    // Panel 구성 뒤에 처리해 이번 프레임에 바뀐 선택과 키보드 캡처 상태를 반영한다.
    // 우클릭 비행 중에는 카메라를 사용자가 조작하고 있으므로 포커스하지 않는다.
    if (InputFrame.WasPressed(EInputKey::F) && !InputFrame.IsDown(EInputKey::MouseRight) &&
        !EditorUI->WantsKeyboardCapture())
    {
        const AActor* SelectedActor = EditorContext.Selection.GetSelectedActor();
        FEditorViewportClient* ActiveClient = EditorUI->GetActiveViewportClient();
        if (SelectedActor != nullptr && ActiveClient != nullptr)
        {
            ActiveClient->FocusOnActor(*SelectedActor);
        }
    }

    const std::span<const FViewportInputRegion> Regions =
        EditorUI->GetViewportInputRegions();

    FEditorViewportInputRoutingResult Result = ViewportInputRouting.Route(
        InputFrame,
        Regions,
        EditorUI->GetActiveViewport(),
        EditorUI->WantsKeyboardCapture());
    if (Result.ActivatedViewport != nullptr)
    {
        EditorUI->SetActiveViewport(Result.ActivatedViewport);
    }
    return Result.Context;
}

void FEditorEngine::RenderFrame()
{
    FRenderer* FrameRenderer = GetRenderer();
    if (FrameRenderer == nullptr || EditorUI == nullptr || !FrameRenderer->BeginFrame())
    {
        return;
    }

    for (FViewport* Viewport : EditorUI->GetVisibleViewports())
    {
        Viewport->Draw(*FrameRenderer);
    }
    FrameRenderer->EndFrame(&FEditorUI::RecordFinalOverlay, EditorUI.get());
}

void FEditorEngine::OnWindowResized(std::uint32_t Width, std::uint32_t Height)
{
    if (EditorUI != nullptr)
    {
        EditorUI->SetDisplaySize(Width, Height);
    }
}
