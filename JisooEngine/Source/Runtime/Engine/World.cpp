#include "Runtime/Engine/World.h"

#include "Runtime/Engine/Actor.h"
#include "Runtime/Render/Scene/Scene.h"

#include <algorithm>

UWorld::UWorld(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
    , Scene(std::make_unique<FScene>())
{
}

UWorld::~UWorld() = default;

bool UWorld::DestroyActor(AActor* Actor)
{
    if (!IsValid(Actor))
    {
        return false;
    }

    const TWeakObjectPtr<AActor> ActorRef(Actor);
    const auto ActorIterator = std::ranges::find(Actors, ActorRef);
    if (ActorIterator == Actors.end())
    {
        return false;
    }

    Actors.erase(ActorIterator);
    DestroyingActors.push_back(ActorRef);
    Actor->RouteActorDestroyed();
    DestroyObject(Actor);
    return true;
}

std::vector<AActor*> UWorld::GetActors() const
{
    std::vector<AActor*> Result;
    Result.reserve(Actors.size());
    for (const TWeakObjectPtr<AActor>& ActorRef : Actors)
    {
        if (AActor* Actor = ActorRef.Get())
        {
            Result.push_back(Actor);
        }
    }
    return Result;
}

FScene* UWorld::GetScene()
{
    return Scene.get();
}

const FScene* UWorld::GetScene() const
{
    return Scene.get();
}

bool UWorld::HasBegunPlay() const
{
    return bHasBegunPlay;
}

void UWorld::BeginPlay()
{
    if (bHasBegunPlay || !CanAcceptActors())
    {
        return;
    }

    bHasBegunPlay = true;
    const std::vector<TWeakObjectPtr<AActor>> ActorSnapshot = Actors;
    for (const TWeakObjectPtr<AActor>& ActorRef : ActorSnapshot)
    {
        if (AActor* Actor = ActorRef.Get())
        {
            Actor->DispatchBeginPlay();
        }
    }
}

void UWorld::Tick(float DeltaSeconds)
{
    if (!bHasBegunPlay || !CanAcceptActors())
    {
        return;
    }

    const std::vector<TWeakObjectPtr<AActor>> ActorSnapshot = Actors;
    for (const TWeakObjectPtr<AActor>& ActorRef : ActorSnapshot)
    {
        if (AActor* Actor = ActorRef.Get())
        {
            Actor->DispatchTick(DeltaSeconds);
        }
    }
}

void UWorld::EndPlay()
{
    if (!bHasBegunPlay)
    {
        return;
    }

    const std::vector<TWeakObjectPtr<AActor>> ActorSnapshot = Actors;
    for (const TWeakObjectPtr<AActor>& ActorRef : ActorSnapshot)
    {
        if (AActor* Actor = ActorRef.Get())
        {
            Actor->DispatchEndPlay();
        }
    }
    bHasBegunPlay = false;
}

void UWorld::BeginDestroy()
{
    RouteWorldDestroyed();
    Super::BeginDestroy();
}

bool UWorld::IsReadyForFinishDestroy() const
{
    if (!Super::IsReadyForFinishDestroy())
    {
        return false;
    }

    const auto IsStillAllocated = [](const TWeakObjectPtr<AActor>& ActorRef)
    {
        return ActorRef.IsAllocated();
    };
    return std::ranges::none_of(Actors, IsStillAllocated)
        && std::ranges::none_of(DestroyingActors, IsStillAllocated);
}

bool UWorld::CanAcceptActors() const
{
    return IsValid(this) && !bWorldDestroyRouted;
}

void UWorld::AddActor(AActor* Actor)
{
    if (!IsValid(Actor) || Actor->GetOuter() != this)
    {
        return;
    }

    Actors.push_back(TWeakObjectPtr<AActor>(Actor));
    if (bHasBegunPlay)
    {
        Actor->DispatchBeginPlay();
    }
}

void UWorld::RouteWorldDestroyed()
{
    if (bWorldDestroyRouted)
    {
        return;
    }

    bWorldDestroyRouted = true;
    EndPlay();

    const std::vector<TWeakObjectPtr<AActor>> ActorSnapshot = Actors;
    for (const TWeakObjectPtr<AActor>& ActorRef : ActorSnapshot)
    {
        if (AActor* Actor = ActorRef.Get())
        {
            Actor->RouteActorDestroyed();
            DestroyObject(Actor);
        }
    }
    DestroyingActors.insert(
        DestroyingActors.end(),
        Actors.begin(),
        Actors.end());
    Actors.clear();
}
