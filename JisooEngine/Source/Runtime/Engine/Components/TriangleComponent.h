#pragma once

#include "Runtime/Engine/Components/PrimitiveComponent.h"

#include <memory>

#include "Runtime/Engine/Components/TriangleComponent.generated.h"

UCLASS()
/** Mesh 제출 경로를 수직 검증하기 위한 단일 삼각형 Primitive이다. */
class UTriangleComponent final : public UPrimitiveComponent
{
    GENERATED_BODY()

public:
    /** 삼각형의 기본 색(Linear 공간)이다. sRGB로 작성한 색은 FLinearColor::FromSRGB로 변환해 넘긴다. */
    [[nodiscard]] const FLinearColor& GetColor() const;

    /** 색을 바꾸고 등록된 상태이면 Render Scene Proxy를 다시 만들어 반영한다. */
    void SetColor(const FLinearColor& InColor);

protected:
    explicit UTriangleComponent(const FObjectInitializer& ObjectInitializer);
    ~UTriangleComponent() override;

    std::unique_ptr<FPrimitiveSceneProxy> CreateSceneProxy() const override;

private:
    /** 기존에 보이던 주황색(sRGB 0.95, 0.25, 0.12)을 Linear로 변환한 기본값이다. */
    FLinearColor Color = FLinearColor::FromSRGB(0.95f, 0.25f, 0.12f);
};
