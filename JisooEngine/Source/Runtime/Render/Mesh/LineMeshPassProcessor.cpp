#include "Runtime/Render/Mesh/LineMeshPassProcessor.h"

#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Mesh/MeshPassCommon.h"

FLineMeshPassProcessor::FLineMeshPassProcessor(
    ID3D12PipelineState* InPipelineState)
    : PipelineState(InPipelineState)
{
}

bool FLineMeshPassProcessor::AddMeshBatch(
    const FMeshBatch& MeshBatch,
    const FMeshPassProcessorContext& Context,
    std::vector<FMeshDrawCommand>& DrawCommands) const
{
    // 홀수 개의 마지막 정점은 LINELIST에서 버려지므로 잘못 만든 Batch로 보고 그리지 않는다.
    if (PipelineState == nullptr ||
        MeshBatch.Material.BlendMode != EMeshBlendMode::Opaque ||
        MeshBatch.PrimitiveTopology != EMeshPrimitiveTopology::LineList ||
        MeshBatch.Vertices.size() % 2 != 0)
    {
        return false;
    }

    return AddDynamicMeshDrawCommand(
        MeshBatch,
        Context,
        *PipelineState,
        D3D_PRIMITIVE_TOPOLOGY_LINELIST,
        DrawCommands);
}
