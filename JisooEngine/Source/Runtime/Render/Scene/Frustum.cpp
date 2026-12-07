#include "Runtime/Render/Scene/Frustum.h"

#include <cmath>

FFrustum FFrustum::FromViewProjection(const FMatrix& ViewProjection)
{
    const auto& M = ViewProjection.M;

    // 행벡터 규칙에서 클립 좌표의 각 성분은 행렬의 "열"이다. D3D 클립 부등식
    // -w<=x<=w, -w<=y<=w, 0<=z<=w 를 평면 (a,b,c,d)에 대한 열 조합으로 바꾼다.
    const auto Column = [&M](int Index) -> std::array<float, 4>
    {
        return {M[0][Index], M[1][Index], M[2][Index], M[3][Index]};
    };
    const auto Combine = [](const std::array<float, 4>& A, const std::array<float, 4>& B, float Sign)
    {
        return std::array<float, 4>{
            A[0] + Sign * B[0], A[1] + Sign * B[1], A[2] + Sign * B[2], A[3] + Sign * B[3]};
    };

    const std::array<float, 4> X = Column(0);
    const std::array<float, 4> Y = Column(1);
    const std::array<float, 4> Z = Column(2);
    const std::array<float, 4> W = Column(3);

    const std::array<std::array<float, 4>, PlaneCount> Raw{
        Combine(W, X, 1.0f),   // Left:   w + x >= 0
        Combine(W, X, -1.0f),  // Right:  w - x >= 0
        Combine(W, Y, 1.0f),   // Bottom: w + y >= 0
        Combine(W, Y, -1.0f),  // Top:    w - y >= 0
        Z,                     // Near:   z >= 0
        Combine(W, Z, -1.0f)}; // Far:    w - z >= 0

    FFrustum Result;
    for (int Index = 0; Index < PlaneCount; ++Index)
    {
        const std::array<float, 4>& Plane = Raw[Index];
        const float Length = std::sqrt(Plane[0] * Plane[0] + Plane[1] * Plane[1] + Plane[2] * Plane[2]);
        // 퇴화한 평면은 항상 안쪽으로 두어 잘못된 행렬이 모든 Primitive를 숨기지 않게 한다.
        if (Length <= 0.0f)
        {
            Result.Planes[Index] = {{0.0f, 0.0f, 0.0f}, 1.0f};
            continue;
        }
        const float InverseLength = 1.0f / Length;
        Result.Planes[Index] = {
            {Plane[0] * InverseLength, Plane[1] * InverseLength, Plane[2] * InverseLength},
            Plane[3] * InverseLength};
    }
    return Result;
}

bool FFrustum::IntersectsPoint(const FVector& Point) const
{
    for (const FPlane& Plane : Planes)
    {
        if (Plane.Normal.X * Point.X + Plane.Normal.Y * Point.Y + Plane.Normal.Z * Point.Z + Plane.D < 0.0f)
        {
            return false;
        }
    }
    return true;
}

bool FFrustum::IntersectsBox(const FBox& Box) const
{
    for (const FPlane& Plane : Planes)
    {
        // 법선 방향으로 가장 먼 모서리가 평면 바깥이면 상자 전체가 바깥이다.
        const FVector Farthest{
            Plane.Normal.X >= 0.0f ? Box.Max.X : Box.Min.X,
            Plane.Normal.Y >= 0.0f ? Box.Max.Y : Box.Min.Y,
            Plane.Normal.Z >= 0.0f ? Box.Max.Z : Box.Min.Z};
        if (Plane.Normal.X * Farthest.X + Plane.Normal.Y * Farthest.Y + Plane.Normal.Z * Farthest.Z + Plane.D < 0.0f)
        {
            return false;
        }
    }
    return true;
}
