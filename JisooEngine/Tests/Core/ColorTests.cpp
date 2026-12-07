#include "Framework/TestRunner.h"

#include "Runtime/Core/Math/MathTypes.h"

#include <cmath>

namespace
{
bool IsNear(float Actual, float Expected, float Tolerance = 1.0e-4f)
{
    return std::fabs(Actual - Expected) <= Tolerance;
}
}

void RegisterColorTests(FTestRunner& Runner)
{
    Runner.Add(
        "Color.SRGBToLinearMatchesKnownValues",
        [](FTestContext& Test)
        {
            Test.Expect(IsNear(SRGBToLinear(0.0f), 0.0f), "sRGB 0은 Linear 0이어야 한다.");
            Test.Expect(IsNear(SRGBToLinear(1.0f), 1.0f), "sRGB 1은 Linear 1이어야 한다.");
            // 선형 구간(0.04045 이하)과 거듭제곱 구간의 알려진 값이다.
            Test.Expect(IsNear(SRGBToLinear(0.04045f), 0.04045f / 12.92f), "선형 구간 경계 값이 맞아야 한다.");
            Test.Expect(IsNear(SRGBToLinear(0.5f), 0.214041f), "sRGB 회색 0.5는 Linear 약 0.2140이어야 한다.");
            Test.Expect(IsNear(LinearToSRGB(0.5f), 0.735357f), "Linear 0.5는 sRGB 약 0.7354이어야 한다.");
        });

    Runner.Add(
        "Color.SRGBLinearRoundTripPreservesValue",
        [](FTestContext& Test)
        {
            for (float Value = 0.0f; Value <= 1.0f; Value += 0.05f)
            {
                Test.Expect(
                    IsNear(LinearToSRGB(SRGBToLinear(Value)), Value),
                    "sRGB -> Linear -> sRGB 왕복 결과가 원래 값과 같아야 한다.");
            }
        });

    Runner.Add(
        "Color.FromSRGBConvertsRGBButNotAlpha",
        [](FTestContext& Test)
        {
            const FLinearColor Color = FLinearColor::FromSRGB(0.5f, 0.5f, 0.5f, 0.5f);
            Test.Expect(IsNear(Color.R, 0.214041f) && IsNear(Color.G, 0.214041f) && IsNear(Color.B, 0.214041f), "FromSRGB는 RGB를 Linear로 변환해야 한다.");
            Test.Expect(Color.A == 0.5f, "FromSRGB는 Alpha를 변환하지 않아야 한다.");

            const FLinearColor Direct(0.5f, 0.5f, 0.5f);
            Test.Expect(Direct.R == 0.5f, "생성자는 값을 Linear로 간주해 변환하지 않아야 한다.");
        });
}
