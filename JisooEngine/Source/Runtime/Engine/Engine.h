#pragma once

#include "Runtime/CoreUObject/WeakObjectPtr.h"
#include "Runtime/Input/InputRouter.h"
#include "Runtime/Input/InputSystem.h"
#include "Runtime/Platform/WindowEvent.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class FRenderer;
class UWorld;
struct FFrameStatsSnapshot;

/**
 * 엔진 초기화에 필요한 플랫폼 창 정보를 전달한다.
 * ClientWidth와 ClientHeight는 Window Client Area의 pixel 크기다.
 */
struct FEngineInitParams
{
    void* NativeWindowHandle = nullptr;
    std::uint32_t ClientWidth = 0;
    std::uint32_t ClientHeight = 0;
};

/**
 * 런타임 엔진의 생애주기를 제공하고 World 컨테이너와 Renderer를 소유한다.
 * 파생 엔진은 Initialize, Tick, Shutdown 순서를 유지하면서 기능을 확장한다.
 */
class FEngine
{
public:
    FEngine();
    virtual ~FEngine();

    /**
     * 플랫폼 창에 연결된 Renderer를 생성한다.
     * 초기화가 완료된 뒤 다시 호출하면 현재 상태를 유지하고 성공을 반환한다.
     */
    virtual bool Initialize(const FEngineInitParams& InitParams);

    /** 모든 World와 Renderer를 갱신한 뒤 파괴 대기 UObject를 처리한다. */
    virtual void Tick(float DeltaSeconds);

    /** 소유한 런타임 시스템을 해제하며, 반복 호출해도 안전하다. */
    virtual void Shutdown();

    /** Engine이 관리하고 Tick할 World를 생성한다. 초기화 이후 생성하면 즉시 BeginPlay한다. */
    [[nodiscard]] UWorld* CreateWorld(std::string Name = {});

    /** World를 Tick 컨테이너에서 제외하고 파괴를 예약한다. */
    bool DestroyWorld(UWorld* World);

    [[nodiscard]] std::vector<UWorld*> GetWorlds() const;

    /** Window가 입력 이벤트를 전달할 비소유 연결 지점을 반환한다. */
    [[nodiscard]] IInputEventSink& GetInputEventSink() noexcept;

    /**
     * Window Client Area 변경을 프레임 시작 전에 Renderer와 구체 Engine에 적용한다.
     * 최소화 이벤트는 GPU 자원을 재생성하지 않고 복원될 때까지 렌더링을 중단한다.
     */
    bool HandleWindowResize(const FWindowResizeEvent& Event);

    /**
     * 새로 산출된 프레임 통계를 전달한다. 통계 구간이 끝날 때만 Tick 전에 호출된다.
     *
     * @return 구체 Engine이 직접 표시하면 true, false면 호출자가 Window 제목에 표시한다.
     */
    virtual bool DisplayFrameStats(const FFrameStatsSnapshot& Stats);

protected:
    /** 현재 입력 프레임을 바탕으로 실행 모드의 활성·Hover·Capture 정책을 적용한 대상을 반환한다. */
    [[nodiscard]] virtual FInputRouteContext BuildInputRouteContext(
        const FInputFrame& InputFrame,
        float DeltaSeconds);

    /** World Tick 이후 구체 Engine이 Viewport 렌더 요청을 제출하는 프레임 단계다. */
    virtual void RenderFrame();

    /** Renderer의 SwapChain Resize가 성공한 뒤 구체 Engine의 출력 크기를 동기화한다. */
    virtual void OnWindowResized(std::uint32_t Width, std::uint32_t Height);

    [[nodiscard]] FRenderer* GetRenderer() const noexcept;

private:
    void RouteCurrentInput(float DeltaSeconds);

    FInputSystem InputSystem;
    FInputRouter InputRouter;
    std::unique_ptr<FRenderer> Renderer;
    std::vector<TWeakObjectPtr<UWorld>> Worlds;
    bool bWindowMinimized = false;
    bool bInitialized = false;
};
