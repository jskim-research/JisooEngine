#pragma once

#include "Runtime/Render/Mesh/MeshPass.h"

#include <wrl/client.h>

#include <memory>

class FLineMeshPassProcessor;

/**
 * LineList Batch를 1 pixel 단색 선으로 그리는 Raster Pass다. Pipeline에서 Opaque 다음에 실행한다.
 * PSO는 Opaque가 남긴 Depth로 가림을 판정(LESS_EQUAL)하지만 Depth를 쓰지 않으므로
 * 선이 뒤에 오는 Pass의 Geometry나 다른 선을 가리지 않는다. 실행 Context에는 초기화 형식과 같은 DSV가 있어야 한다.
 */
class FLineMeshPass final : public FMeshPass
{
public:
    FLineMeshPass();
    ~FLineMeshPass() override;

    EMeshPass GetType() const override
    {
        return EMeshPass::Line;
    }

    bool Initialize(const FMeshPassInitializationContext& Context) override;
    void Shutdown() override;
    bool IsRelevant(const FMeshBatch& MeshBatch) const override;

protected:
    const FMeshPassProcessor* GetProcessor() const override;
    void BindPassState(const FMeshPassExecutionContext& Context) const override;

private:
    Microsoft::WRL::ComPtr<ID3D12RootSignature> RootSignature;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> PipelineState;
    std::unique_ptr<FLineMeshPassProcessor> Processor;
};
