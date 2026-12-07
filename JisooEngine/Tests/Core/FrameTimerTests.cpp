#include "Framework/TestRunner.h"

#include "Runtime/Core/Time/FrameTimer.h"

#include <cmath>

namespace
{
    bool IsNear(double A, double B)
    {
        return std::abs(A - B) < 1.0e-6;
    }
}

void RegisterFrameTimerTests(FTestRunner& Runner)
{
    Runner.Add(
        "FrameTimer.FirstAdvanceReturnsZeroThenElapsedTime",
        [](FTestContext& Test)
        {
            FFrameTimer Timer(0.1f);
            Test.Expect(Timer.Advance(100.0) == 0.0f, "기준이 없는 첫 Advance는 0을 반환해야 한다.");
            Test.Expect(IsNear(Timer.Advance(100.016), 0.016), "이후 Advance는 경과 시간을 반환해야 한다.");
        });

    Runner.Add(
        "FrameTimer.LargeHitchIsClampedToMaximum",
        [](FTestContext& Test)
        {
            FFrameTimer Timer(0.1f);
            static_cast<void>(Timer.Advance(0.0));
            Test.Expect(Timer.Advance(5.0) == 0.1f, "큰 hitch는 상한으로 잘려야 한다.");
            Test.Expect(IsNear(Timer.Advance(5.016), 0.016), "hitch 직후 프레임은 잘린 시간을 보상하지 않고 정상 Delta를 가져야 한다.");
        });

    Runner.Add(
        "FrameTimer.ResetAfterMinimizeAvoidsJump",
        [](FTestContext& Test)
        {
            FFrameTimer Timer(0.1f);
            static_cast<void>(Timer.Advance(0.0));
            static_cast<void>(Timer.Advance(0.016));

            Timer.Reset();
            Test.Expect(Timer.Advance(600.0) == 0.0f, "Reset 직후 첫 Advance는 정지 시간을 Delta로 전달하면 안 된다.");
            Test.Expect(IsNear(Timer.Advance(600.016), 0.016), "복귀 후 다음 프레임은 정상 Delta여야 한다.");
        });

    Runner.Add(
        "FrameTimer.NonMonotonicTimeNeverProducesNegativeDelta",
        [](FTestContext& Test)
        {
            FFrameTimer Timer(0.1f);
            static_cast<void>(Timer.Advance(10.0));
            Test.Expect(Timer.Advance(9.0) == 0.0f, "시각이 거꾸로 가도 Delta는 음수가 되면 안 된다.");
        });

    Runner.Add(
        "FrameTimer.RemainingTimeUntilNextFrame",
        [](FTestContext& Test)
        {
            FFrameTimer Timer(0.1f);
            Test.Expect(Timer.GetSecondsUntilNextFrame(1.0, 0.01) == 0.0, "기준이 없으면 기다리지 않아야 한다.");

            static_cast<void>(Timer.Advance(1.0));
            Test.Expect(IsNear(Timer.GetSecondsUntilNextFrame(1.004, 0.01), 0.006), "목표 간격까지 남은 시간만 대기해야 한다.");
            Test.Expect(Timer.GetSecondsUntilNextFrame(1.02, 0.01) == 0.0, "목표 간격을 넘겼으면 대기하지 않아야 한다.");
            Test.Expect(Timer.GetSecondsUntilNextFrame(1.0, 0.0) == 0.0, "목표 간격이 0이면 제한하지 않아야 한다.");
        });
}
