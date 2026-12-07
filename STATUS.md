# 현재 상태

> 갱신: 2026-12-07

## 한 줄
DX12 엔진의 **기반 구현 단계**. 객체 시스템 → Game/Render Scene → 삼각형 렌더 → Editor 뷰포트·입력·ImGui UI까지 동작한다.

## 되는 것
- 객체 시스템(UObject), World → Actor → Component 생명주기
- Game Scene / Render Scene 분리(FScene, Proxy, Handle)
- 메시 제출 경로(MeshBatch → Pass → DrawCommand)로 삼각형 렌더
- Editor: 뷰포트 최대 4칸, 입력 라우팅, 비행 카메라, ImGui UI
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
| 색은 Linear로 계산하고 최종 출력에서만 sRGB로 인코딩한다 | 조명·혼합을 올바른 공간에서 하고 ImGui와 BackBuffer 포맷을 공유하기 위해 | [아키텍처](docs/ai/architecture.md) |
| 코드 주석은 Epic 방식의 한글로 쓴다 | 코드로 알기 어려운 의도·계약만 남기고 빠르게 학습하기 위해 | [결정](docs/ai/decisions/Epic%20Games%20방식%20한글%20코드%20주석%20결정.md) |

## 남은 문제 (임시 구현)
- 프레임 속도 제어가 임시 `sleep_for(1ms)`
- UObject 참조가 `FObjectHandle` 직접 저장(타입 안전 포인터로 교체 예정)
- 셰이더·PSO 선택이 단일 경로(Opaque Pass 하나)
- 전체 목록 43개(미완료 37): [재검토 목록](docs/ai/implementation-revisit-list.md)

## 더 보기
[구현 Task 목록](docs/ai/task-list.md) · [아키텍처](docs/ai/architecture.md) · [테스트](docs/ai/testing.md) · [시작하기](docs/human/getting-started.md) · [학습 노트](docs/human/learning) · 주제별 요약: [Scene 분리](docs/human/learning/Game-Scene과-Render-Scene.md)
