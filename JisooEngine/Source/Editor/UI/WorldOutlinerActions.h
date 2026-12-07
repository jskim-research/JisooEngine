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

/**
 * Source Actor의 UTriangleComponent Transform과 색만 복사한 새 Actor를 World에 생성한다.
 * 이름은 "<원본 이름>_Copy"이며, 다른 속성 복제는 범위 밖이다.
 * @return 생성한 Actor. World·Source가 유효하지 않거나 삼각형 Component가 없으면 nullptr이다.
 */
AActor* DuplicateActor(UWorld* World, const AActor* Source);

/** Actor의 모든 Primitive Component 가시성을 바꾼다. 등록된 Component는 Render Proxy flag에 반영된다. */
bool SetActorVisible(AActor* Actor, bool bVisible);

/** Primitive Component가 하나라도 보이면 true다. Primitive가 없으면 false다. */
bool IsActorVisible(const AActor* Actor);

/** Editor 단축키가 요청하는 Actor 편집 동작이다. */
enum class EShortcutAction
{
    None,
    Delete,
    Duplicate
};

/**
 * 이번 프레임 키 입력을 단축키 동작으로 해석한다.
 * 글자 입력 중(ImGui가 키보드를 텍스트로 쓰는 중)에는 항상 None이다. Delete가 Ctrl+D보다 우선한다.
 */
EShortcutAction ResolveShortcut(bool bDeletePressed, bool bCtrlDPressed, bool bTextInputActive);
}
