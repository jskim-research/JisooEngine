#pragma once

#include "Editor/Viewport/EditorViewportGrid.h"
#include "Runtime/Engine/Viewport/ViewportClient.h"

/** Editor 비행 카메라의 이동·회전 입력 정책을 보관하는 ViewportClient다. */
class FEditorViewportClient : public FViewportClient
{
public:
    /** 우클릭 회전과 WASD·QE 이동을 현재 카메라 Transform에 반영한다. */
    void ProcessInput(const FInputFrame& InputFrame, float DeltaSeconds) override;

    /** 이 Viewport에 바닥 Grid와 X·Y·Z 축을 그릴지 정한다. 기본은 켜짐이다. */
    void SetGridVisible(bool bInGridVisible) noexcept;
    [[nodiscard]] bool IsGridVisible() const noexcept;

protected:
    /** Grid가 켜져 있으면 현재 카메라 위치의 Grid·축 LineList Batch를 추가한다. */
    void AddDynamicMeshBatches(FSceneViewFamily& ViewFamily) override;

private:
    float MovementSpeedCentimetersPerSecond = 500.0f;
    float LookSensitivityDegreesPerPixel = 0.15f;

    FEditorGridSettings GridSettings;
    /** 제출한 Grid Batch가 가리키는 정점 저장소다. Draw 사이에 다시 채우며 용량은 재사용한다. */
    FEditorGridLines GridLines;
    bool bGridVisible = true;
};
