#include "Runtime/Render/Mesh/MeshPassCommon.h"

#include "Runtime/Render/D3D12/FrameResource.h"
#include "Runtime/Render/Mesh/MeshBatch.h"

#include <d3dcompiler.h>

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <limits>
#include <utility>

namespace
{
    bool CompileShader(
        const std::filesystem::path& ShaderPath,
        const char* EntryPoint,
        const char* Target,
        Microsoft::WRL::ComPtr<ID3DBlob>& ShaderBytecode)
    {
        UINT CompileFlags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined(_DEBUG)
        CompileFlags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

        Microsoft::WRL::ComPtr<ID3DBlob> Errors;
        const HRESULT CompileResult = D3DCompileFromFile(
            ShaderPath.c_str(),
            nullptr,
            D3D_COMPILE_STANDARD_FILE_INCLUDE,
            EntryPoint,
            Target,
            CompileFlags,
            0,
            &ShaderBytecode,
            &Errors);

        if (Errors != nullptr)
        {
            OutputDebugStringA(static_cast<const char*>(Errors->GetBufferPointer()));
        }
        return SUCCEEDED(CompileResult);
    }
}

bool CreateDefaultMeshRootSignature(
    ID3D12Device& Device,
    Microsoft::WRL::ComPtr<ID3D12RootSignature>& OutRootSignature)
{
    D3D12_ROOT_PARAMETER RootParameter{};
    RootParameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    RootParameter.Constants.ShaderRegister = 0;
    RootParameter.Constants.RegisterSpace = 0;
    RootParameter.Constants.Num32BitValues =
        sizeof(FMeshDrawConstants) / sizeof(std::uint32_t);
    RootParameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_ROOT_SIGNATURE_DESC RootSignatureDescription{};
    RootSignatureDescription.NumParameters = 1;
    RootSignatureDescription.pParameters = &RootParameter;
    RootSignatureDescription.Flags =
        D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

    Microsoft::WRL::ComPtr<ID3DBlob> SerializedRootSignature;
    Microsoft::WRL::ComPtr<ID3DBlob> RootSignatureErrors;
    if (FAILED(D3D12SerializeRootSignature(
            &RootSignatureDescription,
            D3D_ROOT_SIGNATURE_VERSION_1,
            &SerializedRootSignature,
            &RootSignatureErrors)))
    {
        if (RootSignatureErrors != nullptr)
        {
            OutputDebugStringA(static_cast<const char*>(
                RootSignatureErrors->GetBufferPointer()));
        }
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12RootSignature> RootSignature;
    if (FAILED(Device.CreateRootSignature(
            0,
            SerializedRootSignature->GetBufferPointer(),
            SerializedRootSignature->GetBufferSize(),
            IID_PPV_ARGS(&RootSignature))))
    {
        return false;
    }

    OutRootSignature = std::move(RootSignature);
    return true;
}

bool CreateDefaultMeshPipelineState(
    const FMeshPassInitializationContext& Context,
    ID3D12RootSignature& RootSignature,
    const FDefaultMeshPipelineStateOptions& Options,
    Microsoft::WRL::ComPtr<ID3D12PipelineState>& OutPipelineState)
{
    const std::filesystem::path ShaderPath =
        std::filesystem::path(JISOO_ENGINE_SHADER_DIRECTORY) /
        L"DefaultMesh.hlsl";
    Microsoft::WRL::ComPtr<ID3DBlob> VertexShader;
    Microsoft::WRL::ComPtr<ID3DBlob> PixelShader;
    if (!CompileShader(ShaderPath, "VSMain", "vs_5_1", VertexShader) ||
        !CompileShader(ShaderPath, "PSMain", "ps_5_1", PixelShader))
    {
        return false;
    }

    D3D12_INPUT_ELEMENT_DESC InputElements[] = {
        {
            "POSITION",
            0,
            DXGI_FORMAT_R32G32B32_FLOAT,
            0,
            0,
            D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
            0}};

    D3D12_GRAPHICS_PIPELINE_STATE_DESC PipelineDescription{};
    PipelineDescription.pRootSignature = &RootSignature;
    PipelineDescription.VS = {
        VertexShader->GetBufferPointer(),
        VertexShader->GetBufferSize()};
    PipelineDescription.PS = {
        PixelShader->GetBufferPointer(),
        PixelShader->GetBufferSize()};
    PipelineDescription.BlendState.AlphaToCoverageEnable = FALSE;
    PipelineDescription.BlendState.IndependentBlendEnable = FALSE;
    PipelineDescription.BlendState.RenderTarget[0].BlendEnable = FALSE;
    PipelineDescription.BlendState.RenderTarget[0].LogicOpEnable = FALSE;
    PipelineDescription.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;
    PipelineDescription.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_ZERO;
    PipelineDescription.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    PipelineDescription.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_ONE;
    PipelineDescription.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_ZERO;
    PipelineDescription.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    PipelineDescription.BlendState.RenderTarget[0].LogicOp = D3D12_LOGIC_OP_NOOP;
    PipelineDescription.BlendState.RenderTarget[0].RenderTargetWriteMask =
        D3D12_COLOR_WRITE_ENABLE_ALL;
    PipelineDescription.SampleMask = UINT_MAX;
    PipelineDescription.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
    PipelineDescription.RasterizerState.CullMode = Options.CullMode;
    // 앞면은 화면에서 시계 방향이다(docs/ai/coordinate-system.md의 Winding 규칙).
    PipelineDescription.RasterizerState.FrontCounterClockwise = FALSE;
    PipelineDescription.RasterizerState.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
    PipelineDescription.RasterizerState.DepthBiasClamp =
        D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
    PipelineDescription.RasterizerState.SlopeScaledDepthBias =
        D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    PipelineDescription.RasterizerState.DepthClipEnable = TRUE;
    PipelineDescription.RasterizerState.MultisampleEnable = FALSE;
    PipelineDescription.RasterizerState.AntialiasedLineEnable = FALSE;
    PipelineDescription.RasterizerState.ForcedSampleCount = 0;
    PipelineDescription.RasterizerState.ConservativeRaster =
        D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
    PipelineDescription.DepthStencilState.DepthEnable = TRUE;
    PipelineDescription.DepthStencilState.DepthWriteMask = Options.DepthWriteMask;
    PipelineDescription.DepthStencilState.DepthFunc = Options.DepthFunc;
    PipelineDescription.DepthStencilState.StencilEnable = FALSE;
    PipelineDescription.DepthStencilState.StencilReadMask =
        D3D12_DEFAULT_STENCIL_READ_MASK;
    PipelineDescription.DepthStencilState.StencilWriteMask =
        D3D12_DEFAULT_STENCIL_WRITE_MASK;
    PipelineDescription.DepthStencilState.FrontFace.StencilFailOp =
        D3D12_STENCIL_OP_KEEP;
    PipelineDescription.DepthStencilState.FrontFace.StencilDepthFailOp =
        D3D12_STENCIL_OP_KEEP;
    PipelineDescription.DepthStencilState.FrontFace.StencilPassOp =
        D3D12_STENCIL_OP_KEEP;
    PipelineDescription.DepthStencilState.FrontFace.StencilFunc =
        D3D12_COMPARISON_FUNC_ALWAYS;
    PipelineDescription.DepthStencilState.BackFace =
        PipelineDescription.DepthStencilState.FrontFace;
    PipelineDescription.InputLayout = {InputElements, 1};
    PipelineDescription.PrimitiveTopologyType = Options.PrimitiveTopologyType;
    PipelineDescription.NumRenderTargets = 1;
    PipelineDescription.RTVFormats[0] = Context.RenderTargetFormat;
    PipelineDescription.DSVFormat = Context.DepthStencilFormat;
    PipelineDescription.SampleDesc.Count = 1;

    Microsoft::WRL::ComPtr<ID3D12PipelineState> PipelineState;
    if (FAILED(Context.Device.CreateGraphicsPipelineState(
            &PipelineDescription,
            IID_PPV_ARGS(&PipelineState))))
    {
        return false;
    }

    OutPipelineState = std::move(PipelineState);
    return true;
}

bool AddDynamicMeshDrawCommand(
    const FMeshBatch& MeshBatch,
    const FMeshPassProcessorContext& Context,
    ID3D12PipelineState& PipelineState,
    D3D12_PRIMITIVE_TOPOLOGY PrimitiveTopology,
    std::vector<FMeshDrawCommand>& DrawCommands)
{
    if (MeshBatch.Vertices.empty() ||
        MeshBatch.Vertices.size() > (std::numeric_limits<std::uint32_t>::max)())
    {
        return false;
    }

    const std::size_t VertexDataSize = MeshBatch.Vertices.size_bytes();
    const FD3D12UploadAllocation VertexAllocation =
        Context.FrameResource.GetDynamicUploadBuffer().Allocate(
            VertexDataSize,
            alignof(FMeshVertex));
    if (!VertexAllocation.IsValid() ||
        VertexDataSize > (std::numeric_limits<UINT>::max)())
    {
        return false;
    }

    std::memcpy(
        VertexAllocation.CpuAddress,
        MeshBatch.Vertices.data(),
        VertexDataSize);

    FMeshDrawCommand DrawCommand;
    DrawCommand.PipelineState = &PipelineState;
    DrawCommand.VertexBufferView.BufferLocation = VertexAllocation.GpuAddress;
    DrawCommand.VertexBufferView.SizeInBytes = static_cast<UINT>(VertexDataSize);
    DrawCommand.VertexBufferView.StrideInBytes = sizeof(FMeshVertex);
    DrawCommand.PrimitiveTopology = PrimitiveTopology;
    DrawCommand.Constants.WorldViewProjection =
        MeshBatch.LocalToWorld * Context.ViewProjection;
    DrawCommand.Constants.BaseColor = MeshBatch.Material.BaseColor;
    DrawCommand.VertexCount = static_cast<std::uint32_t>(MeshBatch.Vertices.size());
    DrawCommands.push_back(DrawCommand);
    return true;
}

void BindDefaultMeshPassState(
    const FMeshPassExecutionContext& Context,
    ID3D12RootSignature& RootSignature)
{
    Context.CommandList.OMSetRenderTargets(
        1,
        &Context.RenderTargetView,
        FALSE,
        &Context.DepthStencilView);

    D3D12_VIEWPORT Viewport{};
    Viewport.TopLeftX = static_cast<float>(Context.ViewportX);
    Viewport.TopLeftY = static_cast<float>(Context.ViewportY);
    Viewport.Width = static_cast<float>(Context.ViewportWidth);
    Viewport.Height = static_cast<float>(Context.ViewportHeight);
    Viewport.MinDepth = 0.0f;
    Viewport.MaxDepth = 1.0f;
    Context.CommandList.RSSetViewports(1, &Viewport);

    D3D12_RECT ScissorRect{};
    ScissorRect.left = static_cast<LONG>(Context.ViewportX);
    ScissorRect.top = static_cast<LONG>(Context.ViewportY);
    ScissorRect.right = static_cast<LONG>(Context.ViewportX + Context.ViewportWidth);
    ScissorRect.bottom = static_cast<LONG>(Context.ViewportY + Context.ViewportHeight);
    Context.CommandList.RSSetScissorRects(1, &ScissorRect);
    Context.CommandList.SetGraphicsRootSignature(&RootSignature);
}
