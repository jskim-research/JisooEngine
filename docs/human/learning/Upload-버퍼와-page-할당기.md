# Upload 버퍼와 page 할당기

> 상태: 진행 중 · 갱신: 2026-12-07 · 표시: [일반] 일반 지식 / [엔진] 코드에서 확인

## 한 줄
매 프레임 정점을 올리는 버퍼를 고정 64KB 하나에서, 모자라면 늘고 GPU가 끝낸 것만 다시 쓰는 page 방식으로 바꿨다(T08). [엔진]

## 왜 바꿨나
- 이전에는 버퍼가 64KB로 고정이었고, 가득 차면 그 물체가 로그 없이 화면에서 빠졌다(`OpaqueMeshPassProcessor`가 `false` 반환). [엔진]
- `FMeshVertex`는 12바이트라 삼각형 약 1,800개가 한계였다. View마다 다시 올려서 Editor 뷰가 여러 개면 더 빨리 찼다. [엔진]

## 구조
```text
FFrameResource → FD3D12UploadBuffer(page마다 GPU 버퍼) → FUploadPageAllocator(page 규칙, D3D12 없음)
프레임 시작: 완료된 Fence 값 이하의 page 회수 → Allocate: 앞에서부터 잘라 쓰기 → 제출 후: Retire(Fence 값)
```

## 지금 상태
- 되는 것: 64KB page가 차면 추가한다. 64KB보다 큰 요청 하나는 전용 page를 받는다(`FUploadPageAllocator::Allocate`). [엔진]
- 되는 것: 할당에 실패하면 원인과 크기를 `OutputDebugString`으로 남긴다(`FD3D12UploadBuffer::Allocate`). [엔진]
- 용도: 큰 정적 메시는 T10의 영구 GPU 버퍼로 가고, 이 할당기는 주로 매 프레임 바뀌는 데이터(Debug Draw 등)에 쓸 예정이다. 지금은 모든 메시 정점이 이 경로를 쓴다. [엔진]

## Fence를 보는 이유
GPU는 CPU보다 늦게 실행한다. 제출한 명령이 아직 읽는 메모리를 덮어쓰면 화면이 깨진다. [일반]

## 핵심 결정 (최대 3개)
| 결정 | 이유 | 버린 대안 |
|---|---|---|
| 모자라면 page 추가 [엔진] | 장면이 커져도 Draw가 빠지지 않게 | 64KB 고정 버퍼 |
| GPU가 실제로 완료한 Fence 값으로만 회수(`FD3D12CommandContext::BeginFrame`) [엔진] | 프레임 슬롯 대기가 빠져도 page는 보호되고, Fence 값을 넣어 테스트할 수 있다 | 슬롯 대기만 믿고 처음부터 다시 쓰기 |
| 전용 page는 다 쓰면 해제 [엔진] | 크기가 제각각이라 재사용이 어렵다 | 보관해 재사용 |

## 남은 문제 (최대 4개)
- [ ] 기본 page는 종료까지 남고 슬롯끼리 공유하지 않는다 — 메모리 사용을 잴 때 [엔진]
- [ ] 큰 요청은 매 프레임 전용 page를 만들고 지운다 — T10 이후에도 잦으면 [엔진]
- [ ] 제출 성공 뒤 `Signal`이 실패하는 경우(장치 제거)는 다루지 않는다 — 장치 오류를 처리할 때 [엔진]

## 상세
- [D3D12 렌더러 구조](D3D12-렌더러-구조.md) · [재검토 목록](../../ai/implementation-revisit-list.md) · [테스트](../../ai/testing.md)
