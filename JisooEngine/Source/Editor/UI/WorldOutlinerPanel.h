#pragma once

#include "Runtime/CoreUObject/WeakObjectPtr.h"

#include <array>

class AActor;
class UWorld;

/** World의 현재 Actor 목록을 검색·선택할 수 있는 최소 Editor Panel이다. */
class FWorldOutlinerPanel
{
public:
    void Draw(UWorld& World);

    void SetOpen(bool bInOpen);
    [[nodiscard]] bool IsOpen() const noexcept;

private:
    void ResetState();
    void DrawSpawnControls(UWorld& World);

    std::array<char, 128> SearchText{};
    TWeakObjectPtr<AActor> SelectedActor;
    /** 생성할 삼각형의 World 위치(cm)와 sRGB 표시 색이다. Linear 변환은 생성 시점에 한다. */
    std::array<float, 3> SpawnLocation{300.0f, 0.0f, 0.0f};
    std::array<float, 3> SpawnColorSRGB{0.2f, 0.6f, 0.95f};
    int SpawnCounter = 0;
    bool bOpen = true;
};
