#include "Runtime/Engine/Actor.h"

#include "Runtime/Engine/Components/ActorComponent.h"
#include "Runtime/Engine/Components/SceneComponent.h"
#include "Runtime/Engine/World.h"

#include <algorithm>

AActor::AActor(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
}

AActor::~AActor() = default;

UWorld* AActor::GetWorld() const
{
    UWorld* World = Cast<UWorld>(GetOuter());
    return IsValid(World) ? World : nullptr;
}

bool AActor::DestroyComponent(UActorComponent* Component)
{
    if (!IsValid(Component) || !OwnsComponent(Component))
    {
        return false;
    }

    const TWeakObjectPtr<UActorComponent> ComponentRef(Component);
    if (RootComponent.GetHandle() == ComponentRef.GetHandle())
    {
        RootComponent.Reset();
    }

    if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
    {
        const std::vector<USceneComponent*> Children = SceneComponent->GetAttachChildren();
        for (USceneComponent* Child : Children)
        {
            Child->DetachFromParent();
        }
        SceneComponent->DetachFromParent();
    }

    Component->UnregisterComponent();
    std::erase(OwnedComponents, ComponentRef);
    DestroyingComponents.push_back(ComponentRef);
    DestroyObject(Component);
    return true;
}

std::vector<UActorComponent*> AActor::GetComponents() const
{
    std::vector<UActorComponent*> Result;
    Result.reserve(OwnedComponents.size());
    for (const TWeakObjectPtr<UActorComponent>& ComponentRef : OwnedComponents)
    {
        if (UActorComponent* Component = ComponentRef.Get())
        {
            Result.push_back(Component);
        }
    }
    return Result;
}

bool AActor::SetRootComponent(USceneComponent* Component)
{
    if (Component == nullptr)
    {
        RootComponent.Reset();
        return true;
    }

    if (!OwnsComponent(Component))
    {
        return false;
    }

    Component->DetachFromParent();
    RootComponent = Component;
    return true;
}

USceneComponent* AActor::GetRootComponent() const
{
    return RootComponent.Get();
}

bool AActor::HasBegunPlay() const
{
    return bHasBegunPlay;
}

void AActor::BeginPlay()
{
}

void AActor::Tick(float)
{
}

void AActor::EndPlay()
{
}

void AActor::BeginDestroy()
{
    RouteActorDestroyed();
    Super::BeginDestroy();
}

bool AActor::IsReadyForFinishDestroy() const
{
    if (!Super::IsReadyForFinishDestroy())
    {
        return false;
    }

    const auto IsStillAllocated = [](const TWeakObjectPtr<UActorComponent>& ComponentRef)
    {
        return ComponentRef.IsAllocated();
    };
    return std::ranges::none_of(OwnedComponents, IsStillAllocated)
        && std::ranges::none_of(DestroyingComponents, IsStillAllocated);
}

bool AActor::AddOwnedComponent(UActorComponent* Component)
{
    if (!IsValid(Component)
        || Component->GetOuter() != this
        || OwnsComponent(Component))
    {
        return false;
    }

    Component->RegisterComponent(this);
    OwnedComponents.push_back(TWeakObjectPtr<UActorComponent>(Component));

    if (!RootComponent.GetHandle().IsSet())
    {
        if (USceneComponent* SceneComponent = Cast<USceneComponent>(Component))
        {
            RootComponent = SceneComponent;
        }
    }

    if (bHasBegunPlay)
    {
        Component->DispatchBeginPlay();
    }
    return true;
}

bool AActor::OwnsComponent(const UActorComponent* Component) const
{
    if (Component == nullptr)
    {
        return false;
    }
    return std::ranges::find(OwnedComponents, TWeakObjectPtr<UActorComponent>(Component)) != OwnedComponents.end();
}

void AActor::DispatchBeginPlay()
{
    if (bHasBegunPlay || bActorDestroyRouted)
    {
        return;
    }

    bHasBegunPlay = true;
    const std::vector<TWeakObjectPtr<UActorComponent>> ComponentSnapshot = OwnedComponents;
    for (const TWeakObjectPtr<UActorComponent>& ComponentRef : ComponentSnapshot)
    {
        if (UActorComponent* Component = ComponentRef.Get())
        {
            Component->DispatchBeginPlay();
        }
    }
    BeginPlay();
}

void AActor::DispatchTick(float DeltaSeconds)
{
    if (!bHasBegunPlay || bActorDestroyRouted)
    {
        return;
    }

    const std::vector<TWeakObjectPtr<UActorComponent>> ComponentSnapshot = OwnedComponents;
    Tick(DeltaSeconds);

    for (const TWeakObjectPtr<UActorComponent>& ComponentRef : ComponentSnapshot)
    {
        if (UActorComponent* Component = ComponentRef.Get())
        {
            Component->DispatchTick(DeltaSeconds);
        }
    }
}

void AActor::DispatchEndPlay()
{
    if (!bHasBegunPlay)
    {
        return;
    }

    const std::vector<TWeakObjectPtr<UActorComponent>> ComponentSnapshot = OwnedComponents;
    EndPlay();
    for (const TWeakObjectPtr<UActorComponent>& ComponentRef : ComponentSnapshot)
    {
        if (UActorComponent* Component = ComponentRef.Get())
        {
            Component->DispatchEndPlay();
        }
    }
    bHasBegunPlay = false;
}

void AActor::RouteActorDestroyed()
{
    if (bActorDestroyRouted)
    {
        return;
    }

    bActorDestroyRouted = true;
    DispatchEndPlay();

    const std::vector<TWeakObjectPtr<UActorComponent>> ComponentSnapshot = OwnedComponents;
    for (const TWeakObjectPtr<UActorComponent>& ComponentRef : ComponentSnapshot)
    {
        if (UActorComponent* Component = ComponentRef.Get())
        {
            Component->UnregisterComponent();
            DestroyObject(Component);
        }
    }
    DestroyingComponents.insert(
        DestroyingComponents.end(),
        OwnedComponents.begin(),
        OwnedComponents.end());
    OwnedComponents.clear();
    RootComponent.Reset();
}
