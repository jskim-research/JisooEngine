#include "Editor/UI/WorldOutlinerPanel.h"

#include "Editor/Engine/EditorContext.h"
#include "Editor/UI/WorldOutlinerActions.h"
#include "Runtime/Engine/Actor.h"
#include "Runtime/Engine/World.h"

#include "imgui.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace
{
bool ContainsCaseInsensitive(std::string_view Text, std::string_view Search)
{
    if (Search.empty())
    {
        return true;
    }

    return std::search(
        Text.begin(),
        Text.end(),
        Search.begin(),
        Search.end(),
        [](char Left, char Right)
        {
            return std::tolower(static_cast<unsigned char>(Left)) ==
                std::tolower(static_cast<unsigned char>(Right));
        }) != Text.end();
}
}

FWorldOutlinerPanel::FWorldOutlinerPanel(FEditorContext& InContext)
    : Context(InContext)
{
}

void FWorldOutlinerPanel::Draw(UWorld& World)
{
    if (!bOpen)
    {
        return;
    }

    const bool bDrawContents = ImGui::Begin("World Outliner", &bOpen);
    if (bDrawContents && bOpen)
    {
        DrawSpawnControls(World);
        ImGui::Separator();

        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##ActorSearch",
            "Search actors",
            SearchText.data(),
            SearchText.size());
        ImGui::Separator();

        const std::string_view Search(SearchText.data());
        for (AActor* Actor : World.GetActors())
        {
            if (Actor == nullptr || !ContainsCaseInsensitive(Actor->GetName(), Search))
            {
                continue;
            }

            const FObjectHandle ActorHandle = Actor->GetHandle();
            ImGui::PushID(static_cast<int>(ActorHandle.Index));
            ImGui::PushID(static_cast<int>(ActorHandle.SerialNumber));
            const char* Label = Actor->GetName().empty()
                ? "<Unnamed Actor>"
                : Actor->GetName().c_str();
            if (ImGui::Selectable(Label, Context.Selection.IsSelected(Actor)))
            {
                Context.Selection.Select(Actor);
            }
            ImGui::PopID();
            ImGui::PopID();
        }
    }
    ImGui::End();

    if (!bOpen)
    {
        ResetState();
    }
}

void FWorldOutlinerPanel::DrawSpawnControls(UWorld& World)
{
    ImGui::DragFloat3("Location", SpawnLocation.data(), 1.0f);
    ImGui::ColorEdit3("Color", SpawnColorSRGB.data());

    if (ImGui::Button("Spawn Triangle"))
    {
        ++SpawnCounter;
        const FLinearColor Color = FLinearColor::FromSRGB(
            SpawnColorSRGB[0],
            SpawnColorSRGB[1],
            SpawnColorSRGB[2]);
        AActor* Spawned = WorldOutlinerActions::SpawnTriangleActor(
            &World,
            "Triangle_" + std::to_string(SpawnCounter),
            {SpawnLocation[0], SpawnLocation[1], SpawnLocation[2]},
            Color);
        if (Spawned != nullptr)
        {
            Context.Selection.Select(Spawned);
        }
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(Context.Selection.GetSelectedActor() == nullptr);
    if (ImGui::Button("Destroy Selected"))
    {
        WorldOutlinerActions::DestroyActor(&World, Context.Selection.GetSelectedActor());
        Context.Selection.Clear();
    }
    ImGui::EndDisabled();
}

void FWorldOutlinerPanel::SetOpen(bool bInOpen)
{
    if (bOpen == bInOpen)
    {
        return;
    }
    bOpen = bInOpen;
    ResetState();
}

bool FWorldOutlinerPanel::IsOpen() const noexcept
{
    return bOpen;
}

void FWorldOutlinerPanel::ResetState()
{
    SearchText.fill('\0');
}
