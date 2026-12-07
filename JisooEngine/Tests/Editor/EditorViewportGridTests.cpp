#include "Framework/TestRunner.h"

#include "Editor/Viewport/EditorViewportClient.h"
#include "Editor/Viewport/EditorViewportGrid.h"
#include "Runtime/Engine/Viewport/GameViewportClient.h"
#include "Runtime/Engine/Viewport/SceneView.h"

#include <cmath>
#include <limits>
#include <vector>

namespace
{
    bool NearlyEqual(float Left, float Right)
    {
        return std::abs(Left - Right) <= 0.001f;
    }

    bool IsCellMultiple(float Value, float CellSize)
    {
        const float Cells = Value / CellSize;
        return NearlyEqual(Cells, std::round(Cells));
    }

    bool SameVertices(const std::vector<FMeshVertex>& Left, const std::vector<FMeshVertex>& Right)
    {
        if (Left.size() != Right.size())
        {
            return false;
        }
        for (std::size_t Index = 0; Index < Left.size(); ++Index)
        {
            const FVector& A = Left[Index].Position;
            const FVector& B = Right[Index].Position;
            if (!NearlyEqual(A.X, B.X) || !NearlyEqual(A.Y, B.Y) || !NearlyEqual(A.Z, B.Z))
            {
                return false;
            }
        }
        return true;
    }

    bool SameColor(const FLinearColor& Left, const FLinearColor& Right)
    {
        return NearlyEqual(Left.R, Right.R) && NearlyEqual(Left.G, Right.G) &&
            NearlyEqual(Left.B, Right.B) && NearlyEqual(Left.A, Right.A);
    }

    /** 한 선분이 Z=0 평면 위에서 X 또는 Y 축에 평행하고 고정 좌표가 칸 간격의 정수배인지 확인한다. */
    bool IsAxisAlignedGridLine(const FVector& Start, const FVector& End, float CellSize)
    {
        if (!NearlyEqual(Start.Z, 0.0f) || !NearlyEqual(End.Z, 0.0f))
        {
            return false;
        }
        if (NearlyEqual(Start.X, End.X))
        {
            return IsCellMultiple(Start.X, CellSize);
        }
        if (NearlyEqual(Start.Y, End.Y))
        {
            return IsCellMultiple(Start.Y, CellSize);
        }
        return false;
    }

    class FDynamicBatchEditorClient final : public FEditorViewportClient
    {
    public:
        void AddBatches(FSceneViewFamily& ViewFamily)
        {
            AddDynamicMeshBatches(ViewFamily);
        }
    };

    class FDynamicBatchGameClient final : public FGameViewportClient
    {
    public:
        void AddBatches(FSceneViewFamily& ViewFamily)
        {
            AddDynamicMeshBatches(ViewFamily);
        }
    };
}

void RegisterEditorViewportGridTests(FTestRunner& Runner)
{
    Runner.Add(
        "EditorViewportGrid.BuildsAxisAlignedLinesAtCellMultiples",
        [](FTestContext& Test)
        {
            const FEditorGridSettings Settings;
            FEditorGridLines Lines;
            Test.Expect(BuildEditorGridLines(Settings, {0.0f, 0.0f, 500.0f}, Lines), "기본 설정으로 Grid를 만들어야 한다.");

            // 방향마다 -50..50의 101개 선 중 축 위치(0)를 뺀 100개, 주 선은 그중 10의 배수 10개다.
            Test.Expect(Lines.MajorLines.size() == 2 * 10 * 2, "주 선은 방향마다 10개(선분당 정점 2개)여야 한다.");
            Test.Expect(Lines.MinorLines.size() == 2 * 90 * 2, "보조 선은 방향마다 90개여야 한다.");

            bool bAllGridLinesValid = true;
            bool bAllInsideExtent = true;
            for (const std::vector<FMeshVertex>* Group : {&Lines.MinorLines, &Lines.MajorLines})
            {
                for (std::size_t Index = 0; Index + 1 < Group->size(); Index += 2)
                {
                    const FVector& Start = (*Group)[Index].Position;
                    const FVector& End = (*Group)[Index + 1].Position;
                    bAllGridLinesValid = bAllGridLinesValid && IsAxisAlignedGridLine(Start, End, Settings.CellSizeCentimeters);
                    for (const FVector& Point : {Start, End})
                    {
                        bAllInsideExtent = bAllInsideExtent && std::abs(Point.X) <= 5000.001f && std::abs(Point.Y) <= 5000.001f;
                    }
                }
            }
            Test.Expect(bAllGridLinesValid, "모든 Grid 선은 Z=0에서 X·Y 축에 평행하고 칸 간격의 정수배 위치에 있어야 한다.");
            Test.Expect(bAllInsideExtent, "원점 근처 카메라의 Grid는 ±5000cm 안에 있어야 한다.");

            bool bMajorAtMajorInterval = true;
            for (std::size_t Index = 0; Index + 1 < Lines.MajorLines.size(); Index += 2)
            {
                const FVector& Start = Lines.MajorLines[Index].Position;
                const FVector& End = Lines.MajorLines[Index + 1].Position;
                const float Fixed = NearlyEqual(Start.X, End.X) ? Start.X : Start.Y;
                bMajorAtMajorInterval = bMajorAtMajorInterval && IsCellMultiple(Fixed, 1000.0f);
            }
            Test.Expect(bMajorAtMajorInterval, "주 선은 10칸(1000cm) 간격 위치에만 있어야 한다.");
        });

    Runner.Add(
        "EditorViewportGrid.AxesPassThroughOriginWithoutOverlappingGridLines",
        [](FTestContext& Test)
        {
            FEditorGridLines Lines;
            Test.Expect(BuildEditorGridLines({}, {}, Lines), "원점 카메라로 Grid를 만들어야 한다.");

            Test.Expect(
                SameVertices(Lines.AxisX, {FMeshVertex{{-5000.0f, 0.0f, 0.0f}}, FMeshVertex{{5000.0f, 0.0f, 0.0f}}}),
                "X축은 Y=0, Z=0에서 Grid 범위만큼 X 방향 선분 하나여야 한다.");
            Test.Expect(
                SameVertices(Lines.AxisY, {FMeshVertex{{0.0f, -5000.0f, 0.0f}}, FMeshVertex{{0.0f, 5000.0f, 0.0f}}}),
                "Y축은 X=0, Z=0에서 Grid 범위만큼 Y 방향 선분 하나여야 한다.");
            Test.Expect(
                SameVertices(Lines.AxisZ, {FMeshVertex{{0.0f, 0.0f, -5000.0f}}, FMeshVertex{{0.0f, 0.0f, 5000.0f}}}),
                "Z축은 원점을 지나는 위아래 선분 하나여야 한다.");

            bool bNoOverlap = true;
            for (const std::vector<FMeshVertex>* Group : {&Lines.MinorLines, &Lines.MajorLines})
            {
                for (std::size_t Index = 0; Index + 1 < Group->size(); Index += 2)
                {
                    const FVector& Start = (*Group)[Index].Position;
                    const FVector& End = (*Group)[Index + 1].Position;
                    const bool bOnYAxis = NearlyEqual(Start.X, 0.0f) && NearlyEqual(End.X, 0.0f);
                    const bool bOnXAxis = NearlyEqual(Start.Y, 0.0f) && NearlyEqual(End.Y, 0.0f);
                    bNoOverlap = bNoOverlap && !bOnXAxis && !bOnYAxis;
                }
            }
            Test.Expect(bNoOverlap, "축과 같은 자리의 Grid 선은 만들지 않아 같은 깊이의 선이 겹치지 않아야 한다.");
        });

    Runner.Add(
        "EditorViewportGrid.StaysWorldFixedAndRecentersByMajorStep",
        [](FTestContext& Test)
        {
            const FEditorGridSettings Settings;
            FEditorGridLines AtOrigin;
            FEditorGridLines Moved;
            (void)BuildEditorGridLines(Settings, {0.0f, 0.0f, 300.0f}, AtOrigin);
            (void)BuildEditorGridLines(Settings, {420.0f, -180.0f, 2000.0f}, Moved);
            Test.Expect(
                SameVertices(AtOrigin.MinorLines, Moved.MinorLines) && SameVertices(AtOrigin.MajorLines, Moved.MajorLines) &&
                    SameVertices(AtOrigin.AxisX, Moved.AxisX),
                "주 선 간격 안에서 카메라가 움직이면 Grid 선이 그대로여야 한다(월드 고정).");

            FEditorGridLines Recentered;
            (void)BuildEditorGridLines(Settings, {1600.0f, 0.0f, 300.0f}, Recentered);
            bool bInRange = true;
            bool bOnCells = true;
            for (const FMeshVertex& Vertex : Recentered.MinorLines)
            {
                bInRange = bInRange && Vertex.Position.X >= -3000.001f && Vertex.Position.X <= 7000.001f;
                bOnCells = bOnCells && IsCellMultiple(Vertex.Position.X, Settings.CellSizeCentimeters);
            }
            Test.Expect(bInRange, "X=1600 카메라는 가장 가까운 주 선(2000)을 중심으로 -3000..7000 범위를 그려야 한다.");
            Test.Expect(bOnCells, "중심이 옮겨져도 선은 월드의 칸 위치에 남아야 한다.");
            Test.Expect(!Recentered.AxisY.empty() && !Recentered.AxisZ.empty(), "원점이 Grid 안이면 Y·Z축을 유지해야 한다.");

            FEditorGridLines FarAway;
            (void)BuildEditorGridLines(Settings, {60000.0f, 0.0f, 300.0f}, FarAway);
            Test.Expect(FarAway.AxisY.empty() && FarAway.AxisZ.empty(), "원점의 X가 Grid 밖이면 Y·Z축을 만들지 않아야 한다.");
            Test.Expect(
                SameVertices(FarAway.AxisX, {FMeshVertex{{55000.0f, 0.0f, 0.0f}}, FMeshVertex{{65000.0f, 0.0f, 0.0f}}}),
                "X축은 Grid 범위로 잘라 그려야 한다.");

            FEditorGridLines NonFinite;
            const float NaN = std::numeric_limits<float>::quiet_NaN();
            (void)BuildEditorGridLines(Settings, {NaN, std::numeric_limits<float>::infinity(), 0.0f}, NonFinite);
            Test.Expect(SameVertices(NonFinite.MinorLines, AtOrigin.MinorLines), "유한하지 않은 카메라 좌표는 원점 중심 Grid로 대체해야 한다.");
        });

    Runner.Add(
        "EditorViewportGrid.InvalidSettingsClearLines",
        [](FTestContext& Test)
        {
            FEditorGridLines Lines;
            (void)BuildEditorGridLines({}, {}, Lines);

            FEditorGridSettings ZeroCell;
            ZeroCell.CellSizeCentimeters = 0.0f;
            FEditorGridSettings ZeroInterval;
            ZeroInterval.MajorLineInterval = 0;
            FEditorGridSettings ZeroHalf;
            ZeroHalf.HalfCellCount = 0;
            for (const FEditorGridSettings& Settings : {ZeroCell, ZeroInterval, ZeroHalf})
            {
                Test.Expect(!BuildEditorGridLines(Settings, {}, Lines), "유효하지 않은 설정은 실패를 반환해야 한다.");
                Test.Expect(
                    Lines.MinorLines.empty() && Lines.MajorLines.empty() && Lines.AxisX.empty() &&
                        Lines.AxisY.empty() && Lines.AxisZ.empty(),
                    "실패하면 이전 프레임의 선을 남기지 않아야 한다.");
                (void)BuildEditorGridLines({}, {}, Lines);
            }
        });

    Runner.Add(
        "EditorViewportGrid.BatchesAreOpaqueLineListsWithAuthoredColors",
        [](FTestContext& Test)
        {
            FEditorGridLines Lines;
            (void)BuildEditorGridLines({}, {}, Lines);
            const FEditorGridColors& Colors = GetDefaultEditorGridColors();
            std::vector<FMeshBatch> Batches;
            AppendEditorGridMeshBatches(Lines, Colors, Batches);

            Test.Expect(Batches.size() == 5, "보조·주 선과 X·Y·Z축의 다섯 색 그룹이 각각 Batch여야 한다.");
            bool bAllLineList = true;
            for (const FMeshBatch& Batch : Batches)
            {
                bAllLineList = bAllLineList && Batch.PrimitiveTopology == EMeshPrimitiveTopology::LineList &&
                    Batch.Material.BlendMode == EMeshBlendMode::Opaque && Batch.Vertices.size() % 2 == 0 &&
                    NearlyEqual(Batch.LocalToWorld.M[3][0], 0.0f) && NearlyEqual(Batch.LocalToWorld.M[0][0], 1.0f);
            }
            Test.Expect(bAllLineList, "Grid Batch는 짝수 정점의 Opaque LineList이고 정점이 이미 월드 좌표여야 한다.");
            if (Batches.size() == 5)
            {
                Test.Expect(Batches[0].Vertices.data() == Lines.MinorLines.data(), "Batch는 정점을 복사하지 않고 Lines 저장소를 가리켜야 한다.");
                Test.Expect(SameColor(Batches[2].Material.BaseColor, Colors.AxisX), "X축 Batch는 X축 색을 써야 한다.");
                Test.Expect(SameColor(Batches[4].Material.BaseColor, Colors.AxisZ), "Z축 Batch는 Z축 색을 써야 한다.");
            }

            Test.Expect(
                SameColor(Colors.MinorLine, FLinearColor::FromSRGB(0.22f, 0.24f, 0.27f)),
                "Grid 색은 sRGB로 정한 값을 FromSRGB로 변환한 Linear 값이어야 한다.");
            Test.Expect(Colors.AxisX.R > Colors.AxisX.G && Colors.AxisX.R > Colors.AxisX.B, "X축은 빨강 계열이어야 한다.");
            Test.Expect(Colors.AxisY.G > Colors.AxisY.R && Colors.AxisY.G > Colors.AxisY.B, "Y축은 초록 계열이어야 한다.");
            Test.Expect(Colors.AxisZ.B > Colors.AxisZ.R && Colors.AxisZ.B > Colors.AxisZ.G, "Z축은 파랑 계열이어야 한다.");

            FEditorGridLines Empty;
            Batches.clear();
            AppendEditorGridMeshBatches(Empty, Colors, Batches);
            Test.Expect(Batches.empty(), "빈 색 그룹은 Batch를 만들지 않아야 한다.");
        });

    Runner.Add(
        "EditorViewportGrid.OnlyVisibleEditorClientAddsGridBatches",
        [](FTestContext& Test)
        {
            FDynamicBatchEditorClient EditorClient;
            Test.Expect(EditorClient.IsGridVisible(), "Editor Viewport는 Grid가 켜진 상태로 시작해야 한다.");

            FSceneViewFamily VisibleFamily;
            EditorClient.AddBatches(VisibleFamily);
            bool bAllLines = !VisibleFamily.DynamicMeshBatches.empty();
            for (const FMeshBatch& Batch : VisibleFamily.DynamicMeshBatches)
            {
                bAllLines = bAllLines && Batch.PrimitiveTopology == EMeshPrimitiveTopology::LineList;
            }
            Test.Expect(bAllLines, "Grid가 켜진 Editor Client는 LineList Batch만 Family에 추가해야 한다.");

            EditorClient.SetGridVisible(false);
            FSceneViewFamily HiddenFamily;
            EditorClient.AddBatches(HiddenFamily);
            Test.Expect(HiddenFamily.DynamicMeshBatches.empty(), "Grid를 끄면 Batch를 추가하지 않아야 한다.");

            FDynamicBatchGameClient GameClient;
            FSceneViewFamily GameFamily;
            GameClient.AddBatches(GameFamily);
            Test.Expect(GameFamily.DynamicMeshBatches.empty(), "Game Viewport Client는 Grid·축 Batch를 추가하지 않아야 한다.");
        });
}
