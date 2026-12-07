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
    // Panel이 닫혀 있어도 단축키는 동작해야 하므로 열림 여부 판정보다 먼저 처리한다.
    HandleShortcuts(World);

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
            bool bVisible = WorldOutlinerActions::IsActorVisible(Actor);
            if (ImGui::Checkbox("##Visible", &bVisible))
            {
                WorldOutlinerActions::SetActorVisible(Actor, bVisible);
            }
            ImGui::SameLine();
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

void FWorldOutlinerPanel::HandleShortcuts(UWorld& World)
{
    const ImGuiIO& Io = ImGui::GetIO();
    const WorldOutlinerActions::EShortcutAction Action = WorldOutlinerActions::ResolveShortcut(
        ImGui::IsKeyPressed(ImGuiKey_Delete, false),
        Io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_D, false),
        Io.WantTextInput);

    AActor* Selected = Context.Selection.GetSelectedActor();
    if (Selected == nullptr)
    {
        return;
    }

    if (Action == WorldOutlinerActions::EShortcutAction::Delete)
    {
        WorldOutlinerActions::DestroyActor(&World, Selected);
        Context.Selection.Clear();
    }
    else if (Action == WorldOutlinerActions::EShortcutAction::Duplicate)
    {
        if (AActor* Copy = WorldOutlinerActions::DuplicateActor(&World, Selected))
        {
            Context.Selection.Select(Copy);
        }
    }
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
