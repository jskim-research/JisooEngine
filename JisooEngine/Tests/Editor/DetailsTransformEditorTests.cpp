#include "Framework/TestRunner.h"

#include "Editor/UI/DetailsTransformEditor.h"
#include "Editor/UI/WorldOutlinerActions.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/SceneComponent.h"
#include "Runtime/Engine/World.h"
#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Mesh/MeshBatchCollection.h"
#include "Runtime/Render/Scene/Scene.h"

#include <cmath>

namespace
{
    bool NearlyEqual(float Left, float Right)
    {
        return std::abs(Left - Right) < 0.001f;
    }

    bool NearlyEqual(const FQuat& Left, const FQuat& Right)
    {
        // q와 -q는 같은 회전이다.
        const float Dot = Left.X * Right.X + Left.Y * Right.Y + Left.Z * Right.Z + Left.W * Right.W;
        return std::abs(Dot) > 0.99999f;
    }

    void DestroyTestWorld(UWorld* World)
    {
        DestroyObject(World);
        FlushPendingDestroyObjects();
    }
}

void RegisterDetailsTransformEditorTests(FTestRunner& Runner)
{
    Runner.Add(
        "DetailsTransformEditor.EditsReachComponentAndRenderProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "DetailsEditWorld");
            AActor* Actor = WorldOutlinerActions::SpawnTriangleActor(
                World, "Edit", {0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
            USceneComponent* Root = Actor->GetRootComponent();

            FDetailsTransformEditor Editor;
            Editor.Sync(Root);
            Test.Expect(Editor.HasTarget(), "Root Component가 있으면 편집 대상이 잡혀야 한다.");

            Test.Expect(Editor.SetLocation({100.0f, 20.0f, -30.0f}), "위치 적용이 성공해야 한다.");
            Test.Expect(Editor.SetRotation({0.0f, 90.0f, 0.0f}), "회전 적용이 성공해야 한다.");
            Test.Expect(Editor.SetScale({2.0f, 3.0f, 4.0f}), "배율 적용이 성공해야 한다.");

            const FTransform& Relative = Root->GetRelativeTransform();
            Test.Expect(
                NearlyEqual(Relative.Translation.X, 100.0f) && NearlyEqual(Relative.Translation.Y, 20.0f)
                    && NearlyEqual(Relative.Translation.Z, -30.0f),
                "위치가 Component 상대 Transform에 반영되어야 한다.");
            Test.Expect(
                NearlyEqual(Relative.Rotation, FQuat::FromRotator({0.0f, 90.0f, 0.0f})),
                "회전이 Quaternion으로 저장되어야 한다.");
            Test.Expect(
                NearlyEqual(Relative.Scale3D.X, 2.0f) && NearlyEqual(Relative.Scale3D.Y, 3.0f)
                    && NearlyEqual(Relative.Scale3D.Z, 4.0f),
                "배율이 Component 상대 Transform에 반영되어야 한다.");

            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);
            Test.Expect(Collector.Num() == 1, "Proxy가 MeshBatch를 하나 제출해야 한다.");
            if (Collector.Num() == 1)
            {
                const FMeshBatch& Batch = Collector.GetMeshBatches().front();
                Test.Expect(
                    NearlyEqual(Batch.LocalToWorld.M[3][0], 100.0f)
                        && NearlyEqual(Batch.LocalToWorld.M[3][1], 20.0f)
                        && NearlyEqual(Batch.LocalToWorld.M[3][2], -30.0f),
                    "편집한 위치가 Render Proxy에 반영되어야 한다.");
            }

            DestroyTestWorld(World);
        });

    Runner.Add(
        "DetailsTransformEditor.PitchThroughNinetyKeepsYawRollAndStoresQuaternion",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "DetailsPitchWorld");
            AActor* Actor = World->SpawnActor<AActor>("Pitch");
            USceneComponent* Root = Actor->AddComponent<USceneComponent>("Root");

            FDetailsTransformEditor Editor;
            for (const float Pitch : {80.0f, 90.0f, 100.0f})
            {
                Editor.Sync(Root);
                Editor.SetRotation({Pitch, 30.0f, 20.0f});

                // 다음 프레임의 Sync가 표시 값을 덮어쓰면 안 된다.
                Editor.Sync(Root);
                const FRotator Shown = Editor.GetRotation();
                Test.Expect(
                    NearlyEqual(Shown.Pitch, Pitch) && NearlyEqual(Shown.Yaw, 30.0f)
                        && NearlyEqual(Shown.Roll, 20.0f),
                    "입력한 Pitch를 지나도 표시한 Yaw·Roll이 튀지 않아야 한다.");
                Test.Expect(
                    NearlyEqual(Root->GetRelativeTransform().Rotation, FQuat::FromRotator({Pitch, 30.0f, 20.0f})),
                    "저장 값은 입력한 Rotator로 만든 Quaternion이어야 한다.");
            }

            DestroyTestWorld(World);
        });

    Runner.Add(
        "DetailsTransformEditor.RereadsRotationOnlyOnSelectionOrExternalChange",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "DetailsSyncWorld");
            AActor* First = World->SpawnActor<AActor>("First");
            AActor* Second = World->SpawnActor<AActor>("Second");
            USceneComponent* FirstRoot = First->AddComponent<USceneComponent>("Root");
            USceneComponent* SecondRoot = Second->AddComponent<USceneComponent>("Root");

            FTransform SecondTransform;
            SecondTransform.Rotation = FQuat::FromRotator({10.0f, 40.0f, 5.0f});
            SecondRoot->SetRelativeTransform(SecondTransform);

            FDetailsTransformEditor Editor;
            Editor.Sync(FirstRoot);
            Editor.SetRotation({70.0f, 15.0f, 25.0f});
            Editor.Sync(FirstRoot);
            Test.Expect(
                NearlyEqual(Editor.GetRotation().Roll, 25.0f) && NearlyEqual(Editor.GetRotation().Yaw, 15.0f),
                "변경이 없으면 표시 값을 다시 읽지 않아야 한다.");

            Editor.Sync(SecondRoot);
            Test.Expect(
                NearlyEqual(Editor.GetRotation().Pitch, 10.0f) && NearlyEqual(Editor.GetRotation().Yaw, 40.0f)
                    && NearlyEqual(Editor.GetRotation().Roll, 5.0f),
                "선택이 바뀌면 새 Actor의 회전을 읽어야 한다.");

            FTransform External = SecondRoot->GetRelativeTransform();
            External.Rotation = FQuat::FromRotator({-20.0f, 100.0f, 0.0f});
            SecondRoot->SetRelativeTransform(External);
            Editor.Sync(SecondRoot);
            Test.Expect(
                NearlyEqual(Editor.GetRotation().Pitch, -20.0f) && NearlyEqual(Editor.GetRotation().Yaw, 100.0f),
                "외부에서 회전이 바뀌면 표시 값을 다시 읽어야 한다.");

            Editor.Sync(nullptr);
            Test.Expect(!Editor.HasTarget() && !Editor.SetLocation({1.0f, 2.0f, 3.0f}),
                "대상이 해제되면 편집은 실패해야 한다.");

            DestroyTestWorld(World);
        });
}
