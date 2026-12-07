#pragma once

#include "Editor/Viewport/EditorViewportGrid.h"
#include "Runtime/Engine/Viewport/ViewportClient.h"

#include <optional>

class AActor;

/** Editor 비행 카메라의 이동·회전 입력 정책을 보관하는 ViewportClient다. */
class FEditorViewportClient : public FViewportClient
{
public:
    /** 비행 카메라 이동 속도의 기본값과 허용 범위다. 단위는 cm/s다. */
    static constexpr float DefaultMovementSpeed = 500.0f;
    static constexpr float MinMovementSpeed = 10.0f;
    static constexpr float MaxMovementSpeed = 100000.0f;

    /** 포커스 거리 계산에 쓰는 수직 FOV(도)다. FViewportClient의 투영 FOV(60도)와 같아야 한다. */
    static constexpr float DefaultFocusFovDegrees = 60.0f;

    /**
     * 우클릭 회전과 WASD·QE 이동을 현재 카메라 Transform에 반영한다.
     * 우클릭 중의 휠은 한 칸마다 이동 속도를 현재 값의 10%만큼 올리거나 내린다.
     */
    void ProcessInput(const FInputFrame& InputFrame, float DeltaSeconds) override;

    /** 속도(cm/s)를 허용 범위로 잘라 적용한다. NaN은 무시한다. */
    void SetMovementSpeed(float CentimetersPerSecond) noexcept;
    [[nodiscard]] float GetMovementSpeed() const noexcept;

    /** 이 Viewport에 바닥 Grid와 X·Y·Z 축을 그릴지 정한다. 기본은 켜짐이다. */
    void SetGridVisible(bool bInGridVisible) noexcept;
    [[nodiscard]] bool IsGridVisible() const noexcept;

    /**
     * Bounds의 경계구가 수직 시야에 여유 있게 들어오는 카메라 위치를 반환한다.
     * 결과는 Bounds 중심에서 CameraForward(단위 벡터) 반대쪽에 있으며, 크기가 0인 Bounds에도 최소 거리를 둔다.
     * VerticalFovDegrees는 0보다 크고 180보다 작아야 한다.
     */
    [[nodiscard]] static FVector ComputeFocusCameraPosition(
        const FBox& Bounds,
        const FVector& CameraForward,
        float VerticalFovDegrees);

    /**
     * Actor의 모든 PrimitiveComponent World Bounds 합집합을 반환한다.
     * Primitive가 없으면 Root Component 위치 주변의 작은 상자를, Root도 없으면 빈 값을 반환한다.
     */
    [[nodiscard]] static std::optional<FBox> ComputeActorFocusBounds(const AActor& Actor);

    /** 카메라 회전은 두고 위치만 옮겨 Bounds가 화면 가운데에 오게 한다. */
    void FocusOnBounds(const FBox& Bounds);

    /** ComputeActorFocusBounds 결과에 FocusOnBounds를 적용한다. Bounds가 없으면 카메라를 두고 false를 반환한다. */
    bool FocusOnActor(const AActor& Actor);

protected:
    /** Grid가 켜져 있으면 현재 카메라 위치의 Grid·축 LineList Batch를 추가한다. */
    void AddDynamicMeshBatches(FSceneViewFamily& ViewFamily) override;

private:
    float MovementSpeedCentimetersPerSecond = DefaultMovementSpeed;
    float LookSensitivityDegreesPerPixel = 0.15f;

    FEditorGridSettings GridSettings;
    /** 제출한 Grid Batch가 가리키는 정점 저장소다. Draw 사이에 다시 채우며 용량은 재사용한다. */
    FEditorGridLines GridLines;
    bool bGridVisible = true;
};
