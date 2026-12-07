#pragma once

#include "Runtime/Core/Math/MathTypes.h"
#include "Runtime/Render/Mesh/MeshBatch.h"

#include <cstdint>
#include <vector>

/** Editor 바닥 Grid의 간격과 범위다. 거리 단위는 cm다. */
struct FEditorGridSettings
{
    /** 이웃한 Grid 선 사이 거리. 0보다 커야 한다. */
    float CellSizeCentimeters = 100.0f;
    /** 몇 칸마다 주 선(밝은 선)을 둘지. 1 이상이어야 하며 Grid 중심도 이 간격 단위로 옮긴다. */
    std::int32_t MajorLineInterval = 10;
    /** Grid 중심에서 한쪽으로 그릴 칸 수. 1 이상이어야 하며 Grid 한 변은 2 * HalfCellCount 칸이다. */
    std::int32_t HalfCellCount = 50;
};

/** Grid와 축을 색 그룹별 LineList 정점(정점 두 개가 선분 하나, 월드 좌표)으로 보관한다. */
struct FEditorGridLines
{
    std::vector<FMeshVertex> MinorLines;
    std::vector<FMeshVertex> MajorLines;
    std::vector<FMeshVertex> AxisX;
    std::vector<FMeshVertex> AxisY;
    std::vector<FMeshVertex> AxisZ;
};

/** Grid 색 그룹별 Linear 색이다. */
struct FEditorGridColors
{
    FLinearColor MinorLine;
    FLinearColor MajorLine;
    FLinearColor AxisX;
    FLinearColor AxisY;
    FLinearColor AxisZ;
};

/**
 * Z=0 평면에서 카메라 아래를 중심으로 한 정사각형 Grid와 원점을 지나는 X·Y·Z 축 선분을 만든다.
 *
 * 선은 항상 CellSize의 정수배 월드 위치에 놓이므로 카메라가 움직여도 미끄러지지 않는다. 중심은 카메라 XY를
 * 주 선 간격으로 반올림한 위치이며, 그 간격을 넘을 때만 Grid 가장자리가 한 번에 옮겨진다.
 * X=0·Y=0 위치의 Grid 선은 같은 자리의 축과 겹치지 않도록 만들지 않는다. 축은 Grid 범위
 * (Z축은 높이 ±반 변)로 잘라 만들며 원점이 Grid 밖이면 해당 축을 만들지 않는다.
 *
 * @param OutLines 기존 내용을 지우고 채운다. 저장 공간은 재사용한다.
 * @return Settings가 유효하지 않으면 OutLines를 비우고 false를 반환한다.
 */
bool BuildEditorGridLines(
    const FEditorGridSettings& Settings,
    const FVector& CameraPosition,
    FEditorGridLines& OutLines);

/** Editor 기본 Grid 색이다. sRGB로 정한 값을 FLinearColor::FromSRGB로 변환해 둔다. */
[[nodiscard]] const FEditorGridColors& GetDefaultEditorGridColors();

/**
 * 비어 있지 않은 색 그룹마다 Opaque LineList Batch(LocalToWorld = Identity) 하나를 OutBatches에 추가한다.
 * Batch의 Vertices는 Lines를 가리키므로 Lines는 Batch 사용이 끝날 때까지 바뀌거나 파괴되면 안 된다.
 */
void AppendEditorGridMeshBatches(
    const FEditorGridLines& Lines,
    const FEditorGridColors& Colors,
    std::vector<FMeshBatch>& OutBatches);
