#include "Editor/UI/WorldOutlinerActions.h"

#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/PrimitiveComponent.h"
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

AActor* DuplicateActor(UWorld* World, const AActor* Source)
{
    if (!IsValid(World) || Source == nullptr)
    {
        return nullptr;
    }

    const UTriangleComponent* SourceTriangle = Source->GetComponentByClass<UTriangleComponent>();
    if (SourceTriangle == nullptr)
    {
        return nullptr;
    }

    const FTransform Transform = SourceTriangle->GetRelativeTransform();
    const FLinearColor Color = SourceTriangle->GetColor();
    AActor* Copy = SpawnTriangleActor(World, Source->GetName() + "_Copy", Transform.Translation, Color);
    if (Copy == nullptr)
    {
        return nullptr;
    }

    // Spawn은 위치만 적용하므로 회전·스케일은 별도로 복사한다.
    Copy->GetComponentByClass<UTriangleComponent>()->SetRelativeTransform(Transform);
    return Copy;
}

bool SetActorVisible(AActor* Actor, bool bVisible)
{
    if (Actor == nullptr)
    {
        return false;
    }

    bool bChanged = false;
    for (UActorComponent* Component : Actor->GetComponents())
    {
        if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
        {
            Primitive->SetVisibility(bVisible);
            bChanged = true;
        }
    }
    return bChanged;
}

bool IsActorVisible(const AActor* Actor)
{
    if (Actor == nullptr)
    {
        return false;
    }

    for (UActorComponent* Component : Actor->GetComponents())
    {
        const UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component);
        if (Primitive != nullptr && Primitive->IsVisible())
        {
            return true;
        }
    }
    return false;
}

EShortcutAction ResolveShortcut(bool bDeletePressed, bool bCtrlDPressed, bool bTextInputActive)
{
    if (bTextInputActive)
    {
        return EShortcutAction::None;
    }
    if (bDeletePressed)
    {
        return EShortcutAction::Delete;
    }
    return bCtrlDPressed ? EShortcutAction::Duplicate : EShortcutAction::None;
}
}
