# Viewport, ViewportClient, SceneView, ViewFamily

요약 2026-12-07 · 코드: `JisooEngine/Source/Runtime/Engine/Viewport/`, `Source/Editor/Viewport/`

## 핵심
**오래 유지되는 상태(Viewport, Client)** 와 **프레임마다 만드는 값(Family, View)** 을 나눈다. Renderer는 Client나 Camera를 다시 조회하지 않고 전달받은 프레임 값만 쓴다.

```text
Editor Viewport Layout
└─ FViewport ── FViewportClient     (지속)
                  │ 프레임마다 생성
                  ▼
           FSceneViewFamily         (프레임 값)
           └─ FSceneView[1..N]
                  ▼
              FRenderer
```

| 객체 | 한 줄 책임 |
|---|---|
| `FViewport` | 어느 RenderTarget(Handle)에 어떤 크기로 출력하는가. GPU 자원은 갖지 않음 |
| `FViewportClient` | 카메라와 ViewMode 정책을 보관하고 프레임마다 Family·View를 만들어 Renderer에 제출 |
| `FSceneViewFamily` | 같은 Scene·출력·ViewMode를 공유해 한 번에 제출하는 View 묶음 |
| `FSceneView` | 한 카메라 시점의 스냅숏(View·Projection 행렬, ViewRect, 카메라 위치) |

Color·Normal·Depth는 보통 서로 다른 View가 아니라 같은 View의 서로 다른 출력이다. 출력이나 공통 설정이 다르면(예: Lit와 WorldNormal 패널) Family를 분리한다. 로컬 2인 분할이나 VR은 Family 하나에 View 여러 개다.

## Editor 렌더 순서
```text
Renderer.BeginFrame
→ Layout.GetVisibleViewports → 각 Viewport.Draw → Client.Draw → Renderer.RenderViewFamily
→ Renderer.EndFrame / Present
```
Layout은 무엇이 보이는가, Editor Engine은 언제·어떤 순서로, Client는 어떤 View를, Renderer는 어떻게 GPU Pass로 실행하는가를 맡는다. Viewport가 여러 개여도 `BeginFrame`·`EndFrame`·Present·Fence는 프레임당 한 번이다.

## 현재 범위
- Layout은 최대 4 Slot 구조이고 Slot 0만 활성화(Single 모드)
- Renderer Main RenderTarget Handle(`Index + Generation`)에 연결된 단일 Viewport
- 고정 Perspective Camera로 Family 1개·View 1개, ViewRect를 Pass의 Viewport·Scissor로 전달
- ViewMode는 `Lit`만 실제 처리하고 `Wireframe`·`Depth`·`WorldNormal`은 후속 Pass용 값
- Renderer는 Main·off-screen Target마다 같은 크기의 Depth를 함께 소유하고 생성·Resize·해제를 Color와 맞춘다(T06)
- Family는 Scene 밖 프레임 로컬 Batch(`DynamicMeshBatches`)도 싣는다. Editor Client가 `AddDynamicMeshBatches`로 Grid·축 선을 넣고 Game Client는 넣지 않는다(E08)

## 다음 확장
2·4분할 활성화, Gizmo·Selection, Wireframe·Depth·Normal Pass(Depth sampling 포함), Render Thread 시 프레임 요청을 값 패킷으로 복사.

참고: UE `UnrealClient.cpp`(`FViewport::Draw`), `EditorViewportClient.cpp`, `SceneView.h`.
