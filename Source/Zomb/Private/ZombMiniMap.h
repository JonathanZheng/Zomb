#pragma once

#include "CoreMinimal.h"

class AHUD;
class AZombGameMode;
class UCanvas;

// The mini map panel in the top left corner. Unit is the HUD scale.
void DrawMiniMap(AHUD& Hud, UCanvas& Canvas, const AZombGameMode& Mode, float Unit);
