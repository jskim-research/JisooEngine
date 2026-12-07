#pragma once

#include "Runtime/Core/Math/MathTypes.h"

#include <string>

class AActor;
class UWorld;

/** World Outliner가 호출하는 Actor 생성·삭제 로직이다. ImGui에 의존하지 않아 단위 테스트할 수 있다. */
namespace WorldOutlinerActions
{
/**
 * UTriangleComponent 하나를 Root로 가진 Actor를 World에 생성한다.
 * @param Name 비어 있으면 "TriangleActor"로 대체한다.
 * @param Location World 공간 위치(cm). Component의 상대 위치로 적용한다.
 * @param Color Linear 공간 색이다. sRGB 입력은 호출자가 FLinearColor::FromSRGB로 변환한다.
 * @return 생성한 Actor. World가 유효하지 않거나 Component 추가에 실패하면 nullptr이다(실패 시 Actor는 파괴한다).
 */
AActor* SpawnTriangleActor(
    UWorld* World,
    std::string Name,
    const FVector& Location,
    const FLinearColor& Color);

/** World가 소유한 Actor를 삭제한다. Render Scene Proxy는 Component 해제 경로에서 함께 제거된다. */
bool DestroyActor(UWorld* World, AActor* Actor);
}
