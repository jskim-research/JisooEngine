#pragma once

#include <algorithm>
#include <cmath>
#include <limits>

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
