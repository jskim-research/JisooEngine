#include "Editor/Viewport/EditorViewportClient.h"

#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/PrimitiveComponent.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
    /** 아주 작거나 크기가 없는 대상에서 카메라가 대상에 붙지 않게 하는 경계구 반지름 하한(cm)이다. */
    constexpr float MinFocusRadius = 25.0f;
    /** 대상이 화면 위아래에 꽉 차지 않게 두는 거리 여유 계수다. */
    constexpr float FocusDistanceMargin = 1.2f;
    /** Primitive가 없는 Actor를 포커스할 때 쓰는 상자의 절반 크기(cm)다. */
    constexpr float FallbackFocusHalfExtent = 50.0f;
}

void FEditorViewportClient::ProcessInput(const FInputFrame& InputFrame, float DeltaSeconds)
{
    if (!InputFrame.IsWindowFocused())
    {
        return;
    }

    if (InputFrame.IsDown(EInputKey::MouseRight))
    {
        constexpr float MaxPitchDegrees = 89.0f;
        const float PitchDegrees = (std::clamp)(
            GetCameraPitchDegrees() +
                static_cast<float>(InputFrame.GetPointerDeltaY()) * LookSensitivityDegreesPerPixel,
            -MaxPitchDegrees,
            MaxPitchDegrees);
        const float YawDegrees = std::remainder(
            GetCameraYawDegrees() +
                static_cast<float>(InputFrame.GetPointerDeltaX()) * LookSensitivityDegreesPerPixel,
            360.0f);
        SetCameraRotationDegrees(PitchDegrees, YawDegrees);

        // 고해상도 휠은 한 칸보다 작은 값을 보내므로 칸 수를 지수로 써서 나눠 받아도 같은 결과가 되게 한다.
        const float WheelNotches = InputFrame.GetWheelDelta();
        if (WheelNotches != 0.0f)
        {
            const float StepPerNotch = WheelNotches > 0.0f ? 1.1f : 0.9f;
            SetMovementSpeed(
                MovementSpeedCentimetersPerSecond * std::pow(StepPerNotch, std::abs(WheelNotches)));
        }
    }

    FVector MovementDirection{};
    const FVector Forward = GetCameraForwardVector();
    const FVector Right = GetCameraRightVector();
    if (InputFrame.IsDown(EInputKey::W))
    {
        MovementDirection = MovementDirection + Forward;
    }
    if (InputFrame.IsDown(EInputKey::S))
    {
        MovementDirection = MovementDirection - Forward;
    }
    if (InputFrame.IsDown(EInputKey::D))
    {
        MovementDirection = MovementDirection + Right;
    }
    if (InputFrame.IsDown(EInputKey::A))
    {
        MovementDirection = MovementDirection - Right;
    }
    if (InputFrame.IsDown(EInputKey::E))
    {
        MovementDirection.Z += 1.0f;
    }
    if (InputFrame.IsDown(EInputKey::Q))
    {
        MovementDirection.Z -= 1.0f;
    }

    const float LengthSquared = MovementDirection.X * MovementDirection.X +
        MovementDirection.Y * MovementDirection.Y +
        MovementDirection.Z * MovementDirection.Z;
    if (LengthSquared <= 0.0f || DeltaSeconds <= 0.0f)
    {
        return;
    }

    const float Distance = MovementSpeedCentimetersPerSecond * DeltaSeconds;
    const float Scale = Distance / std::sqrt(LengthSquared);
    SetCameraPosition(GetCameraPosition() + MovementDirection * Scale);
}

void FEditorViewportClient::SetMovementSpeed(float CentimetersPerSecond) noexcept
{
    if (!std::isnan(CentimetersPerSecond))
    {
        MovementSpeedCentimetersPerSecond =
            (std::clamp)(CentimetersPerSecond, MinMovementSpeed, MaxMovementSpeed);
    }
}

float FEditorViewportClient::GetMovementSpeed() const noexcept
{
    return MovementSpeedCentimetersPerSecond;
}

void FEditorViewportClient::SetGridVisible(bool bInGridVisible) noexcept
{
    bGridVisible = bInGridVisible;
}

bool FEditorViewportClient::IsGridVisible() const noexcept
{
    return bGridVisible;
}

FVector FEditorViewportClient::ComputeFocusCameraPosition(
    const FBox& Bounds,
    const FVector& CameraForward,
    float VerticalFovDegrees)
{
    const FVector Center = (Bounds.Min + Bounds.Max) * 0.5f;
    const FVector Diagonal = Bounds.Max - Bounds.Min;
    const float Radius = (std::max)(
        0.5f * std::sqrt(
            Diagonal.X * Diagonal.X + Diagonal.Y * Diagonal.Y + Diagonal.Z * Diagonal.Z),
        MinFocusRadius);
    const float HalfFovRadians = VerticalFovDegrees * std::numbers::pi_v<float> / 360.0f;
    const float Distance = Radius / std::sin(HalfFovRadians) * FocusDistanceMargin;
    return Center - CameraForward * Distance;
}

std::optional<FBox> FEditorViewportClient::ComputeActorFocusBounds(const AActor& Actor)
{
    std::optional<FBox> Result;
    for (UActorComponent* Component : Actor.GetComponents())
    {
        const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component);
        if (Primitive == nullptr)
        {
            continue;
        }

        const FBox& Bounds = Primitive->GetWorldBounds();
        if (!Result)
        {
            Result = Bounds;
            continue;
        }
        Result->Min.X = (std::min)(Result->Min.X, Bounds.Min.X);
        Result->Min.Y = (std::min)(Result->Min.Y, Bounds.Min.Y);
        Result->Min.Z = (std::min)(Result->Min.Z, Bounds.Min.Z);
        Result->Max.X = (std::max)(Result->Max.X, Bounds.Max.X);
        Result->Max.Y = (std::max)(Result->Max.Y, Bounds.Max.Y);
        Result->Max.Z = (std::max)(Result->Max.Z, Bounds.Max.Z);
    }

    const USceneComponent* Root = Actor.GetRootComponent();
    if (!Result && Root != nullptr)
    {
        const FMatrix& RootToWorld = Root->GetComponentToWorld();
        const FVector Location{RootToWorld.M[3][0], RootToWorld.M[3][1], RootToWorld.M[3][2]};
        const FVector HalfExtent{
            FallbackFocusHalfExtent, FallbackFocusHalfExtent, FallbackFocusHalfExtent};
        Result = FBox{Location - HalfExtent, Location + HalfExtent};
    }
    return Result;
}

void FEditorViewportClient::FocusOnBounds(const FBox& Bounds)
{
    SetCameraPosition(ComputeFocusCameraPosition(
        Bounds, GetCameraForwardVector(), GetVerticalFieldOfViewDegrees()));
}

bool FEditorViewportClient::FocusOnActor(const AActor& Actor)
{
    const std::optional<FBox> Bounds = ComputeActorFocusBounds(Actor);
    if (!Bounds)
    {
        return false;
    }
    FocusOnBounds(*Bounds);
    return true;
}

void FEditorViewportClient::AddDynamicMeshBatches(FSceneViewFamily& ViewFamily)
{
    if (!bGridVisible)
    {
        return;
    }

    BuildEditorGridLines(GridSettings, GetCameraPosition(), GridLines);
    AppendEditorGridMeshBatches(GridLines, GetDefaultEditorGridColors(), ViewFamily.DynamicMeshBatches);
}
