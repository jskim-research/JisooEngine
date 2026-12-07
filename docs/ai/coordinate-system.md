# 좌표계와 변환 규칙

JisooEngine의 공간, 단위, 회전 및 행렬 규칙을 정의한다. 수학 코드, 렌더링 코드와 셰이더는 이 문서를 공통 기준으로 사용한다.

## 기본 규칙

| 항목 | 규칙 |
|---|---|
| 좌표계 | 왼손 좌표계 |
| Forward | +X |
| Right | +Y |
| Up | +Z |
| 월드 거리 단위 | 센티미터(`cm`) |
| 외부 회전 각도 단위 | 도(`degree`) |

삼각 함수처럼 라디안을 요구하는 연산은 수학 계층의 경계에서 명시적으로 변환한다. 단위 변환이 필요한 API는 함수명이나 타입을 통해 단위를 드러낸다.

## 회전

| 회전 | 축 | 양의 방향 |
|---|---|---|
| Roll | +X | 양의 축 위에서 원점을 바라볼 때 시계 방향 |
| Pitch | +Y | 양의 축 위에서 원점을 바라볼 때 시계 방향 |
| Yaw | +Z | 양의 축 위에서 원점을 바라볼 때 시계 방향 |

양의 회전은 DirectXMath의 회전 부호 규칙을 따른다.

Euler 회전(`FRotator`)은 **Roll → Pitch → Yaw 순으로 적용**한다(`Q = Roll * Pitch * Yaw`, 행렬 `Rx * Ry * Rz`). Yaw가 마지막이므로 월드 Up(+Z) 둘레이고, Pitch는 Yaw로 돌아간 Right 둘레다. 양의 Pitch는 Forward(+X)를 -Z로 향하게 하며(코가 아래) 위 방향 규칙과 모순이 없다. Rotator는 입력·표시 경계에서만 쓰고 저장·합성·보간은 Quaternion으로 한다. Pitch ±90도 부근에서 Quaternion을 Rotator로 되돌릴 때는 Roll을 0으로 고정하고 Yaw가 합쳐 갖는다. 근거는 [결정 문서](decisions/Euler%20회전%20합성%20순서와%20SIMD%20사용%20결정.md)를 따른다.

## 벡터와 행렬

| 항목 | 규칙 |
|---|---|
| 행렬 저장 | 행 우선(`row-major`) |
| 벡터 표현 | 행벡터 |
| 벡터 변환 | `Vector * Matrix` |
| 위치 벡터의 동차 좌표 | `w = 1` |
| 방향 벡터의 동차 좌표 | `w = 0` |

변환 행렬은 다음 순서로 조합한다.

```text
Local = Scale * Rotation * Translation
World = Local * ParentWorld
ClipPosition = LocalPosition * World * View * Projection
```

## CPU와 HLSL

| 구간 | 규칙 |
|---|---|
| CPU | 행 우선 행렬과 행벡터 사용 |
| HLSL 행렬 선언 | `row_major` 사용 |
| HLSL 행렬 곱 | `mul(Vector, Matrix)` 사용 |
| CPU에서 GPU로 전달 | 관례적인 전치 행렬을 만들지 않음 |
| 상수 버퍼 | CPU 구조체와 셰이더의 메모리 배치를 일치시킴 |

```hlsl
row_major float4x4 WorldViewProjection;
float4 ClipPosition = mul(float4(LocalPosition, 1.0f), WorldViewProjection);
```

## Direct3D NDC

| 축 | 범위 |
|---|---|
| X | `[-1, 1]` |
| Y | `[-1, 1]` |
| 깊이 | `[0, 1]` |

## 삼각형 앞면 winding

| 항목 | 규칙 |
|---|---|
| 앞면 | 카메라에서 볼 때(화면 기준) 정점이 **시계 방향(CW)** 인 면 |
| Rasterizer | `FrontCounterClockwise = FALSE`(D3D 기본), Opaque PSO `CullMode = BACK` |

왼손 좌표계에서 CW를 앞면으로 삼는 것은 Direct3D 기본이며 Unreal과 같다. 예: -X 쪽에서 +X를 볼 때(Right=+Y, Up=+Z) 왼쪽 아래 -> 위 -> 오른쪽 아래 순서가 앞면이다. 근거와 대안은 [결정 문서](decisions/삼각형%20앞면%20winding과%20Cull%20Mode%20결정.md)를 따른다. 에셋 가져오기에서 반대 winding 원본을 만나면 가져오기 단계에서 정점 순서를 뒤집는다.

## 추후 확정할 규칙

다음 항목은 관련 시스템을 구현할 때 별도 그래픽스 컨벤션으로 확정한다.

- UV 원점
- 에셋 가져오기 과정의 축과 단위 변환
