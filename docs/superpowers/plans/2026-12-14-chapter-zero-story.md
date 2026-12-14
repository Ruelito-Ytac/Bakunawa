# Chapter 0 "Ang Ikapitong Buwan" (story, menu, unlock) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A title menu, then a guided day:
- Morning: the bangka, then the legend.
- Afternoon: pot, drum, Sabay, wake, torch, pull Caloy, then a shadow under the water.
- Night: the real match, with Lola's tips.
- Winning plays the bamboo-moon ending, and that unlocks Bantay Buwan. A `-sim=story` run proves the chapter can be
  finished.

**Architecture:**
- **Pure, tested modules decide.**
  - `PlayMode` says which mode a launch is.
  - `Progress` saves the unlock.
  - `Menu` lays out the title screen.
  - `Story` is the day's step machine, plus Lola's lines and night tips.
- **`ABakunawaGame` carries them out.** A new `BakunawaGame_Story.cpp` handles the day world, Lola, the bangka and the
  shadow pass. The HUD draws the menu, the title cards, the subtitles, the objective, the marker and the
  shadow-puppet legend.
- **A mode is chosen per level load.** Switching mode reopens the level with `?mode=day|night|match` (the same path as
  today's `R` restart). Every mode starts from a fresh world.

**Tech Stack:** UE 5.9 C++, `USaveGame`, AHUD canvas drawing, automation tests.

**Spec:** `docs/superpowers/specs/2026-12-14-chapter-zero-design.md` (Part 2).

## Global Constraints
- No change to match rules or `Tune.h` numbers. `-sim good|ok|none` runs the night match directly: no menu, no
  chapter, no Lola.
- Lola speaks in subtitles: Tagalog first, English under it. One short line at a time (≤ 90 characters each). No voice.
- Morning plus afternoon take ≤ ~3:00 for a player who follows the marker. The chapter is about 5–6 minutes.
- The night is still the showpiece. The day has no serpent attacks and no MOON / IBALIK bars.
- Every new pack asset is a `Look.h` path in `Look::All`. The logo comes from `docs/brand/bakunawa-logo.png`.
- Commits go on branch `chapter-zero` and end with the `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>` line.
- Build and test with `Tools/build.ps1` and `Tools/run.ps1 -Tests` (the log is `Saved/tests.log`).

## Review Focus
1. **No soft-locks.** Whatever the player does (wanders, jumps in the sea, ignores the marker), every day step can
   still be finished:
   - Caloy cannot climb out by himself during his step.
   - Ana and Ben do not do the player's tasks: no pulling Caloy, no relighting the torch.
   - A doused torch stays out until the player relights it.
2. **Keys out of place:** `R` during the day or the legend does nothing. `R` after a night loss retries the night.
   `Esc` frees the mouse everywhere.
3. **The save file** may be missing, corrupt or from an older version. Then the chapter reads as not finished, and
   nothing crashes.
4. **The menu.**
   - Clicking a locked or coming-soon card does nothing.
   - Keys `1` and `2` work too.
   - The mouse is free on the menu and captured once play starts.
5. **Headless runs.**
   - `Tools/package.ps1 -Check`, `-sim good|ok|none` and the balance numbers are unchanged.
   - `-sim=story` never waits on a key press: the legend and the ending skip themselves.

---

### Task 1: Play modes and the saved unlock

**Files:**
- Create: `Source/Bakunawa/PlayMode.h/.cpp`, `Source/Bakunawa/Progress.h/.cpp`, `Source/Bakunawa/Tests/StoryTests.cpp`.
- Modify: `BakunawaGame.h`, `BakunawaGame.cpp` (BeginPlay, Restart), `BakunawaGame_World.cpp` (ParseArgs).

**Interfaces (produced):**
- `enum class EPlayMode : uint8 { Menu, Day, Night, Match };`
- `EPlayMode PlayMode::Resolve(const FString& Sim, const FString& UrlMode);`
- `const TCHAR* PlayMode::Option(EPlayMode);` returns `"mode=day"` etc.
- `bool Progress::ChapterDone(const FString& Slot = Progress::SLOT);`
- `void Progress::SetChapterDone(bool bDone, const FString& Slot = Progress::SLOT);`
- `Progress::SLOT = TEXT("Bakunawa")`. `UBakunawaSave : USaveGame { UPROPERTY() int32 Version = 1; UPROPERTY() bool bChapterDone = false; }`.
- `ABakunawaGame::Mode` (EPlayMode) and `void ABakunawaGame::Go(EPlayMode M)`: reopens the level with the option.

- [ ] **Step 1: Failing tests.**
  - `Bakunawa.Story.PlayMode`:

    | Sim | UrlMode | Result |
    |---|---|---|
    | "good" | "" | Match |
    | "ok" | "day" | Match |
    | "none" | "" | Match |
    | "story" | "" | Day |
    | "story" | "night" | Night |
    | "menu" | "" | Menu |
    | "" | "" | Menu |
    | "" | "day" | Day |
    | "" | "night" | Night |
    | "" | "match" | Match |
    | "" | "bogus" | Menu |

  - `Bakunawa.Story.Progress`, on slot `"BakunawaTest"` (deleted at the start and the end):
    - with no file, it reads false;
    - after `SetChapterDone(true)` it reads true;
    - after `SetChapterDone(false)` it reads false;
    - a file holding a different `USaveGame` class reads false.

  Expected: FAIL.
- [ ] **Step 2: Implement.**
  - `Resolve` follows the table above.
  - `Progress` uses `UGameplayStatics::SaveGameToSlot` and `LoadGameFromSlot`, with a `Cast` that may fail.
  - BeginPlay sets `Mode = Resolve(Sim, GetWorld()->URL.GetOption(TEXT("mode="), TEXT("")))`.
  - Until Task 2, `Menu` plays like `Match`.
  - `Restart()` reopens with the current mode's option.
- [ ] **Step 3:** All tests pass. `-sim good` runs and gives SAVED, unchanged. Commit
  `Story: play modes and the saved unlock`.

### Task 2: Title menu

**Files:**
- Create: `Source/Bakunawa/Menu.h/.cpp`.
- Modify: `BakunawaHUD.h/.cpp`, `BakunawaPlayerController.cpp`, `BakunawaGame*.cpp`, `Tools/make_assets.py` (logo import),
  `Tests/StoryTests.cpp`.

**Interfaces (produced):**
- `struct Menu::FItem { FString Title, Sub; bool bEnabled; EPlayMode Goes; bool bCard; };`
- `TArray<Menu::FItem> Menu::Items(bool bChapterDone);`
- `int32 ABakunawaHUD::MenuHit(const FVector2D& ScreenPx) const;` returns -1 when nothing is hit.
- `void ABakunawaGame::MenuPick(int32 Index);`

- [ ] **Step 1: Failing test `Bakunawa.Story.Menu`.** Exactly five items, in this order:
  1. `"Kabanata 0 · Ang Ikapitong Buwan"`: always enabled, goes to Day.
  2. `"Bantay Buwan"`: enabled only when the chapter is done, goes to Match. When locked, Sub is
     `"Tapusin muna ang Kabanata 0 · Finish Kabanata 0 first"`.
  3. Manananggal, Tikbalang, Kapre: `bCard`, never enabled, Sub `"Malapit na · Coming soon"`.
- [ ] **Step 2: Implement.**
  - **Logo:** `make_assets.py` imports `docs/brand/bakunawa-logo.png` as `/Game/Bakunawa/UI/T_Logo` (UI group, no
    mips, never streamed).
  - **Layout:** the HUD's menu layer, at 1080p design units:
    - the logo at the top, 46% of the screen width;
    - the two buttons stacked in the centre (hovered: brighter; locked: dim, with a padlock glyph and its Sub);
    - three cards in a row along the bottom.
  - **Mouse:** free in Menu mode. A click calls `MenuHit` then `MenuPick`.
  - **Keys:** `1` = item 0, `2` = item 1, `Enter` = the first enabled button.
  - **Menu world:**
    - night with Eaten 0;
    - an orbit camera around (0, 14, 10), radius 38 m, 16 m up, one turn per 90 s;
    - RunState, the bots and the banners are off.
  - **Shots:** `-sim=menu` lets shot runs see the menu.
- [ ] **Step 3:** All tests pass. Take a menu shot in both states (locked and unlocked; the test slot is toggled by a
  `-progress=done|none` debug arg). Commit `Story: title menu with the logo`.

### Task 3: The day's director, Lola's lines, the story HUD

**Files:**
- Create: `Source/Bakunawa/Story.h/.cpp`.
- Modify: `BakunawaHUD.h/.cpp`, `Tests/StoryTests.cpp`.

**Interfaces (produced):**
- `enum class EStep : uint8 { MorningCard, FindLola, PullBangka, Legend, AfternoonCard, TakePot, DrumAlong, Sabay, Wake, Torch, PullCaloy, Shadow, DuskCard, Done };`
- `struct FStoryIn { FVector PlayerG; int32 Pulls; int32 GoodHits; int32 SabayWithYou; bool bWoke; bool bRelit; bool bPulled; bool bSkip; };`
  The counters count from the start of the current step.
- `class FStory { public: EStep Step = EStep::MorningCard; float StepT = 0; bool Tick(float Dt, const FStoryIn& In); /* true = moved on */ };`
- `struct FLine { const TCHAR* Tl; const TCHAR* En; float Secs; };`
- `TArrayView<const FLine> Story::Lines(EStep);`
- `const TCHAR* Story::Objective(EStep);` (bilingual; empty for cards and the legend)
- `ETimeOfDay`-style light: `DayLook::ETime Story::Light(EStep)`: Morning to Legend is morning; AfternoonCard to Shadow
  is afternoon; DuskCard is dusk.
- `enum class ETip : uint8 { Rise, Slam, Roar, Tongue, Call, Lost, Win1, Win2, Win3 };` and `FLine Story::Tip(ETip);`
- Positions (Godot m) in `Story.h`:

  | Name | Value |
  |---|---|
  | `LOLA_SHORE` | (-14, 0, 2.6) |
  | `BANGKA_FROM` | (-14, 0, -1.2) |
  | `BANGKA_TO` | (-14, 0, 2.8) |
  | `LOLA_DRUM` | (2.6, 0, 8.4) |
  | `CALOY_SEA` | (9, SEA_Y, -5) |
  | `SHADOW_Z` | -14 |
  | `CARD_SECS` | 3.0 |
  | `LEGEND_SECS` | 24.0 |
  | `SHADOW_SECS` | 9.0 |
  | `PULLS_NEEDED` | 4 |
  | `HITS_NEEDED` | 4 |
  | `SABAY_NEEDED` | 2 |

- [ ] **Step 1: Failing tests.**
  - `Bakunawa.Story.Director`: drive a fresh `FStory` with synthetic inputs.
    - Each step stays put while its condition is unmet:
      - FindLola / TakePot: farther than 3 m from Lola;
      - Pulls 3; GoodHits 3; SabayWithYou 1;
      - !bWoke, !bRelit, !bPulled;
      - a card or the shadow before its seconds are up.
    - Each step moves on once its condition is met. Legend also moves on with `bSkip`.
    - The order is exactly the enum order. `Done` stays `Done`.
    - The minimum day time (cards + legend skipped + shadow) is ≤ 25 s of fixed waits.
  - `Bakunawa.Story.Lines`:
    - every step before `Done` has ≥ 1 line (cards may have 1);
    - every line's Tl and En are non-empty and ≤ 90 characters;
    - Secs is in 2.5–6;
    - every `ETip` has its line;
    - `Objective` is non-empty for the task steps.

  Expected: FAIL.
- [ ] **Step 2: Implement** `Story.cpp`, with the lines written in plain Tagalog and English: Lola teaching, warm and
  short. The legend lines carry the "seven moons, six eaten, the village's noise saves the last one" story.
- [ ] **Step 3: HUD story layer.**
  - **Title card:** a fade to black, then the big word (e.g. "Umaga") with "Morning" under it, for 3 s.
  - **Subtitles:** a dark box at the bottom centre: Tagalog 26 px, English 18 px pale under it.
  - **Objective:** a line at the top left. In Day mode it replaces the MOON / IBALIK bars.
  - **Marker:** a gold diamond over the target in the world, with its distance. Off-screen, it becomes an edge arrow.
- [ ] **Step 4:** All tests pass. Commit `Story: director, Lola's lines, story HUD`.

### Task 4: The day world and the morning

**Files:**
- Create: `Source/Bakunawa/BakunawaGame_Story.cpp`.
- Modify: `BakunawaGame.h/.cpp` (Tick, KidAction, KidHit, RunState gate, PlanBots / BotQuickActions gates), `BakunawaHUD.cpp` (legend).

**Interfaces:**
- Consumes: Tasks 1–3.
- Produces:
  - `void ABakunawaGame::BeginDay();`
  - `void ABakunawaGame::TickDay(float Dt);`
  - `FPlan ABakunawaGame::StoryPlan(AKid* K) const;`
  - `ABakunawaHUD::DrawLegend(float T)`.

- [ ] **Step 1: Day mode.**
  - **Light:** `TimeOfDay` follows `Story::Light(Step)`.
  - **Serpent:** hidden (Presence 0, Rise 0).
  - **Off:** `RunState`, hazards and the MOON / IBALIK bars.
  - **On:** the drum. Lolo keeps the beat all day, because the tasks need it.
  - **Bots** follow `StoryPlan`:
    - Ana and Ben idle by the drum at (−2, 0, 8) and (2, 0, 8), and bang on the beat during DrumAlong and Sabay;
    - Caloy stands by the middle dock until PullCaloy.
  - **`BotQuickActions`** in Day runs only for an auto player.
  - **Houses** all sleep (siesta). Waking is allowed in Day mode only at the Wake step's house.
- [ ] **Step 2: Lola and the morning.**
  - **Lola:** a mannequin (the villager mesh) tinted plum, scale 0.88, with a "Lola" label. She stands at
    `LOLA_SHORE`, then at `LOLA_DRUM` from AfternoonCard on.
  - **Bangka:** a `Look::Rowboat` at `BANGKA_FROM`. During PullBangka, `KidAction` within 2.5 m of the boat judges the
    hit:
    - good or perfect: `Pulls++`; the boat slides 1 m toward `BANGKA_TO` over 0.4 s with a splash;
    - a miss: Lola's "Sa kumpas! · On the beat!" (once).
- [ ] **Step 3: The legend.** `DrawLegend` is a shadow-puppet screen, drawn with canvas shapes on warm paper:
  - seven moons in an arc;
  - a serpent made of a chain of discs on a sine path, swallowing moons 1–6 one at a time;
  - village silhouettes banging pots (bobbing, with "BANG!" pops);
  - the serpent recoiling and spitting out the last moon.

  Lola's legend lines are timed to it. `Space`, `Enter` or a click skips it; `-sim=story` skips it after 2 s.
- [ ] **Step 4: Check.** A rendered `-mode=day` run (debug arg `-mode=` mirrors the URL option), with shots of:
  - the morning card;
  - Lola at the shore with the marker;
  - the bangka mid-pull;
  - the legend.

  All tests pass. Commit `Story: day world, Lola, the bangka and the legend`.

### Task 5: The afternoon

**Files:** `BakunawaGame_Story.cpp`, `BakunawaGame.cpp`.

- [ ] **Step 1: TakePot, DrumAlong, Sabay.** The inputs come from the existing paths:
  - player hits judged good or perfect count as GoodHits;
  - `ResolveBeats`' Sabay with `bWithYou` counts as SabayWithYou.
- [ ] **Step 2: Wake.** The step's house is the sleeping house whose door is nearest the drum. The marker sits on its
  door. The existing door mechanic wakes it (`AddWake` with 5 good hits).
- [ ] **Step 3: Torch.** At the step's start, `Douse(the torch at x = −7)`, and Lola says the wind blew it out. It
  relights only by the player's `KidAction`. In Day mode, bots never relight.
- [ ] **Step 4: PullCaloy.** At the step's start, Caloy is flung to `CALOY_SEA` (`FlingTo`), with `SwimLimit` set to
  infinity for this step. The player pulls him out (`Pull`). In Day mode, bots never pull.
- [ ] **Step 5: Shadow.** A long dark shape passes under the clear water:
  - 30 flattened dark spheres (unlit, near-black) on a slow sine path;
  - 2.4 m deep, at z = `SHADOW_Z`, from x = −80 to 80 over `SHADOW_SECS`.

  Lola, Ana, Ben and Caloy face the sea. Lola: "Nakita mo ba 'yon? … · Did you see that? …". Then the DuskCard, then
  `Go(Night)`.
- [ ] **Step 6: Check.** A rendered run through the afternoon, with shots of each task and the shadow. All tests pass.
  Commit `Story: the afternoon tasks and the shadow`.

### Task 6: The night, the ending, the unlock

**Files:** `BakunawaGame*.cpp`, `BakunawaHUD.cpp`, `Tools/make_assets.py` (M_Moon "Spots").

- [ ] **Step 1: Night mode** is the match, unchanged, plus:
  - Lola stands by the drum;
  - `Story::Tip` subtitles the first time each of these happens: the Rise, a Slam, a Roar, a Tongue, and THE CALL
    starting.

  The existing banners stay.
- [ ] **Step 2: Loss.** The end screen adds "R = subukan ulit ang gabi · try the night again". `R` reopens Night.
- [ ] **Step 3: Win.** The ending replaces the plain end screen:
  - the camera tilts up to the moon as it is spat out;
  - the moon's dark spots fade in (`M_Moon` gains a `Spots` parameter, default 0);
  - Lola's lines Win1–Win3, ending with "Babalik siya. · It will come back.";
  - `Progress::SetChapterDone(true)`;
  - a card: "Bantay Buwan — bukas na! · unlocked";
  - `Enter` or a click goes to the Menu. `-sim=story` goes on its own after 3 s.
- [ ] **Step 4:** All tests pass. Take a rendered night shot with a tip showing. Commit
  `Story: Lola's night tips, the bamboo-moon ending, the unlock`.

### Task 7: The story sim, pacing, packaging

**Files:** `BakunawaGame_Story.cpp`, `BakunawaGame.cpp` (End / SimLog), `Tools/run.ps1` (accepts `-Sim story`), docs.

- [ ] **Step 1: `-sim=story`.** The player is `bAuto`, with the good-sim skills.
  - **Day:** `StoryPlan(Player)` targets the step's marker. Auto hits are on only where a step needs them: at the
    bangka, during DrumAlong and Sabay, and at the Wake door. The auto player's `KidAction` handles the torch and the
    pull.
  - **Night:** played as `-sim good`.
  - **Result line:** `SIM RESULT sim=story CHAPTER DONE day=m:ss nights=N`, or `CHAPTER FAILED` after 3 lost nights.
  - Expected: `CHAPTER DONE`, with day ≤ 3:00.
- [ ] **Step 2: Verify.**
  - all tests;
  - `-sim good` ×2 and `-sim none`, all unchanged;
  - `-sim story` ×2;
  - a rendered menu, day and night run, with fps ≥ 90;
  - `Tools/package.ps1 -Check`, then a packaged run with no arguments shows the menu.
- [ ] **Step 3: Docs.**
  - The README in `package.ps1` gets the menu and the chapter.
  - Memory.
  - Commit `Chapter 0: verified, packaged`.
