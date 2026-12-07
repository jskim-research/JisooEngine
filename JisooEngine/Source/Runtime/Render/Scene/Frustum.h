#pragma once

#include "Runtime/Core/Math/MathTypes.h"

#include <array>

/**
 * View-Projection 행렬에서 뽑은 여섯 평면의 시야 절두체다.
 * 평면은 월드 공간이며 바깥쪽이 음수가 되도록 법선이 절두체 안쪽을 향하게 정규화한다.
 */
struct FFrustum
{
    /** 평면 방정식 `Normal . P + D >= 0`이면 P가 평면의 안쪽이다. */
    struct FPlane
    {
        FVector Normal{};
        float D = 0.0f;
    };

    enum EPlane : int
    {
        Left,
        Right,
        Bottom,
        Top,
        Near,
        Far,
        PlaneCount
    };

    std::array<FPlane, PlaneCount> Planes{};

    /**
     * `ClipPosition = WorldPosition * ViewProjection`(행벡터)이고 NDC 깊이가 [0, 1]인
     * Direct3D 투영 행렬로부터 절두체를 만든다. 좌표계 규칙은 coordinate-system.md를 따른다.
     */
    [[nodiscard]] static FFrustum FromViewProjection(const FMatrix& ViewProjection);

    /** 점이 절두체 안이거나 경계 위에 있으면 true다. */
    [[nodiscard]] bool IntersectsPoint(const FVector& Point) const;

    /**
     * AABB가 절두체와 겹치거나 접하면 true다.
     * 평면별 검사라 모서리 근처의 일부 완전 바깥 상자를 통과시킬 수 있다(보수적, 컬링 안전 방향).
     */
    [[nodiscard]] bool IntersectsBox(const FBox& Box) const;
};
