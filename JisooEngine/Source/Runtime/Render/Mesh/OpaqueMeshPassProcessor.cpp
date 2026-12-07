#include "Runtime/Render/Mesh/OpaqueMeshPassProcessor.h"

#include "Runtime/Render/Mesh/MeshBatch.h"
#include "Runtime/Render/Mesh/MeshPassCommon.h"

FOpaqueMeshPassProcessor::FOpaqueMeshPassProcessor(
    ID3D12PipelineState* InPipelineState)
    : PipelineState(InPipelineState)
{
}

bool FOpaqueMeshPassProcessor::AddMeshBatch(
    const FMeshBatch& MeshBatch,
    const FMeshPassProcessorContext& Context,
    std::vector<FMeshDrawCommand>& DrawCommands) const
{
    if (PipelineState == nullptr ||
        MeshBatch.Material.BlendMode != EMeshBlendMode::Opaque ||
        MeshBatch.PrimitiveTopology != EMeshPrimitiveTopology::TriangleList)
    {
        return false;
    }

    return AddDynamicMeshDrawCommand(
        MeshBatch,
        Context,
        *PipelineState,
        D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST,
        DrawCommands);
}
