# Game Scene과 Render Scene 책임 분리 결정

작성일: 2026-09-22
갱신일: 2026-10-05

## 현재 결정

**상태: 확정**

`UPrimitiveComponent`가 속한 Game Scene과 Renderer가 소비하는 Render Scene을 독립된 표현으로 분리한다. `FScene`은 `FPrimitiveSceneProxy`를 소유하며, SceneProxy는 자신을 생성한 Component 포인터를 저장하지 않는다.

```text
UPrimitiveComponent
    │
    ├─ CreateSceneProxy(SceneDescription)
    ├─ AddPrimitive(Proxy)
    ├─ UpdatePrimitive(SceneHandle, Values)
    └─ RemovePrimitive(SceneHandle)
                         ↓
FScene
└─ FPrimitiveSceneProxy
       └─ Component 포인터 없음
                         ↓
Renderer
```

Component는 등록 후 안정적인 scene handle만 보관한다. Renderer는 Render Scene 표현만 읽고 Component, Actor와 World를 역참조하지 않는다.

이 결정은 SceneProxy를 성능 캐시로 도입한다는 뜻이 아니다. SceneProxy의 우선 목적은 Game Scene과 Render Scene의 책임·의존성·생애주기 경계를 만드는 것이다.

## 책임 경계

`UPrimitiveComponent`는 게임 객체가 의도하는 시각적 상태를 소유한다.

- Transform과 Bounds
- Geometry 또는 Mesh 설정
- Material 설정
- Visibility
- Cast Shadow 같은 렌더 의도
- Render Scene 등록, 값 갱신과 해제에 사용하는 scene handle

`FScene`과 `FPrimitiveSceneProxy`는 Renderer가 사용할 Scene 상태를 소유한다.

- Component가 현재 값을 복사해 생성한 Proxy의 소유권 인수
- Handle을 통한 Proxy 갱신·제거
- 등록된 Proxy의 수명과 식별 관리
- Culling 입력과 View별 Visible 목록의 기반 제공
- Component나 다른 Game Scene 객체를 역참조하지 않는 Renderer 입력 제공

Renderer는 GPU 실행 정책을 소유한다.

- View와 Culling
- Render Pass 선택과 실행 순서
- Shader·PSO·Descriptor 결정
- Draw 정렬과 Command 기록
- D3D12 제출, Present, Barrier와 Fence
- GPU resource의 지연 해제와 실제 수명

Component는 D3D12 CommandList, PSO, Descriptor, Render Pass와 Draw 순서를 알지 않는다.

## 생애주기와 초기 실행 모델

초기 구현은 Single Thread를 유지한다. Component 등록·변경·제거는 동일 스레드에서 `FScene`에 동기적으로 반영한다.

```text
Component 등록
→ 값 형태의 Scene description으로 Proxy 생성
→ FScene에 Proxy 소유권 전달
→ Component가 scene handle 보관

Component 변경
→ handle과 변경 값을 FScene에 전달
→ Proxy 상태 갱신

Component 제거
→ handle로 FScene 등록 해제
→ Proxy 제거
→ Component 파괴
```

Culling 결과는 등록 생애주기와 분리한다. 화면에 보이지 않는 Proxy도 Component가 Scene에 등록된 동안 `FScene`에 남아 있고, 프레임별 Visible 목록에서만 제외한다.

Render Thread와 비동기 update command queue는 현재 추가하지 않는다. 도입할 경우 Component 포인터 없는 값 기반 경계를 유지한 채 동기 호출을 command 전달로 바꾸는 방향을 검토한다.

## 선택을 가른 이유

- 엔진 수명 구조와 Renderer는 이후 기능의 기반이므로 Game Scene과 Render Scene의 책임을 먼저 명확히 한다.
- Renderer가 Component 공통 인터페이스를 직접 소비하면 게임 객체 계층과 Render 실행 계층의 의존이 쉽게 섞일 수 있다.
- 이전 자체엔진은 SceneProxy를 도입했지만 Proxy가 `TWeakObjectPtr<UPrimitiveComponent>`를 보관하고 갱신·일부 Draw 준비에서 원본을 역참조했다. 이 혼합형은 별도 Proxy 생애주기와 상태 동기화 비용을 부담하면서도 독립된 Render Scene 경계를 만들지 못했다.
- UE의 Component와 SceneProxy 분리 방향을 참고하되, 현재 범위에 불필요한 Render Thread, RHI, MeshBatch, PassProcessor와 Render Graph까지 함께 도입하지 않는다.
- Component 포인터 없는 값 기반 경계는 현재 Single Thread에서도 책임을 명확히 하고, 향후 Render Thread가 필요해질 때 Renderer가 게임 객체를 역참조하지 않는 기반을 유지한다.

## 검토한 대안

| 방식 | 판단 |
|---|---|
| `FScene`이 `UPrimitiveComponent*`를 직접 등록 | 구현은 가장 단순하지만 Renderer가 Game Scene 객체를 직접 소비하고 공통 렌더 인터페이스가 Component 책임으로 들어가므로 제외한다. |
| SceneProxy가 Component 포인터를 저장하고 필요할 때 원본을 조회 | 이전 자체엔진과 같은 혼합형이다. 책임 경계와 Render Thread 독립성을 얻지 못하면서 중간 객체를 추가하므로 제외한다. |
| **Component 포인터 없는 SceneProxy와 값 기반 Add·Update·Remove** | Render Scene의 소유권과 Renderer 입력을 분리하며, 현재는 동기적으로 단순 구현하고 향후 전달 방식만 확장할 수 있어 채택한다. |

## 비용과 위험

- Component 상태와 Proxy 상태가 분리되므로 갱신 누락 시 Render Scene이 오래된 값을 보유할 수 있다.
- 등록·갱신·제거와 scene handle 유효성 관리가 필요하다.
- Component가 파괴되기 전에 Proxy 제거 요청이 반드시 전달되어야 한다.
- Geometry와 Material의 Render reference 수명을 Component 수명과 별도로 정의해야 한다.
- 현재 Single Thread 기능만 보면 Component 직접 접근보다 구현량이 많다.

구현 시 Component의 setter와 생애주기 진입점에서 Scene 갱신을 중앙화하고, 중복 등록·잘못된 handle·제거 누락을 assertion과 생애주기 테스트로 검증한다. GPU resource 해제는 Proxy 제거와 동일시하지 않고 Fence 기반으로 별도 관리한다.

## 2026-10-01 최소 SceneProxy 축소 결정

**상태: 확정·구현**

UE의 `FPrimitiveSceneProxy`가 제공하는 전체 Render Thread·View relevance·Static/Dynamic mesh 제출 인터페이스를 복제하지 않고, 현재 Game Scene과 Render Scene 경계를 검증하는 데 필요한 CPU-side 상태만 구현한다.

초기 `FPrimitiveSceneProxy`는 다음 상태만 보관한다.

- LocalToWorld
- Local Bounds와 World Bounds
- Visibility
- Cast Shadow

`UPrimitiveComponent::CreateSceneProxy`가 현재 Component 값을 `FPrimitiveSceneDescription`으로 복사해 Proxy를 만들고, `FScene`은 Proxy 소유권을 받아 `Index + Generation` Handle을 반환한다. Component는 Proxy 포인터를 보관하지 않으며 Transform, Bounds와 Flags 변경을 각각의 값 payload로 `FScene`에 전달한다. 제거된 슬롯을 재사용할 때 Generation을 증가시켜 오래된 Handle이 새 Proxy를 가리키지 않게 한다.

현재 생략한 항목과 받아들인 한계는 다음과 같다.

| 생략한 항목 | 생략 이유 | 현재 한계 | 재검토 조건 |
|---|---|---|---|
| Render Thread와 update command queue | 프레임이 World Tick → Renderer 순서로 단일 스레드에서 실행된다. | Game과 Render CPU 작업을 병렬화할 수 없고 update 비용이 호출 시점에 반영된다. | CPU 병렬 실행이 필요하거나 Scene 변경을 Renderer와 겹쳐 처리할 때 |
| 공개 `FPrimitiveSceneInfo` | Octree, packed index, cached draw command처럼 담을 Renderer 상태가 아직 없다. | Scene은 generation slot을 선형 순회하며 대규모 Primitive 최적화가 없다. | 공간 인덱스나 draw cache 등 Proxy 외 Scene 상태가 누적될 때 |
| Dirty queue와 batch update | 즉시 갱신이 상태 일치와 생명주기 검증에 더 단순하다. | 같은 프레임의 반복 변경을 합치지 못한다. | Transform·Instance 대량 갱신 비용이 측정될 때 |
| `GetViewRelevance`, `DrawStaticElements`, `GetDynamicMeshElements` | View, MeshBatch와 Render Pass 표현이 아직 결정되지 않았다. | Proxy만으로 실제 메시 Draw를 생성할 수 없다. | Static Mesh·Material을 Render Pipeline에 연결할 때 |
| Proxy별 GPU resource hook | GPU 자원은 Renderer resource 관리와 Fence 수명으로 분리할 계획이다. | Primitive별 특수 GPU 상태를 Proxy가 직접 생성할 수 없다. | 공통 resource handle로 표현하기 어려운 Primitive가 생길 때 |
| 재등록을 넘어 유지되는 Component ID | 현재는 등록된 Proxy 수명 안의 식별만 필요하다. | Proxy 재생성 전후를 같은 Primitive로 추적할 수 없다. | 선택·스트리밍·렌더 피드백이 재등록 전후의 동일성을 요구할 때 |

이 축소가 합리적인 근거는 Render Thread용 전달 장치를 생략하면서도 Component 포인터 없는 값 경계, FScene의 Proxy 소유권과 Handle 기반 갱신을 유지하기 때문이다. 향후 Render Thread를 추가할 때 Component API를 다시 Component 포인터 접근 방식에서 뜯어고치지 않고, 동기 `FScene` 갱신을 값 command 전달로 교체할 수 있다.

단, CPU가 Single Thread여도 GPU 실행은 비동기다. Geometry·Material GPU 자원을 추가할 때 Proxy 제거와 실제 D3D12 resource 해제를 동일시하지 않고 Fence 완료 뒤 지연 해제해야 한다.

## 2026-10-05 Component 등록 World 캐시 결정

**상태: 확정·구현**

`UActorComponent`는 실제 등록된 `UWorld`를 `RegisteredWorld` 비소유 raw pointer로 캐시한다. 등록 전에 포인터를 설정해 `OnRegister`에서 사용할 수 있게 하고, `OnUnregister`와 SceneProxy 제거가 끝난 뒤 포인터를 비운다. `GetWorld()`는 등록 중에는 이 캐시를 우선하고 미등록 상태에서만 Owner의 World를 조회한다.

이 캐시는 World 소유권이나 생존 참조를 만들지 않는다. `shared_ptr`과 `unique_ptr`은 CoreUObject와 별도의 소유권을 만들므로 사용하지 않고, `FObjectHandle`은 `PendingDestroy` 상태를 허용하는 별도 해석 경로가 필요해 등록 문맥 표현이 복잡해지므로 사용하지 않는다. `FScene*` 직접 캐시는 범용 Component를 Render 계층에 결합하므로 제외한다.

raw pointer의 유효성은 World가 Actor 정리를 기다리고 Actor가 Component 정리를 기다리는 현재 파괴 순서로 보장한다. Owner 변경 기능을 추가할 경우 등록 중 포인터를 교체하지 않고 기존 World 등록 해제, Owner·Outer 변경, 새 World 등록 순서를 적용한다.

## 미결정 사항

다음은 책임 경계를 바꾸지 않는 하위 설계이므로 관련 타입 구현 전에 별도로 확정한다.

- Static Mesh용 Geometry와 Material render reference의 타입과 resource 소유권
- Texture·Descriptor 기반 Material binding과 다중 PSO 구성

Dynamic Triangle 범위의 Draw 중간 표현과 Command 제출 방식은 2026-10-06에 확정·구현했다. Proxy가 `FMeshBatch`를 제출하고 Renderer가 Visibility와 PassMask를 판단한 뒤 Pass Processor가 `FMeshDrawCommand`를 생성하며, 실제 D3D12 기록은 Renderer가 담당한다. 상세 결정은 [Proxy-MeshBatch-PassProcessor 메시 제출 결정](Proxy-MeshBatch-PassProcessor%20메시%20제출%20결정.md)에 기록한다.

## 재검토 조건

- 값 기반 동기화 비용이나 갱신 누락 위험이 현재 프로젝트 규모에 비해 과도하다고 검증될 때
- 동일 Component가 여러 Render Scene에 서로 다른 표현을 가져야 할 때
- Render Thread 또는 비동기 Scene update를 도입할 때
- Render resource와 Proxy의 수명 규칙을 변경할 때

재검토 시에도 기존 결정을 삭제하지 않고 상태와 변경 이유를 이 문서에 갱신한다.

## 관련 자료

- [엔진 아키텍처](../architecture.md)
- [개발 계획](../../human/development-plan.md)
- 이전 자체엔진 `FPrimitiveSceneProxy`: `C:\Users\김지수\Desktop\AI_Workspace\Jungle_Week14_Team3\KraftonEngine\Source\Engine\Render\Proxy\PrimitiveSceneProxy.h`
- 이전 자체엔진 `FScene`: `C:\Users\김지수\Desktop\AI_Workspace\Jungle_Week14_Team3\KraftonEngine\Source\Engine\Render\Scene\FScene.cpp`
- UE `FPrimitiveSceneProxy`: `C:\UE5.8.2-Source\Engine\Source\Runtime\Engine\Public\PrimitiveSceneProxy.h`
- `FScene`: `JisooEngine/Source/Runtime/Render/Scene/Scene.h`
- `FPrimitiveSceneProxy`: `JisooEngine/Source/Runtime/Render/Scene/PrimitiveSceneProxy.h`
- `UPrimitiveComponent`: `JisooEngine/Source/Runtime/Engine/Components/PrimitiveComponent.h`
