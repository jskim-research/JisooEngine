#include "Runtime/Render/Scene/TriangleSceneProxy.h"

FTriangleSceneProxy::FTriangleSceneProxy(const FPrimitiveSceneDescription& Description)
    : FPrimitiveSceneProxy(Description)
    , Vertices{
        // -X에서 +X를 볼 때 시계 방향(앞면)이 되도록 왼쪽 아래 -> 위 -> 오른쪽 아래 순으로 둔다.
        FMeshVertex{{0.0f, -50.0f, -50.0f}},
        FMeshVertex{{0.0f, 0.0f, 50.0f}},
        FMeshVertex{{0.0f, 50.0f, -50.0f}}}
{
    Material.BlendMode = EMeshBlendMode::Opaque;
    // 기존에 보이던 색을 유지하도록 sRGB로 작성한 색을 Linear로 변환해 넣는다.
    Material.BaseColor = FLinearColor::FromSRGB(0.95f, 0.25f, 0.12f);
}

void FTriangleSceneProxy::GatherMeshBatches(FMeshBatchCollector& Collector) const
{
    FMeshBatch MeshBatch;
    MeshBatch.Vertices = Vertices;
    MeshBatch.LocalToWorld = GetLocalToWorld();
    MeshBatch.Material = Material;
    MeshBatch.PrimitiveTopology = EMeshPrimitiveTopology::TriangleList;
    Collector.AddMesh(MeshBatch);
}
