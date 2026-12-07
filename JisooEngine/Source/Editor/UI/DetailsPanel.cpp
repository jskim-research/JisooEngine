#include "Editor/UI/DetailsPanel.h"

#include "Editor/Engine/EditorContext.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/Components/SceneComponent.h"

#include "imgui.h"

FDetailsPanel::FDetailsPanel(FEditorContext& InContext)
    : Context(InContext)
{
}

void FDetailsPanel::Draw()
{
    if (!bOpen)
    {
        return;
    }

    const bool bDrawContents = ImGui::Begin("Details", &bOpen);
    if (bDrawContents && bOpen)
    {
        AActor* Actor = Context.Selection.GetSelectedActor();
        TransformEditor.Sync(Actor != nullptr ? Actor->GetRootComponent() : nullptr);

        if (Actor == nullptr)
        {
            ImGui::TextUnformatted("No actor selected");
        }
        else if (!TransformEditor.HasTarget())
        {
            ImGui::TextUnformatted("Selected actor has no root component");
        }
        else
        {
            ImGui::TextUnformatted(Actor->GetName().empty() ? "<Unnamed Actor>" : Actor->GetName().c_str());
            ImGui::Separator();
            ImGui::TextUnformatted("Transform (relative)");

            const FVector Location = TransformEditor.GetLocation();
            float LocationValues[3] = {Location.X, Location.Y, Location.Z};
            if (ImGui::DragFloat3("Location", LocationValues, 1.0f))
            {
                TransformEditor.SetLocation({LocationValues[0], LocationValues[1], LocationValues[2]});
            }

            const FRotator Rotation = TransformEditor.GetRotation();
            float RotationValues[3] = {Rotation.Roll, Rotation.Pitch, Rotation.Yaw};
            if (ImGui::DragFloat3("Rotation (R/P/Y)", RotationValues, 0.5f, 0.0f, 0.0f, "%.2f"))
            {
                TransformEditor.SetRotation({RotationValues[1], RotationValues[2], RotationValues[0]});
            }

            const FVector Scale = TransformEditor.GetScale();
            float ScaleValues[3] = {Scale.X, Scale.Y, Scale.Z};
            if (ImGui::DragFloat3("Scale", ScaleValues, 0.01f))
            {
                TransformEditor.SetScale({ScaleValues[0], ScaleValues[1], ScaleValues[2]});
            }
        }
    }
    ImGui::End();
}

void FDetailsPanel::SetOpen(bool bInOpen)
{
    bOpen = bInOpen;
}

bool FDetailsPanel::IsOpen() const noexcept
{
    return bOpen;
}
