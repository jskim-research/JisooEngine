# 엔진 구현 Task 목록

AI에게 Task를 하나씩 맡겨 구현하기 위한 작업 목록이다. 범위의 원본은 [개발 계획](../human/development-plan.md), 임시 구현 항목의 원본은 [재검토 목록](implementation-revisit-list.md)이다. 둘이 바뀌면 이 문서도 같은 작업 안에서 고친다.

> 작성: 2026-12-07 · 기준: STATUS.md의 "기반 구현 단계" (UObject, Game/Render Scene 분리, 삼각형 렌더, Editor 뷰포트·입력·ImGui 완료)

## 사용법

1. 아래 의존 순서에서 선행 Task가 모두 끝난 Task를 고른다.
2. AI에게 "`docs/ai/task-list.md`의 T-xx를 구현해 줘"라고 맡긴다. AI는 CLAUDE.md의 "구현·수정 시 먼저 확인할 문서"를 읽고 시작한다.
3. **승인 필요** 표시가 있는 Task는 근거와 영향 범위를 먼저 설명받고 승인한 뒤 구현한다(CLAUDE.md "승인이 필요한 변경").
4. **결정 필요** 표시가 있는 Task는 코드 전에 결정 문서(`docs/ai/decisions/`)부터 작성한다.
5. 끝나면 현황판과 상세 블록의 상태를 `완료`로 바꾸고, 해당하는 재검토 목록 항목과 STATUS.md를 함께 갱신한다.

### 모든 Task의 공통 완료 조건

- `BuildAll.bat Debug`와 `BuildAll.bat Release`가 경고 증가 없이 성공한다.
- `RunTests.bat`가 전부 통과한다. 새 동작에는 테스트를 추가하고 `docs/ai/testing.md`에 검증 대상과 이유를 적는다.
- Engine Runtime → Editor/Game 의존 방향 규칙(architecture.md "의존 규칙")을 어기지 않는다.
- 공개 선언부 한글 문서 주석 규칙을 지킨다.
- 해결한 재검토 목록 항목은 체크하고, 결정·구현 상태가 바뀌면 관련 `docs/human/learning/` 요약과 STATUS.md를 갱신한다.

### 크기 기준

S = 파일 1~3개, 한 번의 작업으로 끝남 / M = 한 모듈 안 여러 파일, 테스트 포함 / L = 여러 모듈에 걸침. L은 가능하면 하위 Task로 나눠 맡긴다.

## 진행 현황판

상태 값: **미진행** / **진행중** / **완료**. Task를 시작·종료할 때 이 표와 아래 상세 블록의 `상태` 줄을 함께 바꾼다. 구분: 승인 = 구현 전 사용자 승인, 결정 = 결정 문서 먼저, 사용자 = 사용자가 결정.

| 상태 | 개수 |
|---|---|
| 미진행 | 28 |
| 진행중 | 0 |
| 완료 | 10 |

| ID | 영역 | Task | 선행 | 크기 | 구분 | 상태 |
|---|---|---|---|---|---|---|
| T01 | A 기반 | Math 규칙 확정(Quaternion·역행렬·Euler) | - | M | 결정 | 완료 |
| T02 | A 기반 | Frame Pacing과 Delta clamp | - | S~M | - | 완료 |
| T03 | A 기반 | 타입 안전 약한 UObject 참조 `TWeakObjectPtr` | - | M | 승인 | 완료 |
| T04 | A 기반 | World 파괴 중 정책 정리 | - | S~M | - | 완료 |
| T05 | A 기반 | Frustum Culling·앞면 winding | T01, T06 | M | - | 완료 (화면 컬링·winding 수동 확인 대기) |
| T06 | B 렌더링 | Depth Target·깊이 렌더링 | - | M | - | 완료 (T27 merge 완료, 에디터에서 화면 가림 재검증 대기) |
| T07 | B 렌더링 | Shader Library·PSO Cache | T06 | M~L | 승인 | 미진행 |
| T08 | B 렌더링 | Upload Buffer 페이지 할당기 | (T07 권장) | M | - | 완료 (실행 확인 대기) |
| T09 | B 렌더링 | `FLinearColor` 색 공간 | - | S | - | 완료 |
| T10 | B 렌더링 | Static Mesh·영구 GPU Buffer | T05, T06, T07 | L | 결정·승인 | 미진행 |
| T11 | B 렌더링 | 최소 Material·Texture | T09, T10 | L | - | 미진행 |
| T12 | B 렌더링 | Ambient + Directional 라이팅 | T11 | M | - | 미진행 |
| T13 | B 렌더링 | 그림자(추가 범위) | T12 | L | - | 미진행 |
| T14 | C 장면 | 수동 Property 등록 | T03 | M~L | 승인 | 미진행 |
| T15 | C 장면 | 직렬화·논리 Asset 경로 | T10, T14 | L | 결정 | 미진행 |
| T16 | C 장면 | Level·장면 저장·로드 | T15 | L | 승인 | 미진행 |
| T17 | C 장면 | World Context·편집↔플레이 전환 | T01, T16 | L | - | 미진행 |
| T18 | D 충돌·이동 | 충돌 라이브러리·충돌체 결정 | - | S~M | 결정 | 완료 (Jolt 채택, 충돌체 범위·포함 방식 확정) |
| T19 | D 충돌·이동 | Collision Component·충돌 월드 | T10, T18 | L | 승인 | 미진행 |
| T20 | D 충돌·이동 | Raycast·Sweep·Overlap | T01, T19 | L | - | 미진행 |
| T21 | D 충돌·이동 | 이동 입력·추적 카메라·Fixed Tick | T01, T02, T20 | L | - | 미진행 |
| T22 | E 진단·실행 | Debug Draw·상태 표시 | T07, T19 | M | - | 미진행 |
| T23 | E 진단·실행 | Debug Layer·PIX·DRED | (T06 권장) | S~M | - | 미진행 |
| T24 | E 진단·실행 | 패키징·exe·PDB 보존 | T16 | M | - | 미진행 |
| T25 | C 장면 | GC와 강한 참조 `TObjectPtr` | T03, T14 | L | 승인·결정 | 미진행 |
| T26 | E 진단·실행 | Frame 표시(FPS·프레임 시간) | T02 | S~M | - | 미진행 |
| T27 | C 장면 | 에디터 Actor 생성·삭제 UI | - | M | - | 완료 (수동 확인 대기) |
| T28 | C 장면 | 이동·회전·스케일 기즈모 | T01, T27 | M~L | - | 미진행 |
| V1 | F 수직 검증 | 충돌 질의 검증 | T20, T21 | S | - | 미진행 |
| V2 | F 수직 검증 | 기본 이동 | T20, T21 | M | - | 미진행 |
| V3 | F 수직 검증 | 벽 한 면 | T20, T21 | M | - | 미진행 |
| V4 | F 수직 검증 | 완만한 전환 | T20, T21 | M | - | 미진행 |
| V5 | F 수직 검증 | 날카로운 경계(90도) | T20, T21 | S | - | 미진행 |
| V6 | F 수직 검증 | 반복 검증 | T20, T21 | M | - | 미진행 |
| D1 | F 채택 | 채택 결정 | V1~V6 | - | 사용자 | 미진행 |
| G1~G3 | 채택 후 | 지상 보드 / 제한 벽면 / 연속 주행 | D1 | - | - | 미진행 (D1 대기) |

## 의존 순서 한눈에 보기

```text
[A 기반 정리]  T01 Math ─┬─ T05 Frustum/Culling
               T02 루프  │
               T03 약한참조├─ T04 World 파괴 정책
[B 렌더링]     T06 Depth ─ T07 Shader/PSO Cache ─ T08 Upload 할당기
               T09 색공간      │
                               ├─ T10 StaticMesh ─ T11 Material/Texture ─ T12 라이팅 ─ (T13 그림자)
[C 장면·속성]  T14 Property ─ T15 직렬화/Asset ─ T16 Level/저장·로드 ─ T17 편집↔플레이 월드
               T03 + T14 ─ T25 GC·TObjectPtr
               T27 Actor 생성·삭제 ─ T28 기즈모 (T01 필요, T16 이전에 장면을 구성하는 수단)
[D 충돌·이동]  T18 충돌 라이브러리 결정 ─ T19 Collision Component ─ T20 Raycast/Sweep ─ T21 이동·카메라
[E 진단·배포]  T22 Debug Draw ─ T23 GPU 진단 / T24 패키징·보존 / T02 ─ T26 Frame 표시
[F 수직 검증]  V1~V6 ─ D1 채택 결정 ─ G1~G3 (채택 후)
```

T01~T03, T06, T09는 서로 독립이라 병렬로 맡길 수 있다.

---

## A. 기반 정리

### T01 Math 규칙 확정: Quaternion·역행렬·Euler 순서 — **결정 필요**
- 상태: 완료 (Euler 순서 Roll→Pitch→Yaw, SIMD 미도입으로 사용자 확정: [결정 문서](decisions/Euler%20회전%20합성%20순서와%20SIMD%20사용%20결정.md))
- 목표: 회전·변환 수학을 확정해 이후 이동·충돌·카메라가 같은 규칙을 쓰게 한다.
- 선행: 없음
- 변경 범위: `JisooEngine/Source/Runtime/Core/Math`, `docs/ai/coordinate-system.md`, `docs/ai/decisions/`(Euler 합성 순서 결정 문서 신규), `JisooEngine/Tests/` 수학 테스트
- 완료 조건: Quaternion 곱·정규화·축각 변환, 4x4 역행렬, Rotator↔Quaternion 변환이 구현됨. 합성 순서가 coordinate-system.md에 명시됨. 알려진 값(90도 회전, `A * A⁻¹ = I`, 회전 합성)을 검증하는 테스트 통과. SIMD 사용 여부와 오차 허용치 정책을 결정 문서에 기록.
- 크기: M
- 재검토 목록: "최소 Math 타입…", "Euler 회전 합성 순서…"

### T02 Frame Pacing과 DeltaSeconds clamp
- 상태: 완료 (수동 확인 대기: Editor 실행 중 CPU 점유가 이전 `sleep_for(1ms)`보다 낮은지)
- 목표: 임시 `sleep_for(1ms)`를 실제 프레임 제어로 바꾸고 hitch가 Gameplay에 그대로 전달되지 않게 한다.
- 선행: 없음
- 변경 범위: `Runtime/Launch`(FEngineLoop), 시간 계산 로직 분리 시 `Runtime/Core`, 테스트
- 완료 조건: 시간 계산(Delta 산출·clamp)이 시계 주입 가능한 순수 로직으로 분리되어 단위 테스트(큰 hitch가 상한으로 잘림, 최소화 후 복귀 시 점프 없음) 통과. 대기 방식(VSync / Waitable Timer / `sleep_until`) 중 선택 이유를 결정 문서 또는 재검토 목록에 기록. Editor 실행 중 CPU 점유가 busy loop 때보다 낮음을 수동 확인 기록.
- 크기: S~M
- 재검토 목록: "`sleep_for(1ms)`…", "최대 DeltaSeconds clamp…". Fixed Tick 분리는 T20에서 다룬다.

### T03 타입 안전 약한 UObject 참조 `TWeakObjectPtr` — **승인 필요** (1안으로 사용자 승인)
- 상태: 완료
- 목표: 컨테이너와 객체 관계에 직접 저장한 `FObjectHandle`을 `TWeakObjectPtr<T>`로 교체해 타입 안전한 접근을 얻는다. 파괴나 슬롯 재사용 뒤에는 `nullptr`로 해석되어야 한다. `std::shared_ptr`은 쓰지 않는다. 강한 참조 `TObjectPtr`과 Owner·부착 관계의 강/약 결정은 GC 도입 Task(T25)로 미룬다. 이번에는 소유 관계도 `TWeakObjectPtr`로 통일한다.
- 선행: 없음
- 변경 범위: `Runtime/CoreUObject`(`TWeakObjectPtr`), `Runtime/Engine`의 World·Actor·Component 컨테이너와 호출부, 테스트
- 완료 조건: 기존 `CoreUObject.*`, `EngineLifecycle.*`, `SceneComponent.*`, `RenderScene.*` 테스트가 통과하고(API 변경분만 수정), 약한 참조 신규 테스트(파괴 후 `nullptr`, 슬롯 재사용 후 `nullptr`, 타입 불일치 시 `nullptr`)가 통과함. `std::shared_ptr`을 쓰지 않음.
- 크기: M (참조 타입과 단위 테스트 → 컨테이너·관계 교체로 2분할)
- 재검토 목록: "`FObjectHandle`을 타입 안전한…". "`Component → Owner`와…"는 T25로 넘긴다.

### T04 World 파괴 중 정책 정리
- 상태: 완료
- 목표: 파괴 중 World·Actor에 대한 접근 규칙을 명시하고 거부 동작을 구현한다.
- 선행: 없음 (T03과 같은 파일을 건드리므로 동시에 맡기지 않는다)
- 변경 범위: `Runtime/Engine/World.*`, `Actor.*`, `Runtime/CoreUObject/Object.*`, 테스트
- 완료 조건: `GetWorld()`의 PendingDestroy/BeginDestroyed 시점 규칙, `BeginDestroyed` 설정 시점이 architecture.md에 문서화됨. 파괴 중 World에서 `SpawnActor`·BeginPlay가 거부되는 테스트 통과. 기존 `UnregisterKeepsWorld*` 테스트 유지.
- 크기: S~M
- 재검토 목록: "`AActor::GetWorld()`…", "`BeginDestroyed` 상태…", "World 파괴 중 `SpawnActor`…"

### T05 Frustum Culling과 앞면 winding 확정
- 상태: 완료 (수동 확인 대기: 실행 중 뷰포트에서 삼각형이 앞쪽(-X)에서 보이고 뒤쪽에서는 사라지는지, 카메라를 돌려 화면 밖일 때 삼각형이 사라졌다 돌아오는지, Debug Layer 메시지 없음)
- 목표: Primitive Visibility를 `IsVisible()`뿐 아니라 View Frustum으로도 판정하고, 앞면 winding·Cull Mode를 확정한다.
- 선행: T01 (Bounds·변환), T06 권장
- 변경 범위: `Runtime/Render/Scene`(Visible 목록 수집), `Runtime/Render/Mesh`(PSO Cull Mode), `Runtime/Engine/Viewport`(Frustum 생성), 테스트
- 완료 조건: `FSceneView`에서 Frustum을 만들고 Proxy World Bounds와 교차 검사. 화면 밖 Proxy는 해당 프레임 MeshBatch 수집에서만 제외되고 Scene에는 남음(`RenderScene.VisibilitySkipsBatchWithoutRemovingProxy` 계열 테스트 추가). Cull Mode None을 Back으로 바꾸고 삼각형·이후 메시가 올바르게 보임을 coordinate-system.md의 winding 규칙과 함께 문서화.
- 크기: M

## B. 렌더링

### T06 Depth Target과 깊이 렌더링
- 상태: 완료 (수동 확인 대기: 겹친 삼각형의 화면 가림, 실행 중 Debug Layer 메시지 없음. T27 merge 완료, 에디터에서 Actor 두 개(색이 다른 삼각형, 깊이가 다른 위치)를 만들어 재검증 대기)
- 목표: Viewport RenderTarget에 Depth를 추가해 겹친 메시의 가림이 올바르게 렌더되게 한다.
- 선행: 없음
- 변경 범위: `Runtime/Render/Target`, `Runtime/Render/D3D12`, `Runtime/Render/Mesh`(Opaque PSO Depth 상태), `Renderer.cpp`, 리사이즈 경로
- 완료 조건: Main·off-screen Target마다 Depth 자원이 생성·리사이즈·해제됨(Fence 완료 후 해제). Opaque PSO가 Depth Test/Write 사용. 서로 다른 깊이의 삼각형 둘이 그리기 순서와 무관하게 올바르게 가려지는 장면을 수동 확인하고, Target 슬롯 수명·리사이즈 계약은 테스트. Debug Layer에서 오류·경고 없음.
- 크기: M

### T07 Shader Library와 Root Signature·PSO Cache — **승인 필요**
- 상태: 미진행
- 목표: `DefaultMesh.hlsl` 직접 경로를 Shader Library와 Key 기반 PSO 조회로 교체한다.
- 선행: T06
- 변경 범위: `Runtime/Render/Mesh`(FOpaqueMeshPass), `Runtime/Render/D3D12`, `JisooEngine/Shaders`, 테스트
- 완료 조건: Shader·Root Signature·PSO가 한 번 초기화·종료되고 Pass는 Key(Shader, Root Signature, Input Layout, RT Format, Rasterizer/Blend/Depth)로 요청함. 같은 Key 두 번 요청 시 같은 PSO가 반환되는 테스트. 셰이더 컴파일 실패가 명확한 오류로 보고됨. Pass마다 Root Parameter 구성이 달라질 때를 위해 Root Constants slot 0 전제 계약을 확장(재검토 목록 마지막 항목). Render Graph·RHI는 도입하지 않는다.
- 크기: M~L

### T08 Dynamic Upload Buffer 페이지 할당기
- 상태: 완료 (page 규칙은 Fence 완료 값을 주입받는 `FUploadPageAllocator`로 분리해 단위 테스트, 렌더 결과는 Renderer Readback 테스트로 확인. 수동 확인 대기: 에디터 실행에서 삼각형이 정상으로 그려지는지, 할당 실패 시 Visual Studio 출력 창에 진단 로그가 보이는지)
- 목표: 고정 단일 용량 Upload Buffer를 프레임별 페이지 기반 선형 할당기로 확장한다.
- 선행: T07 권장 (독립 진행 가능)
- 변경 범위: `Runtime/Render/D3D12` 또는 `Render/Mesh`의 FrameResource·Upload 관련 코드, 테스트
- 완료 조건: 페이지 초과 시 새 페이지 사용, 기본 페이지보다 큰 요청은 전용 페이지 처리. 프레임 Fence 완료 전 페이지 재사용 없음(테스트). 할당 실패가 Draw 누락으로 숨지 않고 진단 로그로 드러남. 정점이 기존 용량을 넘는 장면에서 정상 렌더.
- 크기: M

### T09 `FLinearColor` 색 공간 계약
- 상태: 완료 (수동 확인 대기: 회색 0.5 입력의 화면 밝기)
- 목표: 입력 색의 sRGB/Linear 구분을 API 경계에서 명시하고 최종 출력에서만 sRGB 변환한다.
- 선행: 없음
- 변경 범위: `Runtime/Core/Math`(색 타입), SwapChain·RenderTarget 포맷 설정, 셰이더 출력
- 완료 조건: sRGB→Linear 변환 API와 단위 테스트(알려진 값). 출력 경계의 변환 위치가 문서화됨. 회색 `0.5` 입력이 의도한 밝기로 보임을 수동 확인.
- 크기: S

### T10 Static Mesh와 영구 GPU Buffer — **결정 필요**
- 상태: 미진행
- 목표: 파일에서 읽은 메시를 `UStaticMeshComponent`로 배치해 렌더한다.
- 선행: T05, T06, T07
- 변경 범위: `Runtime/Engine/Components`(UStaticMeshComponent), `Runtime/Render/Scene`(FStaticMeshSceneProxy), `Runtime/Render/Mesh`(Geometry 영구 Buffer·Handle), 메시 로더(신규, 위치는 승인 시 확정), 테스트. 결정 문서: 최소 메시 포맷(OBJ 등)과 Geometry render reference 형태
- 완료 조건: 샘플 메시 1개(`JisooEngine/Content`)를 로드해 Editor·Game 양쪽에서 렌더. Proxy는 Component 포인터 없이 Geometry Handle만 보유(기존 Scene 분리 결정 유지). GPU Buffer 해제는 Fence 완료 뒤. 로더 단위 테스트(정점·인덱스 수, 잘못된 파일 거부). 사용자가 쓸 포맷과 첫 지형·보드 에셋이 정해져야 하므로 결정 후 착수.
- 크기: L (로더 / Geometry 자원 / Component·Proxy로 3분할 권장)
- 비고: 새 모듈·계층이 생기면 CLAUDE.md 규칙에 따라 승인 필요.

### T11 최소 Material과 Texture
- 상태: 미진행
- 목표: 기본 색·텍스처를 가진 Material을 Proxy가 render reference로 참조하게 한다.
- 선행: T10, T09
- 변경 범위: `Runtime/Render/Mesh`(Material 입력), `Runtime/Render/D3D12`(Texture 업로드·SRV), `JisooEngine/Shaders`, `FMeshDrawCommand::SortKey`
- 완료 조건: 같은 메시에 서로 다른 Material 둘을 적용해 렌더. Texture 로드(포맷 1종)·업로드·Descriptor 수명이 Fence와 연동됨. SortKey가 `PSO → Material Binding → Mesh`의 안정 ID 순서이고(포인터 주소 금지) 정렬 결과 테스트 통과. 재검토 목록의 Shader Permutation 기준(동적 값은 Binding, 구조 변화만 Permutation)을 결정 문서에 반영.
- 크기: L

### T12 Ambient + Directional 라이팅
- 상태: 미진행
- 목표: 단순 셰이딩으로 입체감을 준다.
- 선행: T11
- 변경 범위: `Runtime/Engine/Components`(Light Component), `Runtime/Render/Scene`(Light Proxy 값), `JisooEngine/Shaders`, 법선 정점 데이터
- 완료 조건: Directional Light 방향·색 변경이 렌더에 반영(Component → Proxy 값 갱신 경로 테스트). Light 방향이 좌표계 문서(+X Forward, +Z Up)와 일치함을 수동 확인. 라이팅 계산이 Linear 공간에서 수행됨.
- 크기: M

### T13 그림자 (추가 범위)
- 상태: 미진행
- 목표: Directional Light의 단일 그림자 맵. 다수 광원·CSM은 보류.
- 선행: T12
- 변경 범위: 새 Shadow Depth Pass(`FMeshPass` 계약 사용), `IsRelevant` 입력을 View·Primitive relevance context로 확장
- 완료 조건: Cast Shadow 플래그가 꺼진 Primitive는 그림자에서 제외(테스트). 그림자 맵 크기·bias 조정 가능. 우선순위가 낮아 수직 검증이 끝난 뒤 진행해도 된다.
- 크기: L

## C. 장면·속성·저장

### T14 수동 Property 등록 — **승인 필요**
- 상태: 미진행
- 목표: 자동 생성기 없이, 직접 작성한 등록 코드로 Component·Actor 속성을 열거·읽기·쓰기 할 수 있게 한다.
- 선행: T03
- 변경 범위: `Runtime/CoreUObject`(Property 메타데이터), 대표 클래스 몇 개의 등록 코드, 테스트. 자동 UProperty 생성기는 범위 밖
- 완료 조건: 대표 속성(Transform, Visibility 등)을 이름으로 get/set하는 테스트. 잘못된 타입 설정 거부. Property 편집 패널(T17)이 쓸 수 있는 열거 API 제공.
- 크기: M~L

### T15 직렬화와 논리 Asset 경로 — **결정 필요**
- 상태: 미진행
- 목표: 객체·Asset을 저장·복원하는 직렬화 계층과 논리 콘텐츠 경로 규칙을 만든다.
- 선행: T14, T10
- 변경 범위: `Runtime/CoreUObject`(Archive), 이름 기반 Class Registry, 콘텐츠 경로 해석, 결정 문서(파일 포맷·경로 규칙)
- 완료 조건: Property를 가진 객체가 저장 → 로드 후 동일 값으로 복원되는 왕복 테스트. 물리 경로가 아닌 논리 경로가 직렬화됨. 알 수 없는 클래스·깨진 파일은 크래시 없이 오류 반환.
- 크기: L

### T16 Level과 장면 저장·로드
- 상태: 미진행
- 목표: 배치한 Actor 집합을 파일로 저장하고 다시 불러온다. `UWorld → ULevel → Actor` 구조 채택 여부를 결정한다.
- 선행: T15
- 변경 범위: `Runtime/Engine`(World/Level), Editor 저장·열기 메뉴, 샘플 장면 파일
- 완료 조건: 샘플 장면 저장 → 재시작 → 로드 시 Actor 수·Transform 동일(테스트). Game 시작 시 장면 연결(임시 `RenderValidationTriangle` 제거). Level 도입 시 근거를 설명하고 승인받음.
- 크기: L
- 비고: 에디터에서 Actor를 배치하는 수단은 T27(생성·삭제)과 T28(기즈모)이다. T16은 T27·T28로 배치한 Actor 집합을 저장·로드한다. 저장·로드 테스트는 코드로 만든 Actor로도 가능해 선행 칸에는 넣지 않았다.

### T17 World Context와 편집 ↔ 플레이 전환
- 상태: 미진행
- 목표: Editor World와 Play World를 분리해 실행 후 편집 상태를 복원한다.
- 선행: T01, T16
- 변경 범위: `Runtime/Engine`(World Context), `Editor/Engine`, `Editor/UI`(Play/Stop, 속성 패널), 공용 Selection
- 회전 규칙: 회전은 Quaternion으로 저장·합성·보간하고 Rotator(Euler)는 사용자 입력과 표시 경계에서만 쓴다. Pitch ±90도 부근에서 Quaternion을 Rotator로 되돌린 값을 저장했다가 다시 읽어 쓰는 구조는 만들지 않는다(그 구간에서 Yaw·Roll 분해가 모호하다. T01 결정 문서 참조).
- 완료 조건: Play 중 변경이 Stop 후 사라지고 편집 상태가 유지됨(테스트). Editor World와 Play World가 별도 Scene을 가짐. 속성 패널에서 선택 Actor의 Property 편집 가능. 속성 패널의 Rotator 표시·입력은 Quaternion과 상호 변환만 하고 저장되는 값은 Quaternion이며, 패널에서 Rotator를 편집해도 Pitch ±90도 근처에서 값이 튀지 않음(테스트). Viewport Camera·Layout 상태 복원 범위도 이 Task에서 결정.
- 크기: L (World Context / Play 전환 / 속성 패널로 분할 권장)

### T25 GC와 강한 참조 `TObjectPtr` — **승인 필요 · 결정 필요**
- 상태: 미진행
- 목표: GC 도입 시 Outer, 강한 참조, Root Set, 도달성 규칙을 확정하고 `TObjectPtr`을 추가한다. `Component → Owner`와 `SceneComponent → AttachParent/Children`의 강/약 구분을 결정하고, 수동 연쇄 파괴와 GC의 역할을 재검토한다.
- 선행: T03, T14 (GC가 Property 참조를 추적하므로)
- 변경 범위: `Runtime/CoreUObject`(GC, `TObjectPtr`, Root Set), `Runtime/Engine`의 소유 관계, 결정 문서(`docs/ai/decisions/`), 테스트
- 완료 조건: 도달성 테스트 통과(Root Set에서 닿지 않는 객체는 수집되고 강한 참조로 닿는 객체는 유지됨). 기존 테스트 통과. Owner·부착 관계의 강/약 결정과 수동 연쇄 파괴와의 역할이 결정 문서에 기록됨.
- 크기: L

### T27 에디터 Actor 생성·삭제 UI
- 상태: 완료 (수동 확인 대기: 색이 다른 삼각형 생성·삭제와 T06 가림 재검증, 절차는 testing.md "수동 확인: T06 가림 재검증")
- 목표: World Outliner에서 Actor를 생성·삭제하고 생성한 Actor의 위치를 지정할 수 있다. 초기에는 `UTriangleComponent` Actor만 만들고, T10 이후 Static Mesh를 추가한다. T06 가림 재검증에 쓸 색이 다른 삼각형을 만들 수 있어야 한다.
- 선행: 없음
- 변경 범위: `JisooEngine/Source/Editor/UI`(World Outliner Panel), Editor가 World에 Actor를 Spawn·Destroy하는 경로(`Runtime/Engine` 공개 API가 필요하면 최소로), 삼각형 색 지정(Component 속성 또는 생성 시 색 인자. 새 추상화는 만들지 않는다), 테스트
- 완료 조건: Outliner에서 Actor를 생성하면 World와 Render Scene Proxy가 생기고 삭제하면 제거된다(`RenderScene.ActorDestroyRemovesProxy`류 테스트 재사용 가능). 생성·삭제 로직은 UI와 분리된 함수로 단위 테스트. `BuildAll.bat Debug`·`Release`와 `RunTests.bat` 통과. 수동 확인: Editor에서 색이 다른 삼각형을 둘 이상 만들어 화면에 보이는지, 이어서 깊이가 다른 위치로 겹쳐 T06 가림을 재검증.
- 크기: M
- 구분: 새 UI Panel 기능만 추가하고 새 모듈·타깃·계층이 없어 승인 불필요로 판단했다. 공개 API 추가가 필요하면 그 시점에 승인받는다.

### T28 이동·회전·스케일 기즈모
- 상태: 미진행
- 목표: Viewport에서 선택한 Actor를 기즈모로 이동·회전·스케일한다.
- 선행: T01, T27
- 변경 범위: `Editor/Viewport`, `Editor/UI`(기즈모 입력·그리기). 그리기는 ImGui 오버레이로 하면 T22의 Line Pass에 의존하지 않는다(기본 방침, 구현 때 확정). Line 렌더가 필요해지면 T22와 중복 여부를 확인한 뒤 선행을 조정한다.
- 회전 규칙: 회전은 Quaternion으로 저장·합성하고 Rotator(Euler)는 입력·표시 경계에서만 쓴다. Pitch ±90도 부근에서 Quaternion을 Rotator로 되돌린 값을 저장했다가 다시 읽어 쓰는 구조는 만들지 않는다(T01 결정 문서 참조).
- 완료 조건: 기즈모 드래그 계산(축 투영, 이동량·회전량·스케일량)을 순수 로직으로 분리해 단위 테스트 통과. 회전 드래그가 Quaternion으로 누적되고 Pitch ±90도 근처에서도 값이 튀지 않는 테스트 통과. `BuildAll.bat Debug`·`Release`와 `RunTests.bat` 통과. 수동 확인: Editor에서 Actor를 기즈모로 이동·회전·스케일.
- 크기: M~L
- 구분: Editor 안의 입력 도구이며 새 모듈·타깃·계층을 만들지 않으므로 승인 불필요로 판단했다. 기즈모를 위한 새 렌더 경로나 추상화가 필요해지면 그때 승인받는다.

## D. 충돌·이동

### T18 충돌 라이브러리와 충돌체 형태 결정
- 상태: 완료 (Jolt Physics 채택으로 사용자 확정: [결정 문서](decisions/충돌%20라이브러리와%20충돌체%20형태%20결정.md). 충돌체 범위와 ThirdParty 소스 복사 포함 방식도 2026-12-07 사용자가 확정)
- 목표: 직접 구현 vs 물리 라이브러리, 충돌체 형태(Box/Sphere/Capsule/Mesh)를 확정한다.
- 선행: 없음 (조사 Task)
- 변경 범위: `docs/ai/decisions/` 결정 문서만. 코드 없음
- 완료 조건: 후보 2~3개를 요구 기능(정적 지형, 이동 충돌체, Raycast·Sweep·필터·겹침, 법선·접촉점 조회)으로 비교하고 권장안을 제시. 사용자가 승인하면 확정. 참고: UE5 소스(`C:\UE5.8.2-Source`)와 이전 엔진 코드.
- 크기: S~M

### T19 Collision Component와 충돌 월드
- 상태: 미진행
- 목표: Component 등록 단계에서 충돌 상태를 만들고 Game Scene·Render Scene과 분리된 충돌 월드에 연결한다.
- 선행: T18, T10
- 변경 범위: `Runtime/Engine/Components`(충돌 Component), `Runtime/Physics`(신규 — 승인 필요), 빌드 설정, Jolt 포함(고정 버전 소스 복사, CRT /MD 맞춤, 단위 cm↔m 환산, 위쪽 +Z 설정)
- Jolt 채택(T18). 이동 로직은 직접 작성하고 Jolt는 충돌 질의에 쓴다. `Runtime/Physics` 모듈 신설과 ThirdParty 포함 방식은 승인 필요.
- 완료 조건: 등록·해제 순서와 실패 처리가 문서화됨(`OnRegister`/`OnUnregister` 규칙). 충돌체 등록 후 제거 시 충돌 월드에 남지 않음(테스트). Render Scene 의존 없음.
- 크기: L

### T20 충돌 질의: Raycast·Sweep·Overlap
- 상태: 미진행
- 목표: 개발 계획 2단계 수직 검증에 필요한 질의를 제공한다.
- 선행: T19, T01
- 변경 범위: 충돌 모듈, 테스트
- 질의 결과는 Sweep 기준 법선과 면 기준 법선, 시작 시 겹침과 그 깊이를 구분한다(T18 문서 참조).
- 완료 조건: 평지·경사·벽·구석에 대해 접촉 위치·법선·거리가 기대값과 일치(수치 테스트). 필터(채널)와 자기 자신 무시. Sweep이 터널링 없이 벽에서 멈춤.
- 크기: L (Raycast / Sweep / Overlap·필터로 분할 권장)

### T21 이동 입력·추적 카메라와 Fixed Tick
- 상태: 미진행
- 목표: Game에서 입력으로 이동체를 움직이고 카메라가 따라가게 한다. Physics는 Fixed Tick으로 분리한다.
- 선행: T01, T02, T20
- 회전 규칙: 회전은 Quaternion으로 저장·합성·보간하고 Rotator(Euler)는 사용자 입력과 표시 경계에서만 쓴다. Pitch ±90도 부근에서 Quaternion을 Rotator로 되돌린 값을 저장했다가 다시 읽어 쓰는 구조는 만들지 않는다(T01 결정 문서 참조).
- 변경 범위: `Runtime/Engine`(Tick 구조, Fixed Tick accumulator), 입력 매핑, `Runtime/Engine/Viewport`(Game Viewport Client 카메라), `JisooGame/Source/Runtime`(필요 시)
- 완료 조건: accumulator·최대 substep·느린 프레임 처리 정책이 문서화되고 단위 테스트(프레임 시간이 달라도 Fixed 스텝 수 일정) 통과. 프레임 순서 `입력 → 이동·충돌 → 카메라 → 렌더`가 테스트로 고정됨. Game Viewport 카메라의 Pitch·Yaw 입력은 Quaternion 또는 clamp된 Pitch·Yaw 상태에서 만들고 Rotator를 되읽어 재저장하지 않으며, Pitch ±90도 부근 입력에서 ViewMatrix가 뒤집히지 않음(테스트). Game 실행에서 이동체와 추적 카메라 동작을 수동 확인.
- 크기: L
- 비고: Tick Function·Manager 도입은 여전히 보류. 필요성이 생기면 별도 승인 Task로 만든다.

## E. 진단·실행

### T22 Debug Draw와 상태 표시
- 상태: 미진행
- 목표: 충돌체·접촉점·법선·속도·이동 상태를 화면에 그린다.
- 선행: T19 (표시 대상), 라인 렌더용 PSO는 T07
- 변경 범위: `Runtime/Render`(Line Pass), Editor·Game 표시 토글
- 완료 조건: 충돌체 외곽선·접촉점·법선 화살표를 토글로 표시. Debug 그리기 데이터는 프레임 로컬 값으로 전달(Component 포인터 역참조 금지).
- 크기: M

### T23 GPU 진단: Debug Layer·PIX·DRED
- 상태: 미진행
- 목표: 렌더링 오류 조사를 쉽게 한다.
- 선행: 없음 (T06 이후 권장)
- 변경 범위: `Runtime/Render/D3D12`(Debug Layer 설정, 오브젝트 이름 지정, DRED 옵션), 문서
- 완료 조건: Debug 구성에서 Debug Layer 메시지가 로그로 남고 Release에서는 꺼짐. 주요 자원에 이름이 붙어 PIX 캡처에서 식별 가능. DRED는 옵션 플래그로 켜고 끌 수 있음. 사용법을 `docs/human/getting-started.md`에 추가.
- 크기: S~M

### T24 IDE 밖 실행·패키징과 빌드 보존
- 상태: 미진행
- 목표: 독립 실행 가능한 배포 폴더와 exe·PDB·소스 버전 보존 절차를 만든다.
- 선행: T16 (콘텐츠 로드 후가 의미 있음)
- 변경 범위: `Scripts/`, 루트·JisooGame CMake, `.bat`
- 완료 조건: 스크립트 한 번으로 exe·PDB·콘텐츠·설정이 담긴 폴더 생성 후 Visual Studio 없이 실행됨. 소스 커밋 해시가 빌드에 기록됨. 크래시 덤프를 PDB로 분석하는 절차를 문서화하고 의도적 크래시로 확인.
- 크기: M

### T26 Frame 표시(FPS·프레임 시간) — 결정 완료: Game은 창 제목 표시(B안)
- 상태: 미진행
- 목표: Editor 화면에 FPS와 프레임 시간(ms)을 보여 주고, Game 실행 파일은 창 제목 표시줄에 FPS를 표시한다.
- 선행: T02 (시계 주입형 `FFrameTimer`가 프레임 시간의 원천). 현재 Editor ImGui 기반은 이미 구현되어 있어 별도 선행이 아니다.
- 변경 범위: `JisooEngine/Source/Editor/UI`(Viewport 모서리 ImGui 오버레이), Engine이 프레임 시간 값을 읽기 전용으로 제공하는 최소 인터페이스(`Runtime/Engine` 또는 `Runtime/Launch`, 새 모듈·타깃 없음), `Runtime/Platform/Windows`의 `FWindowsWindow`에 창 제목 갱신 기능(`SetWindowText` 기반, 현재 제목 변경 API가 없어 추가 필요), Game 실행 경로의 제목 갱신 호출, `JisooEngine/Tests/` 계산·포맷 테스트
- 기본 방침(사소한 선택, 구현 때 문서에 기록): Editor 표시 위치는 Viewport 모서리 오버레이, 갱신 주기는 약 0.25초 평균, 표시 항목은 FPS·평균 frame ms·최대 frame ms. Game 제목 갱신 주기도 같은 약 0.25초이며 FPS 계산 로직은 Editor와 공유한다.
- 완료 조건: 프레임 시간 이동 평균·FPS 계산이 순수 로직으로 분리되어 단위 테스트 통과(일정 간격 입력 → 기대 FPS, 갱신 주기 경계, 0 프레임 시간 입력 방어). 창 제목 문자열 생성(포맷)을 순수 함수로 분리해 단위 테스트 통과. `BuildAll.bat Debug`·`Release`와 `RunTests.bat` 통과. Game 실행 파일이 ImGui를 링크하지 않는 기존 규칙과 의존 방향 규칙 유지. 수동 확인 항목으로 따로 적는다: Editor 실행에서 오버레이 표시가 뜨는지, Game 실행에서 창 제목에 FPS가 갱신되어 표시되는지.
- 크기: S~M (Editor 오버레이, 공유 계산 로직, Game 창 제목 갱신으로 세 갈래)
- 결정: Game 실행 파일(ImGui 없음)의 FPS 표시는 사용자가 B안(창 제목 표시줄, `SetWindowText`)으로 확정했다. 검토한 대안은 A(Editor에서만 표시), C(Game용 최소 텍스트 렌더링, 새 렌더 기능이라 별도 승인 필요)였다.
- 비고: 제목 표시는 창 모드에서만 보이고 풀스크린에서는 보이지 않는다. 필요해지면 C안을 별도 Task로 올린다.

## F. 기능 수직 검증과 채택 (개발 계획 2·3절)

수직 검증은 임시 모델과 최소 이동으로 실험한다. T20 직후 Jolt로 V3·V4를 먼저 시험하고, 막히면 PhysX나 직접 구현으로 되돌리는 것을 검토한다(T18). 각 V Task의 결과는 `docs/ai/` 검증 기록과 `.portfolio/ai-worklog/`에 남긴다. 선행은 모두 T20·T21이다.

| ID | 목표 | 완료 조건 | 크기 | 상태 |
|---|---|---|---|---|
| V1 | 충돌 질의 검증: 평지·경사·벽의 접촉 위치·법선·Sweep 결과 | 케이스별 기대값 표와 통과한 테스트 | S | 미진행 |
| V2 | 기본 이동: 최소 가속·회전·정지, 접촉 유지·낙하 | 프레임 시간을 바꿔도 같은 궤적(허용 오차 내)을 보이는 테스트 | M | 미진행 |
| V3 | 벽 한 면: 붙은 상태의 이동·자세 유지, 이탈 방향·속도 | 지정 벽에서 반복 실행 시 같은 결과, 이탈 속도 기록 | M | 미진행 |
| V4 | 완만한 전환: 바닥 → 벽 표면 선택·충돌·속도·자세 | 곡면 전환 장면에서 끊김 없이 통과하는 실행 결과 기록 | M | 미진행 |
| V5 | 날카로운 경계(90도): 실패 원인 조사. 성공은 필수 아님 | 실패 조건과 원인 가설 문서 | S | 미진행 |
| V6 | 반복 검증: 속도·진입 방향·프레임 조건 비교, 카메라·입력 일관성 | 조건 표와 성공·실패 비율 기록 | M | 미진행 |

### D1 채택 결정 — **사용자 결정**
- 상태: 미진행
- 선행: V1~V6
- 내용: 가능한 지형·조건과 남은 위험을 정리하고 채택·범위 축소·보류를 결정한다. AI는 결과 요약과 권장안을 제시하고, 결정은 사용자가 한다.
- 완료 조건: 결정 문서(`docs/ai/decisions/`)와 STATUS.md 갱신.

### 채택 후 단계 (D1이 "채택"일 때 세부 Task로 분해)

| ID | 단계 | 범위 | 남길 결과물 | 상태 |
|---|---|---|---|---|
| G1 | 지상 보드 | 가속·회전·제동·드리프트, 작은 주행 구역 (`JisooGame/Source/Runtime`) | 설정 수정·상태 확인·재시작이 가능한 독립 실행 빌드 | 미진행 (D1 대기) |
| G2 | 제한된 벽면 주행 | 지정 표면의 진입·주행·이탈·착지 | 지원 조건에서 반복 동작하고 실패 이유를 확인할 수 있는 빌드 | 미진행 (D1 대기) |
| G3 | 연속 주행 연구 | 바닥↔벽·벽↔벽 경계 확장 (지연 시 축소) | 성공 범위·실패 조건 기록, 안정 기능만 통합 | 미진행 (D1 대기) |

G1~G3은 D1 이후 이 문서에 하위 Task로 풀어 쓴다. 우산·공중 공격은 범위에서 제외한다.

## 보류 항목 (Task로 만들지 않음)

개발 계획과 재검토 목록에서 "필요해질 때"로 미룬 것들이다. 조건이 생기면 새 Task로 올린다.

| 항목 | 올리는 조건 |
|---|---|
| 동적 모듈(DLL) | 정적 링크의 한계가 실제로 드러날 때 |
| 자동 UProperty 생성기 / Clang 기반 분석기 | 수동 Property 등록이 부담될 때 |
| CDO·Archetype | 기본값 관리가 한계일 때 (GC는 T25로 올렸다) |
| Tick Function·Tick Manager | Tick 선후행·병렬 실행이 필요할 때 |
| Render Thread, 비동기 update queue, SceneInfo·공간 인덱스 | 단일 스레드가 병목으로 측정될 때 |
| 다수 광원·CSM | 그림자 범위를 넓힐 때 |
| Lua 이벤트, 스켈레탈·애니메이션·파티클·래그돌 | 수직 검증 이후 별도 판단 |
| Pass별 Batch 분배(전체 순회 교체) | Pass·Batch 수가 커질 때 |
| GUObjectArray 슬롯 축소, Pending batch 할당 최적화 | 메모리·프레임 비용이 측정될 때 |

## 해석 메모

- "AI 친화 엔진 계획"에 해당하는 별도 문서는 저장소에 없어, `development-plan.md`, `architecture.md`, `implementation-revisit-list.md`, `testing.md`, STATUS.md를 근거로 통합했다.
- 파일 경로는 현재 폴더 구조 기준이며, 새 모듈·폴더가 필요한 Task는 구현 전에 승인을 받는다.
