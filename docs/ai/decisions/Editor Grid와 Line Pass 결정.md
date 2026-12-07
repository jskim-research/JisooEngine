# Editor Grid와 Line Pass 결정

작성일: 2026-12-07

## 결정

**상태: 구현 완료 (E08). 사용자 수동 확인 대기**

- `EMeshPrimitiveTopology::LineList`와 `FLineMeshPass`를 추가하고 `FMeshPassPipeline`에서 Opaque 다음에 실행한다.
- Line PSO는 Depth Test `LESS_EQUAL`, **Depth Write 끔**, Cull None, 1 pixel aliased line이다. 셰이더는 Opaque와 같은 `DefaultMesh.hlsl`이다.
- Opaque Pass의 relevance는 `Opaque && TriangleList`, Line Pass는 `Opaque && LineList`다. 한 Batch는 Topology에 따라 두 Pass 중 하나에만 들어간다.
- Grid는 Actor·Component가 아니다. `FSceneViewFamily::DynamicMeshBatches`(Scene 밖 프레임 로컬 Batch)를 추가하고, `FViewportClient::AddDynamicMeshBatches`(기본 구현은 빈 함수)를 `FEditorViewportClient`가 재정의해 Grid·축 Batch를 싣는다. Game Client는 재정의하지 않으므로 아무것도 싣지 않는다.
- 켜기·끄기는 `FEditorViewportClient`의 Viewport별 상태이고 지금은 Editor 주 메뉴 `View > Grid`가 활성 Viewport의 값을 바꾼다. E20에서 Viewport 툴바로 옮긴다.

## 근거

- **Pass 분리**: D3D12 PSO는 Topology Type(Triangle·Line)이 고정이라 같은 PSO로 두 Topology를 그릴 수 없다. 기존 Opaque relevance는 BlendMode만 봐서 LineList도 후보로 받았으므로 Topology 조건을 추가했다.
- **Opaque 다음 실행**: 선은 Opaque가 쓴 Depth로 가려져야 한다. 등록 순서가 실행 순서인 기존 Pipeline 계약을 그대로 쓴다.
- **Depth Write 끔**: (1) 선은 바닥 표시용이라 다른 물체를 가릴 이유가 없고, 이후 E09 선택 상자나 T22 Debug Draw가 Grid에 가려지지 않아야 한다. (2) 같은 깊이의 선(Grid와 축 교차점)끼리 그리기 순서에 따라 서로 지우지 않는다. 대가는 선끼리 앞뒤가 정확하지 않다는 것인데, 단색 보조선에서는 눈에 띄지 않는다.
- **LESS_EQUAL**: 물체 표면 위에 정확히 놓인 선(이후 Debug Draw)도 통과시킨다. 선과 삼각형의 깊이 보간이 달라 완전한 해결은 아니다(재검토 목록의 Depth Bias 항목).
- **ViewFamily 경로**: Grid는 월드에 저장되는 물체가 아니고 Editor Viewport마다 켜고 끄는 표시다. Actor로 만들면 Game·저장·Outliner에 섞이므로 Unreal의 `FEditorViewportClient::Draw`(PDI로 Grid를 그림)처럼 Client가 프레임마다 제출한다. Batch 정점은 Client가 소유하고 Renderer가 `RenderViewFamily` 안에서 Upload 영역으로 복사하므로 수명은 한 번의 Draw로 끝난다.
- **Grid 모양**: Z=0 평면, 칸 100cm, 10칸마다 주 선, 중심에서 ±50칸(±50m). 중심은 카메라 XY를 주 선 간격(10m)으로 반올림한 위치라 선은 항상 월드의 같은 자리에 있고 가장자리만 10m 단위로 옮겨진다. X=0·Y=0 Grid 선은 축과 같은 자리라 만들지 않는다. 축 색은 X 빨강, Y 초록, Z 파랑이며 sRGB로 정한 값을 `FLinearColor::FromSRGB`로 변환한다.

## 대안

| 안 | 장점 | 한계 |
|---|---|---|
| A. Line Pass + ViewFamily 선 목록(채택) | 물체에 올바르게 가려짐, Actor·Game에 섞이지 않음, T22·E09가 같은 경로 사용 | 1 pixel aliased line, 멀리서 Moire |
| B. ImGui 오버레이 | 렌더러 변경 없음 | Depth가 없어 물체에 가려지지 않음 |
| C. 바닥 평면 셰이더(무한 Grid) | 두께·페이드·무한 범위 | Alpha Blend 필요(현재 sRGB 저장 Target에서 혼합 문제), 새 셰이더·Pass |

Depth Write를 켜는 안은 선끼리 순서 의존 가림이 생기고 이후 보조 표시가 Grid에 가려질 수 있어 버렸다.

## 영향

- 공개 API: `EMeshPrimitiveTopology::LineList`, `EMeshPass::Line`, `FSceneViewFamily::DynamicMeshBatches`, `FViewportClient::AddDynamicMeshBatches`(protected virtual), `FEditorViewportClient::SetGridVisible`·`IsGridVisible`, `FViewportPanel::GetActiveViewportClient`.
- `DynamicMeshBatches`는 Frustum Culling을 하지 않는다. Grid 정점은 약 400개라 문제가 없지만 Debug Draw가 커지면 재검토한다.
- 두 Pass의 Root Signature·PSO 생성, 정점 Upload·Draw Command 생성, Pass 상태 바인딩은 `Runtime/Render/Mesh/MeshPassCommon`의 함수로 공유한다. 각 Pass가 자기 Root Signature·PSO를 소유하는 기존 책임은 그대로다.
- Grid 켜기 상태는 Viewport Panel을 닫았다 열면(Layout 재생성) 기본값(켜짐)으로 돌아간다. Camera 상태와 같은 기존 한계다.
- 임시 선택은 [재검토 목록](../implementation-revisit-list.md)의 "Editor Grid와 Line Pass(E08)"에서 추적한다.
