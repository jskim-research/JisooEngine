#include "Runtime/Render/Mesh/LineMeshPass.h"

#include "Runtime/Render/Mesh/LineMeshPassProcessor.h"
#include "Runtime/Render/Mesh/MeshPassCommon.h"

FLineMeshPass::FLineMeshPass() = default;

FLineMeshPass::~FLineMeshPass()
{
    Shutdown();
}

bool FLineMeshPass::Initialize(
    const FMeshPassInitializationContext& Context)
{
    if (PipelineState != nullptr && Processor != nullptr)
    {
        return true;
    }

    // 선은 Opaque Depth로만 가려지고 Depth는 쓰지 않는다. 같은 깊이의 선끼리 그리기 순서에 따라
    // 서로 지우지 않고, 이후 Pass(선택 상자 등)가 Grid에 가려지지 않게 하기 위해서다.
    // LESS_EQUAL은 Opaque 표면과 같은 깊이에 놓인 선을 통과시킨다.
    FDefaultMeshPipelineStateOptions Options;
    Options.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
    Options.CullMode = D3D12_CULL_MODE_NONE;
    Options.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    Options.DepthFunc = D3D12_COMPARISON_FUNC_LESS_EQUAL;

    if (!CreateDefaultMeshRootSignature(Context.Device, RootSignature) ||
        !CreateDefaultMeshPipelineState(Context, *RootSignature.Get(), Options, PipelineState))
    {
        Shutdown();
        return false;
    }

    Processor = std::make_unique<FLineMeshPassProcessor>(PipelineState.Get());
    return true;
}

void FLineMeshPass::Shutdown()
{
    Processor.reset();
    PipelineState.Reset();
    RootSignature.Reset();
}

bool FLineMeshPass::IsRelevant(const FMeshBatch& MeshBatch) const
{
    return MeshBatch.Material.BlendMode == EMeshBlendMode::Opaque &&
        MeshBatch.PrimitiveTopology == EMeshPrimitiveTopology::LineList;
}

const FMeshPassProcessor* FLineMeshPass::GetProcessor() const
{
    return Processor.get();
}

void FLineMeshPass::BindPassState(
    const FMeshPassExecutionContext& Context) const
{
    BindDefaultMeshPassState(Context, *RootSignature.Get());
}
