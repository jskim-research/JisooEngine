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
}
