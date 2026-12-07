#include "Editor/Viewport/EditorViewportGrid.h"

#include <cmath>

namespace
{
    // 카메라 좌표가 비정상적으로 커도 칸 Index 계산이 정수 범위를 넘지 않도록 중심 칸을 제한한다.
    constexpr double MaxCenterCellIndex = 1.0e9;

    std::int64_t ComputeCenterCellIndex(float CameraCoordinate, const FEditorGridSettings& Settings)
    {
        if (!std::isfinite(CameraCoordinate))
        {
            return 0;
        }

        const double MajorSpacing =
            static_cast<double>(Settings.CellSizeCentimeters) * Settings.MajorLineInterval;
        const double MajorIndex = std::round(static_cast<double>(CameraCoordinate) / MajorSpacing);
        const double CellIndex = MajorIndex * Settings.MajorLineInterval;
        if (CellIndex > MaxCenterCellIndex || CellIndex < -MaxCenterCellIndex)
        {
            return 0;
        }
        return static_cast<std::int64_t>(CellIndex);
    }

    void AddLine(std::vector<FMeshVertex>& Lines, const FVector& Start, const FVector& End)
    {
        Lines.push_back(FMeshVertex{Start});
        Lines.push_back(FMeshVertex{End});
    }

    void AppendBatch(
        std::span<const FMeshVertex> Vertices,
        const FLinearColor& Color,
        std::vector<FMeshBatch>& OutBatches)
    {
        if (Vertices.empty())
        {
            return;
        }

        FMeshBatch MeshBatch;
        MeshBatch.Vertices = Vertices;
        MeshBatch.Material.BlendMode = EMeshBlendMode::Opaque;
        MeshBatch.Material.BaseColor = Color;
        MeshBatch.PrimitiveTopology = EMeshPrimitiveTopology::LineList;
        OutBatches.push_back(MeshBatch);
    }
}

bool BuildEditorGridLines(
    const FEditorGridSettings& Settings,
    const FVector& CameraPosition,
    FEditorGridLines& OutLines)
{
    OutLines.MinorLines.clear();
    OutLines.MajorLines.clear();
    OutLines.AxisX.clear();
    OutLines.AxisY.clear();
    OutLines.AxisZ.clear();

    if (!(Settings.CellSizeCentimeters > 0.0f) || !std::isfinite(Settings.CellSizeCentimeters) ||
        Settings.MajorLineInterval < 1 || Settings.HalfCellCount < 1)
    {
        return false;
    }

    const float CellSize = Settings.CellSizeCentimeters;
    const std::int64_t CenterCellX = ComputeCenterCellIndex(CameraPosition.X, Settings);
    const std::int64_t CenterCellY = ComputeCenterCellIndex(CameraPosition.Y, Settings);
    const std::int64_t MinCellX = CenterCellX - Settings.HalfCellCount;
    const std::int64_t MaxCellX = CenterCellX + Settings.HalfCellCount;
    const std::int64_t MinCellY = CenterCellY - Settings.HalfCellCount;
    const std::int64_t MaxCellY = CenterCellY + Settings.HalfCellCount;
    const float MinX = static_cast<float>(MinCellX) * CellSize;
    const float MaxX = static_cast<float>(MaxCellX) * CellSize;
    const float MinY = static_cast<float>(MinCellY) * CellSize;
    const float MaxY = static_cast<float>(MaxCellY) * CellSize;

    const std::size_t LinesPerAxis = static_cast<std::size_t>(Settings.HalfCellCount) * 2 + 1;
    OutLines.MinorLines.reserve(LinesPerAxis * 4);
    OutLines.MajorLines.reserve((LinesPerAxis / Settings.MajorLineInterval + 1) * 4);

    const auto SelectGroup = [&OutLines, &Settings](std::int64_t CellIndex) -> std::vector<FMeshVertex>&
    {
        return CellIndex % Settings.MajorLineInterval == 0 ? OutLines.MajorLines : OutLines.MinorLines;
    };

    for (std::int64_t CellX = MinCellX; CellX <= MaxCellX; ++CellX)
    {
        if (CellX != 0)
        {
            const float X = static_cast<float>(CellX) * CellSize;
            AddLine(SelectGroup(CellX), {X, MinY, 0.0f}, {X, MaxY, 0.0f});
        }
    }
    for (std::int64_t CellY = MinCellY; CellY <= MaxCellY; ++CellY)
    {
        if (CellY != 0)
        {
            const float Y = static_cast<float>(CellY) * CellSize;
            AddLine(SelectGroup(CellY), {MinX, Y, 0.0f}, {MaxX, Y, 0.0f});
        }
    }

    const bool bOriginInsideX = MinCellX <= 0 && 0 <= MaxCellX;
    const bool bOriginInsideY = MinCellY <= 0 && 0 <= MaxCellY;
    if (bOriginInsideY)
    {
        AddLine(OutLines.AxisX, {MinX, 0.0f, 0.0f}, {MaxX, 0.0f, 0.0f});
    }
    if (bOriginInsideX)
    {
        AddLine(OutLines.AxisY, {0.0f, MinY, 0.0f}, {0.0f, MaxY, 0.0f});
    }
    if (bOriginInsideX && bOriginInsideY)
    {
        const float HalfExtent = static_cast<float>(Settings.HalfCellCount) * CellSize;
        AddLine(OutLines.AxisZ, {0.0f, 0.0f, -HalfExtent}, {0.0f, 0.0f, HalfExtent});
    }
    return true;
}

const FEditorGridColors& GetDefaultEditorGridColors()
{
    static const FEditorGridColors Colors{
        FLinearColor::FromSRGB(0.22f, 0.24f, 0.27f),
        FLinearColor::FromSRGB(0.38f, 0.40f, 0.44f),
        FLinearColor::FromSRGB(0.86f, 0.22f, 0.22f),
        FLinearColor::FromSRGB(0.33f, 0.76f, 0.24f),
        FLinearColor::FromSRGB(0.25f, 0.47f, 0.95f)};
    return Colors;
}

void AppendEditorGridMeshBatches(
    const FEditorGridLines& Lines,
    const FEditorGridColors& Colors,
    std::vector<FMeshBatch>& OutBatches)
{
    AppendBatch(Lines.MinorLines, Colors.MinorLine, OutBatches);
    AppendBatch(Lines.MajorLines, Colors.MajorLine, OutBatches);
    AppendBatch(Lines.AxisX, Colors.AxisX, OutBatches);
    AppendBatch(Lines.AxisY, Colors.AxisY, OutBatches);
    AppendBatch(Lines.AxisZ, Colors.AxisZ, OutBatches);
}
