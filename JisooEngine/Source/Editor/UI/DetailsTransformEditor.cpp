#include "Editor/UI/DetailsTransformEditor.h"

#include "Runtime/Engine/Components/SceneComponent.h"

namespace
{
bool SameRotation(const FQuat& Left, const FQuat& Right)
{
    return Left.X == Right.X && Left.Y == Right.Y && Left.Z == Right.Z && Left.W == Right.W;
}
}

void FDetailsTransformEditor::Sync(USceneComponent* Root)
{
    if (Root == nullptr)
    {
        Target.Reset();
        return;
    }

    const FTransform& Relative = Root->GetRelativeTransform();
    const bool bRetargeted = Target.Get() != Root;
    Target = Root;

    DisplayLocation = Relative.Translation;
    DisplayScale = Relative.Scale3D;
    if (bRetargeted || !SameRotation(Relative.Rotation, LastRotation))
    {
        DisplayRotation = Relative.Rotation.ToRotator();
        LastRotation = Relative.Rotation;
    }
}

bool FDetailsTransformEditor::HasTarget() const
{
    return Target.Get() != nullptr;
}

bool FDetailsTransformEditor::SetLocation(const FVector& Location)
{
    USceneComponent* Root = Target.Get();
    if (Root == nullptr)
    {
        return false;
    }

    FTransform Transform = Root->GetRelativeTransform();
    Transform.Translation = Location;
    Root->SetRelativeTransform(Transform);
    DisplayLocation = Location;
    return true;
}

bool FDetailsTransformEditor::SetRotation(const FRotator& Rotation)
{
    USceneComponent* Root = Target.Get();
    if (Root == nullptr)
    {
        return false;
    }

    FTransform Transform = Root->GetRelativeTransform();
    Transform.Rotation = FQuat::FromRotator(Rotation);
    Root->SetRelativeTransform(Transform);

    // 표시 값은 입력 그대로 둔다. LastRotation을 갱신해 방금 쓴 값을 외부 변경으로 오인하지 않는다.
    DisplayRotation = Rotation;
    LastRotation = Transform.Rotation;
    return true;
}

bool FDetailsTransformEditor::SetScale(const FVector& Scale)
{
    USceneComponent* Root = Target.Get();
    if (Root == nullptr)
    {
        return false;
    }

    FTransform Transform = Root->GetRelativeTransform();
    Transform.Scale3D = Scale;
    Root->SetRelativeTransform(Transform);
    DisplayScale = Scale;
    return true;
}
