# 삼각형 앞면 winding과 Cull Mode 결정

작성일: 2026-12-07

## 결정

**상태: 구현 완료 (T05). 사용자 확인 대기**

앞면은 카메라에서 볼 때 정점이 **시계 방향(CW)** 인 면이다. Opaque PSO는 `FrontCounterClockwise = FALSE`, `CullMode = BACK`을 쓴다.

## 근거

- 엔진은 왼손 좌표계(Forward +X, Right +Y, Up +Z)이고 Direct3D NDC를 그대로 쓴다. CW 앞면은 D3D 기본값이며 Unreal도 같은 규칙이라 참고 코드·에셋 규칙과 어긋나지 않는다.
- 기존 `FTriangleSceneProxy`의 정점은 -X에서 +X를 볼 때 반시계였다(왼쪽 아래 -> 오른쪽 아래 -> 위). 앞면 규칙에 맞춰 정점 순서를 왼쪽 아래 -> 위 -> 오른쪽 아래로 바꿨다. 삼각형은 카메라가 -X 쪽에 있을 때 보이고 +X 쪽에서는 Back Cull로 사라진다.
- 테스트 전용 NDC 삼각형(`RendererTests`)은 이미 CW여서 변경이 없다.

## 대안

| 안 | 장점 | 한계 |
|---|---|---|
| A. CW 앞면(채택) | D3D 기본·Unreal과 동일. PSO 설정이 기본값 | 삼각형 정점 순서를 바꿔야 함 |
| B. CCW 앞면(`FrontCounterClockwise = TRUE`) | 기존 삼각형 정점 유지 | OpenGL·glTF 계열 에셋과는 맞지만 Unreal 참고 코드와 반대 |
| C. Cull None 유지 | 어느 방향에서도 보임 | 뒷면 렌더 낭비, 이후 Static Mesh·라이팅에서 앞면 판정을 쓸 수 없음 |

## 영향

- 에셋 가져오기(T10 이후)에서 반대 winding 원본은 가져올 때 정점 순서를 뒤집는다.
- 양면 재질이 필요해지면 Material 단위로 Cull None PSO를 따로 요청한다(T07 PSO Key의 Rasterizer 항목).
- Frustum Culling 구현은 `FSceneView::CreateFrustum()`과 `GatherVisibleMeshBatches(Scene, Frustum, Collector)`이며 Bounds 경계는 안쪽으로 판정한다.
