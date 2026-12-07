#include "Fixtures/TestObjectTypes.h"
#include "Framework/TestRunner.h"

#include "Runtime/CoreUObject/Class.h"
#include "Runtime/CoreUObject/ObjectGlobals.h"
#include "Runtime/CoreUObject/WeakObjectPtr.h"

void RegisterCoreUObjectTests(FTestRunner& Runner)
{
    Runner.Add(
        "CoreUObject.ObjectCarriesRuntimeIdentity",
        [](FTestContext& Test)
        {
            UObject* BaseObject = NewObject<UObject>(nullptr, "Base");
            ULifecycleTestObject* DerivedObject =
                NewObject<ULifecycleTestObject>(BaseObject, "Derived");

            Test.Expect(BaseObject->GetClass() == UObject::StaticClass(), "UObject의 런타임 Class가 일치해야 한다.");
            Test.Expect(
                DerivedObject->GetClass() == ULifecycleTestObject::StaticClass(),
                "파생 객체의 런타임 Class가 일치해야 한다.");
            Test.Expect(DerivedObject->GetOuter() == BaseObject, "생성 시 지정한 Outer가 보존되어야 한다.");
            Test.Expect(DerivedObject->GetPathName() == "Base.Derived", "객체 경로가 Outer 체인을 따라야 한다.");

            DestroyObject(DerivedObject);
            DestroyObject(BaseObject);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.CastFollowsClassHierarchy",
        [](FTestContext& Test)
        {
            UObject* BaseObject = NewObject<UObject>(nullptr, "Base");
            ULifecycleTestObject* DerivedObject =
                NewObject<ULifecycleTestObject>(nullptr, "Derived");

            Test.Expect(BaseObject->IsA(UObject::StaticClass()), "UObject는 자기 Class에 속해야 한다.");
            Test.Expect(!BaseObject->IsA(ULifecycleTestObject::StaticClass()), "기반 객체를 파생 Class로 판정하면 안 된다.");
            Test.Expect(DerivedObject->IsA(UObject::StaticClass()), "파생 객체는 기반 Class에 속해야 한다.");
            Test.Expect(Cast<ULifecycleTestObject>(BaseObject) == nullptr, "잘못된 Cast는 nullptr을 반환해야 한다.");
            Test.Expect(Cast<ULifecycleTestObject>(DerivedObject) == DerivedObject, "유효한 Cast는 같은 객체를 반환해야 한다.");

            DestroyObject(DerivedObject);
            DestroyObject(BaseObject);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.PendingDestroyStopsPublicResolve",
        [](FTestContext& Test)
        {
            ULifecycleTestObject* Object =
                NewObject<ULifecycleTestObject>(nullptr, "PendingDestroy");
            const FObjectHandle Handle = Object->GetHandle();

            Test.Expect(IsValid(Object), "새 객체는 공개 API에서 유효해야 한다.");
            Test.Expect(ResolveObject(Handle) == Object, "살아 있는 Handle은 객체로 해석되어야 한다.");
            DestroyObject(Object);
            Test.Expect(!IsValid(Object), "파괴 대기 객체는 즉시 유효하지 않아야 한다.");
            Test.Expect(ResolveObject(Handle) == nullptr, "파괴 대기 Handle은 공개 API에서 해석되지 않아야 한다.");

            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.DestroyHooksRunExactlyOnce",
        [](FTestContext& Test)
        {
            ULifecycleTestObject::ResetCounters();
            ULifecycleTestObject* Object =
                NewObject<ULifecycleTestObject>(nullptr, "DestroyHooks");

            DestroyObject(Object);
            DestroyObject(Object);
            FlushPendingDestroyObjects();

            Test.Expect(ULifecycleTestObject::GetBeginDestroyCount() == 1, "BeginDestroy는 한 번만 호출되어야 한다.");
            Test.Expect(ULifecycleTestObject::GetFinishDestroyCount() == 1, "FinishDestroy는 한 번만 호출되어야 한다.");
            Test.Expect(ULifecycleTestObject::GetDestructorCount() == 1, "소멸자는 한 번만 호출되어야 한다.");
        });

    Runner.Add(
        "CoreUObject.StaleHandleCannotResolveReusedSlot",
        [](FTestContext& Test)
        {
            ULifecycleTestObject* Original =
                NewObject<ULifecycleTestObject>(nullptr, "Original");
            const FObjectHandle OriginalHandle = Original->GetHandle();
            DestroyObject(Original);
            FlushPendingDestroyObjects();

            ULifecycleTestObject* Replacement =
                NewObject<ULifecycleTestObject>(nullptr, "Replacement");
            const FObjectHandle ReplacementHandle = Replacement->GetHandle();

            Test.Expect(ReplacementHandle.Index == OriginalHandle.Index, "해제된 슬롯을 재사용해야 한다.");
            Test.Expect(
                ReplacementHandle.SerialNumber != OriginalHandle.SerialNumber,
                "재사용된 슬롯은 새로운 Serial을 받아야 한다.");
            Test.Expect(ResolveObject(OriginalHandle) == nullptr, "이전 Serial로 새 객체를 해석하면 안 된다.");

            DestroyObject(Replacement);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.WeakPtrResolvesAliveObject",
        [](FTestContext& Test)
        {
            ULifecycleTestObject* Object =
                NewObject<ULifecycleTestObject>(nullptr, "WeakAlive");
            const TWeakObjectPtr<ULifecycleTestObject> Weak(Object);
            const TWeakObjectPtr<UObject> WeakBase = Weak;
            const TWeakObjectPtr<ULifecycleTestObject> Empty;

            Test.Expect(Weak.Get() == Object, "살아 있는 객체는 약한 참조로 해석되어야 한다.");
            Test.Expect(WeakBase.Get() == Object, "기반 타입으로 변환한 약한 참조도 같은 객체를 가리켜야 한다.");
            Test.Expect(Weak == TWeakObjectPtr<ULifecycleTestObject>(Object), "같은 객체의 약한 참조는 같아야 한다.");
            Test.Expect(Empty.Get() == nullptr && !Empty.IsValid(), "빈 약한 참조는 nullptr로 해석되어야 한다.");

            DestroyObject(Object);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.WeakPtrReturnsNullAfterDestroy",
        [](FTestContext& Test)
        {
            ULifecycleTestObject* Object =
                NewObject<ULifecycleTestObject>(nullptr, "WeakDestroy");
            TWeakObjectPtr<ULifecycleTestObject> Weak(Object);

            DestroyObject(Object);
            Test.Expect(Weak.Get() == nullptr, "파괴 대기 객체는 약한 참조로 해석되면 안 된다.");
            Test.Expect(Weak.IsAllocated(), "Flush 전에는 슬롯이 아직 할당되어 있어야 한다.");

            FlushPendingDestroyObjects();
            Test.Expect(Weak.Get() == nullptr, "해제된 객체는 약한 참조로 해석되면 안 된다.");
            Test.Expect(!Weak.IsAllocated(), "Flush 뒤에는 슬롯이 해제되어야 한다.");
        });

    Runner.Add(
        "CoreUObject.WeakPtrReturnsNullAfterSlotReuse",
        [](FTestContext& Test)
        {
            ULifecycleTestObject* Original =
                NewObject<ULifecycleTestObject>(nullptr, "WeakOriginal");
            const TWeakObjectPtr<ULifecycleTestObject> Weak(Original);
            DestroyObject(Original);
            FlushPendingDestroyObjects();

            ULifecycleTestObject* Replacement =
                NewObject<ULifecycleTestObject>(nullptr, "WeakReplacement");
            Test.Expect(
                Replacement->GetHandle().Index == Weak.GetHandle().Index,
                "해제된 슬롯을 재사용해야 한다.");
            Test.Expect(Weak.Get() == nullptr, "재사용된 슬롯의 새 객체를 이전 약한 참조가 가리키면 안 된다.");
            Test.Expect(!Weak.IsAllocated(), "이전 Serial의 약한 참조는 할당된 슬롯으로 보면 안 된다.");

            DestroyObject(Replacement);
            FlushPendingDestroyObjects();
        });

    Runner.Add(
        "CoreUObject.WeakPtrReturnsNullOnTypeMismatch",
        [](FTestContext& Test)
        {
            UObject* BaseObject = NewObject<UObject>(nullptr, "WeakBase");
            const TWeakObjectPtr<ULifecycleTestObject> Mismatched(BaseObject->GetHandle());
            const TWeakObjectPtr<UObject> Matched(BaseObject->GetHandle());

            Test.Expect(Mismatched.Get() == nullptr, "대상의 실제 타입이 T가 아니면 nullptr이어야 한다.");
            Test.Expect(!Mismatched.IsValid(), "타입이 맞지 않는 약한 참조는 유효하지 않아야 한다.");
            Test.Expect(Matched.Get() == BaseObject, "타입이 맞는 약한 참조는 객체로 해석되어야 한다.");

            DestroyObject(BaseObject);
            FlushPendingDestroyObjects();
        });
}
