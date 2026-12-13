# Bakunawa: Wake the Village (Unreal 5.9 port) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Port the Godot spike v2 "Wake the Village" to an Unreal 5.9 C++ game with the painterly moonlit eclipse look, playable and packaged as a Windows ZIP.

**Architecture:** One C++ runtime module `Bakunawa`. A `ABakunawaGame` actor (port of `main.gd`) builds the world at runtime from shapes and runs the match; `AKid` (port of `kid.gd`), `ASerpent` (`bakunawa.gd`), `ABakunawaHUD` (`hud.gd`, Canvas drawing) and `UEclipseLook` (lights, sky, fog, post-process driven by the MOON bar). All game logic stays in the spike's space (Godot metres, Y up, −Z = sea) and converts to Unreal space only when placing things. Materials, map and sounds are created by scripts, not by hand.

**Tech Stack:** Unreal Engine 5.9 (C++, Lumen, volumetric fog), MSVC from VS 2022 Build Tools ≥ 14.44.35211, Unreal Python editor scripting (assets), Python 3 (WAV synthesis), Godot 4.7 (reference sims of the spike).

**Spec:** `docs/design.md`

## Status (2026-12-13)

- Done: Tasks 1-7 and 9 (compiles with VS 2022 Build Tools, cl.exe 14.44.35230; 5 tests pass; sims match the spike, see docs/sim-reference.md; look pass 1 from screenshots; Build/Bakunawa-Win64.zip 324 MB, checked from an unzipped copy, headless and rendered).
- Task 10: docs/tripo-assets.md written; the MeshTable code (model or graybox fallback) is not written yet.
- Not done: Task 8 painted HUD (HUD is the spike's layout in Roboto), final whole-branch review.

## Global Constraints

- Engine `D:\Epic Games\UE_5.9`; project `D:\Development\Bakunawa\Bakunawa.uproject`; everything bulky (DDC/Zen data, builds) on D:, never C:.
- Spike source of truth: `C:\Users\63923\Documents\Development\Bakunawa-Spike\{main,kid,bakunawa,hud,synth}.gd`. Every constant is copied verbatim (BPM 96 → 108 at 110 s, PERFECT ±0.07 s, GOOD ±0.14 s, WARMUP 8 s, RISE 3 s, BITE_BASE 0.018, BITE_RAMP 0.0001, K_PUSH 0.001, K_CALL 0.00065, KID_CALL_SHARE 0.4, MULT [0,1,1.7,2.4,3.2], POT 1.0, BELL 2.2, BELL_WAKE 0.35 within 16 m, VILLAGER_NOISE 0.35, WAKE_NEED 5, LIGHT_SLEEP_NEED 2, WAKE_R 3.8, TORCH_LIGHT_R 11, TORCH_USE_R 2.6, PULL_R 3.4, SWIM_AUTO 7, SLAM 1.8 s / 5.5 m, ROAR 1.3 s / 13.5 m, TONGUE track 1.4 s + lock 0.7 s / 2.2 m, CALL_NEED_KIDS 2, CALL_FAIL_KEEP 0.6, layouts HOUSE_SPOTS / TORCH_SPOTS / DOCK_XS / BELL_POS / MOON_POS).
- Space conversion (one helper, used everywhere): `UE = FVector(-g.Z, g.X, g.Y) * 100`.
- Sim CLI mirrors the spike: `-sim=good|ok|none -speed=N -shots=20,45 -shotdir=PATH -camfollow`; per-15 s log line and `SIM RESULT ...` line with the spike's exact format.
- Look: A · Painterly glow. Sky/moon/moonlight follow `eaten` (silver-blue → violet → blood red); windows warm only when awake; torch light readable.
- Jam: Windows ZIP, play length 3–5 min; Tripo models replace graybox later through one mesh table.

## Review Focus

1. **Frame rate vs hit timing:** a player at 30 fps or 144 fps gets the same PERFECT/GOOD/MISS as at 60 fps for the same real press time. Test in Task 2 (`Judge` takes a timestamp, not a frame) and Task 6 (sims at `-fps=30` and `-fps=144` land in the same outcome band as 60).
2. **Focus loss / Alt-Tab:** the first click after the mouse was freed only recaptures the mouse and never counts as a pot hit (spike rule). Test in Task 4.
3. **Clean judge PC:** the packaged ZIP starts on a PC without Visual Studio (prerequisites included). Test in Task 9 (prereq installer staged; exe runs from a copy outside the project with no editor paths).
4. **Weaker GPU:** Lumen + volumetric fog must not drop a mid laptop below ~30 fps. Default scalability High, not Epic; Task 7 records `stat fps` at Epic and High.
5. **Replay:** pressing R after the end screen (or mid-match) restarts cleanly with no leftover hazards, villagers or sounds. Test in Task 6 (sim restarts twice in one process and both results print).

---

### Task 1: Toolchain, project skeleton, scripts, git

**Files:**
- Create: `Bakunawa.uproject` (done), `Source/Bakunawa.Target.cs`, `Source/BakunawaEditor.Target.cs`, `Source/Bakunawa/Bakunawa.Build.cs`, `Source/Bakunawa/Bakunawa.{h,cpp}` (done)
- Create: `Config/DefaultEngine.ini` (maps, game mode, Lumen, `[Zen.AutoLaunch] DataPath=D:/UnrealDDC/Zen/Data`), `Config/DefaultGame.ini`
- Create: `Tools/build.ps1` (Build.bat BakunawaEditor Win64 Development), `Tools/run.ps1` (`-game` runs: play / sim / shots / tests), `.gitignore` (Binaries, Intermediate, Saved, DerivedDataCache, Build, .superpowers, *.sln)
- Test: `Source/Bakunawa/Tests/SmokeTest.cpp`

**Interfaces:**
- Produces: `Tools/build.ps1` (exit 0 = compiled), `Tools/run.ps1 -Tests "Bakunawa"` (runs automation tests headless, prints `TEST COMPLETE. EXIT CODE: 0`), `Tools/run.ps1 -Sim good [-Speed 3] [-Shots "20,45"]`.

- [ ] Step 1: VS Build Tools updated (MSVC ≥ 14.44.35211) and .NET Framework 4.8 SDK present (elevated installer started 2026-12-13).
- [ ] Step 2: Write `Bakunawa.Smoke.True` automation test (asserts `true`).
- [ ] Step 3: `Tools/build.ps1` → exit 0. `Tools/run.ps1 -Tests Bakunawa` → test passes.
- [ ] Step 4: `git init`, commit skeleton + design doc + plan.

### Task 2: Pure logic core with tests

**Files:**
- Create: `Source/Bakunawa/Tune.h` (all spike constants in `namespace Tune`, `FVector G2U(const FVector& G)`, `FVector U2G(const FVector& U)`)
- Create: `Source/Bakunawa/BeatClock.{h,cpp}`, `Source/Bakunawa/VillageGeo.{h,cpp}`
- Test: `Source/Bakunawa/Tests/LogicTests.cpp`

**Interfaces:**
- Produces:
  - `struct FBeatClock { double Period=60/96; double AnchorT=3; int32 AnchorN=0; int32 NextN=0; double BeatTime(int32 N) const; int32 NearestBeat(double T) const; void SetBpm(double Bpm); /* re-anchors at NextN */ }`
  - `struct FJudge { float Quality; FString Word; double Offset; int32 Beat; }` and `FJudge JudgeHit(const FBeatClock&, double T)` (1.0 PERFECT ≤0.07, 0.7 GOOD ≤0.14, else 0 MISS)
  - `float SabayMult(int32 Count)` → MULT clamped to 4
  - `FVector ClimbPoint(const FVector& G)`, `float DockOf(float X)`, `FVector Waypoint(const FVector& From, const FVector& Target)` (verbatim ports of main.gd `climb_point`, kid.gd `_dock_of` / `_waypoint`)

- [ ] Step 1: Tests: `G2U(FVector(1,2,-3)) == FVector(300,100,200)` and U2G round-trips; `JudgeHit` at beat+0.05 → PERFECT, +0.10 → GOOD 0.7, −0.15 → MISS, offset sign kept; after `SetBpm(108)` at NextN=10 → `BeatTime(10)` unchanged and `BeatTime(11)-BeatTime(10) == 60/108`; `SabayMult(1..5)` = 1, 1.7, 2.4, 3.2, 3.2; `ClimbPoint((0,-1.2,-15))` lands on dock 0 platform (z in [-19,-12], x in [-4.4,4.4]); `ClimbPoint((30,-1.2,-3))` → shore (x 30, z 1); `Waypoint` from shore (10,0,5) to dock target (24,0,-15) → (24,0,2.5) first.
- [ ] Step 2: Run tests → fail (missing symbols).
- [ ] Step 3: Implement.
- [ ] Step 4: Run tests → pass. Commit.

### Task 3: Script-made assets (materials, map, sounds)

**Files:**
- Create: `Tools/synth_sounds.py` (port of synth.gd → `Tools/Sounds/{drum,pot,bell,gong,mortar,roar,splash}.wav`, same rates/lengths/partials)
- Create: `Tools/make_assets.py` (Unreal Python; run by `Tools/run.ps1 -MakeAssets`)
- Test: `Source/Bakunawa/Tests/AssetTests.cpp`

**Interfaces:**
- Produces (asset paths used by later tasks, all under `/Game/Bakunawa/`):
  - `Materials/M_Lit` (params `Color` vec, `Roughness`, `Metallic`, `Emissive` vec, `EmissiveStrength`, `RimColor` vec, `RimStrength`)
  - `Materials/M_Translucent` (unlit, `Color` vec incl. alpha → opacity)
  - `Materials/M_Moon` (unlit; `Col`, `Bite` 0..1, `Radius`; bite disc slides in from the right like moon.gdshader)
  - `Materials/M_Sea` (world-position-offset waves = sea.gdshader formula, `Deep`, `Tint`, roughness 0.08)
  - `Materials/M_Sky` (IsSky; `Top`, `Horizon`, `Glow` colours, `GlowDir` vec, `GlowSize`)
  - `Materials/M_Unlit` (stars, flames: `Color` × `Strength`)
  - `Materials/PP_Painterly` (post-process, Kuwahara-style smoothing `Radius`, `Strength`)
  - `Maps/Village` (empty map), `Audio/S_{Drum,Pot,Bell,Gong,Mortar,Roar,Splash}`
- [ ] Step 1: Test `Bakunawa.Assets.Load`: every path above loads non-null.
- [ ] Step 2: Run → fail.
- [ ] Step 3: Write scripts; run `python Tools/synth_sounds.py` then `Tools/run.ps1 -MakeAssets`.
- [ ] Step 4: Test passes. Commit (scripts + generated .uasset/.umap + WAVs).

### Task 4: Graybox village, player kid, camera, input, HUD bars

**Files:**
- Create: `Source/Bakunawa/BakunawaGameMode.{h,cpp}`, `BakunawaPlayerController.{h,cpp}`, `Kid.{h,cpp}`, `BakunawaGame.{h,cpp}` (+ `BakunawaGame_World.cpp`), `BakunawaHUD.{h,cpp}`
- Modify: `Config/DefaultEngine.ini` (GameDefaultMap `/Game/Bakunawa/Maps/Village`, GlobalDefaultGameMode `/Script/Bakunawa.BakunawaGameMode`)

**Interfaces:**
- Consumes: `Tune`, `G2U`, materials from Task 3.
- Produces: `ABakunawaGame` (spawned by the game mode; owns `Kids`, `Houses`, `Villagers`, `Torches`, `Spots`, `Bell`; `double Clock`; `UMaterialInstanceDynamic* MakeMat(FLinearColor, float Rough, float Metal)`; `UStaticMeshComponent* AddBox(FVector SizeG, FVector PosG, UMaterialInterface*, ECollide)`, `AddCyl`, `AddDisc`, `AddLabel(FString, FVector PosG, FLinearColor, float Size, bool bThrough)`), `AKid` (`Setup(Game, bPlayer, Name, Color)`, `TryHit(double T)`, `Knock(FVector VelG)`, `PullOut()`, `FlingTo(FVector G)`, `SwimT`, `KnockT`, `LockUntil`, `React`, `PHit`, `TimingSd`, `Slot`, `bAuto`), `ABakunawaHUD` (fields mirroring hud.gd: `Eaten`, `CallMeter`, `BeatProgress`, `BeatFlash`, `bAccent`, `Info`, `Corner`, `Prompt`, `bCallActive`, `CallMarks[4]`, `CallIndex`; `Judge()`, `Sabay()`, `Banner()`, `Pop()`, `ShowEnd()`; world labels drawn by projecting `ABakunawaGame` labels).
- [ ] Step 1: Port world building (land, sea grid, docks, drum, houses with window + door ring + Zzz, torches with point lights, bell, shore spots, stars) and the player kid (capsule + nose + pot, SPEED 6, JUMP 7, GRAVITY 20, swim, spring-arm camera 7.5 m / FOV 70, mouse look pitch −1.1..0.35).
- [ ] Step 2: Controller: WASD/arrows, Space, LMB/J/K hit, R restart, `[`/`]` offset, Esc frees mouse; first click while the mouse is free only recaptures (Review Focus 2).
- [ ] Step 3: Build; screenshot run at t=5 shows the village from behind the kid; walking off a dock puts the kid in the water (swim prompt), climbing out works.
- [ ] Step 4: Commit.

### Task 5: Match rules and bots

**Files:**
- Modify: `BakunawaGame.{h,cpp}`; Create: `BakunawaGame_Bots.cpp`

**Interfaces:**
- Consumes: `FBeatClock`, `JudgeHit`, `SabayMult`, `ClimbPoint`, `Waypoint`.
- Produces: state machine `WARMUP→RISE→BITE→CALL→SPIT|LOST`, `KidAction`, `KidHit`, pending-beat resolution, waking (+0.5 SABAY at the door), bell wake, villagers walk/bang/flee/freeze, IBALIK, THE CALL (3 of 4 with ≥ min(2, dry kids) incl. you), end screen with stats, bot planning every 0.5 s (pull > torch > keep house > nearest house > idle shore), quick actions, `-sim` auto-player (good p_hit 0.92 sd 0.045; ok 0.7 / 0.09 / react 0.6; none 0), per-15 s log + SIM RESULT, `-shots`, `-speed`.
- [ ] Step 1: Port; build.
- [ ] Step 2: Reference: run the Godot spike sims (`godot --headless --path <spike> --fixed-fps 60 -- sim=good|ok|none`, 3× each) and save their SIM RESULT lines to `docs/sim-reference.md`.
- [ ] Step 3: Commit (hazards come next; sims are compared after Task 6).

### Task 6: Serpent, attacks, sounds; sims match the spike

**Files:**
- Create: `Serpent.{h,cpp}`, `BakunawaGame_Hazards.cpp`

**Interfaces:**
- Produces: `ASerpent` (`Rise`, `Presence`, `Jaw`, `Flinch`, `RoarT`, `TongueT`, `TongueTarget`; 44 segments + head/jaw/eyes/tongue posed exactly like bakunawa.gd), slam / roar / tongue hazards with telegraph discs, knock into the sea near the shore, scare-home → light sleep, douse → freeze, grab → fling, escape_point for bots; sounds from Task 3 (drum accent −4/0/+3 dB, crowd volume by banging count, 3D pot/bell/roar/splash/mortar).
- [ ] Step 1: Port; build.
- [ ] Step 2: Sims, 5 runs each: `none` → always LOST; `good` → SAVED, time within ±20 s of the Godot reference mean; `ok` → mostly SAVED. Also `good` at `-fps=30` and `-fps=144` lands in the same band (Review Focus 1). A `-restarts=2` sim prints two SIM RESULT lines (Review Focus 5).
- [ ] Step 3: Record results in `docs/sim-reference.md`; commit.

### Task 7: The eclipse look

**Files:**
- Create: `EclipseLook.{h,cpp}` (`UEclipseLook` actor component on `ABakunawaGame`)
- Modify: `BakunawaGame_World.cpp` (materials: rim light on serpent, warm windows, flames), `Config/DefaultEngine.ini` (Lumen GI + reflections, volumetric fog, scalability default High)

**Interfaces:**
- Produces: `void UEclipseLook::Update(float Eaten, bool bLate, double Clock)` driving moonlight colour/intensity, sky `Top/Horizon/Glow`, moon `Col/Bite`, fog colour/density, torch flicker, post-process (manual exposure, bloom, painterly strength, colour grade).
- [ ] Step 1: Implement: moonlight (directional, shadows), sky dome (M_Sky), real-time skylight, exponential height fog + volumetric fog, low mist over water, torch point lights with volumetric scattering, window glow, serpent rim light, painterly post-process; palette keys: start silver-blue `#0e1a3a→#3a4a78`, middle violet `#120c2c→#4a1a48`, late blood red `#14040a→#8a1020` (mockup strip).
- [ ] Step 2: Screenshot runs `-sim=good -shots=5,40,100 -camfollow` and a forced-late run; compare with mockup A; iterate until house state, torches and hazard circles stay readable.
- [ ] Step 3: `stat fps` at Epic and High noted in `docs/perf.md` (Review Focus 4). Commit.

### Task 8: HUD in the painted style

**Files:**
- Modify: `BakunawaHUD.{h,cpp}`

- [ ] Step 1: Same layout and texts as hud.gd (bars top-left, beat ring bottom-centre, judge left / SABAY right, banner, pop, THE CALL boxes I-BA- / LIK / ANG BU- / WAN!, end screen), restyled: warm parchment/ink palette, soft shadows, moon-coloured MOON bar fading to red.
- [ ] Step 2: Screenshots during BITE and THE CALL; text readable at 1280×720 and 2560×1440. Commit.

### Task 9: Windows package

**Files:**
- Create: `Tools/package.ps1` (RunUAT BuildCookRun Win64 Shipping, `-prereqs`, archive to `D:\Development\Bakunawa\Build`, zip to `Build\Bakunawa-Win64.zip`)

- [ ] Step 1: Package; ZIP created.
- [ ] Step 2: Unzip to `D:\BakunawaTest`, run `Bakunawa.exe -sim=good -speed=3` → SIM RESULT printed; prerequisites installer present (Review Focus 3). Commit.

### Task 10: Tripo hand-off and mesh table

**Files:**
- Create: `docs/tripo-assets.md` (prompts, target sizes in metres, pivot/forward conventions, poly budgets, which graybox shape each replaces)
- Modify: `BakunawaGame_World.cpp` (one `MeshTable` mapping roles → optional `/Game/Bakunawa/Models/...` paths; missing → graybox)

- [ ] Step 1: Write the doc; implement the table with fallback; build; screenshot still identical with no models present. Commit.
