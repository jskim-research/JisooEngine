#pragma once

#include "Runtime/Core/Math/MathTypes.h"
#include "Runtime/CoreUObject/WeakObjectPtr.h"

class USceneComponent;

/**
 * Details 패널이 편집하는 Root Component의 상대 Transform 표시·입력 상태다. ImGui에 의존하지 않는다.
 *
 * 회전은 Component에 Quaternion으로만 저장한다. Rotator(Euler)는 이 객체의 표시·입력 값일 뿐이며,
 * 선택이 바뀌었거나 Component의 회전이 외부에서 바뀐 때만 Quaternion에서 다시 읽는다.
 * 그래서 Pitch ±90도 부근에서 입력한 Yaw·Roll이 되돌린 Rotator로 덮이지 않는다.
 */
class FDetailsTransformEditor
{
public:
    /**
     * 편집 대상을 Root Component로 맞추고 표시 값을 갱신한다. nullptr이면 대상을 해제한다.
     * 위치·배율은 매번 다시 읽고, 회전은 대상이 바뀌었거나 저장된 Quaternion이 마지막으로 적용·읽은 값과
     * 다를 때만 다시 읽는다.
     */
    void Sync(USceneComponent* Root);

    [[nodiscard]] bool HasTarget() const;

    [[nodiscard]] const FVector& GetLocation() const { return DisplayLocation; }
    [[nodiscard]] const FRotator& GetRotation() const { return DisplayRotation; }
    [[nodiscard]] const FVector& GetScale() const { return DisplayScale; }

    /** 입력 값을 대상 Component에 적용한다. 대상이 없으면 false다. 회전은 Quaternion으로 변환해 저장한다. */
    bool SetLocation(const FVector& Location);
    bool SetRotation(const FRotator& Rotation);
    bool SetScale(const FVector& Scale);

private:
    TWeakObjectPtr<USceneComponent> Target;
    FVector DisplayLocation{};
    FRotator DisplayRotation{};
    FVector DisplayScale{1.0f, 1.0f, 1.0f};
    /** 마지막으로 적용했거나 읽은 저장 회전이다. 외부 변경을 감지하는 기준이다. */
    FQuat LastRotation{};
};
