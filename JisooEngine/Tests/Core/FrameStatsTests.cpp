#include "Framework/TestRunner.h"

#include "Editor/Engine/EditorEngine.h"
#include "Runtime/Core/Time/FrameStats.h"
#include "Runtime/Engine/GameEngine.h"

#include <cmath>

namespace
{
    bool IsNear(double A, double B)
    {
        return std::abs(A - B) < 1.0e-6;
    }
}

void RegisterFrameStatsTests(FTestRunner& Runner)
{
    Runner.Add(
        "FrameStats.ComputesFpsAverageAndMax",
        [](FTestContext& Test)
        {
            FFrameStats Stats;
            Test.Expect(!Stats.Advance(10.0), "기준이 없는 첫 호출은 프레임으로 세면 안 된다.");
            Test.Expect(!Stats.Advance(10.05), "구간이 차기 전에는 갱신하면 안 된다.");
            Test.Expect(!Stats.Advance(10.20), "구간이 차기 전에는 갱신하면 안 된다.");
            Test.Expect(Stats.Advance(10.30), "0.25초를 넘으면 갱신해야 한다.");

            const FFrameStatsSnapshot& Result = Stats.GetSnapshot();
            Test.Expect(IsNear(Result.FramesPerSecond, 10.0), "FPS는 프레임 수 / 구간 시간이어야 한다.");
            Test.Expect(IsNear(Result.AverageFrameMilliseconds, 100.0), "평균은 구간 시간 / 프레임 수여야 한다.");
            Test.Expect(IsNear(Result.MaxFrameMilliseconds, 150.0), "최대는 가장 긴 간격이어야 한다.");
        });

    Runner.Add(
        "FrameStats.WindowBoundaryPublishesAndRestarts",
        [](FTestContext& Test)
        {
            // 부동소수점 오차 없이 경계에 닿도록 2의 거듭제곱 분수를 쓴다.
            FFrameStats Stats;
            static_cast<void>(Stats.Advance(0.0));
            Test.Expect(!Stats.Advance(0.125), "경계 전에는 갱신하면 안 된다.");
            Test.Expect(Stats.GetSnapshot().FramesPerSecond == 0.0, "첫 구간 전의 값은 0이어야 한다.");
            Test.Expect(Stats.Advance(0.25), "정확히 0.25초에서 갱신해야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().FramesPerSecond, 8.0), "경계 프레임까지 포함해야 한다.");

            Test.Expect(!Stats.Advance(0.3125), "다음 구간은 처음부터 다시 쌓아야 한다.");
            Test.Expect(Stats.Advance(0.5), "다음 구간도 0.25초에서 갱신해야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().MaxFrameMilliseconds, 187.5), "이전 구간 값이 섞이면 안 된다.");
        });

    Runner.Add(
        "FrameStats.IgnoresZeroAndNegativeIntervals",
        [](FTestContext& Test)
        {
            FFrameStats Stats;
            static_cast<void>(Stats.Advance(1.0));
            Test.Expect(!Stats.Advance(1.0), "0 간격은 갱신하면 안 된다.");
            Test.Expect(!Stats.Advance(0.5), "음수 간격은 갱신하면 안 된다.");
            Test.Expect(Stats.Advance(0.75), "거꾸로 간 시각을 새 기준으로 삼아야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().FramesPerSecond, 4.0), "무시한 간격은 프레임 수에 들어가면 안 된다.");
        });

    Runner.Add(
        "FrameStats.PreservesIntervalsLongerThanGameplayClamp",
        [](FTestContext& Test)
        {
            FFrameStats Stats;
            static_cast<void>(Stats.Advance(0.0));
            Test.Expect(Stats.Advance(2.0), "긴 프레임 하나로도 갱신해야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().MaxFrameMilliseconds, 2000.0), "0.1초 상한 없이 실제 간격이어야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().FramesPerSecond, 0.5), "FPS도 실제 간격 기준이어야 한다.");
        });

    Runner.Add(
        "FrameStats.ResetExcludesStallAndKeepsSnapshot",
        [](FTestContext& Test)
        {
            FFrameStats Stats;
            static_cast<void>(Stats.Advance(0.0));
            static_cast<void>(Stats.Advance(0.25));
            static_cast<void>(Stats.Advance(0.375));

            Stats.Reset();
            Test.Expect(IsNear(Stats.GetSnapshot().FramesPerSecond, 4.0), "Reset은 표시 중인 값을 지우면 안 된다.");
            Test.Expect(!Stats.Advance(600.0), "Reset 직후에는 정지 시간을 집계하면 안 된다.");
            Test.Expect(!Stats.Advance(600.125), "Reset 전의 부분 구간이 남으면 안 된다.");
            Test.Expect(Stats.Advance(600.25), "복귀 후 새 구간이 갱신되어야 한다.");
            Test.Expect(IsNear(Stats.GetSnapshot().MaxFrameMilliseconds, 125.0), "정지 시간이 최대값에 새면 안 된다.");
        });

    Runner.Add(
        "FrameStats.FormatsWindowTitle",
        [](FTestContext& Test)
        {
            FFrameStatsSnapshot Snapshot;
            Snapshot.FramesPerSecond = 59.94;
            Test.Expect(
                FormatFrameStatsWindowTitle(L"JisooEngine", Snapshot) == L"JisooEngine - 60 FPS",
                "제목은 반올림한 정수 FPS를 붙여야 한다.");
        });

    Runner.Add(
        "FrameStats.OnlyEditorConsumesStats",
        [](FTestContext& Test)
        {
            FGameEngine GameEngine;
            FEditorEngine EditorEngine;
            Test.Expect(!GameEngine.DisplayFrameStats({}), "Game은 Loop가 창 제목에 표시해야 한다.");
            Test.Expect(EditorEngine.DisplayFrameStats({}), "Editor는 창 제목을 바꾸지 않아야 한다.");
        });
}
