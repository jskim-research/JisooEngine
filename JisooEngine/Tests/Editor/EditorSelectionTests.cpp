#include "Framework/TestRunner.h"

#include "Editor/Engine/EditorSelection.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/World.h"

void RegisterEditorSelectionTests(FTestRunner& Runner)
{
    Runner.Add(
        "EditorSelection.SelectReplacesAndClears",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "SelectionWorld");
            AActor* First = World->SpawnActor<AActor>("First");
            AActor* Second = World->SpawnActor<AActor>("Second");
            FEditorSelection Selection;

            Test.Expect(Selection.GetSelectedActor() == nullptr, "처음에는 선택이 비어 있어야 한다.");
            Test.Expect(!Selection.IsSelected(nullptr), "빈 선택에서 nullptr은 선택된 것이 아니다.");

            Selection.Select(First);
            Test.Expect(Selection.GetSelectedActor() == First, "선택한 Actor를 조회해야 한다.");
            Test.Expect(Selection.IsSelected(First) && !Selection.IsSelected(Second), "선택한 Actor만 선택 상태여야 한다.");

            Selection.Select(Second);
            Test.Expect(!Selection.IsSelected(First) && Selection.IsSelected(Second), "새 선택은 이전 선택을 대체해야 한다.");

            Selection.Clear();
            Test.Expect(Selection.GetSelectedActor() == nullptr && !Selection.IsSelected(Second), "해제하면 선택이 비어야 한다.");

            Selection.Select(First);
            Selection.Select(nullptr);
            Test.Expect(Selection.GetSelectedActor() == nullptr, "nullptr 선택은 해제와 같아야 한다.");

            DestroyObject(World);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "EditorSelection.DestroyedActorReadsAsEmpty",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "SelectionDestroyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Doomed");
            FEditorSelection Selection;
            Selection.Select(Actor);

            Test.Expect(World->DestroyActor(Actor), "Actor 파괴 요청이 성공해야 한다.");
            Test.Expect(Selection.GetSelectedActor() == nullptr, "파괴 대기 중인 Actor는 선택에서 빈 것으로 읽혀야 한다.");
            Test.Expect(!Selection.IsSelected(Actor), "파괴 대기 중인 Actor는 선택 상태가 아니어야 한다.");

            FlushPendingDestroyObjects();
            AActor* Replacement = World->SpawnActor<AActor>("Replacement");
            Test.Expect(Selection.GetSelectedActor() == nullptr, "해제 뒤 새로 만든 Actor가 선택을 이어받지 않아야 한다.");
            Test.Expect(!Selection.IsSelected(Replacement), "새 Actor는 선택 상태가 아니어야 한다.");

            DestroyObject(World);
            FlushPendingDestroyObjects();
        });
}
