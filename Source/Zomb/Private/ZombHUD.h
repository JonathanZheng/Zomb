#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ZombHUD.generated.h"

UCLASS()
class AZombHUD final : public AHUD
{
    GENERATED_BODY()

public:
    void DrawHUD() override;

private:
    FIntPoint LastSize = FIntPoint::ZeroValue;
};
