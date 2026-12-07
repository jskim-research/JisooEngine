#include "Runtime/Render/Scene/TriangleSceneProxy.h"

FTriangleSceneProxy::FTriangleSceneProxy(
    const FPrimitiveSceneDescription& Description,
    const FLinearColor& BaseColor)
    : FPrimitiveSceneProxy(Description)
    , Vertices{
        FMeshVertex{{0.0f, -50.0f, -50.0f}},
        FMeshVertex{{0.0f, 50.0f, -50.0f}},
        FMeshVertex{{0.0f, 0.0f, 50.0f}}}
{
    Material.BlendMode = EMeshBlendMode::Opaque;
    Material.BaseColor = BaseColor;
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
