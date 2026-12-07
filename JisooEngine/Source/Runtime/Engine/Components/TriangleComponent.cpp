#include "Runtime/Engine/Components/TriangleComponent.h"

#include "Runtime/Render/Scene/TriangleSceneProxy.h"

UTriangleComponent::UTriangleComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    SetLocalBounds({{-1.0f, -50.0f, -50.0f}, {1.0f, 50.0f, 50.0f}});
}

UTriangleComponent::~UTriangleComponent() = default;

const FLinearColor& UTriangleComponent::GetColor() const
{
    return Color;
}

void UTriangleComponent::SetColor(const FLinearColor& InColor)
{
    Color = InColor;
    RecreateSceneProxy();
}

std::unique_ptr<FPrimitiveSceneProxy> UTriangleComponent::CreateSceneProxy() const
{
    return std::make_unique<FTriangleSceneProxy>(BuildSceneDescription(), Color);
}
