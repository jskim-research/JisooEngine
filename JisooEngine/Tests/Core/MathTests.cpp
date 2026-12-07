#include "Framework/TestRunner.h"

#include "Runtime/Core/Math/MathTypes.h"

#include <cmath>

namespace
{
    bool Near(float Left, float Right, float Tolerance = 0.0001f)
    {
        return std::abs(Left - Right) < Tolerance;
    }

    bool NearVector(const FVector& Left, const FVector& Right, float Tolerance = 0.0001f)
    {
        return Near(Left.X, Right.X, Tolerance)
            && Near(Left.Y, Right.Y, Tolerance)
            && Near(Left.Z, Right.Z, Tolerance);
    }

    bool NearMatrix(const FMatrix& Left, const FMatrix& Right, float Tolerance = 0.0001f)
    {
        for (int Row = 0; Row < 4; ++Row)
        {
            for (int Column = 0; Column < 4; ++Column)
            {
                if (!Near(Left.M[Row][Column], Right.M[Row][Column], Tolerance))
                {
                    return false;
                }
            }
        }
        return true;
    }

    // 회전 동등 비교. q와 -q는 같은 회전이다.
    bool SameRotation(const FQuat& Left, const FQuat& Right, float Tolerance = 0.0001f)
    {
        const float Dot = Left.X * Right.X + Left.Y * Right.Y + Left.Z * Right.Z + Left.W * Right.W;
        return std::abs(std::abs(Dot) - 1.0f) < Tolerance;
    }

    FMatrix MakeSampleTransform()
    {
        FTransform Transform;
        Transform.Translation = {10.0f, -20.0f, 30.0f};
        Transform.Rotation = FQuat::FromAxisAngleDegrees({1.0f, 2.0f, 3.0f}, 50.0f);
        Transform.Scale3D = {2.0f, 3.0f, 0.5f};
        return Transform.ToMatrixWithScale();
    }
}

void RegisterMathTests(FTestRunner& Runner)
{
    Runner.Add(
        "Math.QuaternionAxisAngleRotates90Degrees",
        [](FTestContext& Test)
        {
            const FQuat Yaw90 = FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 1.0f}, 90.0f);
            Test.Expect(NearVector(Yaw90.RotateVector({1.0f, 0.0f, 0.0f}), {0.0f, 1.0f, 0.0f}), "+Z 90도 회전은 +X를 +Y로 보내야 한다(DirectXMath 부호).");

            const FQuat Roll90 = FQuat::FromAxisAngleDegrees({1.0f, 0.0f, 0.0f}, 90.0f);
            Test.Expect(NearVector(Roll90.RotateVector({0.0f, 1.0f, 0.0f}), {0.0f, 0.0f, 1.0f}), "+X 90도 회전은 +Y를 +Z로 보내야 한다.");

            const FQuat Pitch90 = FQuat::FromAxisAngleDegrees({0.0f, 1.0f, 0.0f}, 90.0f);
            Test.Expect(NearVector(Pitch90.RotateVector({0.0f, 0.0f, 1.0f}), {1.0f, 0.0f, 0.0f}), "+Y 90도 회전은 +Z를 +X로 보내야 한다.");

            // 행렬 경로(Vector * Matrix)와 같은 결과여야 한다.
            const FVector ByMatrix = Yaw90.ToRotationMatrix().TransformPosition({1.0f, 0.0f, 0.0f});
            Test.Expect(NearVector(ByMatrix, {0.0f, 1.0f, 0.0f}), "회전 행렬의 Vector * Matrix 결과가 Quaternion 회전과 같아야 한다.");

            Test.Expect(NearVector(Yaw90.Inverse().RotateVector({0.0f, 1.0f, 0.0f}), {1.0f, 0.0f, 0.0f}), "역 Quaternion은 회전을 되돌려야 한다.");
        });

    Runner.Add(
        "Math.QuaternionNormalizeAndAxisAngleRoundTrip",
        [](FTestContext& Test)
        {
            const FQuat Normalized = FQuat(2.0f, 0.0f, 0.0f, 2.0f).GetNormalized();
            Test.Expect(Normalized.IsNormalized(), "정규화 결과는 단위 길이여야 한다.");
            Test.Expect(Near(Normalized.X, std::sqrt(0.5f)) && Near(Normalized.W, std::sqrt(0.5f)), "(2,0,0,2)는 (√½,0,0,√½)이 되어야 한다.");
            Test.Expect(FQuat(0.0f, 0.0f, 0.0f, 0.0f).GetNormalized().W == 1.0f, "길이 0 Quaternion은 Identity로 대체되어야 한다.");
            Test.Expect(FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 0.0f}, 45.0f).W == 1.0f, "길이 0 축은 Identity를 만들어야 한다.");

            FVector Axis;
            float Degrees = 0.0f;
            FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 5.0f}, 120.0f).ToAxisAngleDegrees(Axis, Degrees);
            Test.Expect(NearVector(Axis, {0.0f, 0.0f, 1.0f}) && Near(Degrees, 120.0f, 0.001f), "축각 변환 왕복이 축과 각도를 보존해야 한다.");

            // 최단 회전으로 보고한다. 270도는 반대 축의 90도와 같다.
            FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 1.0f}, 270.0f).ToAxisAngleDegrees(Axis, Degrees);
            Test.Expect(NearVector(Axis, {0.0f, 0.0f, -1.0f}) && Near(Degrees, 90.0f, 0.001f), "각도는 [0, 180] 최단 회전으로 보고되어야 한다.");

            FQuat::Identity().ToAxisAngleDegrees(Axis, Degrees);
            Test.Expect(Near(Degrees, 0.0f), "Identity의 각도는 0이어야 한다.");
        });

    Runner.Add(
        "Math.QuaternionCompositionAppliesLeftFirst",
        [](FTestContext& Test)
        {
            const FQuat Yaw90 = FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 1.0f}, 90.0f);
            const FQuat Roll90 = FQuat::FromAxisAngleDegrees({1.0f, 0.0f, 0.0f}, 90.0f);

            // 왼쪽을 먼저 적용: +X --Yaw--> +Y --Roll--> +Z
            Test.Expect(NearVector((Yaw90 * Roll90).RotateVector({1.0f, 0.0f, 0.0f}), {0.0f, 0.0f, 1.0f}), "A * B는 A를 먼저 적용해야 한다.");
            // 반대 순서: +X --Roll--> +X --Yaw--> +Y
            Test.Expect(NearVector((Roll90 * Yaw90).RotateVector({1.0f, 0.0f, 0.0f}), {0.0f, 1.0f, 0.0f}), "회전 합성은 교환법칙이 성립하지 않아야 한다.");

            const FQuat A = FQuat::FromAxisAngleDegrees({1.0f, 1.0f, 0.0f}, 33.0f);
            const FQuat B = FQuat::FromAxisAngleDegrees({0.0f, 1.0f, 1.0f}, 71.0f);
            Test.Expect(NearMatrix((A * B).ToRotationMatrix(), A.ToRotationMatrix() * B.ToRotationMatrix()), "Quaternion 곱은 행렬 곱 A * B와 같아야 한다.");
            Test.Expect(SameRotation(A * A.Inverse(), FQuat::Identity()), "Q * Q⁻¹는 Identity여야 한다.");
        });

    Runner.Add(
        "Math.MatrixInverseMultipliesToIdentity",
        [](FTestContext& Test)
        {
            const FMatrix A = MakeSampleTransform();
            FMatrix Inverse;
            Test.Expect(A.TryInverse(Inverse), "회전·스케일·이동 행렬은 역행렬이 있어야 한다.");
            Test.Expect(NearMatrix(A * Inverse, FMatrix::Identity(), 0.001f), "A * A⁻¹는 Identity여야 한다.");
            Test.Expect(NearMatrix(Inverse * A, FMatrix::Identity(), 0.001f), "A⁻¹ * A는 Identity여야 한다.");

            const FVector Point{3.0f, 4.0f, 5.0f};
            Test.Expect(NearVector(Inverse.TransformPosition(A.TransformPosition(Point)), Point, 0.001f), "역행렬은 위치 변환을 되돌려야 한다.");

            // 행 교환이 필요한 행렬(주대각 0)도 풀려야 한다.
            FMatrix Permutation{};
            Permutation.M[0][1] = 1.0f;
            Permutation.M[1][0] = 1.0f;
            Permutation.M[2][2] = 1.0f;
            Permutation.M[3][3] = 1.0f;
            Test.Expect(NearMatrix(Permutation.Inverse() * Permutation, FMatrix::Identity()), "피벗 선택이 필요한 행렬의 역행렬도 맞아야 한다.");
        });

    Runner.Add(
        "Math.MatrixInverseRejectsSingular",
        [](FTestContext& Test)
        {
            FMatrix Singular = FMatrix::Identity();
            Singular.M[1][1] = 0.0f;
            FMatrix Out = FMatrix::Identity();
            Out.M[0][0] = 7.0f;
            Test.Expect(!Singular.TryInverse(Out), "특이 행렬은 실패를 보고해야 한다.");
            Test.Expect(Out.M[0][0] == 7.0f, "실패 시 출력 행렬을 바꾸면 안 된다.");
            Test.Expect(NearMatrix(Singular.Inverse(), FMatrix::Identity()), "Inverse()는 특이 행렬에서 Identity를 반환해야 한다.");
        });

    Runner.Add(
        "Math.RotatorQuaternionRoundTripAndKnownValues",
        [](FTestContext& Test)
        {
            // 확정된 Euler 순서(Roll→Pitch→Yaw)에서의 알려진 값. 순서가 바뀌면 이 테스트도 함께 갱신한다.
            Test.Expect(NearVector(FQuat::FromRotator({0.0f, 90.0f, 0.0f}).RotateVector({1.0f, 0.0f, 0.0f}), {0.0f, 1.0f, 0.0f}), "Yaw 90도는 +X를 +Y로 보내야 한다.");
            Test.Expect(NearVector(FQuat::FromRotator({90.0f, 0.0f, 0.0f}).RotateVector({0.0f, 0.0f, 1.0f}), {1.0f, 0.0f, 0.0f}), "Pitch 90도는 +Z를 +X로 보내야 한다.");
            Test.Expect(NearVector(FQuat::FromRotator({0.0f, 0.0f, 90.0f}).RotateVector({0.0f, 1.0f, 0.0f}), {0.0f, 0.0f, 1.0f}), "Roll 90도는 +Y를 +Z로 보내야 한다.");

            // 기존 카메라의 Forward 벡터식(Pitch·Yaw)과 일치해야 한다.
            const float Pitch = 30.0f;
            const float Yaw = 40.0f;
            const float CosPitch = std::cos(Math::DegreesToRadians(Pitch));
            const FVector CameraForward{
                CosPitch * std::cos(Math::DegreesToRadians(Yaw)),
                CosPitch * std::sin(Math::DegreesToRadians(Yaw)),
                -std::sin(Math::DegreesToRadians(Pitch))};
            Test.Expect(NearVector(FQuat::FromRotator({Pitch, Yaw, 0.0f}).RotateVector({1.0f, 0.0f, 0.0f}), CameraForward), "Pitch·Yaw 회전은 뷰포트 카메라 Forward와 같아야 한다.");

            const FRotator Samples[] = {
                {0.0f, 0.0f, 0.0f}, {30.0f, 45.0f, 60.0f}, {-45.0f, 170.0f, -120.0f}, {10.0f, -90.0f, 20.0f}, {-80.0f, 10.0f, 179.0f}};
            for (const FRotator& Sample : Samples)
            {
                const FQuat Quat = FQuat::FromRotator(Sample);
                const FRotator Back = Quat.ToRotator();
                Test.Expect(SameRotation(Quat, FQuat::FromRotator(Back)), "Rotator → Quaternion → Rotator 왕복이 같은 회전을 보존해야 한다.");
                Test.Expect(Near(Back.Pitch, Sample.Pitch, 0.01f) && Near(Back.Yaw, Sample.Yaw, 0.01f) && Near(Back.Roll, Sample.Roll, 0.01f), "짐벌락이 아닌 값은 각도도 그대로 복원되어야 한다.");
            }

            // 짐벌락: Pitch ±90도에서 Roll을 0으로 고정해도 회전은 같아야 한다.
            const FQuat Gimbal = FQuat::FromRotator({90.0f, 20.0f, 30.0f});
            const FRotator GimbalBack = Gimbal.ToRotator();
            Test.Expect(Near(GimbalBack.Pitch, 90.0f, 0.05f) && GimbalBack.Roll == 0.0f, "짐벌락에서는 Roll이 0으로 정규화되어야 한다.");
            Test.Expect(SameRotation(Gimbal, FQuat::FromRotator(GimbalBack), 0.001f), "짐벌락 변환 뒤에도 회전 자체는 보존되어야 한다.");
        });

    Runner.Add(
        "Math.RotatorCompositionOrderIsIsolated",
        [](FTestContext& Test)
        {
            // 합성 순서가 한 곳(EulerConvention)에서 정의됨을 확인한다. 확정 순서: Q = Roll * Pitch * Yaw.
            const FQuat Expected =
                FQuat::FromAxisAngleDegrees({1.0f, 0.0f, 0.0f}, 20.0f)
                * FQuat::FromAxisAngleDegrees({0.0f, 1.0f, 0.0f}, 30.0f)
                * FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 1.0f}, 40.0f);
            Test.Expect(SameRotation(FQuat::FromRotator({30.0f, 40.0f, 20.0f}), Expected), "FromRotator는 EulerConvention의 확정 순서와 같은 합성이어야 한다.");
            Test.Expect(SameRotation(EulerConvention::Compose({30.0f, 40.0f, 20.0f}), Expected), "Compose가 단일 정의 지점이어야 한다.");
        });
}
