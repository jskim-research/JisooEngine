#pragma once

#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/CoreUObject/ObjectHandle.h"

#include <cstddef>
#include <type_traits>

/**
 * 대상의 생존을 보장하지 않고 타입 T로 조회하는 약한 UObject 참조.
 * 내부에는 FObjectHandle(Index + Serial)만 저장하므로 대상이 파괴 대기에 들어가거나
 * 슬롯이 재사용되면 Get()이 nullptr을 반환한다.
 *
 * T는 Get()을 호출하는 번역 단위에서만 완전한 타입이면 된다.
 * 호출자는 Get() 결과를 장기간 보관하지 말고 사용 시점마다 다시 조회해야 한다.
 */
template<typename T>
class TWeakObjectPtr final
{
public:
    TWeakObjectPtr() = default;
    TWeakObjectPtr(std::nullptr_t) {}

    /** Object의 Handle을 저장한다. nullptr이면 빈 참조가 된다. */
    TWeakObjectPtr(const T* Object)
        : Handle(Object != nullptr ? Object->GetHandle() : FObjectHandle{})
    {
    }

    /** 파생 타입의 약한 참조를 기반 타입 참조로 변환한다. 업캐스트만 허용한다. */
    template<typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    TWeakObjectPtr(const TWeakObjectPtr<U>& Other)
        : Handle(Other.GetHandle())
    {
    }

    /**
     * Handle로 참조를 만든다. 대상의 실제 타입이 T가 아니면 Get()이 nullptr을 반환한다.
     * 저장된 Handle을 다시 타입 참조로 복원할 때 쓴다.
     */
    explicit TWeakObjectPtr(FObjectHandle InHandle)
        : Handle(InHandle)
    {
    }

    /** 대상이 Alive이고 실제 타입이 T 또는 그 파생일 때만 반환한다. 아니면 nullptr이다. */
    [[nodiscard]] T* Get() const
    {
        static_assert(std::is_base_of_v<UObject, T>, "TWeakObjectPtr의 대상은 UObject 파생 타입이어야 한다.");
        return Cast<T>(ResolveObject(Handle));
    }

    /** Get()이 nullptr이 아닌지 확인한다. 타입 불일치도 false다. */
    [[nodiscard]] bool IsValid() const
    {
        return Get() != nullptr;
    }

    /**
     * 파괴 대기나 소멸 중이어도 대상 메모리 슬롯이 아직 할당되어 있는지 확인한다.
     * 소유자가 자식의 메모리 해제를 기다릴 때만 사용한다.
     */
    [[nodiscard]] bool IsAllocated() const
    {
        return IsObjectAllocated(Handle);
    }

    [[nodiscard]] FObjectHandle GetHandle() const
    {
        return Handle;
    }

    void Reset()
    {
        Handle = {};
    }

    [[nodiscard]] T* operator->() const
    {
        return Get();
    }

    [[nodiscard]] T& operator*() const
    {
        return *Get();
    }

    [[nodiscard]] explicit operator bool() const
    {
        return IsValid();
    }

    /** Handle이 같으면 같은 참조로 본다. 두 참조가 모두 해석 불가여도 Handle이 다르면 다르다. */
    friend bool operator==(const TWeakObjectPtr&, const TWeakObjectPtr&) = default;

private:
    FObjectHandle Handle;
};
