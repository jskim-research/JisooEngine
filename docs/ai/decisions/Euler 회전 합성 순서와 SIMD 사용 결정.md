# Euler 회전 합성 순서와 SIMD 사용 결정

작성일: 2026-12-07

## 현재 결정

**상태: 미결정 (사용자 결정 대기)**

아래 두 항목은 사용자가 정한다. 확정되기 전까지 `docs/ai/coordinate-system.md`는 고치지 않는다. 구현은 잠정 권장안을 쓰며 확정으로 간주하지 않는다.

## 이미 구현된 규칙 (T01, 결정과 무관)

- `FQuat A * B`는 A를 먼저, B를 나중에 적용한다. `Local = Scale * Rotation * Translation`과 같은 좌→우 순서이며 `ToRotationMatrix(A * B) == ToRotationMatrix(A) * ToRotationMatrix(B)`다.
- 외부 각도는 도 단위(`FromAxisAngleDegrees`, `FRotator`). 양의 회전은 DirectXMath 부호다(+Z 90도: +X → +Y).
- 4x4 역행렬은 부분 피벗 Gauss-Jordan이며 특이 행렬은 `TryInverse`가 실패를 보고한다.
- 오차 허용치는 잠정으로 `SmallNumber = 1e-6`(0 판정), `KindaSmallNumber = 1e-4`(근사 비교)를 쓴다. 최종 정책은 아래 SIMD 결정과 함께 정한다.

## 결정 1. Euler 합성 순서

`FRotator`(Pitch=+Y, Yaw=+Z, Roll=+X, 도)를 하나의 회전으로 합치는 순서다. 구현은 `MathTypes.h` 끝의 `EulerConvention::Compose`/`Decompose` 한 곳에 격리되어 있어, 순서를 바꿀 때 이 두 함수와 `Math.Rotator*` 테스트의 알려진 값만 고치면 된다.

| 안 | 장점 | 단점 |
|---|---|---|
| A. Roll → Pitch → Yaw 순으로 적용 (`Q = Roll * Pitch * Yaw`, Yaw가 마지막이라 월드 Up 기준) | 기존 뷰포트 카메라 `Forward`식과 이미 일치. Yaw·Pitch만 쓰는 카메라·이동에서 Roll 없이 직관적. Unreal과 같은 계열 | 짐벌락이 Pitch ±90도에 있음(카메라는 Pitch를 제한하면 무관). 에디터 Rotator 입력은 이 순서를 알아야 해석됨 |
| B. Yaw → Pitch → Roll 순으로 적용 | 몸체 기준 Roll을 마지막에 얹는 항공기식 해석에 가까움 | 기존 카메라식과 달라 카메라 코드를 고쳐야 함. Yaw만 월드 Up 기준이 아니게 되어 이동 방향 계산이 번거로움 |
| C. Rotator는 입력·표시 전용으로 두고 저장·합성은 Quaternion만 사용 | Euler 순서 의존이 UI 경계로 제한됨. 보간·누적에 안전 | 순서를 정하지 않을 수는 없어(입력 해석에 필요) 결국 A나 B 중 하나가 필요함. 편집기 Rotator 표시 변환 코드가 늘어남 |

**권장: A.** 현재 카메라 규칙과 이미 일치하고 이동·카메라 중심 기능(T20~T21)에서 가장 단순하다. C의 "저장은 Quaternion" 원칙은 A와 함께 적용하는 것이 좋다.

## 결정 2. SIMD 사용 여부

현재 `FVector`·`FQuat`·`FMatrix`는 순수 `float` 스칼라 구현이며 `FMatrix`는 정렬 요구가 없다.

| 안 | 장점 | 단점 |
|---|---|---|
| A. 스칼라 유지(지금), 병목이 측정되면 부분 도입 | 단순하고 테스트·디버깅이 쉬움. 정렬·ABI 제약 없음. 상수 버퍼·직렬화 레이아웃과 그대로 호환 | 대량 행렬 곱·Culling에서 최고 성능이 아님 |
| B. 저장 타입은 float 유지, 연산 내부에서만 DirectXMath 사용(`XMLoad`/`XMStore`) | 핫패스만 SIMD 이득. 저장 레이아웃·공개 API 불변. DirectXMath 부호 규칙과 이미 일치 | Load/Store 비용과 변환 코드가 생김. 비교·테스트 오차가 스칼라와 미세하게 달라질 수 있음 |
| C. 저장 타입을 SIMD 타입(16바이트 정렬 `XMVECTOR`/`__m128`)으로 교체 | 최대 성능 | 정렬 오류 위험, 상수 버퍼·직렬화·reflection 호환 비용, 공개 API 변경 폭이 큼 |

**권장: A.** 아직 병목 측정 근거가 없고, B는 API 변경 없이 나중에 도입할 수 있어 지금 결정할 이유가 약하다.

## 재검토 조건

- 확정되면 이 문서의 상태를 "확정"으로 바꾸고 `coordinate-system.md`의 "추후 확정할 규칙"과 Euler 설명을 갱신한다.
- `implementation-revisit-list.md`의 Math·Euler 두 항목과 `STATUS.md` 핵심 결정을 함께 갱신한다.
