#pragma once

#include "Runtime/CoreUObject/Object.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/CoreUObject/WeakObjectPtr.h"

#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <memory>

#include "Runtime/Engine/World.generated.h"

class AActor;
class FScene;

UCLASS()
/**
 * Actor의 생성·삭제·시작·종료와 프레임 Tick을 관리하는 Game Scene 컨테이너다.
 * Tick 도중 생성된 Actor는 다음 프레임부터 Tick하며 파괴 요청된 Actor는 즉시 순회에서 제외한다.
 */
class UWorld : public UObject
{
    GENERATED_BODY()

public:
    /**
     * 이 World에 Actor를 생성한다.
     * World가 Alive가 아니거나(PendingDestroy 이후) 파괴 전파가 시작됐다면 아무것도 생성하지 않고 nullptr을 반환한다.
     */
    template<typename TActor>
    [[nodiscard]] TActor* SpawnActor(std::string Name = {})
    {
        static_assert(std::is_base_of_v<AActor, TActor>);

        if (!CanAcceptActors())
        {
            return nullptr;
        }

        TActor* Actor = NewObject<TActor>(this, std::move(Name));
        AddActor(Actor);
        return Actor;
    }

    /** 소유한 Actor를 즉시 Tick 컨테이너에서 제외하고 실제 메모리 해제를 예약한다. */
    bool DestroyActor(AActor* Actor);

    [[nodiscard]] std::vector<AActor*> GetActors() const;
    [[nodiscard]] FScene* GetScene();
    [[nodiscard]] const FScene* GetScene() const;
    [[nodiscard]] bool HasBegunPlay() const;

    /** 파괴 중인 World에서는 시작하지 않는다. */
    void BeginPlay();
    void Tick(float DeltaSeconds);
    void EndPlay();

    void BeginDestroy() override;
    [[nodiscard]] bool IsReadyForFinishDestroy() const override;

protected:
    explicit UWorld(const FObjectInitializer& ObjectInitializer);
    ~UWorld() override;

private:
    /** Alive이며 파괴 전파가 시작되지 않은 World만 Actor 생성과 BeginPlay를 허용한다. */
    [[nodiscard]] bool CanAcceptActors() const;
    void AddActor(AActor* Actor);
    void RouteWorldDestroyed();

    std::vector<TWeakObjectPtr<AActor>> Actors;
    std::vector<TWeakObjectPtr<AActor>> DestroyingActors;
    std::unique_ptr<FScene> Scene;
    bool bHasBegunPlay = false;
    bool bWorldDestroyRouted = false;
};
