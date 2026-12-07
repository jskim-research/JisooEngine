#pragma once

#include "Runtime/Render/Mesh/MeshPass.h"

#include <d3d12.h>
#include <wrl/client.h>

#include <vector>

/**
 * DefaultMesh.hlsl을 쓰는 Pass가 서로 다르게 정하는 PSO 상태다.
 * 나머지(Input Layout, Blend 없음, Target 형식, Root Signature)는 모든 Pass가 공유한다.
 */
struct FDefaultMeshPipelineStateOptions
{
    D3D12_PRIMITIVE_TOPOLOGY_TYPE PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    D3D12_CULL_MODE CullMode = D3D12_CULL_MODE_BACK;
    D3D12_DEPTH_WRITE_MASK DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ALL;
    D3D12_COMPARISON_FUNC DepthFunc = D3D12_COMPARISON_FUNC_LESS;
};

/**
 * FMeshDrawConstants를 slot 0의 Root Constants로 받는 Root Signature를 만든다.
 * FMeshPass::Execute의 Draw 기록이 이 배치를 전제로 한다.
 *
 * @return 생성에 실패하면 false이며 OutRootSignature는 바뀌지 않는다.
 */
bool CreateDefaultMeshRootSignature(
    ID3D12Device& Device,
    Microsoft::WRL::ComPtr<ID3D12RootSignature>& OutRootSignature);

/**
 * DefaultMesh.hlsl을 컴파일해 Context의 Target 형식과 Options로 PSO를 만든다.
 * Shader 컴파일 오류는 OutputDebugString으로 남긴다.
 *
 * @return 컴파일이나 PSO 생성에 실패하면 false이며 OutPipelineState는 바뀌지 않는다.
 */
bool CreateDefaultMeshPipelineState(
    const FMeshPassInitializationContext& Context,
    ID3D12RootSignature& RootSignature,
    const FDefaultMeshPipelineStateOptions& Options,
    Microsoft::WRL::ComPtr<ID3D12PipelineState>& OutPipelineState);

/**
 * Batch의 CPU 정점을 FrameResource의 Dynamic Upload 영역에 복사하고 DrawCommand 하나를 추가한다.
 * Topology와 Material 검사는 호출한 Processor가 먼저 끝내야 한다.
 *
 * @return 정점이 없거나 Upload 할당이 실패하면 DrawCommand를 추가하지 않고 false를 반환한다.
 */
bool AddDynamicMeshDrawCommand(
    const FMeshBatch& MeshBatch,
    const FMeshPassProcessorContext& Context,
    ID3D12PipelineState& PipelineState,
    D3D12_PRIMITIVE_TOPOLOGY PrimitiveTopology,
    std::vector<FMeshDrawCommand>& DrawCommands);

/** Execution Context의 RTV·DSV, Viewport, Scissor와 Root Signature를 설정한다. */
void BindDefaultMeshPassState(
    const FMeshPassExecutionContext& Context,
    ID3D12RootSignature& RootSignature);
