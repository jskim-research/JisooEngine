#pragma once

#include "Runtime/Render/Mesh/MeshPass.h"

/** LineList MeshBatch를 현재 Frame의 D3D12 실행 상태로 변환한다. */
class FLineMeshPassProcessor final : public FMeshPassProcessor
{
public:
    explicit FLineMeshPassProcessor(ID3D12PipelineState* InPipelineState);

    /** LineList Batch이면 정점을 FrameResource에 업로드하고 LINELIST DrawCommand를 추가한다. */
    bool AddMeshBatch(
        const FMeshBatch& MeshBatch,
        const FMeshPassProcessorContext& Context,
        std::vector<FMeshDrawCommand>& DrawCommands) const override;

private:
    ID3D12PipelineState* PipelineState = nullptr;
};
