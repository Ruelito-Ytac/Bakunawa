// The whole match (port of the spike's main.gd): builds the village at runtime, runs the beat
// clock, judges hits, wakes houses, drives villagers, bots, the serpent's attacks, the eclipse
// look and the HUD feed. Spawned once by ABakunawaGameMode.
#pragma once

#include "CoreMinimal.h"
#include "Shapes.h"
#include "GameFramework/Actor.h"
#include "BeatClock.h"
#include "DayLook.h"
#include "PlayMode.h"
#include "Rhythm.h"
#include "Village.h"
#include "Waves.h"
#include "Guide.h"
#include "Story.h"
#include "Dialogue.h"
#include "Settings.h"
#include "BakunawaGame.generated.h"

class UTexture2D;

DECLARE_LOG_CATEGORY_EXTERN(LogBakunawa, Log, All);

class AKid;
class ASerpent;
class ABakunawaHUD;
class USoundBase;
class USoundAttenuation;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UNiagaraComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class ACameraActor;
class UPostProcessComponent;
class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UNiagaraComponent;

enum class EMatchState : uint8 { Warmup, Rise, Bite, Call, Spit, Lost };
enum class EHouseState : uint8 { Sleep, Light, Awake };
enum class EVillagerState : uint8 { Home, Walking, Banging, Fleeing, Dodging, Injured };
enum class EHazardKind : uint8 { Slam, Roar, Tongue };
enum class EPlanType : uint8 { None, Pull, Torch, House, Idle, Heal };

/** A billboard text in the world, drawn by the HUD (Godot Label3D). */
/** How the HUD draws a world label (2026-12-15 fix list: "improve the UI tagging"): Place = a cream storybook tag on a
 *  pointer, just above its thing (BELL, LOLO'S DRUM); Sleep = a night-blue Zzz bubble that bobs, with pips for the bangs
 *  so far; Name = a small pill with the kid's colour; Alert = a red tag (!, TORCH OUT, Tulong!); Plain = text sized by
 *  its world height (the galleries). */
enum class ELabelStyle : uint8 { Place, Sleep, Name, Alert, Plain };

struct FWorldLabel
{
	ELabelStyle Style = ELabelStyle::Place;
	FString Text;
	int32 Pips = 0, PipsOf = 0;   // Sleep: bangs so far / needed (no pips when PipsOf is 0)
	FVector PosG = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
	float Size = 96.0f;        // Godot font_size at pixel_size 0.01: world height = Size / 100 m
	bool bThrough = false;     // drawn on top of everything (no_depth_test)
	bool bVisible = true;
	USceneComponent* Follow = nullptr;   // optional: position = Follow's location + PosG offset
};

struct FHouse
{
	int32 Id = 0;
	FVector Pos = FVector::ZeroVector;
	FVector Door = FVector::ZeroVector;
	EHouseState State = EHouseState::Sleep;
	float Progress = 0.0f;
	float Need = 5.0f;
	UMaterialInstanceDynamic* Win = nullptr;
	UPointLightComponent* WinLight = nullptr;
	int32 Zzz = -1;            // label index
	UStaticMeshComponent* Mark = nullptr;          // the ring at the door (M_GroundRing)
	UMaterialInstanceDynamic* MarkMat = nullptr;
	TArray<int32> Fam;         // villager indices
	bool bLamp = false;        // its lantern was lit at sunset (the story's lamps), though the house sleeps
};

/** One of the sunset's lamps (the story's last task): a house's door lantern, lit by a good hit beside it. */
struct FDayLamp
{
	int32 House = -1;
	FVector Pos = FVector::ZeroVector;   // the lantern post's foot (Godot)
	int32 Label = -1;                    // "LAMP" over it while dark
	bool bLit = false;
};

struct FVillager
{
	USceneComponent* Node = nullptr;
	USkeletalMeshComponent* Skel = nullptr;   // mannequin animated by UKidAnim (pot + spoon in hand)
	TObjectPtr<UStaticMeshComponent> Pot;
	TObjectPtr<UStaticMeshComponent> Spoon;
	int32 House = 0;
	EVillagerState State = EVillagerState::Home;
	FVector Pos = FVector::ZeroVector;
	int32 Spot = -1;
	bool bFrozen = false;
	int32 Mark = -1;           // label index ("!")
	float Hop = 0.0f;
	float Tall = 1.5f;
	// the night village (2026-12-15): hurt by a slam, running out of a red circle, drifting between stand spots
	Village::FInjury Hurt;
	int32 HurtMark = -1;       // label index ("Sugatan n/2")
	float DriftT = 10.0f;      // seconds left at this spot
	bool bDrifting = false;    // walking to another spot by choice (not after a wake, a dodge or a heal)
	float ReactT = 0.0f;       // dodging: seconds before running
	FVector DodgeTo = FVector::ZeroVector;
	FVector DodgeC = FVector::ZeroVector;   // the red circle being dodged
	double DodgeUntil = 0.0;   // when its tail lands
	float Sway = 1.0f;         // which way the beat's little step turns
};

struct FTorch
{
	FVector Pos = FVector::ZeroVector;
	bool bLit = true;
	UNiagaraComponent* Flame = nullptr;   // Free Fire's small fire, always running; hidden while the torch is out
	UPointLightComponent* Light = nullptr;
	int32 Mark = -1;
};

struct FSpot
{
	FVector Pos = FVector::ZeroVector;
	bool bTaken = false;
};

struct FHazard
{
	EHazardKind Kind = EHazardKind::Slam;
	double T = 0.0;
	FVector C = FVector::ZeroVector;
	UStaticMeshComponent* Disc = nullptr;
	UMaterialInstanceDynamic* Mat = nullptr;
	Shapes::FRing Ring;        // its circle on the ground (M_GroundRing), updated as the attack comes
	bool bDone = false;
	AKid* Kid = nullptr;
	FVector Run = FVector::ZeroVector;
};

struct FPlan
{
	EPlanType Type = EPlanType::None;
	int32 Ref = -1;            // house / torch index
	AKid* RefKid = nullptr;    // swimmer to pull
	FVector Pos = FVector::ZeroVector;
};

struct FPendingHit
{
	AKid* Kid = nullptr;
	float Noise = 0.0f;
	bool bBell = false;        // rung at the bell (the drum waves' look and the grill's shares)
};

UCLASS()
class ABakunawaGame : public AActor
{
	GENERATED_BODY()

public:
	ABakunawaGame();

	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	// ---- state (read by kids, the HUD and the controller)
	double Clock = 0.0;
	bool bOver = false;
	float Eaten = 0.0f;
	float CallMeter = 0.0f;
	EMatchState State = EMatchState::Warmup;
	double StateT = 0.0;
	double SinceRise = 0.0;
	float UserOffsetMs = 0.0f;
	/** The player's settings (Settings.h): loaded at start (BakunawaGame_Prefs.cpp), saved when they change. */
	Settings::FSettings Prefs;
	void LoadPrefs();
	/** Saves Prefs, with the timing offset taken from UserOffsetMs (rounded to 10 ms, clamped). */
	void SavePrefs();
	void ApplyVolume();
	/** The pause menu is open: the game holds still (ShouldHold). */
	bool bPaused = false;
	void SetPaused(bool bPause);
	/** Whether the game holds still: paused, or a story page at night (a day page does not hold). */
	static bool ShouldHold(EPlayMode Mode, bool bPageUp, bool bPause);
	/** The drum clock after a tick: it stands still while held. */
	static double StepClock(double Clock, float Dt, bool bHold);
	/** Settings' test tap: while bOn the drum plays on its own real-time grid; each press adds its offset (ms, + = late,
	 *  judged like a hit: latency and the offset included) to OutMs, the last 6 kept. Off resets the grid. */
	void TickTapTest(bool bOn, const TArray<double>& Presses, TArray<int32>& OutMs);
	double TapStart = -1.0;
	int32 TapNext = 0;
	bool bCamFollow = false;
	double SwimAt = -1.0;      // checks: -swimat=N flings the player into the sea at N s (shots of a swimmer)
	FString Sim;               // "", "none", "ok", "good", "story", "menu"
	/** What this level load plays (PlayMode::Resolve from -sim and the URL option ?mode=, or -mode= for test runs). */
	EPlayMode Mode = EPlayMode::Match;
	/** The light: night for the match; -tod=morning|afternoon|dusk|night for shots (and the chapter's day). */
	DayLook::ETime TimeOfDay = DayLook::ETime::Night;

	UPROPERTY() TArray<TObjectPtr<AKid>> Kids;
	UPROPERTY() TObjectPtr<AKid> Player;
	UPROPERTY() TObjectPtr<ASerpent> Serpent;
	UPROPERTY() TObjectPtr<ACameraActor> MenuCam;

	TArray<FHouse> Houses;
	TArray<FVillager> Villagers;
	TArray<FTorch> Torches;
	TArray<FSpot> Spots;
	TArray<FWorldLabel> Labels;
	FBeatClock Beat;

	// ---- called by kids / the controller
	/** The one button: pull a friend out, relight a torch, or bang your pot (only at a rhythm spot: SpotOf). */
	void KidAction(AKid* Kid, double T);
	/** Pulls the kid in the sea within Kid's reach (SwimmerNear) out; true if there was one. A click and Space use it. */
	bool PullNear(AKid* Kid);
	/** Time of the player's press (seconds on Clock) from a real-time timestamp. */
	double PlayerHitTime(double PressSeconds) const;
	/** Seconds a click lags the drum it answers: the audio latency plus the player's [ ] offset. PlayerHitTime takes
	 *  it off; the rhythm lane adds it, so a circle on the hit point is a PERFECT click. */
	double InputShift() const;
	bool BotsShouldHit(AKid* Kid) const;
	/** The rhythm spot a kid stands in (the bell, a door that can be woken now, THE CALL, a Chapter 0 lesson): a click
	 *  bangs only there. */
	Rhythm::ESpot SpotOf(const AKid* Kid) const;

	// ---- Chapter 0's day (BakunawaGame_Story.cpp) ----
	FStory Day;                // the day's step (Mode == Day)
	FStoryIn DayIn;            // what happened in this step
	bool bNightWon = false;    // THE CALL worked: the ending plays
	bool bUnlockShown = false; // the unlock card is up; Enter or a click goes to the menu
	/** A story page is up, or a card / the legend / the end of the day: the player stands still and cannot hit. */
	bool InputLocked() const;
	/** Lola's lines on screen and still to come (story pages and corner lines), day and night. */
	Dialogue::FLinePlayer Lines;
	/** A story page is up: the game waits for the player to turn it. */
	bool PageUp() const { return Lines.Shown.bPage; }
	/** The player turned the page (Space / Enter / a click, Dialogue::FPageInput). */
	void TurnPage();
	/** Runs nobody watches (sims, headless) turn a page by themselves after its seconds. */
	bool AutoTurnPages() const;
	/** Waking a house is allowed now: the match after the eclipse starts; the day only the Wake step's house. */
	bool WakeAllowed(const FHouse& H) const;
	FVector BotTarget(const AKid* Kid) const;
	TOptional<FVector> EscapePoint(const AKid* Kid) const;
	void SplashAt(const FVector& PG);
	void PlayPot(AKid* Kid, float Pitch);
	void Banner(const FString& Text, const FLinearColor& Col, float Dur = 3.2f);
	/** Reopens the level in the current mode (R: play the match / the night again). */
	void Restart();
	/** Reopens the level in mode M (a fresh world: the menu, the chapter's day or night, the match). */
	/** Opens the level again in mode M; Extra adds URL options ("day=40.5?nights=1"). */
	void Go(EPlayMode M, const FString& Extra = FString());
	/** Title menu: the player picked item Index (Menu::Items order); locked items and cards do nothing. */
	void MenuPick(int32 Index);

	ABakunawaHUD* Hud() const;
	int32 AwakeCount() const;
	int32 BangingCount() const;
	int32 FrozenCount() const;

private:
	// ---- BakunawaGame_World.cpp
	void ParseArgs();
	void BuildEnv();
	void BuildWorld();
	/** Painted land beyond the play area (solid) + invisible walls that keep you on the old 84 x 36 m. */
	void BuildLand();
	/** Rock clusters along the shore line (no collision). */
	void BuildShore();
	void BuildBank();
	/** The floor of the clear sea (look pass 4), from under the bank out into the deep. */
	void BuildSeabed();
	/** The far rolling hills (Hills.h): one procedural mesh, no collision. */
	void BuildHills();
	// title menu (BakunawaGame_Menu.cpp)
	bool bMenuDone = false;   // the chapter is finished (or -progress=done)
	void BeginMenu();
	void TickMenu(float Dt);
	/** Spawns a Niagara system (a Look.h path) at a Godot-space point; it cleans itself up. */
	class UNiagaraComponent* Fx(const TCHAR* Path, const FVector& PosG, float Scale = 1.0f, float Life = 2.5f);
	/** Stops effects whose life is up (BakunawaGame_Fx.cpp). */
	void TickFx();
	TArray<TPair<TWeakObjectPtr<UNiagaraComponent>, double>> FxLive;
	void PreloadFx();
	/** -fxgallery: plays every effect in a row in front of the beach, every 2 s (screenshot checks). */
	void FxGallery();
	bool bFxGallery = false;
	/** -animgallery: posed mannequins in a lit row east of the village (BakunawaGame_Gallery.cpp). */
	void BuildAnimGallery();
	void TickAnimGallery();
	/** -meshgallery=KuboA,KuboB (Look::Named names, or /Game paths): each mesh four times (Unreal yaw 0/90/180/270) in a row east of the village,
	 *  one row per mesh at Godot z = 10, 34, 58, ... starting at x = 80, 16 m apart (house measuring shots). */
	void BuildMeshGallery();
	FString MeshGallery;
	bool bAnimGallery = false;
	/** -serpentgallery: the random attacks stop; once the Bakunawa bites, the same moves play at fixed times (s since
	 *  the bite: slams at 1, 7, 13 and 32, a roar at 19, a tongue at 24, a flinch at 29, then the tongue alone at five
	 *  spots round the village every 3 s from 38), for screenshot checks. */
	void TickSerpentGallery(float Dt);
	bool bSerpentGallery = false;
	double SerpentGalleryT = -1.0;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> GalleryMeshes;
	TArray<double> GalleryPh;
	double FxGalleryT = 0.0;
	/** Grass, plants, trees, boats and props from Dressing::Layout (one instanced component per kind). */
	void BuildDressing();
	/** One instanced, collision-free mesh component (set dressing). */
	UInstancedStaticMeshComponent* AddInstanced(UStaticMesh* Mesh);
	/** Bakes Paths::Dist and PavedDist into the ground material's path mask (ground blend pass; distances since the ground grill). */
	void BakePathMask();
	UPROPERTY() TObjectPtr<UTexture2D> PathMask;
	void BuildMoon();
	void BuildBell();
	void BuildHouses();
	void MakeVillager(int32 HouseIdx, int32 I);
	void BuildTorches();
	void BuildSpots();
	void LoadSounds();
	void SpawnKids();
	int32 AddLabel(const FString& Text, const FVector& PosG, const FLinearColor& Col, float Size = 96.0f, bool bThrough = false,
		ELabelStyle Style = ELabelStyle::Place);
	UProceduralMeshComponent* MakeSea();

	// ---- BakunawaGame.cpp
	void UpdateBeat();
	void OnBeat(int32 N);
	void KidHit(AKid* Kid, double T);
	void AddWake(FHouse& H, float Add, AKid* Kid);
	void Wake(FHouse& H, AKid* Kid);
	void HouseLabel(FHouse& H);
	int32 FreeSpot(const FVector& From);
	FHouse* HouseNear(const FVector& P);
	bool AtBell(const AKid* Kid) const;
	AKid* SwimmerNear(const AKid* Kid) const;
	void Pull(AKid* Swimmer, AKid* Kid);
	/** Kids in the sea call "Tulong! · Help!" with a splash every few seconds; over one in your reach a pulsing
	 *  CLICK! (the story's gold marker says it over Caloy). */
	void UpdateSwimmerCalls();
	TArray<int32> HelpLabels;   // one world label per kid (Labels index)
	TArray<int32> HelpCycles;   // the 3 s call each swimmer is on, to splash once per call
	int32 UnlitTorchNear(const FVector& P) const;
	void Relight(int32 TorchIdx, AKid* Kid);
	void Douse(FTorch& T);
	bool LitNear(const FVector& P) const;
	void UpdateFrozen();
	void ResolveBeats();
	int32 DryKids() const;
	/** Kids who can drum now: dry and not down hurt (THE CALL's need). */
	int32 ActiveKids() const;
	void UpdateVillagers(float Dt);
	// the night village (2026-12-15): injuries and healing
	/** Is this kid down hurt? (Friends only; the player is never hurt.) */
	bool KidInjured(const AKid* K) const;
	void HurtVillager(FVillager& V);
	/** Back up (healed by Healer, or by themselves when Healer is null): walk to a stand spot, drum again. */
	void GetUp(FVillager& V, AKid* Healer);
	void GetUpKid(AKid* K, AKid* Healer);
	/** A good beat by Healer: a heal pip to the nearest hurt person within HEAL_R (never Healer). */
	void HealNear(AKid* Healer);
	/** Injuries tick: people get up by themselves after INJURY_SECS. */
	void UpdateInjuries(float Dt);
	/** Positions of hurt people a kid could heal (not the kid itself). */
	TArray<FVector> InjuredFor(const AKid* Kid) const;
	/** The injury of the nearest hurt person within HEAL_R of P (not Except), or null (the day: always null). */
	const Village::FInjury* InjuryNear(const FVector& P, const AKid* Except) const;
	TArray<int32> KidHurtLabels;   // one world label per kid (Labels index)
	// night guidance (2026-12-15): wake houses until WakeTarget are awake, then the bell; heal / torch when it matters
	int32 WakeTarget = 6;          // Tune::WAKE_TARGET; the sims' -waketarget=N and styles override it
	FString PlayerStyle = TEXT("guide");   // the auto-player: guide (follow the guidance) or none
	Guide::FHold GuideHold;
	bool bBellFirst = false;       // the moon passed GUIDE_BELL_EATEN this night: the guidance stays bell-first
	// night-village checks (-hurtfriend=T, -flinghurt, -hurtatcall): CHECK lines in the log
	double HurtFriendAt = -1.0;
	bool bFlingHurt = false;
	bool bHurtAtCall = false;
	double CheckAt = -1.0;
	AKid* CheckKid = nullptr;
	Guide::FGuideOut GuideNow;     // what the guidance says now (fed to the HUD; the auto-player follows it)
	int32 GuideHouse = -1, GuideTorch = -1, GuideVillager = -1;   // the guide's targets
	AKid* GuideKid = nullptr;
	/** Work out the guidance, feed the HUD's objective and marker, light the bell when it is the goal. */
	void UpdateGuide();
	/** The auto-player's plan: a friend in the sea first, then whatever the guidance says. */
	FPlan PlayerPlan(AKid* K);
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BellRingMat;
	UPROPERTY() TObjectPtr<UPointLightComponent> BellGlow;
	float BellGlowK = 0.0f;
	Waves::FShare Share;           // who made the night's noise (the grill)
	// the drum waves: every beat's noise flies to the Bakunawa and lands WAVE_FLIGHT later
	TArray<Waves::FWave> InFlight;
	/** Land the waves whose time has come: they push the moon back only while it is being eaten (Bite). */
	void TickWaves(float Dt);
	struct FWaveFx
	{
		TWeakObjectPtr<UNiagaraComponent> C;   // the spell, trailing its sparkles behind the core
		int32 Slot = INDEX_NONE;                // its parts in WaveParts: fronts and the drum's ring
		FLinearColor Col = FLinearColor::White;
		FVector From = FVector::ZeroVector;
		double Launch = 0.0;
		// the spell joins the orb a fifth of the way out (at the drummer it bloomed over the camera; 2026-12-16)
		const TCHAR* Path = nullptr;
		float Scale = 1.0f;
		FLinearColor Tint = FLinearColor::Transparent;
		bool bSpell = false;                    // spawned yet
		bool bLoud = true;                      // every front and its drum's ring (Waves::Fronts): yours, the chorus
	};
	TArray<FWaveFx> WaveFx;        // oldest first; at most Tune::WAVE_FX_MAX
	// the waves' look (2026-12-16 v4, made the way the Free Spells pack makes its spells: Tools/fxart_sound.py meshes
	// with M_SoundBand, M_SoundGlint sprites; made on the first wave and reused): per slot nested wavefronts along the
	// path and a ring at its drum; then WAVE_HITS hits (a flash, a shockwave ring, its echo, sparks)
	// for the head. Before them: inked 2D arcs ("not that good"), rings that read as soap bubbles, unlit orbs
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> WaveParts;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> WavePartMats;
	static constexpr int32 WAVE_HITS = 6;
	TArray<double> WaveHitT;       // per hit: when it burst (< 0: free)
	TArray<float> WaveHitScale;
	TArray<bool> WaveHitLoud;      // yours: the flash, the shockwave and the sparks; else only a small flash
	TArray<FVector> WaveHitFrom;   // where its wave came from (game coords): the flash splats across its flight
	/** A burst of sound on the Bakunawa's head (it follows the head) from a wave sent from FromG, bLoud for yours
	 *  (else only a small flash); false when there are no parts to show it. */
	bool LaunchWaveHit(float Scale, bool bLoud, const FVector& FromG);
	int32 VillageWaveRot = 0;      // which drumming villagers send this beat's notes
	int32 FxGalleryI = 0;
	/** A wave's look: a spell flying from FromG (feet; it starts 1.2 m up) to the serpent's head over WAVE_FLIGHT. */
	void LaunchWaveFx(const TCHAR* Path, const FVector& FromG, float Scale, const FLinearColor& Tint = FLinearColor::Transparent,
		bool bLoud = true);
	/** Move the flying effects along their arcs; stop the ones that arrived. */
	void TickWaveFx();
	/** Stop wave effect I: its spell fades, its orb hides. */
	void EndWaveFx(int32 I);
	void RunState(float Dt);
	void StartCall();
	void FinishCall();
	void End(const FString& Title);
	/** The night's stats screen (or, in a story sim, the next night / the result): End() after a lost night's page. */
	void EndScreen(const FString& Title);
	FString PendingEnd;        // a lost night's title, shown once Lola's Lost page is turned
	/** A story page holds the night still: the clock, the match, the serpent and the kids wait (they tick themselves,
	 *  so their time dilation goes to 0 while held). */
	void HoldMatch(bool bHold);
	bool bHeld = false;
	void UpdateHudFeed();
	// Chapter 0 (BakunawaGame_Story.cpp)
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Bangka;
	UPROPERTY() TObjectPtr<USceneComponent> LolaNode;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> LolaSkel;
	float BangkaPulled = 0.0f, BangkaShown = 0.0f;   // metres dragged (target / drawn)
	float BangkaYaw = 0.0f, BangkaLift = 0.0f;
	int32 WakeHouse = -1, DayTorch = -1;
	bool bCaloyIn = false;     // Caloy reached the water (so "out again" means pulled)
	// the chapter's night (Mode == Night): Lola's tips, the win's ending, the unlock
	Story::FTips Tips;
	double WonAt = 0.0, UnlockAt = 0.0;
	FRotator EndFrom, EndTo;
	uint32 EndShots = 0;       // shot runs: which of the ending's pictures were taken
	// the story sim, carried from level to level in the URL: how long the day took, how many nights were lost
	float StoryDaySecs = 0.0f;
	int32 NightsLost = 0;
	void StoryResult(bool bDone);
	void LogFps();
	UPROPERTY() TObjectPtr<ACameraActor> EndCam;
	void NightTip(ETip T);
	void BeginNightWin();
	void TickNight(float Dt);
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ShadowSegs;
	bool bMissSaid = false;
	/** Plays Lola's lines one tick and hands what is on screen to the HUD (both the day and the night). */
	void TickLines(float Dt);
	uint32 ShotPics = 0;       // shot runs: which story pictures were taken (bit = EStoryPic)
	/** Shot runs: a picture of every story page, once, a second after it opens. */
	void ShootPages();
	void BuildStoryProps();
	void BeginDay();
	void TickDay(float Dt);
	void EnterStep(EStep S);
	void PlanStory();
	void DayHud();
	FVector BangkaG() const;
	bool StoryPull(AKid* Kid, double T);   // the bangka step's hit; true when it took the hit
	bool StoryLamp(AKid* Kid, double T);   // the sunset's hit beside a dark lamp; true when it took the hit
	/** The dark lamp (index into DayLamps) whose reach P is in, nearest first; -1 when none. */
	int32 LampNear(const FVector& P) const;
	/** The dark lamp nearest P (any distance); -1 when all are lit. */
	int32 NextLamp(const FVector& P) const;
	void LanternOn(FHouse& H);
	TArray<FDayLamp> DayLamps;
	/** How far the sunset has deepened toward night (eases to Story::SunsetK of the lamps lit). */
	float SunsetShown = 0.0f;
	FString PlayerPrompt() const;
public:
	/** What the match's bottom prompt is about (pure, so the tests can pin the words). */
	struct FPromptIn
	{
		bool bSwimming = false;
		int32 SwimLeft = 0;          // seconds until the auto climb-out
		bool bCall = false;
		FString Swimmer;             // a kid in the sea within your reach
		bool bTorch = false;         // an unlit torch within reach
		bool bDoor = false;          // at the door of a house that can be woken now...
		int32 Progress = 0, Need = 0;
		bool bDoorTooSoon = false;   // ...or of a sleeping house before the Bakunawa rises (warmup): it cannot wake yet
		bool bBell = false;
		bool bWarmup = false;
		bool bAnyAsleep = false;
		bool bHeal = false;          // beside someone hurt (night): a good beat helps them up
		int32 HealPips = 0;
		bool bGuided = false;        // the night tracker carries the objective: no generic "find houses" line
	};
	static FString PromptText(const FPromptIn& In);
private:
	void SayOnce(const FString& Key, const FString& Text, const FLinearColor& Col, float Dur = 3.2f);
	double Interval(double From, double To) const;
	void SimLog();
	void Automation();
	void Capture(const FString& Name);

	// ---- BakunawaGame_Bots.cpp
	void PlanBots();
	bool Claimed(EPlanType Type, int32 Ref, const AKid* RefKid, const AKid* Except) const;
	FPlan ChoosePlan(AKid* K);
	void BotQuickActions(float Dt);

	// ---- BakunawaGame_Hazards.cpp
	void Slam();
	/** A tail slam at C (Godot space, on the ground): the circle, the villagers running, the tail itself. */
	void SlamAt(FVector C);
	void Roar();
	void Tongue();
	void UpdateHazards(float Dt);
	void SlamHit(FHazard& H);
	void ScareHome(FHouse& House);
	void Grab(AKid* K);
	void RemoveHazard(int32 Index);
	void ClearHazards();
	UStaticMeshComponent* HazardDisc(const FVector& PosG, FHazard& H);

	// ---- BakunawaGame_Look.cpp
	void UpdateLook(float Dt);

	// ---- sound
	void Play2D(USoundBase* S, float VolumeDb = 0.0f, float Pitch = 1.0f);
	void PlayAt(USoundBase* S, const FVector& PG, float VolumeDb = 0.0f, float UnitSize = 30.0f, float Pitch = 1.0f);

	TMap<int32, TArray<FPendingHit>> Pending;
	TArray<FHazard> Hazards;
	double SlamTimer = 0.0;
	double RoarTimer = 0.0;
	double TongueTimer = 0.0;
	int32 CallFirst = -1;
	int32 CallMarks[4] = { 0, 0, 0, 0 };
	TMap<TObjectPtr<AKid>, FPlan> Claims;
	double PlanT = 0.0;
	TMap<TObjectPtr<AKid>, float> ActCd;
	double FreezeT = 0.0;
	TSet<FString> Said;
	bool bLate = false;

	struct FStats
	{
		int32 Perfect = 0, Good = 0, Miss = 0, Woke = 0, Pulled = 0, Relit = 0, Calls = 0, MaxAwake = 0;
		float MaxEaten = 0.0f;
		// the night village grill
		int32 Injured = 0, HealedByPlayer = 0, HealedByFriends = 0, SelfHealed = 0, Dodged = 0, Caught = 0;
		float MaxHurtT = 0.0f;
		float DriftSecs = 0.0f, DrumSecs = 0.0f;   // villager-seconds walking by choice / drumming
	} Stats;
	struct FDbg { int32 Grabbed = 0, Sea = 0, Scared = 0, Doused = 0, Slams = 0, Roars = 0, Tongues = 0; } Dbg;

	// ---- world bits
	UPROPERTY() TObjectPtr<USoundBase> SDrum;
	UPROPERTY() TObjectPtr<USoundBase> SPot;
	UPROPERTY() TObjectPtr<USoundBase> SBell;
	UPROPERTY() TObjectPtr<USoundBase> SRoar;
	UPROPERTY() TObjectPtr<USoundBase> SSplash;
	UPROPERTY() TObjectPtr<USoundBase> SMortar;
	UPROPERTY() TObjectPtr<USoundBase> SGong;
	UPROPERTY() TMap<int32, TObjectPtr<USoundAttenuation>> Attenuations;

	UPROPERTY() TObjectPtr<UStaticMeshComponent> DrumMesh;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Drummer;   // Lolo: mannequin, one punch per beat
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Moon;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MoonMat;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SkyDome;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SkyMat;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SeaMat;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> StarMat;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Stars;
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> MoonLight;
	UPROPERTY() TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Post;
	UPROPERTY() TObjectPtr<UPointLightComponent> DrumLight;

	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> MatWood;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundMat;
	/** The rings painted on the ground (door rings, the bell's reach): their glow follows the light (UpdateLook). */
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> GroundRings;
	/** How bright an unlit ground ring is under the current light (1 by day .. dimmer at night; manual exposure). */
	float GroundGlow = 1.0f;
	/** A sleeping house's door ring (bStirring: banged on, not awake yet), at the current light. */
	Shapes::FRing DoorRing(bool bStirring) const;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> PlankMat;

	struct FBell
	{
		FVector Pos = FVector::ZeroVector;
		USceneComponent* Root = nullptr;
		USceneComponent* Swing = nullptr;   // the pivot at the bell's hook; the bell hangs below it
		float Punch = 0.0f;
	} Bell;

	float DrumPunch = 0.0f;
	float BeatFlash = 0.0f;
	double LastTickReal = 0.0;    // FPlatformTime::Seconds() when Clock was last advanced
	// rendered runs: real frame times since the last report ("fps avg=.. low=.." line every 15 s)
	int32 FpsN = 0;
	double FpsSum = 0.0;
	double FpsWorst = 0.0;

	// automation
	TArray<double> Shots;
	FString ShotDir;
	/** -shotview=x,y,z,yaw,pitch: screenshot runs look through a fixed camera (Godot metres, Unreal degrees; yaw 0 = sea). */
	FString ShotView;
	FString SimOut;            // -simout=<file>: SIM RESULT lines appended here (Shipping builds strip the log)
	float Speed = 1.0f;
	bool bCallShotB = false;
	double CallShotBAt = -1.0;
	double QuitAt = -1.0;
	int32 LastSimLog = 0;
};
