#pragma once

#include "Runtime/Core/Math/MathTypes.h"

#include <cstddef>
#include <span>
#include <vector>

enum class EMeshBlendMode
{
    Opaque
};

/** Vertices를 해석하는 방식이다. 같은 Pass PSO가 두 Topology를 함께 그리지 않으므로 Pass 분류 기준이 된다. */
enum class EMeshPrimitiveTopology
{
    /** 정점 세 개가 삼각형 하나다. Opaque Pass가 그린다. */
    TriangleList,
    /** 정점 두 개가 선분 하나다. Line Pass가 Opaque 뒤에 Depth Test로 그린다. */
    LineList
};

struct FMeshVertex
{
    FVector Position;
};

struct FMeshMaterialData
{
    EMeshBlendMode BlendMode = EMeshBlendMode::Opaque;
    /** Linear 공간의 기본 색. sRGB로 작성한 색은 FLinearColor::FromSRGB로 변환해 넣는다. */
    FLinearColor BaseColor{1.0f, 1.0f, 1.0f, 1.0f};
};

/**
 * Proxy가 한 프레임 동안 제출하는 Pass 독립적인 Mesh Draw 후보이다.
 * Vertices는 원본 Proxy가 소유하며 Collector와 Processor 사용이 끝날 때까지 유효해야 한다.
 */
struct FMeshBatch
{
    std::span<const FMeshVertex> Vertices;
    FMatrix LocalToWorld = FMatrix::Identity();
    FMeshMaterialData Material;
    EMeshPrimitiveTopology PrimitiveTopology = EMeshPrimitiveTopology::TriangleList;
};

/** Proxy가 제출한 MeshBatch를 현재 RenderFrame 동안만 보관한다. */
class FMeshBatchCollector
{
public:
    void AddMesh(FMeshBatch Batch)
    {
        MeshBatches.push_back(Batch);
    }

    [[nodiscard]] std::span<const FMeshBatch> GetMeshBatches() const
    {
        return MeshBatches;
    }

    [[nodiscard]] std::size_t Num() const
    {
        return MeshBatches.size();
    }

private:
    std::vector<FMeshBatch> MeshBatches;
};
