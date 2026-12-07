# 초기 UObject 객체 시스템 결정

작성일: 2026-09-26

## 현재 결정

**상태: 확정·초기 구현 완료**

World·Actor·Component와 Asset이 공유할 객체 정체성과 생애주기 기반을 `Runtime/CoreUObject`에 둔다. 초기 객체 시스템은 다음 구조로 고정한다.

```text
UClass
├─ 타입 이름·부모 UClass
├─ 크기·정렬
└─ 타입별 Construct·Destroy 함수
        │
        ▼
UObject
├─ UClass·Name·Outer
├─ FObjectHandle
└─ 생애주기 상태
        │
        ▼
GUObjectArray
└─ Object 주소 + SerialNumber 슬롯
```

- `UClass`는 `UObject`를 상속하지 않는 프로세스 수명의 런타임 타입 설명자로 둔다.
- UObject는 직접 `new`하지 않고 `NewObject`와 `StaticConstructObject`를 통해서만 생성한다.
- 모든 리플렉션 UObject는 `const FObjectInitializer&` 생성자만 사용한다. 기본 생성자와 TLS를 통한 암묵적 Initializer 조회는 지원하지 않는다.
- `FObjectInitializer`는 Class·Outer·Name·Handle 같은 객체 시스템 생성 문맥을 하나의 안정된 생성자 인터페이스로 전달한다.
- `UClass`의 타입별 함수 포인터가 실제 파생 타입의 placement new와 소멸자를 호출한다.
- Python 생성기가 `StaticClass`, `InternalConstructor`, `InternalDestructor`를 생성한다. 런타임 Initializer 값은 생성기가 아니라 `StaticConstructObject`가 객체마다 구성한다.
- `GUObjectArray`는 `Index + SerialNumber` Handle을 사용해 슬롯 재사용 후 오래된 참조가 새 객체를 가리키지 않게 한다.
- `Outer`는 이름 경로와 논리적 소속을 나타내며 메모리 소유권이나 생존 참조를 만들지 않는다.
- 파괴는 요청과 실제 해제를 분리하고 `BeginDestroy → 준비 확인 → FinishDestroy → C++ 소멸자 → 슬롯 반환 → 메모리 해제` 순서를 따른다.

## 생성과 파괴 흐름

`NewObject<T>`는 타입 안전 편의 API이고, 실제 공통 생성 절차는 `StaticConstructObject(UClass*)`가 담당한다.

```text
NewObject<T>(Outer, Name)
→ T::StaticClass()
→ UClass 크기·정렬에 맞춘 메모리 할당
→ GUObjectArray 슬롯과 Handle 확보
→ FObjectInitializer(Class, Outer, Name, Handle)
→ UClass::Construct
→ generated InternalConstructor
→ new (Memory) T(ObjectInitializer)
→ Alive
```

생성자 예외가 발생하면 확보한 슬롯과 메모리를 반환한 뒤 예외를 다시 전달한다.

파괴 요청은 즉시 메모리를 해제하지 않는다.

```text
DestroyObject
→ PendingDestroy
→ FlushPendingDestroyObjects
→ BeginDestroy
→ IsReadyForFinishDestroy
→ FinishDestroy
→ UClass::Destroy
→ GUObjectArray 슬롯 반환
→ 메모리 해제
```

이 구분은 현재 동기 구현에서도 호출 순서를 고정하고, 이후 비동기 외부 자원 해제를 수용할 생애주기 틀을 제공한다.

## 선택을 가른 이유

### UClass에 타입별 생성·파괴 함수를 둔다

씬 로더나 에디터처럼 구체 C++ 타입을 모르는 코드도 `UClass*`만으로 정확한 파생 객체를 생성·파괴할 수 있어야 한다. 타입마다 중앙 `switch`를 추가하는 대신 각 `UClass`가 자신의 메모리 배치와 생성·소멸 진입점을 보관하도록 결정했다.

일반 virtual 함수는 이미 만들어진 인스턴스의 동작을 다형적으로 호출한다. `UClass::Construct`는 인스턴스가 아직 없을 때 런타임 클래스 정보로 정확한 C++ 타입을 생성한다는 점에서 책임이 다르다.

### FObjectInitializer를 명시적으로 전달한다

객체 시스템 생성 문맥을 개별 생성자 인자로 나열하면 Flags나 생성 옵션이 추가될 때 모든 UObject 생성자 인터페이스가 변경된다. `FObjectInitializer`로 묶어 공통 시그니처를 유지하고, 객체 시스템 정보만 이 문맥에 추가한다.

초기 구현에서는 기본 생성자와 TLS 우회도 잠시 구현했으나 다음 이유로 제거했다.

- generated 함수가 Initializer 인자를 받으면서 실제로는 무시하는 중복 구조였다.
- 생성자가 숨은 Thread 상태에 의존해 호출 관계가 코드에 드러나지 않았다.
- 초기 범위에서는 언리얼처럼 두 생성 방식의 호환성을 제공할 필요가 없다.
- `new (Memory) T(ObjectInitializer)`와 `Super(ObjectInitializer)`로 전달 관계를 명시하는 편이 단순하다.

Health·Weapon처럼 타입별 게임 데이터는 `FObjectInitializer`에 추가하지 않는다. 해당 값은 Property, 별도 초기화 함수나 상위 Factory·Spawn API가 담당한다.

### Python 생성기로 반복 코드를 만든다

각 리플렉션 클래스가 `StaticClass`와 타입별 placement new·소멸 함수를 직접 반복 작성하지 않도록 `UCLASS`와 `GENERATED_BODY`를 Python 생성기가 처리한다. 생성기는 C++ 객체를 만들거나 런타임 Initializer 값을 결정하지 않고, 다음 연결 코드를 생성한다.

```cpp
new (Memory) T(ObjectInitializer);
```

리플렉션 클래스가 요구되는 생성자를 제공하지 않으면 generated C++ 코드의 컴파일이 실패해 생성 규약 위반이 드러난다.

### Handle에 SerialNumber를 포함한다

객체 주소나 배열 Index만 보관하면 해제된 슬롯이 새 객체에 재사용될 때 오래된 참조가 새 객체로 잘못 해석될 수 있다. 슬롯마다 SerialNumber를 증가시키고 Handle이 Index와 SerialNumber를 모두 일치시켜야 해석되도록 결정했다.

## 검토한 대안

| 방식 | 판단 |
|---|---|
| 일반 `new T`·`delete` 사용 | 전역 추적, 런타임 `UClass*` 생성, 단계적 파괴와 Handle 무효화를 통제할 수 없어 제외했다. |
| 이전 자체엔진처럼 `new T()` 후 `SetOuter` | 단순하지만 파생 생성자 실행 중 Class·Outer·Name·Handle을 사용할 수 없고 생성 완료 뒤 객체 시스템 상태를 덧붙이므로 제외했다. |
| 기본 생성자 + TLS에서 현재 Initializer 조회 | 생성자 작성은 간단하지만 숨은 상태에 의존하고 명시적 Initializer 함수 인자와 중복되어 제거했다. |
| 기본 생성자와 Initializer 생성자를 모두 지원 | 언리얼 호환성과 편의성은 높지만 현재 생성기와 규약이 복잡해지므로 보류했다. |
| `UClass`도 `UObject`를 상속 | 클래스 메타 객체도 동일 시스템으로 관리할 수 있지만 초기 등록과 부트스트랩 순환이 생겨 현재 범위에서는 제외했다. |
| 이름 기반 중앙 Class Registry | 직렬화된 클래스 이름으로 조회할 때 필요하지만 현재는 `StaticClass()` 직접 접근만 사용하므로 보류했다. |

## 구현 범위와 검증 결과

구현된 범위는 다음과 같다.

- `UClass`의 이름·부모·크기·정렬과 생성·소멸 함수
- `UObject`의 Class·Name·Outer·Handle·생애주기 상태
- `StaticClass`, `IsA`, `Cast`
- `NewObject`, `StaticConstructObject`
- `FObjectInitializer`의 명시적 전달
- `GUObjectArray`, 슬롯 재사용과 SerialNumber 검증
- 지연 파괴 요청과 `BeginDestroy`·`FinishDestroy` 단계
- Python generated header·source와 CMake 빌드 연결

2026-09-26에 다음을 검증했다.

- Python Header Generator 자체 검사 통과
- CoreUObject와 generated 코드 Debug 빌드 통과
- `UObject`·파생 타입의 `IsA`와 `Cast`
- Outer와 경로 이름 유지
- 생성 객체와 Handle 해석
- 중복 파괴 요청에서 생애주기 함수와 소멸자 1회 호출
- 해제 슬롯 재사용과 오래된 SerialNumber 거부
- 전체 객체 해제 후 전역 객체 수 0

## 현재 비용과 제약

- 모든 리플렉션 UObject가 `const FObjectInitializer&` 생성자를 제공해야 한다.
- 단순 파생 클래스에도 `Super(ObjectInitializer)` 전달 생성자가 필요하며 현재는 자동 생성하지 않는다.
- `FObjectInitializer`는 현재 생성 문맥을 전달하는 Parameter Object이며, 언리얼의 CDO·Archetype·Default Subobject 후처리까지 담당하지 않는다.
- `GUObjectArray`와 파괴 대기 목록은 초기 구현에서 Game Thread 단일 접근을 전제로 한다.
- `Outer`는 생존을 보장하지 않으므로 Outer가 자식보다 먼저 파괴되지 않게 상위 시스템이 순서를 관리해야 한다.
- 이름 기반 Class Registry가 없어 직렬화 데이터만으로 `UClass`를 찾을 수 없다.
- 현재 생성기는 최상위 단일 상속 `UCLASS`만 지원하고 중첩·네임스페이스·템플릿·다중 상속·조건부 선언을 거부한다.

## 보류 범위와 재검토 조건

다음 기능은 초기 객체 시스템에 포함하지 않는다.

- Garbage Collection과 참조 탐색
- Weak Object Pointer 래퍼
- CDO·Archetype과 기본 Property 복사
- Default Subobject 생성·교체
- Property·Function Reflection
- 직렬화, Package·Asset과 이름 기반 Class Registry
- 객체 Flags와 Root Set
- 멀티스레드 객체 생성·파괴
- Hot Reload와 Class 재등록

CDO·Default Subobject를 구현할 때 `FObjectInitializer`의 책임과 생성 후처리 시점을 확장한다. 저장·로드가 클래스 이름으로 객체를 만들어야 할 때 Class Registry를 추가한다. 객체 생성·파괴가 여러 Thread에서 발생할 때 `GUObjectArray`와 파괴 Queue의 동기화 및 Thread 정책을 다시 결정한다. GC를 도입할 때 Outer와 실제 참조 관계, Root와 Weak Handle 규칙을 별도로 확정한다.

## 관련 자료

- [엔진 아키텍처](../architecture.md)
- [개발 계획](../../human/development-plan.md)
- [UClass](../../../JisooEngine/Source/Runtime/CoreUObject/Class.h)
- [UObject](../../../JisooEngine/Source/Runtime/CoreUObject/Object.h)
- [생성·파괴 함수](../../../JisooEngine/Source/Runtime/CoreUObject/ObjectGlobals.cpp)
- [FObjectInitializer](../../../JisooEngine/Source/Runtime/CoreUObject/ObjectInitializer.h)
- [GUObjectArray](../../../JisooEngine/Source/Runtime/CoreUObject/ObjectArray.h)
- [Python Header Generator](../../../Scripts/GenerateHeaders.py)
- [객체 시스템 테스트](../../../JisooEngine/Tests/CoreUObject/ObjectSystemTests.cpp)
