#include "Framework/TestRunner.h"

#include "Editor/UI/WorldOutlinerActions.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/TriangleComponent.h"
#include "Runtime/Engine/World.h"
#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Mesh/MeshBatchCollection.h"
#include "Runtime/Render/Scene/Scene.h"

#include <cmath>

namespace
{
    bool NearlyEqual(float Left, float Right)
    {
        return std::abs(Left - Right) < 0.0001f;
    }

    void DestroyTestWorld(UWorld* World)
    {
        DestroyObject(World);
        FlushPendingDestroyObjects();
    }
}

void RegisterWorldOutlinerActionsTests(FTestRunner& Runner)
{
    Runner.Add(
        "WorldOutlinerActions.SpawnCreatesActorProxyLocationAndColor",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerSpawnWorld");
            const FLinearColor Color(0.1f, 0.2f, 0.3f, 1.0f);
            AActor* Actor = WorldOutlinerActions::SpawnTriangleActor(
                World, "Blue", {400.0f, 10.0f, -20.0f}, Color);

            Test.Expect(Actor != nullptr, "삼각형 Actor 생성이 성공해야 한다.");
            Test.Expect(World->GetActors().size() == 1, "World가 생성한 Actor를 보유해야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "생성 직후 Render Scene Proxy가 하나 있어야 한다.");

            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);
            Test.Expect(Collector.Num() == 1, "Proxy가 MeshBatch를 하나 제출해야 한다.");
            if (Collector.Num() == 1)
            {
                const FMeshBatch& Batch = Collector.GetMeshBatches().front();
                Test.Expect(NearlyEqual(Batch.LocalToWorld.M[3][0], 400.0f), "지정한 X 위치가 Proxy에 반영되어야 한다.");
                Test.Expect(NearlyEqual(Batch.LocalToWorld.M[3][1], 10.0f), "지정한 Y 위치가 Proxy에 반영되어야 한다.");
                Test.Expect(NearlyEqual(Batch.LocalToWorld.M[3][2], -20.0f), "지정한 Z 위치가 Proxy에 반영되어야 한다.");
                Test.Expect(
                    NearlyEqual(Batch.Material.BaseColor.R, 0.1f)
                        && NearlyEqual(Batch.Material.BaseColor.G, 0.2f)
                        && NearlyEqual(Batch.Material.BaseColor.B, 0.3f),
                    "지정한 색이 Proxy Material에 반영되어야 한다.");
            }

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.TwoTrianglesKeepIndependentColorAndDepth",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerTwoWorld");
            AActor* Near = WorldOutlinerActions::SpawnTriangleActor(
                World, "Near", {200.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f});
            AActor* Far = WorldOutlinerActions::SpawnTriangleActor(
                World, "Far", {400.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 1.0f});

            Test.Expect(Near != nullptr && Far != nullptr, "두 Actor 생성이 모두 성공해야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 2, "Proxy가 두 개여야 한다.");

            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);
            int RedAtNear = 0;
            int BlueAtFar = 0;
            for (const FMeshBatch& Batch : Collector.GetMeshBatches())
            {
                const float X = Batch.LocalToWorld.M[3][0];
                RedAtNear += (NearlyEqual(X, 200.0f) && Batch.Material.BaseColor.R > 0.5f) ? 1 : 0;
                BlueAtFar += (NearlyEqual(X, 400.0f) && Batch.Material.BaseColor.B > 0.5f) ? 1 : 0;
            }
            Test.Expect(RedAtNear == 1 && BlueAtFar == 1, "각 Proxy가 자기 위치와 색을 유지해야 한다.");

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.DestroyRemovesActorAndProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerDestroyWorld");
            AActor* First = WorldOutlinerActions::SpawnTriangleActor(
                World, "First", {100.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
            AActor* Second = WorldOutlinerActions::SpawnTriangleActor(
                World, "Second", {200.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f});

            Test.Expect(WorldOutlinerActions::DestroyActor(World, First), "소유한 Actor 삭제가 성공해야 한다.");
            FlushPendingDestroyObjects();

            Test.Expect(World->GetActors().size() == 1 && World->GetActors().front() == Second, "삭제한 Actor만 World에서 빠져야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "삭제한 Actor의 Proxy만 제거되어야 한다.");
            Test.Expect(!WorldOutlinerActions::DestroyActor(World, First), "이미 삭제한 Actor는 다시 삭제할 수 없다.");
            Test.Expect(!WorldOutlinerActions::DestroyActor(World, nullptr), "nullptr 삭제는 실패해야 한다.");

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.SetColorAfterRegistrationReplacesProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerRecolorWorld");
            AActor* Actor = WorldOutlinerActions::SpawnTriangleActor(
                World, "Recolor", {300.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 1.0f});
            UTriangleComponent* Triangle = Actor->GetComponentByClass<UTriangleComponent>();
            Triangle->SetColor({0.0f, 1.0f, 0.0f, 1.0f});

            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "색 변경 후에도 Proxy는 하나여야 한다.");
            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);
            Test.Expect(
                Collector.Num() == 1
                    && NearlyEqual(Collector.GetMeshBatches().front().Material.BaseColor.G, 1.0f)
                    && NearlyEqual(Collector.GetMeshBatches().front().Material.BaseColor.R, 0.0f)
                    && NearlyEqual(Collector.GetMeshBatches().front().LocalToWorld.M[3][0], 300.0f),
                "색 변경이 Proxy에 반영되고 위치는 유지되어야 한다.");

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.InvalidWorldFails",
        [](FTestContext& Test)
        {
            Test.Expect(
                WorldOutlinerActions::SpawnTriangleActor(nullptr, {}, {}, {}) == nullptr,
                "World가 없으면 생성이 실패해야 한다.");
            Test.Expect(!WorldOutlinerActions::DestroyActor(nullptr, nullptr), "World가 없으면 삭제가 실패해야 한다.");
        });

    Runner.Add(
        "WorldOutlinerActions.DuplicateCopiesTransformAndColor",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerDuplicateWorld");
            AActor* Source = WorldOutlinerActions::SpawnTriangleActor(
                World, "Src", {120.0f, -30.0f, 40.0f}, {0.1f, 0.5f, 0.9f, 1.0f});
            AActor* Copy = WorldOutlinerActions::DuplicateActor(World, Source);

            Test.Expect(Copy != nullptr && Copy != Source, "복제는 새 Actor를 만들어야 한다.");
            Test.Expect(World->GetActors().size() == 2, "원본과 복제본이 함께 있어야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 2, "복제본의 Proxy가 추가되어야 한다.");
            if (Copy != nullptr)
            {
                Test.Expect(Copy->GetName() == "Src_Copy", "복제본 이름은 원본 이름에 _Copy를 붙인다.");
                UTriangleComponent* From = Source->GetComponentByClass<UTriangleComponent>();
                UTriangleComponent* To = Copy->GetComponentByClass<UTriangleComponent>();
                Test.Expect(To != nullptr, "복제본에 삼각형 Component가 있어야 한다.");
                if (To != nullptr)
                {
                    const FVector& A = From->GetRelativeTransform().Translation;
                    const FVector& B = To->GetRelativeTransform().Translation;
                    Test.Expect(
                        NearlyEqual(A.X, B.X) && NearlyEqual(A.Y, B.Y) && NearlyEqual(A.Z, B.Z),
                        "복제본 위치가 원본과 같아야 한다.");
                    Test.Expect(
                        NearlyEqual(From->GetColor().R, To->GetColor().R)
                            && NearlyEqual(From->GetColor().G, To->GetColor().G)
                            && NearlyEqual(From->GetColor().B, To->GetColor().B),
                        "복제본 색이 원본과 같아야 한다.");
                }
            }
            Test.Expect(
                WorldOutlinerActions::DuplicateActor(World, nullptr) == nullptr
                    && WorldOutlinerActions::DuplicateActor(nullptr, Source) == nullptr,
                "null 입력은 복제에 실패해야 한다.");

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.HideReflectsInProxyVisibility",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "OutlinerHideWorld");
            AActor* Actor = WorldOutlinerActions::SpawnTriangleActor(
                World, "Hide", {300.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f, 1.0f});
            Test.Expect(WorldOutlinerActions::IsActorVisible(Actor), "생성 직후에는 보여야 한다.");

            Test.Expect(WorldOutlinerActions::SetActorVisible(Actor, false), "숨김 요청이 성공해야 한다.");
            Test.Expect(!WorldOutlinerActions::IsActorVisible(Actor), "숨김 상태로 조회되어야 한다.");
            FMeshBatchCollector Hidden;
            GatherVisibleMeshBatches(*World->GetScene(), Hidden);
            Test.Expect(Hidden.Num() == 0, "숨긴 Actor는 MeshBatch를 제출하지 않아야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "숨겨도 Proxy는 유지되어야 한다.");

            WorldOutlinerActions::SetActorVisible(Actor, true);
            FMeshBatchCollector Shown;
            GatherVisibleMeshBatches(*World->GetScene(), Shown);
            Test.Expect(Shown.Num() == 1, "다시 보이면 MeshBatch를 제출해야 한다.");
            Test.Expect(!WorldOutlinerActions::SetActorVisible(nullptr, true), "null Actor는 실패해야 한다.");

            DestroyTestWorld(World);
        });

    Runner.Add(
        "WorldOutlinerActions.ShortcutIgnoredWhileTyping",
        [](FTestContext& Test)
        {
            using WorldOutlinerActions::EShortcutAction;
            Test.Expect(
                WorldOutlinerActions::ResolveShortcut(true, false, false) == EShortcutAction::Delete,
                "Delete는 삭제 동작이어야 한다.");
            Test.Expect(
                WorldOutlinerActions::ResolveShortcut(false, true, false) == EShortcutAction::Duplicate,
                "Ctrl+D는 복제 동작이어야 한다.");
            Test.Expect(
                WorldOutlinerActions::ResolveShortcut(true, true, true) == EShortcutAction::None,
                "글자 입력 중에는 모든 단축키를 무시해야 한다.");
            Test.Expect(
                WorldOutlinerActions::ResolveShortcut(false, false, false) == EShortcutAction::None,
                "입력이 없으면 동작이 없어야 한다.");
        });
}
