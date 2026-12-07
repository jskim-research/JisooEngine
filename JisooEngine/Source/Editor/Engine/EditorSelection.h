#pragma once

#include "Runtime/CoreUObject/WeakObjectPtr.h"

class AActor;

/**
 * Editor에서 현재 선택한 Actor 하나를 보관한다.
 * 약한 참조만 가지므로 선택한 Actor가 파괴 요청되면 별도 해제 없이 선택이 빈 것으로 읽힌다.
 */
class FEditorSelection
{
public:
    /** 이전 선택을 대체한다. nullptr은 해제와 같다. */
    void Select(const AActor* Actor);
    void Clear();

    /** 선택이 없거나 선택한 Actor가 파괴됐으면 nullptr이다. 결과를 보관하지 말고 사용할 때마다 조회한다. */
    [[nodiscard]] AActor* GetSelectedActor() const;

    /** nullptr과 파괴된 Actor는 항상 false다. */
    [[nodiscard]] bool IsSelected(const AActor* Actor) const;

private:
    TWeakObjectPtr<AActor> SelectedActor;
};
