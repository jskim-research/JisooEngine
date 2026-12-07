#include "Runtime/Render/Mesh/OpaqueMeshPass.h"

#include "Runtime/Render/Mesh/MeshPassCommon.h"
#include "Runtime/Render/Mesh/OpaqueMeshPassProcessor.h"

FOpaqueMeshPass::FOpaqueMeshPass() = default;

FOpaqueMeshPass::~FOpaqueMeshPass()
{
    Shutdown();
}

bool FOpaqueMeshPass::Initialize(
    const FMeshPassInitializationContext& Context)
{
    if (PipelineState != nullptr && Processor != nullptr)
    {
        return true;
    }

    // Depth는 1.0으로 Clear하고 더 가까운(작은) 깊이만 통과시켜 그리기 순서와 무관하게 가림을 판정한다.
    FDefaultMeshPipelineStateOptions Options;
    Options.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    Options.CullMode = D3D12_CULL_MODE_BACK;
    Options.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    Options.DepthFunc = D3D12_COMPARISON_FUNC_LESS;

    if (!CreateDefaultMeshRootSignature(Context.Device, RootSignature) ||
        !CreateDefaultMeshPipelineState(Context, *RootSignature.Get(), Options, PipelineState))
    {
        Shutdown();
        return false;
    }

    Processor = std::make_unique<FOpaqueMeshPassProcessor>(PipelineState.Get());
    return true;
}

void FOpaqueMeshPass::Shutdown()
{
    Processor.reset();
    PipelineState.Reset();
    RootSignature.Reset();
}

bool FOpaqueMeshPass::IsRelevant(const FMeshBatch& MeshBatch) const
{
    // Opaque PSO는 Triangle Topology로 만들어져 LineList를 같은 PSO로 그릴 수 없다.
    return MeshBatch.Material.BlendMode == EMeshBlendMode::Opaque &&
        MeshBatch.PrimitiveTopology == EMeshPrimitiveTopology::TriangleList;
}

const FMeshPassProcessor* FOpaqueMeshPass::GetProcessor() const
{
    return Processor.get();
}

void FOpaqueMeshPass::BindPassState(
    const FMeshPassExecutionContext& Context) const
{
    BindDefaultMeshPassState(Context, *RootSignature.Get());
}
