#pragma once

#include <algorithm>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>

/** 한 통계 구간의 결과다. 시간 단위는 ms다. */
struct FFrameStatsSnapshot
{
    double FramesPerSecond = 0.0;
    double AverageFrameMilliseconds = 0.0;
    double MaxFrameMilliseconds = 0.0;
};

/**
 * 외부에서 주입한 시각(초)으로 약 0.25초 구간의 FPS와 평균·최대 프레임 시간을 산출한다.
 *
 * Gameplay용 FFrameTimer의 상한을 거치지 않으므로 긴 hitch가 실제 길이로 집계된다.
 * 호출자는 단조 증가하는 같은 시계의 값을 프레임마다 한 번 넘긴다.
 */
class FFrameStats
{
public:
    static constexpr double WindowSeconds = 0.25;

    /**
     * 직전 호출부터의 간격을 현재 구간에 더한다. 기준 시각이 없으면 기준만 잡고,
     * 0 이하의 간격은 프레임으로 세지 않는다.
     *
     * @return 구간 길이가 WindowSeconds 이상이 되어 GetSnapshot 값이 갱신되면 true
     */
    bool Advance(double NowSeconds) noexcept
    {
        const bool bHadPreviousTime = bHasPreviousTime;
        const double IntervalSeconds = NowSeconds - PreviousSeconds;
        PreviousSeconds = NowSeconds;
        bHasPreviousTime = true;
        if (!bHadPreviousTime || IntervalSeconds <= 0.0)
        {
            return false;
        }

        AccumulatedSeconds += IntervalSeconds;
        MaxIntervalSeconds = std::max(MaxIntervalSeconds, IntervalSeconds);
        ++FrameCount;
        if (AccumulatedSeconds < WindowSeconds)
        {
            return false;
        }

        Snapshot.FramesPerSecond = FrameCount / AccumulatedSeconds;
        Snapshot.AverageFrameMilliseconds = AccumulatedSeconds * 1000.0 / FrameCount;
        Snapshot.MaxFrameMilliseconds = MaxIntervalSeconds * 1000.0;
        ClearWindow();
        return true;
    }

    /**
     * 기준 시각과 진행 중인 구간을 버린다. Resize·최소화처럼 프레임 진행과 무관한 정지를
     * 집계에서 제외할 때 호출한다. 마지막으로 산출한 Snapshot은 유지한다.
     */
    void Reset() noexcept
    {
        bHasPreviousTime = false;
        ClearWindow();
    }

    /** 첫 구간이 끝나기 전에는 모든 값이 0이다. */
    [[nodiscard]] const FFrameStatsSnapshot& GetSnapshot() const noexcept
    {
        return Snapshot;
    }

private:
    void ClearWindow() noexcept
    {
        AccumulatedSeconds = 0.0;
        MaxIntervalSeconds = 0.0;
        FrameCount = 0;
    }

    FFrameStatsSnapshot Snapshot;
    double PreviousSeconds = 0.0;
    double AccumulatedSeconds = 0.0;
    double MaxIntervalSeconds = 0.0;
    std::uint32_t FrameCount = 0;
    bool bHasPreviousTime = false;
};

/** `<BaseTitle> - <정수로 반올림한 FPS> FPS` 형식의 Window 제목을 만든다. */
[[nodiscard]] inline std::wstring FormatFrameStatsWindowTitle(
    std::wstring_view BaseTitle,
    const FFrameStatsSnapshot& Stats)
{
    return std::format(L"{} - {:.0f} FPS", BaseTitle, Stats.FramesPerSecond);
}
