# 임시 구현 및 재검토 목록

전체 엔진 아키텍처를 완성하기 전에 최소 동작 검증을 위해 단순화했거나 임시로 구현한 항목을 추적한다. 이 문서의 항목은 확정된 설계 결정이 아니며, 관련 시스템을 구현할 때 다시 검토한다.

## UObject 참조와 생명주기

- [x] 컨테이너와 객체 관계에 직접 저장한 `FObjectHandle`을 타입 안전한 UObject 포인터 래퍼로 교체한다.
  - World → Actor, Actor → Component처럼 생존을 보장하는 관계는 `TObjectPtr<T>`에 해당하는 강한 참조가 필요하다.
  - 외부 관찰자처럼 생존을 보장하지 않는 관계는 `TWeakObjectPtr<T>`에 해당하는 약한 참조가 필요하다.
  - `std::shared_ptr`이 아니라 `GUObjectArray`, GC와 Property 참조 추적을 이해하는 전용 타입으로 구현한다.
  - 메모: T03(약한 참조 `TWeakObjectPtr`)에서 처리했다. 강한 참조 `TObjectPtr`은 T25(GC·강한 참조)로 넘긴다.
- [ ] `Component → Owner`와 `SceneComponent → AttachParent/Children` 관계가 강한 참조인지 약한 참조인지 GC·직렬화·복제 요구와 함께 확정한다.
  - 메모: T03에서는 `TWeakObjectPtr`로 통일하고, 강/약 결정은 T25(GC·강한 참조)에서 처리한다.
- [x] `AActor::GetWorld()`가 `PendingDestroy` 또는 `BeginDestroyed` World를 언제부터 `nullptr`로 취급할지 확정한다.
  - Component의 등록 해제는 캐시된 `RegisteredWorld`를 사용하므로 이 결정과 분리한다.
  - 등록되지 않은 객체가 파괴 중 World에 접근해야 하는 사례가 생기면 별도 정리용 API를 검토한다.
  - 메모: T04에서 확정(Alive일 때만 반환). architecture.md 참조.
- [x] `BeginDestroyed` 상태를 `BeginDestroy()` 호출 전과 후 중 언제 설정할지 확정한다.
- [x] World 파괴 중 `SpawnActor`, BeginPlay와 기타 상태 변경 API를 명시적으로 거부한다.
- [ ] GC 도입 시 `Outer`, 강한 참조, Root Set과 도달성 규칙을 확정하고 수동 연쇄 파괴와의 역할을 재검토한다.
  - 메모: T25(GC·강한 참조)에서 처리한다.
- [ ] `GUObjectArray`의 슬롯 vector가 최대 사용량 이후 줄어들지 않는 현재 정책을 검토한다.
  - 현재는 해제된 Index를 `FreeIndices`에 넣어 재사용하며 주소 슬롯을 erase하거나 재배열하지 않는다.
  - 메모리 회수나 compaction이 필요해지면 Handle 안정성과 함께 설계한다.
- [ ] Pending Destroy batch vector의 프레임별 할당이 측정 가능한 비용이 되면 두 개의 재사용 queue 또는 별도 allocator를 검토한다.

## Engine Loop와 시간

- [x] `sleep_for(1ms)`를 실제 Frame Pacing으로 교체한다. (T02 완료)
  - `FEngineLoop`가 `FFrameTimer`의 deadline(Tick 시작 시각 + 목표 간격)까지만 고해상도 Waitable Timer(`CREATE_WAITABLE_TIMER_HIGH_RESOLUTION`)로 대기한다. 생성에 실패하면 `sleep_for`로 대체한다.
  - 선택 이유: 기본 속도는 이미 `Present(1, 0)`(VSync)가 정한다. 그러나 VSync만으로는 최소화·가려짐처럼 Present가 대기하지 않는 경우와 VSync를 끌 경우를 막지 못한다. 그래서 VSync는 주 제어로 두고, 그 위에 deadline 대기를 보조 상한으로 둔다(활성 240 FPS, 최소화 30 FPS).
  - `sleep_until`은 기본 Windows 타이머 해상도(약 15.6ms) 때문에 1~4ms 간격에서 오차가 크고, 전역 `timeBeginPeriod`는 프로세스 외 영향이 있어 쓰지 않았다. 고해상도 Waitable Timer는 Windows 10 1803 이상에서 해상도가 1ms 안팎이다.
  - 재검토: 렌더링 전용 FPS 제한 설정, VSync On/Off 옵션, 스핀 대기로 Jitter를 더 줄일지는 필요해질 때 검토한다.
- [x] 큰 hitch가 Gameplay에 그대로 전달되지 않도록 최대 DeltaSeconds clamp를 둔다. (T02 완료)
  - `FFrameTimer`(`Runtime/Core/Time`)가 Delta를 `[0, 0.1s]`로 자른다. 잘려 나간 시간은 보상하지 않으므로 큰 hitch 동안 시뮬레이션 시간은 실시간보다 느려진다.
  - Resize·최소화 복귀 시에는 `Reset()`으로 기준을 버려 Delta 0부터 시작한다.
  - 상한값 0.1s는 임시 기본값이다. 물리·Fixed Tick을 넣을 때(T20) 최대 substep 정책과 함께 다시 정한다.
- [ ] Gameplay·Rendering의 Variable Tick과 Physics의 Fixed Tick을 분리한다.
  - Fixed Physics가 필요하면 accumulator, 최대 substep 수와 느린 프레임 처리 정책을 함께 정한다.
- [ ] 입력 → 이동·충돌 → 카메라 → 렌더링의 프레임 순서를 실제 시스템 연결 시 검증한다.

## World와 Tick 구조

- [ ] `FEngine`의 World Handle 목록을 Editor World, PIE World와 Game World를 구분하는 World Context 구조로 확장한다.
- [ ] 현재 `UWorld → Actor` 직접 컨테이너를 저장·로드 구현 시 `UWorld → ULevel → Actor` 구조로 확장할지 결정한다.
- [ ] World → Actor → Component 직접 순회 Tick을 Tick Function·Tick Manager로 교체한다.
  - Tick 선후행 조건, Physics 전후 Tick Group과 병렬 실행이 필요해질 때 도입한다.
- [ ] Tick 중 생성된 객체를 다음 프레임부터 실행하는 현재 규칙을 Tick Group 도입 후에도 유지할지 검토한다.

## Component와 Game Scene

- [x] PrimitiveComponent 등록·해제를 FScene의 Proxy 등록·제거와 연결한다.
- [ ] Physics와 Navigation을 Component 등록 과정에 연결할 때 OnRegister·OnUnregister 순서와 실패 처리를 확정한다.
- [ ] SceneComponent 부착 규칙에 KeepRelative·KeepWorld, Socket과 절대 Transform 옵션을 추가할 시점을 결정한다.
- [x] 최소 Math 타입의 Quaternion 연산, 역행렬, SIMD와 수치 오차 정책을 확정한다.
  - 메모: Quaternion·역행렬은 T01에서 구현했다. SIMD는 도입하지 않고 스칼라를 유지하며, 병목이 측정되면 부분 도입을 재검토한다. 오차 허용치는 1e-6/1e-4로 확정했다.
- [x] Euler 회전 합성 순서를 확정한 뒤 외부 Rotator API를 추가한다.
- [x] PrimitiveComponent의 Transform·Bounds·Visibility·Cast Shadow를 FScene의 값 기반 Add·Update·Remove와 연결한다.
- [ ] Collision·Physics State는 FScene 연결과 분리된 Component 등록 단계로 설계한다.

## Object Reflection과 데이터

- [ ] Property·Function Reflection과 자동 참조 추적을 추가한다.
- [ ] CDO·Archetype과 Default Subobject 생성 규칙을 추가할 때 `FObjectInitializer` 책임을 확장한다.
- [ ] 이름 기반 Class Registry는 저장·로드가 클래스 이름으로 객체를 생성해야 할 때 도입한다.
- [ ] 현재 Python Header Generator의 최상위 단일 상속 제한을 확장할지 Clang 기반 분석기로 전환할지 결정한다.
- [ ] 직렬화, Package·Asset과 논리 콘텐츠 경로 규칙을 구현한다.

## Render Scene 이후

- [x] `FScene`, 최소 `FPrimitiveSceneProxy`와 `Index + Generation` Scene Handle을 구현한다.
- [x] Component와 SceneProxy 사이의 최초 description과 Transform·Bounds·Flags update payload를 분리한다.
- [ ] Primitive 수와 갱신량이 커지면 선형 슬롯 순회, 단건 동기 update를 SceneInfo·공간 인덱스·batch update로 확장한다.
- [ ] Geometry·Material render reference와 Renderer 자원 수명·Fence 연동을 구현한다.
- [ ] Render Thread와 비동기 update command queue는 Single Thread 구조가 실제 병목이 된 뒤 검토한다.

## Mesh 제출과 GPU 자원

- [x] `FLinearColor`의 색 공간 변환 계약을 완성한다. (T09: `FromSRGB`·변환 함수와 셰이더 최종 출력 변환 추가, [아키텍처](architecture.md) "색 공간 계약")
- [ ] Alpha Blend나 Texture·Post Process 도입 시 UNORM 타깃에 sRGB 인코딩 값이 저장되는 현재 방식을 재검토한다.
  - 혼합과 샘플링이 Linear에서 일어나도록 `_SRGB` View 분리(Scene용 RTV와 ImGui용 RTV) 또는 중간 Linear 타깃을 검토한다.
- [x] Dynamic Upload Buffer를 고정 단일 용량에서 프레임별 페이지 기반 선형 할당기로 확장한다. (T08 완료)
  - 각 요청은 현재 페이지에서 필요한 크기와 정렬만큼 sub-allocation한다.
  - 남은 공간이 부족하면 새 페이지를 사용하고, 기본 페이지보다 큰 단일 요청은 전용 대형 페이지로 처리한다.
  - Frame Fence 완료 전에는 페이지를 재사용하지 않으며, 할당 실패를 Draw 누락으로 숨기지 않고 진단한다.
  - 메모: page 규칙은 Device 없는 `FUploadPageAllocator`(`Runtime/Render/D3D12`)가 계산하고 `FD3D12UploadBuffer`는 page마다 Upload Heap Buffer를 만든다. 회수 기준은 Slot의 Fence 대기와 별개로 `Fence->GetCompletedValue()`를 주입받으므로 대기가 빠져도 미완료 page는 재사용되지 않는다(`UploadPageAllocator.PageIsNotReusedBeforeFenceCompletes`). 실패는 원인·크기와 함께 `OutputDebugString`으로 남는다.
- [ ] Dynamic Upload page 풀은 FrameResource Slot마다 따로 있고 기본 page(64KB)는 한 번 만들면 종료까지 보관한다(T08).
  - 한 프레임에 정점이 일시적으로 많아지면 그만큼의 page가 계속 남는다. 메모리 사용이 측정되면 오래 쓰지 않은 page 해제나 Slot 간 공유 풀을 검토한다.
  - 기본 page보다 큰 Batch는 매 프레임 전용 page를 만들고 Fence 완료 뒤 해제한다. 큰 정적 Geometry는 T10의 영구 GPU Buffer로 옮기는 것을 전제로 하며, 큰 동적 Batch가 잦아지면 전용 page 재사용이나 page 크기 조정을 검토한다.
  - 직전 프레임이 Retire(Signal) 없이 끝나면 그 page는 제출되지 않은 것으로 보고 바로 회수한다. 현재는 `ExecuteCommandList` 실패 경로만 해당하며, Execute 성공 뒤 `Signal`이 실패하는 경우(Device 제거)는 고려하지 않았다.
- [ ] Opaque `FMeshDrawCommand::SortKey`를 안정적인 `PSO → Material Binding → Mesh` 순서로 구성한다.
  - 포인터 주소가 아닌 Registry ID나 명시적인 안정 ID를 사용하고, 서로 다른 Material의 여러 Draw에서 상태 변경이 줄어드는지 검증한다.
- [x] `FMeshPassPipeline`과 `FMeshPass` 계약으로 Pass 초기화·종료·relevance·순차 실행을 Renderer에서 분리한다.
- [ ] 공용 Shader Library, Root Signature Cache와 Pipeline State Cache를 한 번 초기화·종료하고 Pass가 필요한 상태를 Key로 요청하는 구조를 검토한다.
- [ ] `FOpaqueMeshPass`의 `DefaultMesh.hlsl` 직접 경로와 직접 컴파일을 Shader Library·Material Shader Map 기반 선택으로 교체한다.
  - 동적 Material 값과 Texture는 같은 Shader의 Binding으로 처리하고, Static Switch·Vertex Factory·Pass처럼 코드 구조가 달라지는 조건만 제한된 Shader Permutation으로 만든다.
  - Uber Shader의 Runtime 분기 비용과 Shader Permutation 수 증가 비용을 비교해 기능별 적용 기준을 정한다.
  - 선택된 Shader, Root Signature, Input Layout, RenderTarget Format과 Rasterizer·Blend·Depth 상태로 PSO(Pipeline State Object) Key를 구성해 Cache에서 조회한다.
- [ ] Pass 수와 Batch 수가 커지면 현재의 양방향 전체 순회를 수집 시점의 Pass별 Batch 분배로 교체한다.
- [ ] Shadow·Depth처럼 View와 Primitive 상태가 필요한 Pass를 추가할 때 `IsRelevant` 입력을 Batch 전용에서 View·Primitive relevance context로 확장한다.
- [ ] Pass마다 Root Parameter와 Descriptor Binding 구성이 달라질 때 Root Constants slot 0을 전제하는 공통 Draw 기록 계약을 확장한다.
- [ ] Target Depth를 `D32_FLOAT`·`DENY_SHADER_RESOURCE`로 고정하고 항상 `DEPTH_WRITE` 상태에 둔다(T06).
  - Depth ViewMode·후처리처럼 Depth sampling이 필요해지면 `R32_TYPELESS` 자원, SRV와 `DEPTH_WRITE ↔ PIXEL_SHADER_RESOURCE` 전환을 추가한다.
  - Stencil이 필요해지면 형식을 `D24_UNORM_S8_UINT` 또는 `D32_FLOAT_S8X24_UINT`로 다시 정한다. Reversed-Z 도입 여부는 Projection 정밀도 문제가 실제로 보일 때 결정한다.
- [ ] Target 해제와 Resize가 `WaitForGpu`로 Queue 전체 완료를 기다린 뒤 Color·Depth를 교체한다(T06).
  - Viewport 생성·Resize가 잦아져 CPU 정지가 측정되면 Fence 값과 함께 자원을 보관하는 지연 해제 Queue로 바꾼다.

## Editor Grid와 Line Pass (E08)

근거: [Editor Grid와 Line Pass 결정](decisions/Editor%20Grid와%20Line%20Pass%20결정.md)

- [ ] Line은 MSAA·`AntialiasedLineEnable` 없이 1 pixel aliased line으로 그린다. 비스듬한 선은 계단처럼 보이고 먼 Grid에는 Moire가 생긴다.
  - 화면 품질이 문제가 되면 거리 기반 페이드(Alpha Blend 필요, 색 공간 항목과 함께), 화면 공간 두께 선(Geometry 확장) 또는 MSAA Target을 검토한다.
- [ ] Line PSO는 Depth Write를 끄고 `LESS_EQUAL`만 쓴다. 표면과 같은 깊이의 선은 보간 차이로 깜빡일 수 있고, 선끼리의 앞뒤는 그리기 순서를 따른다.
  - Debug Draw(T22)가 표면 위 선을 많이 그리게 되면 Depth Bias나 View 쪽으로 살짝 당긴 깊이를 검토한다.
- [ ] Grid는 카메라 XY를 10m 단위로 반올림한 중심에서 ±50m 고정 범위이며 카메라 높이에 따라 칸 크기를 바꾸지 않는다.
  - 높은 곳에서 Grid가 작게 끝나 보이거나 멀리 촘촘해지면 높이별 칸 크기 단계(Unreal식)나 무한 Grid 셰이더를 검토한다.
- [ ] `FSceneViewFamily::DynamicMeshBatches`는 Frustum Culling 없이 매 View에 모두 들어가고, Grid 정점은 매 프레임 다시 만들어 Upload한다(약 400개).
  - Debug Draw처럼 Batch가 많아지면 Batch Bounds로 Culling하거나 Grid 정점을 중심이 바뀔 때만 다시 만들어 영구 Buffer에 둔다.
- [ ] Grid 켜기 상태는 Viewport Client에만 있고 Panel을 닫았다 열면 기본값으로 돌아간다. 메뉴는 활성 Viewport만 바꾼다.
  - Viewport 설정 저장(Camera·ViewMode와 함께)과 E20 툴바 이동 때 다시 정한다.

## Editor F 포커스 (E10)

- [ ] 포커스 거리는 수직 FOV만 쓰고 `FEditorViewportClient::DefaultFocusFovDegrees`(60도)를 `FViewportClient`의 FOV와 손으로 맞춘다. 가로가 세로보다 좁은 Viewport에서는 대상 좌우가 잘릴 수 있다.
  - FOV 설정 기능이나 Viewport 분할(E11)을 추가할 때 기본 Client의 FOV·화면 비율을 읽도록 바꾼다.
