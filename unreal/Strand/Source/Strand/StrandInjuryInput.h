// The one button for Core/StrandInjury.h: hold to bind a wound. B on the keyboard, right on the direction pad.
#pragma once
#include "CoreMinimal.h"
#include "Core/StrandInjury.h"
#include "GameFramework/PlayerController.h"

inline bool StrandBindInput(const APlayerController* PC)
{
	return PC && (PC->IsInputKeyDown(EKeys::B) || PC->IsInputKeyDown(EKeys::Gamepad_DPad_Right));
}
