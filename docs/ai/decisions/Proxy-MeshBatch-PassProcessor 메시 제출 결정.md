# Proxy-MeshBatch-PassProcessor 메시 제출 결정

작성일: 2026-10-06

## 현재 결정

**상태: 확정·구현**

Raster Mesh 제출 경로를 다음 책임으로 분리한다.

```text
FPrimitiveSceneProxy
→ FMeshBatch
→ Visibility·Pass Relevance
→ FMeshPassPipeline
→ FMeshPass
→ Pass Processor
→ FMeshDrawCommand
→ FRenderer·D3D12 CommandList
```

Proxy는 Geometry·Material·Primitive 상태를 Pass 독립적인 Batch로 제출한다. Renderer는 View 기준 Visibility를 처리하고, MeshPassPipeline은 각 Pass의 relevance로 Pass 후보와 실행 순서를 결정한다. Pass Processor는 현재 Pass의 PSO와 GPU Binding을 선택해 Draw Command를 만들며, MeshPass의 공통 실행부가 Draw를 기록하고 Renderer가 CommandList와 Queue 제출을 담당한다.

## 최초 적용 범위

- `UTriangleComponent`와 `FTriangleSceneProxy`
- CPU 정점 세 개를 참조하는 프레임 로컬 `FMeshBatch`
- `IsVisible()`만 사용하는 Primitive Visibility
- Opaque 한 bit의 `FMeshPassMask`
- 단일 `FOpaqueMeshPassProcessor`
- Root Constants로 전달하는 WorldViewProjection과 BaseColor
- Renderer가 직접 소유하는 Root Signature와 Opaque PSO 각 하나
- FrameResource가 소유하고 Fence 완료 뒤 재사용하는 Dynamic Upload Buffer

Static Mesh, Frustum·Occlusion Culling, Texture·Descriptor Material, PSO Registry, Depth·Shadow Pass와 Render Graph는 포함하지 않는다.

## 선택을 가른 이유

- 하나의 Geometry 표현을 여러 Raster Pass가 각자의 실행 정책으로 해석할 수 있어야 한다.
- Component와 Proxy가 Render Pass, PSO와 D3D12 Command 기록을 알지 않아야 한다.
- 이전 자체엔진의 중앙 DrawCommandBuilder에 기능별 분기와 특수 Proxy 처리가 누적됐던 경계를 Pass Processor로 분리한다.
- 현재는 한 Pass와 한 PSO뿐이므로 PSO Registry나 범용 Material 시스템을 미리 만들지 않는다.
- Static Mesh를 고려하지 않는 최초 검증에서는 CPU 정점을 FrameResource Upload Buffer에 매 프레임 복사하는 비용을 받아들이고 GPU resource 수명을 단순화한다.

## 데이터와 수명 규칙

`FMeshBatch`의 정점 `std::span`은 정점 메모리를 소유하지 않는다. 원본 정점은 `FTriangleSceneProxy`가 소유하며 현재 Single Thread의 RenderFrame 동안 Scene이 변경되지 않아 Batch 수명보다 오래 유지된다.

Processor가 만든 `D3D12_VERTEX_BUFFER_VIEW`는 현재 FrameResource의 Upload Buffer 할당을 가리킨다. 같은 Frame Slot의 Fence가 완료되기 전에는 Upload Buffer를 Reset하지 않는다. `FMeshDrawCommand`는 Component와 Proxy 포인터를 보관하지 않는다.

## GPU 상태와 확장 기준

Opaque Pass의 Root Signature는 20개의 32-bit Root Constants로 WorldViewProjection과 BaseColor를 전달한다. Material과 Vertex Layout 변형으로 PSO 조합이 실제로 증가할 때 `Pass + Material + Vertex Layout` 기반 PSO Cache를 검토한다.

두 번째 Mesh Pass가 추가되면 같은 Batch의 PassMask에 여러 bit를 설정하고 Pass별 Processor가 독립된 Draw Command를 만들도록 확장한다. Camera/View가 추가되면 현재 Visibility 단계에서 `WorldBounds`와 Frustum 교차 검사를 수행한다.

Static Mesh가 추가되면 CPU span과 매 프레임 Upload 대신 Renderer가 해석할 영구 Geometry Handle과 Default Heap resource 수명을 별도로 결정한다. 이 변경은 Proxy→Batch→Processor→Command의 외부 흐름을 유지한다.

## Pass Pipeline으로 책임 분리

**상태: 확정·구현**

최초 Opaque 수직 검증에서는 Renderer가 Opaque Root Signature·PSO, Processor 생성, PassMask 조건 분기, 정렬과 Draw 기록을 직접 담당했으나, Pass가 늘 때마다 Renderer를 수정해야 하는 구조를 제거하기 위해 다음 책임으로 재분리했다.

- `FMeshPassPipeline`은 순서가 있는 MeshPass 목록을 소유하고 초기화·종료, Batch별 relevance 질의와 순차 실행을 담당한다.
- `FMeshPass`는 영구 Pass 자원, relevance와 Pass 시작 상태를 소유하며 공통 `Execute`가 필터·정렬·Draw 기록을 수행한다.
- `FMeshPassProcessor`는 프레임 Context를 받아 MeshBatch를 DrawCommand로 변환하며 CommandList는 직접 기록하지 않는다.
- Pass 시작 시 RenderTarget, Viewport, Scissor와 Root Signature를 다시 설정하고 PSO 상태 캐시는 Pass마다 비워 이전 Pass의 바인딩에 의존하지 않는다.
- Renderer는 구체 Pass와 Pass별 조건문을 제거하고 Pipeline 실행과 최종 Queue 제출만 조정한다.

현재 relevance는 MeshBatch만 사용하고 Pipeline이 모든 Pass와 Batch를 순회한다. View·Primitive 정보가 필요한 Shadow·Depth relevance, Pass별 직접 분배 최적화와 서로 다른 Root Binding 표현은 실제 두 번째 Pass를 구현할 때 재검토한다.

## 관련 코드와 문서

- [엔진 아키텍처](../architecture.md)
- [Proxy에서 Renderer까지의 메시 제출 흐름](../../human/learning/메시-제출-흐름.md)
- `JisooEngine/Source/Runtime/Render/Mesh/MeshBatch.h`
- `JisooEngine/Source/Runtime/Render/Mesh/MeshPassPipeline.h`
- `JisooEngine/Source/Runtime/Render/Mesh/OpaqueMeshPass.h`
- `JisooEngine/Source/Runtime/Render/Mesh/OpaqueMeshPassProcessor.h`
- `JisooEngine/Source/Runtime/Render/Mesh/MeshDrawCommand.h`
- `JisooEngine/Source/Runtime/Render/Renderer.h`
