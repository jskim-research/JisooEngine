# 현재 상태

> 갱신: 2026-12-07

## 한 줄
DX12 엔진의 **기반 구현 단계**. 객체 시스템 → Game/Render Scene → 삼각형 렌더 → Editor 뷰포트·입력·ImGui UI까지 동작한다.

## 되는 것
- 객체 시스템(UObject), World → Actor → Component 생명주기
- Game Scene / Render Scene 분리(FScene, Proxy, Handle)
- 메시 제출 경로(MeshBatch → Pass → DrawCommand)로 삼각형 렌더
- Main·off-screen Target마다 Depth를 두고 Opaque Pass가 Depth Test·Write로 가림 처리(T06)
- View Frustum Culling(화면 밖 Proxy는 MeshBatch 수집에서만 제외)과 앞면 winding(CW)·Back Cull(T05)
- Editor: 단일 뷰포트(2·4분할 구조만 있고 미활성), 입력 라우팅, 비행 카메라(우클릭+휠 또는 Viewport 툴바로 속도 조절, F로 선택 Actor 포커스, E10·수동 확인 대기), ImGui UI, World Outliner에서 색·위치를 지정한 삼각형 Actor 생성·삭제(T27), Delete·Ctrl+D 단축키와 가시성 체크박스(E13, 수동 확인 대기)
- Editor 공용 선택: `FEditorContext`의 단일 선택, 파괴된 Actor는 자동으로 빔(E01, 수동 확인 대기)
- Details 패널: 선택 Actor의 Root Component 상대 Location·Rotation·Scale 편집, 회전은 Quaternion 저장(E03, 수동 확인 대기)
- Line Pass(Opaque 다음, Depth Test만·Write 없음)와 Editor 뷰포트 바닥 Grid·X/Y/Z 축, `View > Grid`로 켜고 끔. 물체에 가려짐은 Readback 테스트로 확인, 화면 수동 확인 대기(E08)
- 프레임 제어: VSync + 고해상도 Waitable Timer 상한, Delta 상한 0.1초(`FFrameTimer`)
- Frame 표시(E12, 수동 확인 대기): Editor는 Viewport 모서리에 FPS·평균·최대 ms, Game은 창 제목에 FPS
- Dynamic Upload: FrameResource마다 64KB page 선형 할당, 초과 시 다음 page, 큰 Batch는 전용 page, Fence 완료 전 재사용 없음, 실패는 진단 로그(T08)
- 색 공간 계약: `FLinearColor`는 Linear, sRGB 입력은 `FromSRGB`, sRGB 인코딩은 셰이더 최종 출력에서만([아키텍처](docs/ai/architecture.md))

## 아직 없는 것
충돌, 라이팅, Static Mesh·Material, 장면 저장·로드. 보드·벽면 주행은 기반 이후 검증하고 채택 여부를 정한다([개발 계획](docs/human/development-plan.md)).

## 핵심 결정
| 결정 | 이유 | 상세 |
|---|---|---|
| Render Scene은 Component 포인터 없이 값만 받는다 | 게임 객체와 렌더러의 의존·수명 경계를 만들기 위해 | [결정](docs/ai/decisions/Game%20Scene과%20Render%20Scene%20책임%20분리%20결정.md) |
| Proxy → MeshBatch → PassProcessor로 메시를 제출한다 | 하나의 Geometry를 여러 Pass에서 재사용하기 위해 | [결정](docs/ai/decisions/Proxy-MeshBatch-PassProcessor%20메시%20제출%20결정.md) |
| 공통 객체 시스템(UClass·UObject·Handle)을 먼저 만든다 | World·Actor·Component가 같은 타입 식별과 수명 관리를 쓰기 위해 | [결정](docs/ai/decisions/초기%20UObject%20객체%20시스템%20결정.md) |
| Engine·Editor·Game 빌드 타깃을 분리한다 | 의존 방향을 지키기 위해 | [결정](docs/ai/decisions/Engine·Editor·Game%20빌드%20타깃%20분리%20결정.md) |
| Euler는 Roll→Pitch→Yaw, 저장·합성은 Quaternion, SIMD는 미도입 | 언리얼과 같은 계열이며 카메라 규칙과 일치하고, 병목 근거가 아직 없어서 | [결정](docs/ai/decisions/Euler%20회전%20합성%20순서와%20SIMD%20사용%20결정.md) |
| 색은 Linear로 계산하고 최종 출력에서만 sRGB로 인코딩한다 | 조명·혼합을 올바른 공간에서 하고 ImGui와 BackBuffer 포맷을 공유하기 위해 | [아키텍처](docs/ai/architecture.md) |
| 충돌은 Jolt Physics를 질의 전용으로 채택한다 | 벽 주행 검증에서 충돌 정확도를 검증된 라이브러리에 맡기고 이동 제어에 집중하기 위해 | [결정](docs/ai/decisions/충돌%20라이브러리와%20충돌체%20형태%20결정.md) |
| 삼각형 앞면은 화면 기준 CW, Opaque PSO는 Back Cull | D3D 기본이자 Unreal과 같아 왼손 좌표계와 가져오기 규칙이 단순해서 | [결정](docs/ai/decisions/삼각형%20앞면%20winding과%20Cull%20Mode%20결정.md) |
| 에디터 공용 상태는 `FEditorEngine`이 소유한 `FEditorContext`에 둔다 | Panel·Viewport가 서로나 UI에 의존하지 않고 선택을 공유하기 위해 | [결정](docs/ai/decisions/에디터%20Context와%20공용%20Selection%20결정.md) |
| Grid는 Actor가 아니라 Editor ViewportClient가 ViewFamily에 싣는 선 목록이고, Line Pass가 Opaque 뒤에 Depth Test(Write 없음)로 그린다 | 물체에 가려지면서 Game·저장·Outliner에 섞이지 않고 Debug Draw·선택 상자가 같은 경로를 쓰게 하기 위해 | [결정](docs/ai/decisions/Editor%20Grid와%20Line%20Pass%20결정.md) |
| 코드 주석은 Epic 방식의 한글로 쓴다 | 코드로 알기 어려운 의도·계약만 남기고 빠르게 학습하기 위해 | [결정](docs/ai/decisions/Epic%20Games%20방식%20한글%20코드%20주석%20결정.md) |

## 남은 문제 (임시 구현)
- UObject 참조는 `TWeakObjectPtr`(약한 참조)만 있음. 강한 참조·GC는 T25에서 도입
- 셰이더는 `DefaultMesh.hlsl` 하나를 Opaque·Line Pass가 각자 직접 컴파일(Shader Library·PSO Cache 없음)
- Depth는 sampling 불가 형식 고정, Target 해제·Resize는 GPU 전체 대기(T06)
- Upload page는 Slot마다 따로 두고 기본 page를 줄이지 않음(T08)
- 선은 1 pixel aliased(먼 Grid Moire), Grid는 ±50m 고정 범위(E08)
- 전체 목록 52개(미완료 37): [재검토 목록](docs/ai/implementation-revisit-list.md)

## 더 보기
[구현 Task 목록](docs/ai/task-list.md) · [에디터 Task 목록](docs/ai/editor-task-list.md) · [아키텍처](docs/ai/architecture.md) · [테스트](docs/ai/testing.md) · [시작하기](docs/human/getting-started.md) · [학습 노트](docs/human/learning) · 주제별 요약: [Scene 분리](docs/human/learning/Game-Scene과-Render-Scene.md) · [Upload 버퍼](docs/human/learning/Upload-버퍼와-page-할당기.md)
