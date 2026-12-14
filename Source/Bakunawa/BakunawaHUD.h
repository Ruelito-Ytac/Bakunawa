// On-screen info (port of hud.gd): MOON + IBALIK bars, beat ring, judgments, SABAY pop-ups,
// banners, the 4 boxes of THE CALL, world labels (Zzz, TORCH OUT, names) and the end screen.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Menu.h"
#include "BakunawaHUD.generated.h"

class UFont;
class UTexture2D;

UCLASS()
class ABakunawaHUD : public AHUD
{
	GENERATED_BODY()

public:
	ABakunawaHUD();
	virtual void DrawHUD() override;

	float Eaten = 0.0f;
	float CallMeter = 0.0f;
	float BeatProgress = 0.0f;   // 0 right after a beat .. 1 at the next beat
	float BeatFlash = 0.0f;
	bool bAccent = false;
	FString Info;
	FString Corner;
	FString Prompt;
	bool bCallActive = false;
	int32 CallMarks[4] = { 0, 0, 0, 0 };   // 0 waiting, 1 together, -1 missed
	int32 CallIndex = -1;
	bool bEnded = false;

	void Judge(const FString& Text, const FLinearColor& Col);
	void Sabay(int32 Count, bool bWithYou);
	void Banner(const FString& Text, const FLinearColor& Col, float Dur = 3.2f);
	/** Short centre pop, e.g. "GISING! +2". */
	void Pop(const FString& Text, const FLinearColor& Col);
	void ShowEnd(const FString& Title, const FString& Body);

	/** Title menu: when set, DrawHUD draws only the menu (logo, the two buttons, the coming-soon cards). */
	bool bMenu = false;
	TArray<Menu::FItem> MenuItems;
	/** The menu item under a point in viewport pixels, or -1. */
	int32 MenuHit(const FVector2D& ScreenPx) const;

private:
	struct FTimedText { FString Text; FLinearColor Color = FLinearColor::White; float T = 0.0f; };
	FTimedText JudgeT, SabayT, BannerT, PopT;
	FString SabaySub;
	float SabayScale = 1.0f;
	FString EndTitle, EndBody;
	double LastDraw = -1.0;

	UPROPERTY() TObjectPtr<UFont> Font;
	UPROPERTY() TObjectPtr<UTexture2D> Logo;
	float DesignW = 1920.0f;   // last drawn design width
	void DrawMenu(float W, float H);
	void Padlock(float X, float Y, const FLinearColor& Col);

	float Ui = 1.0f;   // UI scale: 1 at 1080p

	enum class EAlign : uint8 { Left, Center, Right };
	void Text(const FString& S, float X, float Y, float W, float Size, const FLinearColor& Col, EAlign Align, float Alpha = 1.0f);
	void Rect(float X, float Y, float W, float H, const FLinearColor& Col);
	void Frame(float X, float Y, float W, float H, const FLinearColor& Col, float Thick);
	void Ring(const FVector2D& C, float R, const FLinearColor& Col, float Thick);
	void Disc(const FVector2D& C, float R, const FLinearColor& Col);
	void DrawLabels();
};
