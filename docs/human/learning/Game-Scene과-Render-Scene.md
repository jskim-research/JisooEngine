# Game Scene과 Render Scene 분리

> 상태: 확정·최소 범위 구현 · 갱신: 2026-12-07

## 한 줄
게임 객체(Component)와 렌더러가 읽는 데이터(FScene)를 분리하고, 값만 복사해 전달한다.

## 구조
- 등록: Component → (값 복사) → FScene이 Proxy를 소유, Component는 handle만 보관
- 갱신·제거: handle로 값 단위 Update·Remove
- Renderer는 FScene만 읽고 Component·Actor·World는 보지 않는다

## 지금 상태
- 되는 것: 등록·갱신·제거, 오래된 handle 차단(Index+Generation), Transform·Bounds·Visibility·Cast Shadow 전달
- 아직 없는 것: Render Thread, 비동기 갱신 큐, 공간 인덱스, 일괄 갱신

## 핵심 결정
| 결정 | 이유 | 버린 대안 |
|---|---|---|
| Proxy는 Component 포인터를 갖지 않는다 | 이전 엔진의 혼합형은 비용만 들고 경계를 못 만들었다 | Proxy가 원본을 역참조 |
| 값 기반 Add·Update·Remove | 나중에 Render Thread를 넣어도 게임 쪽 API를 안 고친다 | FScene이 Component를 직접 등록 |
| Proxy는 필요한 최소 상태만 | 지금 경계 검증에 필요한 것만 구현 | UE의 전체 Proxy 인터페이스 복제 |

## 남은 문제
- [ ] 갱신 누락 시 오래된 값이 남음 — setter·생애주기 진입점에서 중앙화
- [ ] Geometry·Material render 참조의 타입과 소유권 — Static Mesh 연결 시
- [ ] Proxy 제거와 GPU 자원 해제는 분리(Fence 후) — 자원 수명 도입 시
- [ ] Primitive 수가 늘면 선형 순회를 개선 — 측정 뒤

## 상세
- [결정 기록](../../ai/decisions/Game%20Scene과%20Render%20Scene%20책임%20분리%20결정.md)
- [구조](../../ai/architecture.md)
