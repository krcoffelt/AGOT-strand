// The buttons for Core/StrandDuel.h. Slash stays on the attack button that FHeroInput already carries; this adds the rest.
#pragma once
#include "CoreMinimal.h"
#include "Core/StrandDuel.h"
#include "GameFramework/PlayerController.h"

//              mouse and keyboard                          DualSense
//   slash      left button                                 R2
//   thrust     wheel up, or the forward thumb button       R1
//   overhead   wheel down, or the back thumb button        L1 + R2
//   kick       middle button, or Z                         L1 + R1
// Keep a button down for a heavy blow. After a turn of the wheel, the left button does that.
inline Strand::FDuelInput StrandDuelInput(const APlayerController* PC)
{
	using namespace Strand;
	FDuelInput Ask;
	if (!PC) return Ask;
	const auto Down = [PC](const FKey& K) { return PC->IsInputKeyDown(K); };
	const auto Press = [PC](const FKey& K) { return PC->WasInputKeyJustPressed(K); };
	// The trigger itself is read in ReadInput, from a lighter pull than its button gives, so it only has to be told what it means here.
	const bool bShift = Ask.bAlt = Down(EKeys::Gamepad_LeftShoulder);
	if (Press(EKeys::MiddleMouseButton) || Press(EKeys::Z) || (bShift && Press(EKeys::Gamepad_RightShoulder))) Ask.Press = EStroke::Kick;
	else if (Press(EKeys::MouseScrollDown) || Press(EKeys::ThumbMouseButton)) Ask.Press = EStroke::Overhead;
	else if (Press(EKeys::MouseScrollUp) || Press(EKeys::ThumbMouseButton2) || (!bShift && Press(EKeys::Gamepad_RightShoulder))) Ask.Press = EStroke::Thrust;
	Ask.bHeld = Down(EKeys::LeftMouseButton) || Down(EKeys::ThumbMouseButton) || Down(EKeys::ThumbMouseButton2) || Down(EKeys::Gamepad_RightTrigger) || Down(EKeys::Gamepad_RightShoulder);
	return Ask;
}
