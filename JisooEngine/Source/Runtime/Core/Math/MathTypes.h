#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

/**
 * 수학 계층 공용 상수와 단위 변환.
 * 외부 각도는 도(degree), 삼각 함수 호출 직전에만 라디안으로 바꾼다.
 */
namespace Math
{
    inline constexpr float Pi = std::numbers::pi_v<float>;

    /** 일반적인 0 판정 허용치. 정규화·역행렬 특이 판정에 쓴다. */
    inline constexpr float SmallNumber = 1.0e-6f;

    /** 누적 오차를 허용하는 비교 허용치. 테스트와 근사 동등 비교에 쓴다. SIMD를 도입하지 않는 결정과 함께 확정한 값이다. */
    inline constexpr float KindaSmallNumber = 1.0e-4f;

    [[nodiscard]] constexpr float DegreesToRadians(float Degrees)
    {
        return Degrees * (Pi / 180.0f);
    }

    [[nodiscard]] constexpr float RadiansToDegrees(float Radians)
    {
        return Radians * (180.0f / Pi);
    }
}

struct FVector
{
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;

    constexpr FVector() = default;
    constexpr FVector(float InX, float InY, float InZ)
        : X(InX), Y(InY), Z(InZ)
    {
    }

    [[nodiscard]] constexpr FVector operator+(const FVector& Other) const
    {
        return {X + Other.X, Y + Other.Y, Z + Other.Z};
    }

    [[nodiscard]] constexpr FVector operator-(const FVector& Other) const
    {
        return {X - Other.X, Y - Other.Y, Z - Other.Z};
    }

    [[nodiscard]] constexpr FVector operator*(float Scalar) const
    {
        return {X * Scalar, Y * Scalar, Z * Scalar};
    }

    [[nodiscard]] constexpr float Dot(const FVector& Other) const
    {
        return X * Other.X + Y * Other.Y + Z * Other.Z;
    }

    /** 왼손 좌표계에서도 성분식은 동일하다. 결과 방향 해석은 호출자가 좌표계 규칙으로 판단한다. */
    [[nodiscard]] constexpr FVector Cross(const FVector& Other) const
    {
        return {
            Y * Other.Z - Z * Other.Y,
            Z * Other.X - X * Other.Z,
            X * Other.Y - Y * Other.X};
    }

    [[nodiscard]] constexpr float SizeSquared() const
    {
        return Dot(*this);
    }

    [[nodiscard]] float Size() const
    {
        return std::sqrt(SizeSquared());
    }
};

/** sRGB 인코딩된 단일 채널 값[0, 1]을 Linear 값으로 변환한다. 범위 밖 입력은 그대로 외삽한다. */
[[nodiscard]] inline float SRGBToLinear(float Value)
{
    return Value <= 0.04045f
        ? Value / 12.92f
        : std::pow((Value + 0.055f) / 1.055f, 2.4f);
}

/** Linear 단일 채널 값[0, 1]을 sRGB 인코딩 값으로 변환한다. 범위 밖 입력은 그대로 외삽한다. */
[[nodiscard]] inline float LinearToSRGB(float Value)
{
    return Value <= 0.0031308f
        ? Value * 12.92f
        : 1.055f * std::pow(Value, 1.0f / 2.4f) - 0.055f;
}

/**
 * Linear 공간의 색이다. 조명, 혼합, Material 상수 등 엔진 내부 색 계산은 모두 이 타입으로 한다.
 *
 * 생성자는 값을 Linear로 간주한다. 아티스트·UI·파일처럼 sRGB로 작성된 색은 반드시
 * FromSRGB로 변환해 들어와야 하며, 최종 출력의 sRGB 인코딩은 셰이더가 담당한다.
 * Alpha는 색 공간과 무관하므로 변환하지 않는다.
 */
struct FLinearColor
{
    float R = 0.0f;
    float G = 0.0f;
    float B = 0.0f;
    float A = 1.0f;

    constexpr FLinearColor() = default;
    constexpr FLinearColor(float InR, float InG, float InB, float InA = 1.0f)
        : R(InR), G(InG), B(InB), A(InA)
    {
    }

    /** sRGB 인코딩된 RGB 값[0, 1]을 Linear 색으로 변환한다. */
    [[nodiscard]] static FLinearColor FromSRGB(float InR, float InG, float InB, float InA = 1.0f)
    {
        return {SRGBToLinear(InR), SRGBToLinear(InG), SRGBToLinear(InB), InA};
    }

    /** 이 Linear 색의 RGB를 sRGB 인코딩 값으로 변환한 색을 돌려준다. 결과는 Linear 색이 아니다. */
    [[nodiscard]] FLinearColor ToSRGBEncoded() const
    {
        return {LinearToSRGB(R), LinearToSRGB(G), LinearToSRGB(B), A};
    }
};

struct FMatrix;

/**
 * 도(degree) 단위 Euler 회전. Pitch는 +Y, Yaw는 +Z, Roll은 +X 축 회전이다.
 *
 * 세 값을 하나의 회전으로 합치는 순서는 아직 확정되지 않았다. 순서는 이 파일 끝의
 * `EulerConvention` 한 곳에만 있으며 호출부는 순서를 가정하지 않는다.
 */
struct FRotator
{
    float Pitch = 0.0f;
    float Yaw = 0.0f;
    float Roll = 0.0f;

    constexpr FRotator() = default;
    constexpr FRotator(float InPitch, float InYaw, float InRoll)
        : Pitch(InPitch), Yaw(InYaw), Roll(InRoll)
    {
    }
};

/**
 * 회전 Quaternion. 행벡터 규칙(`Vector * Matrix`)과 같은 의미를 갖는다.
 *
 * `A * B`는 A를 먼저, B를 나중에 적용하는 합성이며 `ToRotationMatrix(A * B)`는
 * `ToRotationMatrix(A) * ToRotationMatrix(B)`와 같다. 이는 `Local = Scale * Rotation * Translation`의
 * 좌에서 우로 읽는 순서와 일치한다. 양의 회전 방향은 DirectXMath 부호 규칙을 따른다.
 */
struct FQuat
{
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
    float W = 1.0f;

    constexpr FQuat() = default;
    constexpr FQuat(float InX, float InY, float InZ, float InW)
        : X(InX), Y(InY), Z(InZ), W(InW)
    {
    }

    [[nodiscard]] static constexpr FQuat Identity()
    {
        return {};
    }

    /** `Axis` 둘레로 `Degrees`만큼 회전한다. 축은 내부에서 정규화하며 길이가 0이면 Identity를 반환한다. */
    [[nodiscard]] static FQuat FromAxisAngleDegrees(const FVector& Axis, float Degrees)
    {
        const float AxisSize = Axis.Size();
        if (AxisSize < Math::SmallNumber)
        {
            return Identity();
        }

        const float HalfRadians = 0.5f * Math::DegreesToRadians(Degrees);
        const float Scale = std::sin(HalfRadians) / AxisSize;
        return {Axis.X * Scale, Axis.Y * Scale, Axis.Z * Scale, std::cos(HalfRadians)};
    }

    /** 정의는 파일 끝의 `EulerConvention`에 있다. 합성 순서는 Roll → Pitch → Yaw로 확정되었다. */
    [[nodiscard]] static FQuat FromRotator(const FRotator& Rotator);

    [[nodiscard]] constexpr float SizeSquared() const
    {
        return X * X + Y * Y + Z * Z + W * W;
    }

    /** 길이가 `Tolerance`(제곱 기준)보다 작아 방향을 알 수 없으면 Identity를 반환한다. */
    [[nodiscard]] FQuat GetNormalized(float Tolerance = Math::SmallNumber) const
    {
        const float LengthSquared = SizeSquared();
        if (LengthSquared < Tolerance)
        {
            return Identity();
        }

        const float InverseLength = 1.0f / std::sqrt(LengthSquared);
        return {X * InverseLength, Y * InverseLength, Z * InverseLength, W * InverseLength};
    }

    [[nodiscard]] bool IsNormalized(float Tolerance = Math::KindaSmallNumber) const
    {
        return std::abs(1.0f - SizeSquared()) < Tolerance;
    }

    [[nodiscard]] constexpr FQuat Conjugate() const
    {
        return {-X, -Y, -Z, W};
    }

    /** 단위 Quaternion 전용 역회전. 정규화되지 않은 값은 호출자가 먼저 정규화한다. */
    [[nodiscard]] constexpr FQuat Inverse() const
    {
        return Conjugate();
    }

    /**
     * 합성한다. `*this`를 먼저, `Next`를 나중에 적용한다.
     * 내부적으로는 Hamilton 곱 `Next ⊗ *this`다.
     */
    [[nodiscard]] constexpr FQuat operator*(const FQuat& Next) const
    {
        return {
            Next.W * X + Next.X * W + Next.Y * Z - Next.Z * Y,
            Next.W * Y - Next.X * Z + Next.Y * W + Next.Z * X,
            Next.W * Z + Next.X * Y - Next.Y * X + Next.Z * W,
            Next.W * W - Next.X * X - Next.Y * Y - Next.Z * Z};
    }

    /** 단위 Quaternion을 `(Axis, Degrees)`로 바꾼다. 각도는 최단 회전인 `[0, 180]`이며 Identity의 축은 +X다. */
    void ToAxisAngleDegrees(FVector& OutAxis, float& OutDegrees) const
    {
        const FQuat Unit = GetNormalized();
        const float Sign = Unit.W < 0.0f ? -1.0f : 1.0f;
        const FVector Imaginary{Unit.X * Sign, Unit.Y * Sign, Unit.Z * Sign};
        const float ImaginarySize = Imaginary.Size();
        if (ImaginarySize < Math::SmallNumber)
        {
            OutAxis = {1.0f, 0.0f, 0.0f};
            OutDegrees = 0.0f;
            return;
        }

        OutAxis = Imaginary * (1.0f / ImaginarySize);
        OutDegrees = Math::RadiansToDegrees(2.0f * std::atan2(ImaginarySize, Unit.W * Sign));
    }

    /** 벡터를 회전시킨다. `Vector * ToRotationMatrix()`와 같은 결과다. 단위 Quaternion을 가정한다. */
    [[nodiscard]] FVector RotateVector(const FVector& Vector) const
    {
        const FVector Imaginary{X, Y, Z};
        const FVector Twice = Imaginary.Cross(Vector) * 2.0f;
        return Vector + Twice * W + Imaginary.Cross(Twice);
    }

    /** 정의는 파일 끝의 `EulerConvention`에 있다. 짐벌락에서는 Roll을 0으로 둔다. */
    [[nodiscard]] FRotator ToRotator() const;

    /** 스케일 없는 회전 행렬(행벡터 규칙)이다. 정규화되지 않은 값은 내부에서 정규화한다. */
    [[nodiscard]] FMatrix ToRotationMatrix() const;
};

struct FMatrix
{
    float M[4][4]{};

    [[nodiscard]] static constexpr FMatrix Identity()
    {
        FMatrix Result{};
        Result.M[0][0] = 1.0f;
        Result.M[1][1] = 1.0f;
        Result.M[2][2] = 1.0f;
        Result.M[3][3] = 1.0f;
        return Result;
    }

    [[nodiscard]] FMatrix operator*(const FMatrix& Other) const
    {
        FMatrix Result{};
        for (int Row = 0; Row < 4; ++Row)
        {
            for (int Column = 0; Column < 4; ++Column)
            {
                for (int Index = 0; Index < 4; ++Index)
                {
                    Result.M[Row][Column] += M[Row][Index] * Other.M[Index][Column];
                }
            }
        }
        return Result;
    }

    /**
     * 일반 4x4 역행렬을 구한다. 부분 피벗 Gauss-Jordan(double 누적)을 쓴다.
     * 최대 피벗 크기가 `Tolerance` 이하이면 특이 행렬로 보고 false를 반환하며 `OutInverse`는 바꾸지 않는다.
     */
    [[nodiscard]] bool TryInverse(FMatrix& OutInverse, float Tolerance = Math::SmallNumber) const
    {
        double A[4][8]{};
        for (int Row = 0; Row < 4; ++Row)
        {
            for (int Column = 0; Column < 4; ++Column)
            {
                A[Row][Column] = M[Row][Column];
            }
            A[Row][4 + Row] = 1.0;
        }

        for (int Pivot = 0; Pivot < 4; ++Pivot)
        {
            int Best = Pivot;
            for (int Row = Pivot + 1; Row < 4; ++Row)
            {
                if (std::abs(A[Row][Pivot]) > std::abs(A[Best][Pivot]))
                {
                    Best = Row;
                }
            }

            if (std::abs(A[Best][Pivot]) <= static_cast<double>(Tolerance))
            {
                return false;
            }

            if (Best != Pivot)
            {
                for (int Column = 0; Column < 8; ++Column)
                {
                    std::swap(A[Best][Column], A[Pivot][Column]);
                }
            }

            const double InversePivot = 1.0 / A[Pivot][Pivot];
            for (int Column = 0; Column < 8; ++Column)
            {
                A[Pivot][Column] *= InversePivot;
            }

            for (int Row = 0; Row < 4; ++Row)
            {
                if (Row == Pivot)
                {
                    continue;
                }

                const double Factor = A[Row][Pivot];
                for (int Column = 0; Column < 8; ++Column)
                {
                    A[Row][Column] -= Factor * A[Pivot][Column];
                }
            }
        }

        for (int Row = 0; Row < 4; ++Row)
        {
            for (int Column = 0; Column < 4; ++Column)
            {
                OutInverse.M[Row][Column] = static_cast<float>(A[Row][4 + Column]);
            }
        }
        return true;
    }

    /** 특이 행렬이면 Identity를 반환한다. 실패를 구분해야 하면 `TryInverse`를 쓴다. */
    [[nodiscard]] FMatrix Inverse() const
    {
        FMatrix Result = Identity();
        if (!TryInverse(Result))
        {
            return Identity();
        }
        return Result;
    }

    [[nodiscard]] FVector TransformPosition(const FVector& Position) const
    {
        return {
            Position.X * M[0][0] + Position.Y * M[1][0] + Position.Z * M[2][0] + M[3][0],
            Position.X * M[0][1] + Position.Y * M[1][1] + Position.Z * M[2][1] + M[3][1],
            Position.X * M[0][2] + Position.Y * M[1][2] + Position.Z * M[2][2] + M[3][2]};
    }
};

struct FTransform
{
    FVector Translation{};
    FQuat Rotation{};
    FVector Scale3D{1.0f, 1.0f, 1.0f};

    [[nodiscard]] FMatrix ToMatrixWithScale() const
    {
        const float LengthSquared = Rotation.X * Rotation.X
            + Rotation.Y * Rotation.Y
            + Rotation.Z * Rotation.Z
            + Rotation.W * Rotation.W;
        const float InverseLength = LengthSquared > 0.0f
            ? 1.0f / std::sqrt(LengthSquared)
            : 1.0f;

        const float X = Rotation.X * InverseLength;
        const float Y = Rotation.Y * InverseLength;
        const float Z = Rotation.Z * InverseLength;
        const float W = Rotation.W * InverseLength;

        FMatrix Result = FMatrix::Identity();
        Result.M[0][0] = Scale3D.X * (1.0f - 2.0f * (Y * Y + Z * Z));
        Result.M[0][1] = Scale3D.X * (2.0f * (X * Y + Z * W));
        Result.M[0][2] = Scale3D.X * (2.0f * (X * Z - Y * W));
        Result.M[1][0] = Scale3D.Y * (2.0f * (X * Y - Z * W));
        Result.M[1][1] = Scale3D.Y * (1.0f - 2.0f * (X * X + Z * Z));
        Result.M[1][2] = Scale3D.Y * (2.0f * (Y * Z + X * W));
        Result.M[2][0] = Scale3D.Z * (2.0f * (X * Z + Y * W));
        Result.M[2][1] = Scale3D.Z * (2.0f * (Y * Z - X * W));
        Result.M[2][2] = Scale3D.Z * (1.0f - 2.0f * (X * X + Y * Y));
        Result.M[3][0] = Translation.X;
        Result.M[3][1] = Translation.Y;
        Result.M[3][2] = Translation.Z;
        return Result;
    }
};

struct FBox
{
    FVector Min{};
    FVector Max{};

    FBox() = default;
    FBox(const FVector& InMin, const FVector& InMax)
        : Min(InMin), Max(InMax)
    {
    }

    [[nodiscard]] FBox TransformBy(const FMatrix& Matrix) const
    {
        FVector NewMin{
            std::numeric_limits<float>::max(),
            std::numeric_limits<float>::max(),
            std::numeric_limits<float>::max()};
        FVector NewMax{
            std::numeric_limits<float>::lowest(),
            std::numeric_limits<float>::lowest(),
            std::numeric_limits<float>::lowest()};

        for (int CornerIndex = 0; CornerIndex < 8; ++CornerIndex)
        {
            const FVector Corner{
                (CornerIndex & 1) != 0 ? Max.X : Min.X,
                (CornerIndex & 2) != 0 ? Max.Y : Min.Y,
                (CornerIndex & 4) != 0 ? Max.Z : Min.Z};
            const FVector Transformed = Matrix.TransformPosition(Corner);
            NewMin.X = (std::min)(NewMin.X, Transformed.X);
            NewMin.Y = (std::min)(NewMin.Y, Transformed.Y);
            NewMin.Z = (std::min)(NewMin.Z, Transformed.Z);
            NewMax.X = (std::max)(NewMax.X, Transformed.X);
            NewMax.Y = (std::max)(NewMax.Y, Transformed.Y);
            NewMax.Z = (std::max)(NewMax.Z, Transformed.Z);
        }

        return {NewMin, NewMax};
    }
};

inline FMatrix FQuat::ToRotationMatrix() const
{
    FTransform Transform;
    Transform.Rotation = *this;
    return Transform.ToMatrixWithScale();
}

/**
 * Euler 회전 합성 순서의 단일 격리 지점.
 *
 * 상태: **확정**(Roll → Pitch → Yaw). FRotator↔FQuat 변환은 이 블록만 순서를 안다.
 * 순서를 바꿀 때는 `FromRotator`와 `ToRotator` 두 함수만 함께 고친다.
 * 결정 문서: docs/ai/decisions/Euler 회전 합성 순서와 SIMD 사용 결정.md
 *
 * 순서: Roll(+X) → Pitch(+Y) → Yaw(+Z)를 이 순서로 적용한다
 * (`Q = Roll * Pitch * Yaw`, 행렬 `Rx * Ry * Rz`). 월드 기준으로 Yaw를 마지막에 적용하므로
 * Yaw는 월드 Up 둘레, Pitch는 Yaw로 돌아간 Right 둘레가 된다.
 */
namespace EulerConvention
{
    [[nodiscard]] inline FQuat Compose(const FRotator& Rotator)
    {
        const FQuat Roll = FQuat::FromAxisAngleDegrees({1.0f, 0.0f, 0.0f}, Rotator.Roll);
        const FQuat Pitch = FQuat::FromAxisAngleDegrees({0.0f, 1.0f, 0.0f}, Rotator.Pitch);
        const FQuat Yaw = FQuat::FromAxisAngleDegrees({0.0f, 0.0f, 1.0f}, Rotator.Yaw);
        return Roll * Pitch * Yaw;
    }

    [[nodiscard]] inline FRotator Decompose(const FQuat& Rotation)
    {
        const FQuat Q = Rotation.GetNormalized();

        // 행벡터 회전 행렬에서 필요한 성분만 계산한다. M = Rx * Ry * Rz 일 때
        // M[0][2] = -sin(Pitch), M[0][1]/M[0][0] = tan(Yaw), M[1][2]/M[2][2] = tan(Roll)이다.
        const float M00 = 1.0f - 2.0f * (Q.Y * Q.Y + Q.Z * Q.Z);
        const float M01 = 2.0f * (Q.X * Q.Y + Q.Z * Q.W);
        const float M02 = 2.0f * (Q.X * Q.Z - Q.Y * Q.W);
        const float M10 = 2.0f * (Q.X * Q.Y - Q.Z * Q.W);
        const float M11 = 1.0f - 2.0f * (Q.X * Q.X + Q.Z * Q.Z);
        const float M12 = 2.0f * (Q.Y * Q.Z + Q.X * Q.W);
        const float M22 = 1.0f - 2.0f * (Q.X * Q.X + Q.Y * Q.Y);

        FRotator Result;
        const float SinPitch = (std::max)(-1.0f, (std::min)(1.0f, -M02));
        Result.Pitch = Math::RadiansToDegrees(std::asin(SinPitch));

        // |Pitch| ≈ 90도에서는 Yaw와 Roll이 같은 축이 되어 하나로 합쳐진다. Roll을 0으로 고정한다.
        constexpr float GimbalThreshold = 0.999999f;
        if (std::abs(SinPitch) > GimbalThreshold)
        {
            Result.Roll = 0.0f;
            Result.Yaw = Math::RadiansToDegrees(std::atan2(-M10, M11));
        }
        else
        {
            Result.Yaw = Math::RadiansToDegrees(std::atan2(M01, M00));
            Result.Roll = Math::RadiansToDegrees(std::atan2(M12, M22));
        }
        return Result;
    }
}

inline FQuat FQuat::FromRotator(const FRotator& Rotator)
{
    return EulerConvention::Compose(Rotator);
}

inline FRotator FQuat::ToRotator() const
{
    return EulerConvention::Decompose(*this);
}
