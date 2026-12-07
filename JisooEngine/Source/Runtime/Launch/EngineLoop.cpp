#include "Runtime/Launch/EngineLoop.h"

#include "Runtime/Core/Time/FrameStats.h"
#include "Runtime/Core/Time/FrameTimer.h"
#include "Runtime/Engine/Engine.h"
#include "Runtime/Platform/Windows/WindowsWindow.h"

#include <chrono>
#include <thread>

namespace
{
    constexpr wchar_t WindowTitle[] = L"JisooEngine";

    // 정상 상태에서는 Present(VSync)가 프레임 속도를 정하므로 이 값은 VSync가 막지 못할 때의 상한이다.
    constexpr double ForegroundTargetFrameSeconds = 1.0 / 240.0;
    // 최소화 중에는 Present가 대기하지 않으므로 낮은 속도로 CPU 점유를 줄인다.
    constexpr double MinimizedTargetFrameSeconds = 1.0 / 30.0;

    double GetNowSeconds()
    {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    /** 고해상도 Waitable Timer로 지정 시간만큼 대기한다. 만들 수 없으면 sleep_for로 대체한다. */
    class FFrameWaiter
    {
    public:
        FFrameWaiter()
        {
            TimerHandle = CreateWaitableTimerExW(
                nullptr,
                nullptr,
                CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                TIMER_ALL_ACCESS);
        }

        ~FFrameWaiter()
        {
            if (TimerHandle != nullptr)
            {
                CloseHandle(TimerHandle);
            }
        }

        FFrameWaiter(const FFrameWaiter&) = delete;
        FFrameWaiter& operator=(const FFrameWaiter&) = delete;

        void Wait(double Seconds) const
        {
            if (Seconds <= 0.0)
            {
                return;
            }

            if (TimerHandle != nullptr)
            {
                // 음수는 상대 시간이며 단위는 100ns이다.
                LARGE_INTEGER DueTime;
                DueTime.QuadPart = -static_cast<LONGLONG>(Seconds * 10000000.0);
                if (SetWaitableTimer(TimerHandle, &DueTime, 0, nullptr, nullptr, FALSE))
                {
                    WaitForSingleObject(TimerHandle, INFINITE);
                    return;
                }
            }

            std::this_thread::sleep_for(std::chrono::duration<double>(Seconds));
        }

    private:
        HANDLE TimerHandle = nullptr;
    };
}

int FEngineLoop::Run(FEngine& Engine)
{
    constexpr std::uint32_t ClientWidth = 1280;
    constexpr std::uint32_t ClientHeight = 720;

    FWindowsWindow Window;
    Window.SetInputEventSink(&Engine.GetInputEventSink());
    if (!Window.Initialize(WindowTitle, ClientWidth, ClientHeight))
    {
        Window.SetInputEventSink(nullptr);
        return -1;
    }

    FEngineInitParams InitParams{};
    InitParams.NativeWindowHandle = Window.GetNativeHandle();
    InitParams.ClientWidth = ClientWidth;
    InitParams.ClientHeight = ClientHeight;

    if (!Engine.Initialize(InitParams))
    {
        Window.SetInputEventSink(nullptr);
        Engine.Shutdown();
        return -1;
    }

    FFrameTimer FrameTimer;
    FFrameStats FrameStats;
    FFrameWaiter FrameWaiter;
    bool bMinimized = false;
    while (Window.ProcessMessages())
    {
        FWindowResizeEvent ResizeEvent;
        if (Window.ConsumeResizeEvent(ResizeEvent))
        {
            if (!Engine.HandleWindowResize(ResizeEvent))
            {
                Window.SetInputEventSink(nullptr);
                Engine.Shutdown();
                return -1;
            }

            bMinimized = ResizeEvent.bMinimized;

            // GPU 대기가 포함될 수 있는 Resize와 최소화 복귀 시간을 다음 Simulation Delta에 누적하지 않는다.
            FrameTimer.Reset();
            FrameStats.Reset();
        }

        const double FrameStartSeconds = GetNowSeconds();
        const float DeltaSeconds = FrameTimer.Advance(FrameStartSeconds);

        // 최소화 중에는 렌더하지 않으므로 대기 간격을 프레임 통계로 세지 않는다.
        if (!bMinimized && FrameStats.Advance(FrameStartSeconds) &&
            !Engine.DisplayFrameStats(FrameStats.GetSnapshot()))
        {
            Window.SetTitle(
                FormatFrameStatsWindowTitle(WindowTitle, FrameStats.GetSnapshot()).c_str());
        }

        Engine.Tick(DeltaSeconds);

        // Tick 시작 시각 기준 deadline까지만 대기해 Tick 비용이 프레임 간격에 포함되게 한다.
        FrameWaiter.Wait(FrameTimer.GetSecondsUntilNextFrame(
            GetNowSeconds(),
            bMinimized ? MinimizedTargetFrameSeconds : ForegroundTargetFrameSeconds));
    }

    Window.SetInputEventSink(nullptr);
    Engine.Shutdown();
    return 0;
}
