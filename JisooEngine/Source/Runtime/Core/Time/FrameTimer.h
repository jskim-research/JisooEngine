#pragma once

#include <algorithm>

/**
 * 외부에서 주입한 시각(초)으로 프레임 Delta를 산출하고 상한으로 자르는 순수 로직이다.
 *
 * 시계를 직접 읽지 않으므로 단위 테스트에서 임의의 시각을 넣을 수 있다.
 * 호출자는 단조 증가하는 같은 시계(예: steady_clock)의 값만 넘겨야 한다.
 */
class FFrameTimer
{
public:
    /** 기본 상한은 10 FPS 상당이다. 이보다 긴 hitch는 Gameplay에 그대로 전달하지 않는다. */
    static constexpr float DefaultMaxDeltaSeconds = 0.1f;

    explicit constexpr FFrameTimer(float InMaxDeltaSeconds = DefaultMaxDeltaSeconds) noexcept
        : MaxDeltaSeconds(InMaxDeltaSeconds)
    {
    }

    /**
     * 이전 프레임 이후 경과 시간을 [0, MaxDeltaSeconds]로 잘라 반환하고 기준 시각을 갱신한다.
     * 기준 시각이 없으면(최초 호출 또는 Reset 직후) 0을 반환하고 기준만 잡는다.
     * 잘려 나간 시간은 되돌려 주지 않는다. 시뮬레이션 시간이 실시간보다 느려지는 쪽을 택한다.
     */
    [[nodiscard]] constexpr float Advance(double NowSeconds) noexcept
    {
        float DeltaSeconds = 0.0f;
        if (bHasPreviousTime)
        {
            const double RawDelta = NowSeconds - PreviousSeconds;
            DeltaSeconds = static_cast<float>(
                std::clamp(RawDelta, 0.0, static_cast<double>(MaxDeltaSeconds)));
        }
        PreviousSeconds = NowSeconds;
        bHasPreviousTime = true;
        return DeltaSeconds;
    }

    /**
     * 기준 시각을 버린다. Resize·최소화 복귀처럼 프레임 진행과 무관한 긴 정지 뒤에 호출하면
     * 다음 Advance가 0을 반환해 정지 시간이 Delta로 새지 않는다.
     */
    constexpr void Reset() noexcept
    {
        bHasPreviousTime = false;
    }

    /**
     * 마지막 Advance 시각부터 TargetFrameSeconds가 지나기까지 남은 시간(초)을 반환한다.
     * 이미 지났거나 기준이 없거나 TargetFrameSeconds가 0 이하이면 0이다.
     */
    [[nodiscard]] constexpr double GetSecondsUntilNextFrame(
        double NowSeconds,
        double TargetFrameSeconds) const noexcept
    {
        if (!bHasPreviousTime || TargetFrameSeconds <= 0.0)
        {
            return 0.0;
        }
        return std::max(0.0, PreviousSeconds + TargetFrameSeconds - NowSeconds);
    }

    [[nodiscard]] constexpr float GetMaxDeltaSeconds() const noexcept
    {
        return MaxDeltaSeconds;
    }

private:
    float MaxDeltaSeconds;
    double PreviousSeconds = 0.0;
    bool bHasPreviousTime = false;
};
