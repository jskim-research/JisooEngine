#include "Editor/Engine/EditorSelection.h"

#include "Runtime/Engine/Actor.h"

void FEditorSelection::Select(const AActor* Actor)
{
    SelectedActor = Actor;
}

void FEditorSelection::Clear()
{
    SelectedActor.Reset();
}

AActor* FEditorSelection::GetSelectedActor() const
{
    return SelectedActor.Get();
}

bool FEditorSelection::IsSelected(const AActor* Actor) const
{
    return Actor != nullptr && GetSelectedActor() == Actor;
}
