// Player input. Hits are timestamped the moment Slate receives them (an input pre-processor), so
// judging depends on when you pressed, not on the frame rate. The first click after Esc (or after
// the window lost the mouse) only recaptures the mouse; it never counts as a hit.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Dialogue.h"
#include "MenuUi.h"
#include "BakunawaPlayerController.generated.h"

class FBakunawaInput;
class ABakunawaGame;
class ABakunawaHUD;

UCLASS()
class ABakunawaPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ABakunawaPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void PlayerTick(float Dt) override;

	void CaptureMouse();
	void ReleaseMouse();
	bool IsMouseCaptured() const;

	// filled by the pre-processor (game thread)
	TArray<double> HitPresses;      // FPlatformTime::Seconds() of each hit press
	Dialogue::FPageInput PageIn;    // this frame's clicks and J / K presses, for turning a story page
	FVector2D MouseDelta = FVector2D::ZeroVector;
	bool bWantRelease = false;
	bool bWantCapture = false;
	bool bWantRestart = false;
	int32 OffsetSteps = 0;
	// title menu: set from the game's mode each tick; the input processor routes keys / clicks here instead
	bool bMenu = false;
	int32 MenuKey = -1;        // 1 / 2 / Enter -> item index
	bool bMenuClick = false;
	bool bAwaitMenu = false;   // the chapter's unlock card: Enter or a click goes to the menu
	// the pause menu and Settings (UI pass Task 10): while one is open the input processor routes keys here
	bool bUiOpen = false;
	bool bWantPause = false;      // Esc while playing
	bool bWantSettings = false;   // S (or the gear) on the title menu
	TArray<EUiNav> Nav;

private:
	ABakunawaGame* Game() const;
	void OpenPause(ABakunawaGame* G, ABakunawaHUD* Hd);
	void ClosePause(ABakunawaGame* G, ABakunawaHUD* Hd);
	/** The pause menu / Settings this frame: keys, hover, clicks, the test tap. */
	void TickUi(ABakunawaGame* G, ABakunawaHUD* Hd);
	FVector2D LastUiMouse = FVector2D(-1.0, -1.0);
	bool bHadFocus = false;   // the mouse was captured last frame (losing it while playing opens the pause menu)
	TSharedPtr<FBakunawaInput> Input;
	bool bCaptured = false;
};
