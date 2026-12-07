#include "Editor/UI/WorldOutlinerActions.h"

#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/TriangleComponent.h"
#include "Runtime/Engine/World.h"

#include <utility>

namespace WorldOutlinerActions
{
AActor* SpawnTriangleActor(
    UWorld* World,
    std::string Name,
    const FVector& Location,
    const FLinearColor& Color)
{
    if (!IsValid(World))
    {
        return nullptr;
    }

    if (Name.empty())
    {
        Name = "TriangleActor";
    }

    AActor* Actor = World->SpawnActor<AActor>(std::move(Name));
    if (Actor == nullptr)
    {
        return nullptr;
    }

    UTriangleComponent* Triangle = Actor->AddComponent<UTriangleComponent>("Triangle");
    if (Triangle == nullptr)
    {
        World->DestroyActor(Actor);
        return nullptr;
    }

    // AddComponent가 곧바로 등록하므로 색은 Proxy 재생성으로, 위치는 변환 갱신 경로로 반영된다.
    Triangle->SetColor(Color);
    FTransform Transform;
    Transform.Translation = Location;
    Triangle->SetRelativeTransform(Transform);
    return Actor;
}

bool DestroyActor(UWorld* World, AActor* Actor)
{
    return IsValid(World) && World->DestroyActor(Actor);
}
}
