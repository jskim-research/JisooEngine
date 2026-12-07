#pragma once

#include "Editor/Engine/EditorSelection.h"

/**
 * 여러 Editor 구성 요소가 함께 읽고 쓰는 상태를 모은다. Panel 하나만 쓰는 상태는 넣지 않는다.
 * FEditorEngine이 소유하며 사용자는 참조로만 받는다.
 */
struct FEditorContext
{
    FEditorContext() = default;
    FEditorContext(const FEditorContext&) = delete;
    FEditorContext& operator=(const FEditorContext&) = delete;

    FEditorSelection Selection;
};
