#include "BakunawaPlayerController.h"
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Kid.h"
#include "MenuUi.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

/** Sees every key / mouse event as Slate pumps it, before widgets and the viewport. */
class FBakunawaInput : public IInputProcessor
{
public:
	explicit FBakunawaInput(ABakunawaPlayerController* InPc) : Pc(InPc) {}

	virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& E) override
	{
		ABakunawaPlayerController* P = Pc.Get();
		if (!P || E.IsRepeat())
		{
			return false;
		}
		const FKey Raw = E.GetKey();
		P->Device = Glyphs::Track(P->Device, Raw, 1.0f);
		FKey K = Raw;
		if (Raw.IsGamepadKey())
		{
			// a pad button is its keyboard twin: the D-pad the arrows, A Enter (Space in play), B Esc in menus,
			// X / RT the beat (J), Menu Esc (pause), Y R (restart) or S (Settings on the title)
			const bool bMenus = P->bUiOpen || P->bMenu;
			if (Raw == EKeys::Gamepad_DPad_Up) K = EKeys::Up;
			else if (Raw == EKeys::Gamepad_DPad_Down) K = EKeys::Down;
			else if (Raw == EKeys::Gamepad_DPad_Left) K = EKeys::Left;
			else if (Raw == EKeys::Gamepad_DPad_Right) K = EKeys::Right;
			else if (Raw == EKeys::Gamepad_FaceButton_Bottom)
			{
				if (!bMenus)
				{
					P->bPadA = true;
					return false;
				}
				K = EKeys::Enter;
			}
			else if (Raw == EKeys::Gamepad_FaceButton_Right) K = bMenus ? EKeys::Escape : FKey();
			else if (Raw == EKeys::Gamepad_FaceButton_Left || Raw == EKeys::Gamepad_RightTrigger) K = EKeys::J;
			else if (Raw == EKeys::Gamepad_Special_Right) K = EKeys::Escape;
			else if (Raw == EKeys::Gamepad_FaceButton_Top) K = P->bMenu ? EKeys::S : EKeys::R;
			else return false;
		}
		if (P->bUiOpen)
		{
			// the pause menu / Settings: arrows or WASD move, Enter / Space pick, Esc / Backspace go back; J / K tap
			if (K == EKeys::Up || K == EKeys::W) P->Nav.Add(EUiNav::Up);
			else if (K == EKeys::Down || K == EKeys::S) P->Nav.Add(EUiNav::Down);
			else if (K == EKeys::Left || K == EKeys::A) P->Nav.Add(EUiNav::Left);
			else if (K == EKeys::Right || K == EKeys::D) P->Nav.Add(EUiNav::Right);
			else if (K == EKeys::Enter || K == EKeys::SpaceBar) P->Nav.Add(EUiNav::Select);
			else if (K == EKeys::Escape || K == EKeys::BackSpace) P->Nav.Add(EUiNav::Back);
			else if (K == EKeys::J || K == EKeys::K) P->HitPresses.Add(FPlatformTime::Seconds());   // the test tap
			return false;
		}
		if (P->bMenu)
		{
			if (K == EKeys::One || K == EKeys::NumPadOne)
			{
				P->MenuKey = 0;
			}
			else if (K == EKeys::Enter)
			{
				P->bMenuEnter = true;   // the item picked with the arrows / D-pad, else the first (as before)
			}
			else if (K == EKeys::Up || K == EKeys::W)
			{
				P->MenuStep -= 1;
			}
			else if (K == EKeys::Down)
			{
				P->MenuStep += 1;
			}
			else if (K == EKeys::Two || K == EKeys::NumPadTwo)
			{
				P->MenuKey = 1;
			}
			else if (K == EKeys::Escape)
			{
				P->bWantRelease = true;
			}
			else if (K == EKeys::S)
			{
				P->bWantSettings = true;
			}
			return false;
		}
		if (K == EKeys::J || K == EKeys::K)
		{
			P->HitPresses.Add(FPlatformTime::Seconds());
			P->PageIn.Add(Dialogue::EPress::Beat, FPlatformTime::Seconds());   // never turns a page, but blocks a click right after
		}
		else if (K == EKeys::Escape)
		{
			P->bWantPause = true;   // the pause menu while playing (it frees the mouse); elsewhere Esc frees the mouse
		}
		else if (K == EKeys::R)
		{
			P->bWantRestart = true;
		}
		else if (K == EKeys::LeftBracket)
		{
			P->OffsetSteps -= 1;
		}
		else if (K == EKeys::RightBracket)
		{
			P->OffsetSteps += 1;
		}
		return false;
	}

	virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& E) override
	{
		ABakunawaPlayerController* P = Pc.Get();
		if (!P || E.GetEffectingButton() != EKeys::LeftMouseButton)
		{
			return false;
		}
		P->Device = EDevice::KeyboardMouse;
		if (P->bUiOpen || P->bMenu || P->bAwaitMenu)
		{
			P->bMenuClick = true;
			if (P->bUiOpen)
			{
				P->HitPresses.Add(FPlatformTime::Seconds());   // the test tap takes clicks too
			}
			return false;
		}
		// a story page may take this click (Dialogue::FPageInput: not too soon after it opened or after a beat click);
		// a free mouse is still taken back below, and the frame's hit presses are dropped while a page is up
		P->PageIn.Add(Dialogue::EPress::Click, FPlatformTime::Seconds());
		if (P->IsMouseCaptured())
		{
			P->HitPresses.Add(FPlatformTime::Seconds());
		}
		else
		{
			P->bWantCapture = true;   // this click only takes the mouse back
		}
		return false;
	}

	virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& E) override
	{
		ABakunawaPlayerController* P = Pc.Get();
		if (!P)
		{
			return false;
		}
		P->Device = Glyphs::Track(P->Device, EKeys::Mouse2D, float(E.GetCursorDelta().Size()));
		if (P->Device == EDevice::KeyboardMouse && E.GetCursorDelta().Size() > 4.0)
		{
			P->MenuSel = -1;   // the mouse hovers again
		}
		if (P->IsMouseCaptured())
		{
			P->MouseDelta += E.GetCursorDelta();
		}
		return false;
	}

	virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& E) override
	{
		ABakunawaPlayerController* P = Pc.Get();
		if (!P)
		{
			return false;
		}
		const FKey K = E.GetKey();
		const float V = E.GetAnalogValue();
		P->Device = Glyphs::Track(P->Device, K, FMath::Abs(V));
		if (K == EKeys::Gamepad_LeftX) P->PadMove.X = V;
		else if (K == EKeys::Gamepad_LeftY) P->PadMove.Y = V;
		else if (K == EKeys::Gamepad_RightX) P->PadLook.X = V;
		else if (K == EKeys::Gamepad_RightY) P->PadLook.Y = V;
		// in menus the left stick steps like the D-pad: past 0.6, again once back under 0.3
		if (P->bUiOpen || P->bMenu)
		{
			bool& bArmed = K == EKeys::Gamepad_LeftX ? P->bStickArmedX : P->bStickArmedY;
			if (K == EKeys::Gamepad_LeftX || K == EKeys::Gamepad_LeftY)
			{
				if (bArmed && FMath::Abs(V) > 0.6f)
				{
					bArmed = false;
					P->MenuNav(K == EKeys::Gamepad_LeftX ? (V > 0.0f ? EUiNav::Right : EUiNav::Left) : (V > 0.0f ? EUiNav::Up : EUiNav::Down));
				}
				else if (FMath::Abs(V) < 0.3f)
				{
					bArmed = true;
				}
			}
		}
		return false;
	}

	virtual const TCHAR* GetDebugName() const override { return TEXT("BakunawaInput"); }

private:
	TWeakObjectPtr<ABakunawaPlayerController> Pc;
};

ABakunawaPlayerController::ABakunawaPlayerController()
{
	bShowMouseCursor = false;
}

ABakunawaGame* ABakunawaPlayerController::Game() const
{
	for (TActorIterator<ABakunawaGame> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ABakunawaPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (FSlateApplication::IsInitialized())
	{
		Input = MakeShared<FBakunawaInput>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(Input);
	}
	const bool bSim = FString(FCommandLine::Get()).Contains(TEXT("-sim="));
	if (!bSim)
	{
		CaptureMouse();
	}
}

void ABakunawaPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Input.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(Input);
	}
	Input.Reset();
	Super::EndPlay(Reason);
}

bool ABakunawaPlayerController::IsMouseCaptured() const
{
	if (!bCaptured)
	{
		return false;
	}
	const UGameViewportClient* Gv = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	return !Gv || !Gv->Viewport || Gv->Viewport->HasMouseCapture();
}

void ABakunawaPlayerController::CaptureMouse()
{
	bCaptured = true;
	SetShowMouseCursor(false);
	FInputModeGameOnly Mode;
	Mode.SetConsumeCaptureMouseDown(true);
	SetInputMode(Mode);
}

void ABakunawaPlayerController::ReleaseMouse()
{
	bCaptured = false;
	SetShowMouseCursor(true);
	FInputModeGameAndUI Mode;
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	Mode.SetHideCursorDuringCapture(false);
	SetInputMode(Mode);
}

void ABakunawaPlayerController::PlayerTick(float Dt)
{
	Super::PlayerTick(Dt);
	ABakunawaGame* G = Game();
	bMenu = G && G->Mode == EPlayMode::Menu;
	// a story page turns on Space / Enter or a click (once per frame, on every path: the presses never carry over)
	const bool bTurn = G && G->PageUp()
		&& PageIn.TakeTurn(G->Lines.Shown.T, WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter) || bPadA);
	PageIn.Presses.Reset();
	const bool bA = bPadA;   // A this frame (consumed on every path)
	bPadA = false;
	ABakunawaHUD* Hd = Cast<ABakunawaHUD>(GetHUD());
	bUiOpen = G && Hd && (Hd->bPauseOpen || Hd->bSettingsOpen);
	if (bUiOpen)
	{
		TickUi(G, Hd);
		return;
	}
	if (bMenu && G && Hd)
	{
		// the gear (or S) opens Settings over the title menu
		float Mx = 0.0f, My = 0.0f;
		const bool bGear = bMenuClick && GetMousePosition(Mx, My) && MenuUi::GearRect(Hd->DesignWidth()).IsInsideOrOn(Hd->ToDesign(FVector2D(Mx, My)));
		if (bGear || bWantSettings)
		{
			bWantSettings = bMenuClick = false;
			MenuKey = -1;
			Hd->bSettingsOpen = true;
			Hd->SettingsUi = MenuUi::FSettingsUi();
			Hd->TapMs.Reset();
			return;
		}
	}
	bWantSettings = false;
	if (bMenu)
	{
		bWantRestart = bWantCapture = bWantRelease = false;
		if (bCaptured || !bShowMouseCursor)
		{
			ReleaseMouse();   // the menu is clicked, not looked around
		}
		if (MenuStep != 0)
		{
			const int32 N = Hd ? Hd->MenuButtons() : 2;
			MenuSel = MenuSel < 0 ? 0 : ((MenuSel + MenuStep) % N + N) % N;
			MenuStep = 0;
		}
		if (bMenuEnter && MenuKey < 0)
		{
			MenuKey = FMath::Max(MenuSel, 0);
		}
		bMenuEnter = false;
		int32 Pick = MenuKey;
		if (Pick < 0 && bMenuClick)
		{
			float X = 0.0f, Y = 0.0f;
			if (Hd && GetMousePosition(X, Y))
			{
				Pick = Hd->MenuHit(FVector2D(X, Y));
			}
		}
		MenuKey = -1;
		bMenuClick = false;
		HitPresses.Reset();
		MouseDelta = FVector2D::ZeroVector;
		if (Pick >= 0)
		{
			G->MenuPick(Pick);
		}
		return;
	}
	if (bWantRelease)
	{
		bWantRelease = false;   // Esc frees the mouse everywhere, the unlock card included (final review)
		ReleaseMouse();
	}
	bAwaitMenu = G && G->bUnlockShown;
	// Esc, or losing the mouse while playing (the web's pointer lock, another window), opens the pause menu
	const bool bPlaying = G && Hd && !bAwaitMenu && !G->bOver && G->Mode != EPlayMode::Menu;
	const bool bFocusNow = IsMouseCaptured();
	const bool bLostFocus = bCaptured && bHadFocus && !bFocusNow && G && G->Sim.IsEmpty();   // never in a sim or a shot run
	bHadFocus = bFocusNow;
	if (bWantPause || bLostFocus)
	{
		bWantPause = false;
		if (bPlaying)
		{
			OpenPause(G, Hd);
			return;
		}
		ReleaseMouse();   // the end screen, the unlock card: Esc only frees the mouse
	}
	if (bAwaitMenu)
	{
		const bool bGo = bMenuClick || WasInputKeyJustPressed(EKeys::Enter) || bA;
		bMenuClick = bWantRestart = bWantCapture = false;
		HitPresses.Reset();
		if (bGo)
		{
			G->Go(EPlayMode::Menu);
		}
		return;
	}
	if (bWantRestart)
	{
		bWantRestart = false;
		// the chapter's day has no restart, and a won night has its ending: R is a no-op there
		if (G && G->Mode != EPlayMode::Day && !G->bNightWon)
		{
			G->Restart();
			return;
		}
	}
	if (bWantCapture)
	{
		bWantCapture = false;
		if (!G || !G->bOver)
		{
			CaptureMouse();
		}
	}
	if (!G || !G->Player)
	{
		HitPresses.Reset();
		MouseDelta = FVector2D::ZeroVector;
		return;
	}
	if (OffsetSteps != 0)
	{
		G->UserOffsetMs += 10.0f * OffsetSteps;
		G->SavePrefs();   // the [ ] keys save the offset (clamped to +-200 ms)
	}
	OffsetSteps = 0;
	AKid* K = G->Player;
	if (G->PageUp())
	{
		// a story page: the player stands still, nothing is hit; the page turns on a press the guard lets through
		if (bTurn)
		{
			G->TurnPage();
		}
		K->MoveInput = FVector2D::ZeroVector;
		HitPresses.Reset();
		MouseDelta = FVector2D::ZeroVector;
		return;
	}
	if (G->InputLocked())
	{
		K->MoveInput = FVector2D::ZeroVector;
		HitPresses.Reset();
		MouseDelta = FVector2D::ZeroVector;
		return;
	}
	if (!K->bAuto)
	{
		// mouse look (Godot: 0.0025 rad per pixel; screen y grows downwards)
		K->CamYaw -= MouseDelta.X * 0.0025f;
		K->CamPitch = FMath::Clamp(K->CamPitch - MouseDelta.Y * 0.0025f, -1.1f, 0.35f);
		// the right stick: 180 deg/s at full tilt across, 110 deg/s up and down (dead zone 0.2)
		const auto Dead = [](FVector2D V) { const float L = float(V.Size()); return L < 0.2f ? FVector2D::ZeroVector : V * ((L - 0.2f) / 0.8f / L); };
		const FVector2D Look = Dead(PadLook);
		K->CamYaw -= Look.X * PI * Dt;
		K->CamPitch = FMath::Clamp(K->CamPitch + Look.Y * 0.6f * PI * Dt, -1.1f, 0.35f);
		const bool bPad = Device == EDevice::Pad;
		if (bPad && bShowMouseCursor)
		{
			SetShowMouseCursor(false);   // a pad player plays without the mouse: no cursor in the middle of the view
		}
		const bool bFocus = IsMouseCaptured();
		const float Right = bFocus ? (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right) ? 1.0f : 0.0f) - (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left) ? 1.0f : 0.0f) : 0.0f;
		const float Fwd = bFocus ? (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up) ? 1.0f : 0.0f) - (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down) ? 1.0f : 0.0f) : 0.0f;
		FVector2D Move = FVector2D(Right, Fwd) + Dead(PadMove);
		if (Move.Size() > 1.0f)
		{
			Move.Normalize();
		}
		K->MoveInput = Move;
		if (((bFocus && WasInputKeyJustPressed(EKeys::SpaceBar)) || bA) && !G->PullNear(K))
		{
			K->bJumpPressed = true;   // Space pulls a kid in the sea within reach, else jumps
		}
		for (double Press : HitPresses)
		{
			K->TryHit(G->PlayerHitTime(Press));
		}
	}
	HitPresses.Reset();
	MouseDelta = FVector2D::ZeroVector;
}

void ABakunawaPlayerController::OpenPause(ABakunawaGame* G, ABakunawaHUD* Hd)
{
	Hd->bPauseOpen = true;
	Hd->PauseUi = MenuUi::FPause();
	Hd->PauseUi.bCanRestart = G->Mode != EPlayMode::Day && !G->bNightWon;   // as R: no restart in the chapter's day or after a won night
	G->SetPaused(true);
	ReleaseMouse();
	LastUiMouse = FVector2D(-1.0, -1.0);
	HitPresses.Reset();
	Nav.Reset();
}

void ABakunawaPlayerController::ClosePause(ABakunawaGame* G, ABakunawaHUD* Hd)
{
	Hd->bPauseOpen = false;
	Hd->bSettingsOpen = false;
	G->SetPaused(false);
	G->TickTapTest(false, TArray<double>(), Hd->TapMs);
	CaptureMouse();
	bHadFocus = false;   // the capture lands next frame: do not read that as losing it
}

void ABakunawaPlayerController::TickUi(ABakunawaGame* G, ABakunawaHUD* Hd)
{
	if (bCaptured || !bShowMouseCursor)
	{
		ReleaseMouse();   // menus are clicked
	}
	const float W = Hd->DesignWidth();
	FVector2D Pm(-1.0, -1.0);
	float Mx = 0.0f, My = 0.0f;
	if (GetMousePosition(Mx, My))
	{
		Pm = Hd->ToDesign(FVector2D(Mx, My));
	}
	const bool bMoved = !Pm.Equals(LastUiMouse, 0.5);
	LastUiMouse = Pm;
	if (Hd->bSettingsOpen)
	{
		Settings::FSettings S = G->Prefs;
		bool bClose = false;
		for (const EUiNav N : Nav)
		{
			bClose |= MenuUi::SettingsNav(Hd->SettingsUi, S, N);
		}
		if (bMoved && Pm.X >= 0.0)
		{
			const int32 Row = MenuUi::HitSettings(Pm, W);
			if (Row >= 0)
			{
				Hd->SettingsUi.Row = Row;
			}
		}
		if (bMenuClick && Pm.X >= 0.0)
		{
			if (!MenuUi::SettingsPanel(W).IsInsideOrOn(Pm))
			{
				bClose = true;   // a click outside the panel closes it
			}
			else
			{
				MenuUi::SettingsClick(Hd->SettingsUi, S, Pm, W);
			}
		}
		if (S.Lane != G->Prefs.Lane || S.Prompts != G->Prefs.Prompts || S.OffsetMs != G->Prefs.OffsetMs || S.VolumePct != G->Prefs.VolumePct)
		{
			G->Prefs = S;
			G->UserOffsetMs = float(S.OffsetMs);
			G->ApplyVolume();
			G->SavePrefs();   // saved on every change
		}
		// the test tap: the drum plays while the timing row is picked; clicks on the panel's controls are not taps
		TArray<double> Taps;
		for (const double T : HitPresses)
		{
			if (!bMenuClick || !MenuUi::SettingsPanel(W).IsInsideOrOn(Pm) || MenuUi::HitSettings(Pm, W) == MenuUi::ROW_TIMING)
			{
				Taps.Add(T);
			}
		}
		G->TickTapTest(Hd->SettingsUi.Row == MenuUi::ROW_TIMING && !bClose, Taps, Hd->TapMs);
		if (bClose)
		{
			Hd->bSettingsOpen = false;
			Hd->TapMs.Reset();
		}
	}
	else if (Hd->bPauseOpen)
	{
		MenuUi::EPauseAct Act = MenuUi::EPauseAct::None;
		for (const EUiNav N : Nav)
		{
			if (Act == MenuUi::EPauseAct::None)
			{
				Act = MenuUi::PauseNav(Hd->PauseUi, N);
			}
		}
		const int32 Hover = Pm.X >= 0.0 ? MenuUi::HitPause(Pm, W, Hd->PauseUi.bCanRestart) : -1;
		if (bMoved && Hover >= 0)
		{
			Hd->PauseUi.Sel = Hover;
		}
		if (bMenuClick && Hover >= 0 && Act == MenuUi::EPauseAct::None)
		{
			Hd->PauseUi.Sel = Hover;
			Act = MenuUi::PauseAction(Hover, Hd->PauseUi.bCanRestart);
		}
		switch (Act)
		{
		case MenuUi::EPauseAct::Resume:
			ClosePause(G, Hd);
			break;
		case MenuUi::EPauseAct::Settings:
			Hd->bSettingsOpen = true;
			Hd->SettingsUi = MenuUi::FSettingsUi();
			Hd->TapMs.Reset();
			break;
		case MenuUi::EPauseAct::Restart:
			ClosePause(G, Hd);
			G->Restart();
			break;
		case MenuUi::EPauseAct::Title:
			ClosePause(G, Hd);
			G->Go(EPlayMode::Menu);
			break;
		default:
			break;
		}
	}
	Nav.Reset();
	bMenuClick = false;
	MenuKey = -1;
	HitPresses.Reset();
	MouseDelta = FVector2D::ZeroVector;
	bWantPause = bWantRelease = bWantCapture = bWantRestart = bWantSettings = false;
	OffsetSteps = 0;
}

void ABakunawaPlayerController::MenuNav(EUiNav N)
{
	if (bUiOpen)
	{
		Nav.Add(N);
	}
	else if (bMenu && (N == EUiNav::Up || N == EUiNav::Down))
	{
		MenuStep += N == EUiNav::Up ? -1 : 1;
	}
}
