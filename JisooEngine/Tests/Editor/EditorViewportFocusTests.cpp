#include "Framework/TestRunner.h"

#include "Editor/Viewport/EditorViewportClient.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/SceneComponent.h"
#include "Runtime/Engine/Components/TriangleComponent.h"
#include "Runtime/Engine/World.h"

#include <cmath>
#include <numbers>
#include <optional>

namespace
{
    bool NearlyEqual(float Left, float Right)
    {
        return std::abs(Left - Right) <= 0.01f;
    }

    bool SameVector(const FVector& Left, const FVector& Right)
    {
        return NearlyEqual(Left.X, Right.X) && NearlyEqual(Left.Y, Right.Y) &&
            NearlyEqual(Left.Z, Right.Z);
    }

    float Distance(const FVector& Left, const FVector& Right)
    {
        const FVector Delta = Left - Right;
        return std::sqrt(Delta.X * Delta.X + Delta.Y * Delta.Y + Delta.Z * Delta.Z);
    }

    FTransform AtLocation(const FVector& Location)
    {
        FTransform Transform;
        Transform.Translation = Location;
        return Transform;
    }

    constexpr float Fov = 60.0f;
}

void RegisterEditorViewportFocusTests(FTestRunner& Runner)
{
    Runner.Add(
        "EditorViewportFocus.PlacesCameraBehindCenterAlongForward",
        [](FTestContext& Test)
        {
            const FBox Bounds{{90.0f, 180.0f, 270.0f}, {110.0f, 220.0f, 330.0f}};
            const FVector Center{100.0f, 200.0f, 300.0f};
            const FVector Forward{0.6f, 0.0f, -0.8f};

            const FVector Position =
                FEditorViewportClient::ComputeFocusCameraPosition(Bounds, Forward, Fov);
            const float CameraDistance = Distance(Center, Position);

            Test.Expect(SameVector(Position + Forward * CameraDistance, Center), "중심이 시선 축 위, 카메라 앞에 있어야 한다.");
        });

    Runner.Add(
        "EditorViewportFocus.DistanceIsProportionalToRadius",
        [](FTestContext& Test)
        {
            const FVector Forward{1.0f, 0.0f, 0.0f};
            const FBox Small{{-100.0f, -100.0f, -100.0f}, {100.0f, 100.0f, 100.0f}};
            const FBox Large{{-300.0f, -300.0f, -300.0f}, {300.0f, 300.0f, 300.0f}};

            const float SmallDistance = Distance(
                {}, FEditorViewportClient::ComputeFocusCameraPosition(Small, Forward, Fov));
            const float LargeDistance = Distance(
                {}, FEditorViewportClient::ComputeFocusCameraPosition(Large, Forward, Fov));
            const float SmallRadius = 100.0f * std::sqrt(3.0f);
            const float FitDistance =
                SmallRadius / std::sin(Fov * std::numbers::pi_v<float> / 360.0f);

            Test.Expect(NearlyEqual(LargeDistance, SmallDistance * 3.0f), "거리는 경계구 반지름에 비례해야 한다.");
            Test.Expect(SmallDistance >= FitDistance, "경계구 전체가 수직 시야 안에 들어와야 한다.");
        });

    Runner.Add(
        "EditorViewportFocus.DegenerateBoundsKeepMinimumDistance",
        [](FTestContext& Test)
        {
            const FVector Point{10.0f, 20.0f, 30.0f};
            const FVector Position = FEditorViewportClient::ComputeFocusCameraPosition(
                {Point, Point}, {1.0f, 0.0f, 0.0f}, Fov);
            const float CameraDistance = Distance(Point, Position);

            Test.Expect(std::isfinite(CameraDistance), "크기 0 Bounds에서도 위치가 유한해야 한다.");
            Test.Expect(CameraDistance >= 25.0f && Position.X < Point.X, "대상에서 최소 거리만큼 뒤에 있어야 한다.");
        });

    Runner.Add(
        "EditorViewportFocus.TranslatesWithBounds",
        [](FTestContext& Test)
        {
            const FVector Forward{0.0f, 1.0f, 0.0f};
            const FVector Offset{500.0f, -250.0f, 125.0f};
            const FBox Bounds{{-10.0f, -20.0f, -30.0f}, {10.0f, 20.0f, 30.0f}};

            const FVector Before =
                FEditorViewportClient::ComputeFocusCameraPosition(Bounds, Forward, Fov);
            const FVector After = FEditorViewportClient::ComputeFocusCameraPosition(
                {Bounds.Min + Offset, Bounds.Max + Offset}, Forward, Fov);

            Test.Expect(SameVector(After, Before + Offset), "Bounds를 옮긴 만큼 카메라도 옮겨져야 한다.");
        });

    Runner.Add(
        "EditorViewportFocus.ActorBoundsUnitePrimitivesOrFallBackToRoot",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "FocusWorld");

            AActor* Empty = World->SpawnActor<AActor>("Empty");
            Test.Expect(!FEditorViewportClient::ComputeActorFocusBounds(*Empty), "Component가 없으면 Bounds가 없어야 한다.");

            AActor* RootOnly = World->SpawnActor<AActor>("RootOnly");
            USceneComponent* Root = RootOnly->AddComponent<USceneComponent>("Root");
            RootOnly->SetRootComponent(Root);
            Root->SetRelativeTransform(AtLocation({100.0f, 200.0f, 300.0f}));
            const std::optional<FBox> Fallback =
                FEditorViewportClient::ComputeActorFocusBounds(*RootOnly);
            Test.Expect(
                Fallback && SameVector((Fallback->Min + Fallback->Max) * 0.5f, {100.0f, 200.0f, 300.0f}),
                "Primitive가 없으면 Root 위치가 중심이어야 한다.");

            AActor* Pair = World->SpawnActor<AActor>("Pair");
            UTriangleComponent* First = Pair->AddComponent<UTriangleComponent>("First");
            UTriangleComponent* Second = Pair->AddComponent<UTriangleComponent>("Second");
            Pair->SetRootComponent(First);
            Second->SetRelativeTransform(AtLocation({200.0f, -300.0f, 0.0f}));
            const std::optional<FBox> United = FEditorViewportClient::ComputeActorFocusBounds(*Pair);
            Test.Expect(
                United && SameVector(United->Min, {-1.0f, -350.0f, -50.0f}) &&
                    SameVector(United->Max, {201.0f, 50.0f, 50.0f}),
                "모든 Primitive World Bounds의 합집합이어야 한다.");

            DestroyObject(World);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "EditorViewportFocus.FocusOnBoundsUsesClientProjectionFov",
        [](FTestContext& Test)
        {
            const FBox Bounds{{-100.0f, -100.0f, -100.0f}, {100.0f, 100.0f, 100.0f}};

            FEditorViewportClient Client;
            Client.FocusOnBounds(Bounds);

            Test.Expect(
                SameVector(
                    Client.GetCameraPosition(),
                    FEditorViewportClient::ComputeFocusCameraPosition(
                        Bounds, {1.0f, 0.0f, 0.0f}, Client.GetVerticalFieldOfViewDegrees())),
                "포커스 거리는 Client의 투영 FOV로 계산해야 한다.");
        });

    Runner.Add(
        "EditorViewportFocus.FocusOnActorMovesCameraAndKeepsRotation",
        [](FTestContext& Test)
        {
            UWorld* World = NewObject<UWorld>(nullptr, "FocusClientWorld");
            AActor* Actor = World->SpawnActor<AActor>("Target");
            UTriangleComponent* Triangle = Actor->AddComponent<UTriangleComponent>("Triangle");
            Actor->SetRootComponent(Triangle);
            Triangle->SetRelativeTransform(AtLocation({300.0f, 400.0f, 0.0f}));

            FEditorViewportClient Client;
            Client.SetCameraRotationDegrees(0.0f, 90.0f);
            Test.Expect(Client.FocusOnActor(*Actor), "Bounds가 있는 Actor는 포커스해야 한다.");

            const FVector& Position = Client.GetCameraPosition();
            Test.Expect(
                NearlyEqual(Position.X, 300.0f) && NearlyEqual(Position.Z, 0.0f) && Position.Y < 400.0f,
                "+Y를 보는 카메라는 대상의 -Y 쪽에 있어야 한다.");
            Test.Expect(
                Client.GetCameraPitchDegrees() == 0.0f && Client.GetCameraYawDegrees() == 90.0f,
                "회전은 바뀌지 않아야 한다.");

            AActor* Empty = World->SpawnActor<AActor>("Empty");
            const FVector Before = Position;
            Test.Expect(!Client.FocusOnActor(*Empty), "Bounds가 없으면 false여야 한다.");
            Test.Expect(SameVector(Client.GetCameraPosition(), Before), "Bounds가 없으면 카메라를 두어야 한다.");

            DestroyObject(World);
            FlushPendingDestroyObjects();
        });
}
