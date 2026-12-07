#pragma once

#include "Editor/UI/DetailsTransformEditor.h"

struct FEditorContext;

/** 선택한 Actor의 Root Component 상대 Transform(Location·Rotation·Scale)을 편집하는 Editor Panel이다. */
class FDetailsPanel
{
public:
    /** Context는 Panel보다 오래 살아야 한다. */
    explicit FDetailsPanel(FEditorContext& InContext);

    void Draw();

    void SetOpen(bool bInOpen);
    [[nodiscard]] bool IsOpen() const noexcept;

private:
    FEditorContext& Context;
    FDetailsTransformEditor TransformEditor;
    bool bOpen = true;
};
