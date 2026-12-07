# Euler 회전 합성 순서와 SIMD 사용 결정

작성일: 2026-12-07

## 현재 결정

**상태: 확정 (2026-12-07, 사용자 결정)**

1. **Euler 합성 순서: A안.** Roll(+X) → Pitch(+Y) → Yaw(+Z) 순으로 적용한다(`Q = Roll * Pitch * Yaw`, Yaw가 마지막이라 월드 Up 기준). Unreal과 같은 계열이며 기존 뷰포트 카메라 `Forward`식과 일치한다.
2. **SIMD: A안.** 스칼라 구현을 유지하고 지금은 도입하지 않는다. 병목이 측정되면 부분 도입(B안)을 다시 검토한다.
3. **오차 허용치 확정:** `SmallNumber = 1e-6`(0 판정, 정규화·특이 행렬), `KindaSmallNumber = 1e-4`(근사 비교).

### Rotator와 짐벌락 처리 규칙

- `FRotator`(Euler)는 입력·표시 경계에서만 쓴다. 저장·합성·보간은 `FQuat`으로 한다.
- 짐벌락은 Pitch ±90도에서 Yaw와 Roll의 회전축이 겹쳐 생긴다. 내부 연산을 Quaternion으로 하면 이 문제를 피한다.
- 다만 Quaternion을 Rotator로 되돌릴 때 Pitch ±90도 부근에서는 Yaw·Roll 분해가 모호하다. 구현된 규칙은 `|sin(Pitch)| > 0.999999`이면 Roll을 0으로 고정하고 Yaw가 두 회전을 합쳐 갖는 것이다. 같은 회전은 보존되지만 원래 입력한 Yaw·Roll 값은 복원되지 않을 수 있다.
- 따라서 Rotator 값을 저장했다가 다시 읽어 쓰는 구조를 만들지 않는다. 편집기 표시 값은 Quaternion에서 계산한 결과로 본다.

### Pitch 부호 확인

양의 Pitch는 +Y축 둘레의 DirectXMath 회전이며 Forward(+X)가 -Z로 향한다(코가 아래). `coordinate-system.md`의 "양의 축 위에서 원점을 바라볼 때 시계 방향" 규칙(왼손 좌표계·행벡터)과 모순이 없다.

## 이미 구현된 규칙 (T01, 결정과 무관)

- `FQuat A * B`는 A를 먼저, B를 나중에 적용한다. `Local = Scale * Rotation * Translation`과 같은 좌→우 순서이며 `ToRotationMatrix(A * B) == ToRotationMatrix(A) * ToRotationMatrix(B)`다.
- 외부 각도는 도 단위(`FromAxisAngleDegrees`, `FRotator`). 양의 회전은 DirectXMath 부호다(+Z 90도: +X → +Y).
- 4x4 역행렬은 부분 피벗 Gauss-Jordan이며 특이 행렬은 `TryInverse`가 실패를 보고한다.
- 오차 허용치는 `SmallNumber = 1e-6`(0 판정), `KindaSmallNumber = 1e-4`(근사 비교)를 쓴다. 최종 정책은 아래 SIMD 결정과 함께 정한다.

## 검토한 대안

아래는 결정 전에 비교한 안이며, 선택은 위 "현재 결정"이다.

### 결정 1. Euler 합성 순서

`FRotator`(Pitch=+Y, Yaw=+Z, Roll=+X, 도)를 하나의 회전으로 합치는 순서다. 구현은 `MathTypes.h` 끝의 `EulerConvention::Compose`/`Decompose` 한 곳에 격리되어 있어, 순서를 바꿀 때 이 두 함수와 `Math.Rotator*` 테스트의 알려진 값만 고치면 된다.

| 안 | 장점 | 단점 |
|---|---|---|
| A. Roll → Pitch → Yaw 순으로 적용 (`Q = Roll * Pitch * Yaw`, Yaw가 마지막이라 월드 Up 기준) | 기존 뷰포트 카메라 `Forward`식과 이미 일치. Yaw·Pitch만 쓰는 카메라·이동에서 Roll 없이 직관적. Unreal과 같은 계열 | 짐벌락이 Pitch ±90도에 있음(카메라는 Pitch를 제한하면 무관). 에디터 Rotator 입력은 이 순서를 알아야 해석됨 |
| B. Yaw → Pitch → Roll 순으로 적용 | 몸체 기준 Roll을 마지막에 얹는 항공기식 해석에 가까움 | 기존 카메라식과 달라 카메라 코드를 고쳐야 함. Yaw만 월드 Up 기준이 아니게 되어 이동 방향 계산이 번거로움 |
| C. Rotator는 입력·표시 전용으로 두고 저장·합성은 Quaternion만 사용 | Euler 순서 의존이 UI 경계로 제한됨. 보간·누적에 안전 | 순서를 정하지 않을 수는 없어(입력 해석에 필요) 결국 A나 B 중 하나가 필요함. 편집기 Rotator 표시 변환 코드가 늘어남 |

**권장: A.** 현재 카메라 규칙과 이미 일치하고 이동·카메라 중심 기능(T20~T21)에서 가장 단순하다. C의 "저장은 Quaternion" 원칙은 A와 함께 적용하는 것이 좋다.

### 결정 2. SIMD 사용 여부

현재 `FVector`·`FQuat`·`FMatrix`는 순수 `float` 스칼라 구현이며 `FMatrix`는 정렬 요구가 없다.

| 안 | 장점 | 단점 |
|---|---|---|
| A. 스칼라 유지(지금), 병목이 측정되면 부분 도입 | 단순하고 테스트·디버깅이 쉬움. 정렬·ABI 제약 없음. 상수 버퍼·직렬화 레이아웃과 그대로 호환 | 대량 행렬 곱·Culling에서 최고 성능이 아님 |
| B. 저장 타입은 float 유지, 연산 내부에서만 DirectXMath 사용(`XMLoad`/`XMStore`) | 핫패스만 SIMD 이득. 저장 레이아웃·공개 API 불변. DirectXMath 부호 규칙과 이미 일치 | Load/Store 비용과 변환 코드가 생김. 비교·테스트 오차가 스칼라와 미세하게 달라질 수 있음 |
| C. 저장 타입을 SIMD 타입(16바이트 정렬 `XMVECTOR`/`__m128`)으로 교체 | 최대 성능 | 정렬 오류 위험, 상수 버퍼·직렬화·reflection 호환 비용, 공개 API 변경 폭이 큼 |

**권장: A.** 아직 병목 측정 근거가 없고, B는 API 변경 없이 나중에 도입할 수 있어 지금 결정할 이유가 약하다.

## 재검토 조건

- 프로파일링으로 Math(행렬 곱·Culling 등)가 병목으로 측정되면 SIMD B안(연산 내부에서만 DirectXMath 사용)을 검토한다. 저장 레이아웃과 공개 API는 바꾸지 않는다.
- 합성 순서를 바꿔야 하면 `EulerConvention::Compose`/`Decompose`와 `Math.Rotator*` 테스트의 알려진 값, `coordinate-system.md`를 함께 고친다.
