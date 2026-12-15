#include "BakunawaPlayerController.h"
#include "BakunawaGame.h"
#include "BakunawaHUD.h"
#include "Kid.h"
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
		const FKey K = E.GetKey();
		if (P->bMenu)
		{
			if (K == EKeys::One || K == EKeys::NumPadOne || K == EKeys::Enter)
			{
				P->MenuKey = 0;
			}
			else if (K == EKeys::Two || K == EKeys::NumPadTwo)
			{
				P->MenuKey = 1;
			}
			else if (K == EKeys::Escape)
			{
				P->bWantRelease = true;
			}
			return false;
		}
		if (K == EKeys::J || K == EKeys::K)
		{
			P->HitPresses.Add(FPlatformTime::Seconds());
		}
		else if (K == EKeys::Escape)
		{
			P->bWantRelease = true;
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
		if (P->bMenu || P->bAwaitMenu)
		{
			P->bMenuClick = true;
		}
		else if (P->IsMouseCaptured())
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
		if (P && P->IsMouseCaptured())
		{
			P->MouseDelta += E.GetCursorDelta();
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
	if (bMenu)
	{
		bWantRestart = bWantCapture = bWantRelease = false;
		if (bCaptured || !bShowMouseCursor)
		{
			ReleaseMouse();   // the menu is clicked, not looked around
		}
		int32 Pick = MenuKey;
		if (Pick < 0 && bMenuClick)
		{
			float X = 0.0f, Y = 0.0f;
			const ABakunawaHUD* Hd = Cast<ABakunawaHUD>(GetHUD());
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
	if (bAwaitMenu)
	{
		const bool bGo = bMenuClick || WasInputKeyJustPressed(EKeys::Enter);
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
	G->UserOffsetMs += 10.0f * OffsetSteps;
	OffsetSteps = 0;
	AKid* K = G->Player;
	if (G->Mode == EPlayMode::Day && G->Day.Step == EStep::Legend
		&& Story::LegendSkipped(G->Day.StepT, WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter), HitPresses.Num() > 0))
	{
		G->bSkipPressed = true;   // the legend: Space / Enter after a second; the hit keys never skip it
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
		const bool bFocus = IsMouseCaptured();
		const float Right = bFocus ? (IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right) ? 1.0f : 0.0f) - (IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left) ? 1.0f : 0.0f) : 0.0f;
		const float Fwd = bFocus ? (IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::Up) ? 1.0f : 0.0f) - (IsInputKeyDown(EKeys::S) || IsInputKeyDown(EKeys::Down) ? 1.0f : 0.0f) : 0.0f;
		FVector2D Move(Right, Fwd);
		if (Move.Size() > 1.0f)
		{
			Move.Normalize();
		}
		K->MoveInput = Move;
		if (bFocus && WasInputKeyJustPressed(EKeys::SpaceBar) && !G->PullNear(K))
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
