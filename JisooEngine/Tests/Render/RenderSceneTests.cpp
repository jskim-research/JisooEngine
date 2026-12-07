#include "Fixtures/TestObjectTypes.h"
#include "Framework/TestRunner.h"

#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/PrimitiveComponent.h"
#include "Runtime/Engine/Components/SceneComponent.h"
#include "Runtime/Engine/Components/TriangleComponent.h"
#include "Runtime/Engine/Viewport/SceneView.h"
#include "Runtime/Engine/World.h"
#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Mesh/MeshBatchCollection.h"
#include "Runtime/Render/Mesh/MeshPass.h"
#include "Runtime/Render/Mesh/MeshPassPipeline.h"
#include "Runtime/Render/Scene/Frustum.h"
#include "Runtime/Render/Scene/PrimitiveSceneProxy.h"
#include "Runtime/Render/Scene/Scene.h"

#include <cmath>
#include <memory>
#include <type_traits>
#include <utility>

static_assert(std::is_same_v<
    decltype(std::declval<const FScene&>().ResolvePrimitive(
        std::declval<FPrimitiveSceneHandle>())),
    const FPrimitiveSceneProxy*>);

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

    /** 원점에서 +X를 보는 카메라(Right=+Y, Up=+Z)의 View·Projection이다. Near 1, Far 1000, 수직 FOV 90도. */
    FSceneView MakeForwardXView(float Aspect = 1.0f)
    {
        FSceneView View;
        View.ViewMatrix = FMatrix{};
        View.ViewMatrix.M[1][0] = 1.0f;  // View X = Right = World Y
        View.ViewMatrix.M[2][1] = 1.0f;  // View Y = Up = World Z
        View.ViewMatrix.M[0][2] = 1.0f;  // View Z = Forward = World X
        View.ViewMatrix.M[3][3] = 1.0f;
        constexpr float Near = 1.0f;
        constexpr float Far = 1000.0f;
        View.ProjectionMatrix = FMatrix{};
        View.ProjectionMatrix.M[0][0] = 1.0f / Aspect;
        View.ProjectionMatrix.M[1][1] = 1.0f;
        View.ProjectionMatrix.M[2][2] = Far / (Far - Near);
        View.ProjectionMatrix.M[2][3] = 1.0f;
        View.ProjectionMatrix.M[3][2] = -Near * Far / (Far - Near);
        return View;
    }

    FBox BoxAround(const FVector& Center, float HalfExtent)
    {
        return {
            {Center.X - HalfExtent, Center.Y - HalfExtent, Center.Z - HalfExtent},
            {Center.X + HalfExtent, Center.Y + HalfExtent, Center.Z + HalfExtent}};
    }

    std::unique_ptr<FPrimitiveSceneProxy> MakeProxy()
    {
        return std::make_unique<FPrimitiveSceneProxy>(FPrimitiveSceneDescription{});
    }
}

void RegisterRenderSceneTests(FTestRunner& Runner)
{
    Runner.Add(
        "RenderScene.MeshPassPipelineRegistersOpaqueThenLinePass",
        [](FTestContext& Test)
        {
            FMeshPassPipeline Pipeline;

            Test.Expect(Pipeline.NumPasses() == 2, "MeshPassPipeline에는 Opaque와 Line Pass가 등록되어야 한다.");
            if (Pipeline.NumPasses() == 2)
            {
                Test.Expect(Pipeline.GetPassType(0) == EMeshPass::Opaque, "등록 순서의 첫 Pass가 Opaque여야 한다.");
                Test.Expect(Pipeline.GetPassType(1) == EMeshPass::Line, "Line Pass는 Opaque Depth를 쓰므로 Opaque 다음에 실행되어야 한다.");
            }
        });

    Runner.Add(
        "RenderScene.PassMaskSeparatesTrianglesAndLines",
        [](FTestContext& Test)
        {
            const FMeshPassPipeline Pipeline;

            FMeshBatch TriangleBatch;
            TriangleBatch.PrimitiveTopology = EMeshPrimitiveTopology::TriangleList;
            const FMeshPassMask TriangleMask = Pipeline.ComputePassMask(TriangleBatch);
            Test.Expect(TriangleMask.Contains(EMeshPass::Opaque), "Opaque TriangleList는 Opaque Pass 후보여야 한다.");
            Test.Expect(!TriangleMask.Contains(EMeshPass::Line), "TriangleList는 Line Pass 후보가 아니어야 한다.");

            FMeshBatch LineBatch;
            LineBatch.PrimitiveTopology = EMeshPrimitiveTopology::LineList;
            const FMeshPassMask LineMask = Pipeline.ComputePassMask(LineBatch);
            Test.Expect(LineMask.Contains(EMeshPass::Line), "Opaque LineList는 Line Pass 후보여야 한다.");
            Test.Expect(!LineMask.Contains(EMeshPass::Opaque), "Opaque Material이어도 LineList는 Triangle PSO인 Opaque Pass 후보가 아니어야 한다.");
        });

    Runner.Add(
        "RenderScene.TriangleProxySubmitsOpaqueMeshBatch",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "TriangleBatchWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UTriangleComponent* Triangle =
                Actor->AddComponent<UTriangleComponent>("Triangle");

            FTransform Transform;
            Transform.Translation = {300.0f, 0.0f, 0.0f};
            Triangle->SetRelativeTransform(Transform);

            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);

            Test.Expect(Collector.Num() == 1, "Visible Triangle Proxy가 MeshBatch 하나를 제출해야 한다.");
            if (Collector.Num() == 1)
            {
                const FMeshBatch& MeshBatch = Collector.GetMeshBatches().front();
                const FMeshPassPipeline Pipeline;
                const FMeshPassMask PassMask = Pipeline.ComputePassMask(MeshBatch);
                Test.Expect(MeshBatch.Vertices.size() == 3, "Triangle MeshBatch가 정점 세 개를 참조해야 한다.");
                Test.Expect(NearlyEqual(MeshBatch.LocalToWorld.M[3][0], 300.0f), "MeshBatch가 Proxy의 World Transform을 복사해야 한다.");
                Test.Expect(PassMask.Contains(EMeshPass::Opaque), "Opaque Material Batch가 Opaque Pass 후보여야 한다.");
            }

            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.VisibilitySkipsBatchWithoutRemovingProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "TriangleVisibilityWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UTriangleComponent* Triangle =
                Actor->AddComponent<UTriangleComponent>("Triangle");
            Triangle->SetVisibility(false);

            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Collector);

            Test.Expect(Collector.Num() == 0, "Invisible Proxy는 이번 프레임의 MeshBatch를 제출하면 안 된다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "Visibility Culling이 Proxy를 Scene에서 제거하면 안 된다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.RegistersPrimitiveProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "RegisterProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UPrimitiveComponent* Primitive =
                Actor->AddComponent<UPrimitiveComponent>("Primitive");
            const FPrimitiveSceneHandle Handle = Primitive->GetPrimitiveSceneHandle();

            Test.Expect(Handle.IsSet(), "등록된 Primitive가 Scene Handle을 보관해야 한다.");
            Test.Expect(World->GetScene()->ResolvePrimitive(Handle) != nullptr, "Scene Handle이 등록된 Proxy를 해석해야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "World Scene이 Proxy 하나를 소유해야 한다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.ExposesReadOnlyProxyAccess",
        [](FTestContext& Test)
        {
            FScene Scene;
            const FPrimitiveSceneHandle Handle = Scene.AddPrimitive(MakeProxy());
            const FPrimitiveSceneProxy* ResolvedProxy = Scene.ResolvePrimitive(Handle);
            std::size_t VisitCount = 0;
            const FPrimitiveSceneProxy* VisitedProxy = nullptr;

            Scene.ForEachPrimitive(
                [&VisitCount, &VisitedProxy](const FPrimitiveSceneProxy& Proxy)
                {
                    ++VisitCount;
                    VisitedProxy = &Proxy;
                });

            Test.Expect(VisitCount == 1, "등록된 Proxy만 한 번 순회해야 한다.");
            Test.Expect(VisitedProxy == ResolvedProxy, "순회가 Resolve와 같은 읽기 전용 Proxy를 제공해야 한다.");
            Scene.RemovePrimitive(Handle);
        });

    Runner.Add(
        "RenderScene.PropagatesFlags",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "FlagsWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UPrimitiveComponent* Primitive =
                Actor->AddComponent<UPrimitiveComponent>("Primitive");
            const FPrimitiveSceneProxy* Proxy = World->GetScene()->ResolvePrimitive(
                Primitive->GetPrimitiveSceneHandle());

            Primitive->SetVisibility(false);
            Primitive->SetCastShadow(false);

            Test.Expect(Proxy != nullptr && !Proxy->IsVisible(), "Visibility 변경이 Proxy에 동기 반영되어야 한다.");
            Test.Expect(Proxy != nullptr && !Proxy->CastsShadow(), "Cast Shadow 변경이 Proxy에 동기 반영되어야 한다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.PropagatesTransformAndBounds",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "TransformProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            USceneComponent* Root = Actor->AddComponent<USceneComponent>("Root");
            UPrimitiveComponent* Primitive =
                Actor->AddComponent<UPrimitiveComponent>("Primitive");
            Primitive->AttachToComponent(Root);
            const FPrimitiveSceneProxy* Proxy = World->GetScene()->ResolvePrimitive(
                Primitive->GetPrimitiveSceneHandle());

            FTransform RootTransform;
            RootTransform.Translation = {10.0f, 0.0f, 0.0f};
            Root->SetRelativeTransform(RootTransform);
            FTransform PrimitiveTransform;
            PrimitiveTransform.Translation = {5.0f, 0.0f, 0.0f};
            Primitive->SetRelativeTransform(PrimitiveTransform);
            Primitive->SetLocalBounds({{-1.0f, -1.0f, -1.0f}, {1.0f, 1.0f, 1.0f}});

            Test.Expect(Proxy != nullptr && NearlyEqual(Proxy->GetLocalToWorld().M[3][0], 15.0f), "합성된 World Transform이 Proxy에 반영되어야 한다.");
            Test.Expect(Proxy != nullptr && NearlyEqual(Proxy->GetWorldBounds().Min.X, 14.0f), "World Bounds 최솟값이 Proxy에 반영되어야 한다.");
            Test.Expect(Proxy != nullptr && NearlyEqual(Proxy->GetWorldBounds().Max.X, 16.0f), "World Bounds 최댓값이 Proxy에 반영되어야 한다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.RemoveInvalidatesHandle",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "RemoveProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UPrimitiveComponent* Primitive =
                Actor->AddComponent<UPrimitiveComponent>("Primitive");
            const FPrimitiveSceneHandle Handle = Primitive->GetPrimitiveSceneHandle();

            Test.Expect(Actor->DestroyComponent(Primitive), "Primitive 파괴 요청이 성공해야 한다.");
            Test.Expect(World->GetScene()->ResolvePrimitive(Handle) == nullptr, "제거된 Handle은 즉시 무효가 되어야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 0, "Scene이 제거된 Proxy를 소유하면 안 된다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.ReusedSlotChangesGeneration",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "ReuseProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UPrimitiveComponent* Original =
                Actor->AddComponent<UPrimitiveComponent>("Original");
            const FPrimitiveSceneHandle OriginalHandle = Original->GetPrimitiveSceneHandle();
            Actor->DestroyComponent(Original);
            UPrimitiveComponent* Replacement =
                Actor->AddComponent<UPrimitiveComponent>("Replacement");
            const FPrimitiveSceneHandle ReplacementHandle = Replacement->GetPrimitiveSceneHandle();

            Test.Expect(ReplacementHandle.Index == OriginalHandle.Index, "해제된 Scene 슬롯을 재사용해야 한다.");
            Test.Expect(ReplacementHandle.Generation != OriginalHandle.Generation, "재사용된 Scene 슬롯은 새로운 Generation을 받아야 한다.");
            Test.Expect(World->GetScene()->ResolvePrimitive(OriginalHandle) == nullptr, "이전 Generation으로 새 Proxy를 해석하면 안 된다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.InvalidHandleCannotUpdateOrRemove",
        [](FTestContext& Test)
        {
            FScene Scene;
            const FPrimitiveSceneHandle Handle = Scene.AddPrimitive(MakeProxy());
            Scene.RemovePrimitive(Handle);

            Test.Expect(!Scene.UpdatePrimitiveTransform(Handle, {}), "제거된 Handle로 Transform을 갱신하면 안 된다.");
            Test.Expect(!Scene.UpdatePrimitiveBounds(Handle, {}), "제거된 Handle로 Bounds를 갱신하면 안 된다.");
            Test.Expect(!Scene.UpdatePrimitiveFlags(Handle, {}), "제거된 Handle로 Flags를 갱신하면 안 된다.");
            Test.Expect(!Scene.RemovePrimitive(Handle), "제거된 Handle을 다시 제거하면 안 된다.");
        });

    Runner.Add(
        "RenderScene.ActorDestroyRemovesProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "ActorDestroyProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            [[maybe_unused]] UPrimitiveComponent* Primitive =
                Actor->AddComponent<UPrimitiveComponent>("Primitive");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 1, "Actor 파괴 전에 Proxy가 등록되어 있어야 한다.");

            DestroyObject(Actor);
            FlushPendingDestroyObjects();

            Test.Expect(World->GetScene()->GetPrimitiveCount() == 0, "Actor 직접 파괴가 Component Proxy를 제거해야 한다.");
            DestroyTestWorld(World);
        });

    Runner.Add(
        "RenderScene.WorldDestroyRemovesProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "WorldDestroyProxyWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            [[maybe_unused]] UProxyTrackingPrimitiveComponent* Primitive =
                Actor->AddComponent<UProxyTrackingPrimitiveComponent>("Primitive");
            UProxyTrackingPrimitiveComponent::ResetUnregisterObservation(World);

            DestroyObject(World);
            FlushPendingDestroyObjects();

            Test.Expect(UProxyTrackingPrimitiveComponent::ObservedExpectedWorld(), "World 파괴 중에도 Proxy 제거에 등록 World를 사용해야 한다.");
            Test.Expect(UProxyTrackingPrimitiveComponent::GetPrimitiveCountBeforeUnregister() == 1, "OnUnregister 진입 전 Proxy가 Scene에 있어야 한다.");
            Test.Expect(UProxyTrackingPrimitiveComponent::GetPrimitiveCountAfterUnregister() == 0, "OnUnregister가 World 해제 전에 Proxy를 제거해야 한다.");
        });

    Runner.Add(
        "RenderScene.FrustumClassifiesBoxes",
        [](FTestContext& Test)
        {
            const FFrustum Frustum = MakeForwardXView().CreateFrustum();

            Test.Expect(Frustum.IntersectsBox(BoxAround({100.0f, 0.0f, 0.0f}, 10.0f)), "시야 중앙의 상자는 안쪽이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({-100.0f, 0.0f, 0.0f}, 10.0f)), "카메라 뒤의 상자는 바깥이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({2000.0f, 0.0f, 0.0f}, 10.0f)), "Far 평면 너머의 상자는 바깥이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({100.0f, 500.0f, 0.0f}, 10.0f)), "오른쪽 시야 밖의 상자는 바깥이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({100.0f, -500.0f, 0.0f}, 10.0f)), "왼쪽 시야 밖의 상자는 바깥이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({100.0f, 0.0f, 500.0f}, 10.0f)), "위쪽 시야 밖의 상자는 바깥이어야 한다.");
            Test.Expect(!Frustum.IntersectsBox(BoxAround({100.0f, 0.0f, -500.0f}, 10.0f)), "아래쪽 시야 밖의 상자는 바깥이어야 한다.");
            Test.Expect(Frustum.IntersectsBox(BoxAround({100.0f, 105.0f, 0.0f}, 10.0f)), "경계를 걸친 상자는 안쪽으로 판정해야 한다.");
            Test.Expect(Frustum.IntersectsBox(BoxAround({0.0f, 0.0f, 0.0f}, 5.0f)), "Near 평면을 가로지르는 상자는 안쪽이어야 한다.");
            Test.Expect(Frustum.IntersectsBox({{-10000.0f, -10000.0f, -10000.0f}, {10000.0f, 10000.0f, 10000.0f}}), "절두체를 완전히 감싼 상자는 안쪽이어야 한다.");
        });

    Runner.Add(
        "RenderScene.FrustumBoundaryIsInclusive",
        [](FTestContext& Test)
        {
            const FFrustum Frustum = MakeForwardXView().CreateFrustum();

            // 90도 FOV에서 X=100 단면의 오른쪽 경계는 Y=100이다. 경계 위의 점은 안쪽이다.
            Test.Expect(Frustum.IntersectsPoint({100.0f, 100.0f, 0.0f}), "경계 위의 점은 안쪽이어야 한다.");
            Test.Expect(!Frustum.IntersectsPoint({100.0f, 100.5f, 0.0f}), "경계 바로 밖의 점은 바깥이어야 한다.");
            Test.Expect(Frustum.IntersectsPoint({1.0f, 0.0f, 0.0f}), "Near 평면 위의 점은 안쪽이어야 한다.");
            Test.Expect(!Frustum.IntersectsPoint({0.5f, 0.0f, 0.0f}), "Near 평면 앞쪽의 점은 바깥이어야 한다.");
            Test.Expect(Frustum.IntersectsBox({{100.0f, 100.0f, 0.0f}, {110.0f, 110.0f, 0.0f}}), "경계에 접하는 상자는 안쪽이어야 한다.");
        });

    Runner.Add(
        "RenderScene.FrustumRespectsAspectRatio",
        [](FTestContext& Test)
        {
            // Aspect 2이면 X=100 단면의 수평 한계는 Y=200, 수직 한계는 Z=100이다.
            const FFrustum Wide = MakeForwardXView(2.0f).CreateFrustum();
            const FFrustum Narrow = MakeForwardXView(0.5f).CreateFrustum();

            Test.Expect(Wide.IntersectsPoint({100.0f, 150.0f, 0.0f}), "넓은 Aspect의 수평 한계 안쪽 점은 안쪽이어야 한다.");
            Test.Expect(!Wide.IntersectsPoint({100.0f, 250.0f, 0.0f}), "넓은 Aspect의 수평 한계 밖 점은 바깥이어야 한다.");
            Test.Expect(!Wide.IntersectsPoint({100.0f, 0.0f, 150.0f}), "Aspect는 수직 한계를 바꾸면 안 된다.");
            Test.Expect(!Narrow.IntersectsPoint({100.0f, 80.0f, 0.0f}), "좁은 Aspect의 수평 한계(Y=50) 밖 점은 바깥이어야 한다.");
        });

    Runner.Add(
        "RenderScene.FrustumSkipsOffscreenBatchWithoutRemovingProxy",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "FrustumCullWorld");
            AActor* Actor = World->SpawnActor<AActor>("Actor");
            UTriangleComponent* Visible = Actor->AddComponent<UTriangleComponent>("Visible");
            UTriangleComponent* Behind = Actor->AddComponent<UTriangleComponent>("Behind");
            UTriangleComponent* Hidden = Actor->AddComponent<UTriangleComponent>("Hidden");
            FTransform Transform;
            Transform.Translation = {300.0f, 0.0f, 0.0f};
            Visible->SetRelativeTransform(Transform);
            Transform.Translation = {-300.0f, 0.0f, 0.0f};
            Behind->SetRelativeTransform(Transform);
            Transform.Translation = {300.0f, 0.0f, 0.0f};
            Hidden->SetRelativeTransform(Transform);
            Hidden->SetVisibility(false);

            const FFrustum Frustum = MakeForwardXView().CreateFrustum();
            FMeshBatchCollector Collector;
            GatherVisibleMeshBatches(*World->GetScene(), Frustum, Collector);

            Test.Expect(Collector.Num() == 1, "화면 안의 Visible Proxy 하나만 MeshBatch를 제출해야 한다.");
            Test.Expect(World->GetScene()->GetPrimitiveCount() == 3, "Frustum Culling이 Proxy를 Scene에서 제거하면 안 된다.");

            // 카메라가 돌아서면 같은 Proxy가 다음 수집에서 다시 보여야 한다.
            FSceneView Turned = MakeForwardXView();
            Turned.ViewMatrix.M[0][2] = -1.0f;
            Turned.ViewMatrix.M[1][0] = -1.0f;
            FMeshBatchCollector TurnedCollector;
            GatherVisibleMeshBatches(*World->GetScene(), Turned.CreateFrustum(), TurnedCollector);
            Test.Expect(TurnedCollector.Num() == 1 && World->GetScene()->GetPrimitiveCount() == 3, "컬링은 프레임별 결과이며 다음 View에서 제외 대상이 달라질 수 있어야 한다.");

            DestroyTestWorld(World);
        });
}
