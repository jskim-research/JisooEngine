#pragma once

#include <array>

class UWorld;
struct FEditorContext;

/** World의 현재 Actor 목록을 검색·선택할 수 있는 최소 Editor Panel이다. */
class FWorldOutlinerPanel
{
public:
    /** 선택은 Context에 두므로 Panel을 닫아도 유지된다. Context는 Panel보다 오래 살아야 한다. */
    explicit FWorldOutlinerPanel(FEditorContext& InContext);

    void Draw(UWorld& World);

    void SetOpen(bool bInOpen);
    [[nodiscard]] bool IsOpen() const noexcept;

private:
    void ResetState();
    void DrawSpawnControls(UWorld& World);
    /** Delete·Ctrl+D 단축키를 처리한다. 글자 입력 중에는 무시한다. */
    void HandleShortcuts(UWorld& World);

    FEditorContext& Context;
    std::array<char, 128> SearchText{};
    /** 생성할 삼각형의 World 위치(cm)와 sRGB 표시 색이다. Linear 변환은 생성 시점에 한다. */
    std::array<float, 3> SpawnLocation{300.0f, 0.0f, 0.0f};
    std::array<float, 3> SpawnColorSRGB{0.2f, 0.6f, 0.95f};
    int SpawnCounter = 0;
    bool bOpen = true;
};
