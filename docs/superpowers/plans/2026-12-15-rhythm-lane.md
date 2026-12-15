# Rhythm Lane Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Tapping happens only at rhythm spots (the bell, a wakeable door, THE CALL, Chapter 0's drum lessons) on a horizontal
note lane; SABAY is gone; the Caloy rescue says what to press and Space works there.

**Architecture:** The rules become pure functions in a new `Rhythm.h/.cpp` (spot, bell reach, lane position, beat noise) so
the automation tests can pin them without a world; `ABakunawaGame` wraps them and feeds the HUD; `ABakunawaHUD` draws the
lane on the Canvas in place of the beat ring.

**Tech Stack:** UE 5.9 C++, Canvas HUD, UE automation tests (`Tools/run.ps1 -Tests`), headless sims (`Tools/run.ps1 -Sim`).

**Spec:** `docs/superpowers/specs/2026-12-15-rhythm-lane-design.md`

## Global Constraints

- Branch `look-pass-5` (the user's working branch; nothing is pushed: the GitHub remote is public, ask before any push).
- Unchanged: `Tune::BPM` 96 / `BPM_LATE` 108, `PERFECT_WIN` 0.07, `GOOD_WIN` 0.14, the half-beat lockout after a MISS, the
  serpent (bite rates, hazard timers and sizes), the bots' and sim players' `PHit` / `TimingSd` / `React`.
- The HUD is Canvas only (`ABakunawaHUD` helpers `Rect`, `Disc`, `Ring`, `Text`); no UMG.
- Game logic in Godot space (metres); tuning numbers in `Tune.h` / `Story.h`.
- Text on screen is "Tagalog · English", as in `Story.cpp`.
- Build `Tools/build.ps1` (~10 min); tests `Tools/run.ps1 -Tests` (log `Saved/tests.log`); sims
  `Tools/run.ps1 -Sim good|ok|none|story`; screenshots need an absolute `-ShotDir`.
- Phase 1 ends with a web build the user plays (Task 6); Task 7 (full retune) starts only after the user keeps the rule.

## Review Focus

1. The lane and the judge must agree on the web, where audio latency differs: a click as a circle crosses the hit point
   judges PERFECT, with any `[ ]` offset (the lane's shift must be exactly `Latency + UserOffsetMs / 1000`, the inverse of
   `PlayerHitTime`).
2. A click just after stepping out of a door's or the bell's reach: no hit, no MISS, no lockout, and the lane is visibly
   fading, so the click is not silently swallowed.
3. Any on-screen text that still tells the player to bang anywhere, or says SABAY (night tips, banners, prompts, the
   legend, `Story.cpp`), reads wrong after this change.
4. Two to four kids at the bell at once (idle bots now gather there): each rings it; the noise must not make the moon
   trivially safe (the sims of Tasks 6 and 7).
5. Chapter 0's night is a match: the lane at doors, the bell and THE CALL must work there, and its tips must match.

Tests for 1 and 2 are in Task 1 (`LanePos` shift, `Spot` outside reach); 3 is a grep step in Task 4; 4 and 5 are the
sims in Tasks 6–7.

---

### Task 1: Rhythm rules as pure functions

**Files:**
- Create: `Source/Bakunawa/Rhythm.h`, `Source/Bakunawa/Rhythm.cpp`
- Modify: `Source/Bakunawa/Tune.h` (add `BELL_REACH = 2.6f`; remove `MULT`), `Source/Bakunawa/BeatClock.h/.cpp` (remove `SabayMult`)
- Test: `Source/Bakunawa/Tests/LogicTests.cpp` (replace `Bakunawa.Logic.Sabay`)

**Interfaces:**
- Produces (namespace `Rhythm`):
  - `enum class ESpot : uint8 { None, Bell, Door, Call, Lesson };`
  - `struct FSpotIn { FVector KidG; bool bDry = true; bool bCall = false; bool bLesson = false; TArray<FVector> WakeDoors; };`
  - `ESpot Spot(const FSpotIn& In);` — order: not dry → None; Call; Lesson; within `BELL_REACH` (flat) of `Tune::BELL_POS` → Bell; within `Tune::WAKE_R` (flat) of any `WakeDoors` → Door; else None.
  - `bool AtBell(const FVector& KidG, bool bDry);` — dry and flat distance to `BELL_POS` ≤ `BELL_REACH` (no nearest-kid rule).
  - `constexpr int32 LEAD_BEATS = 3;`
  - `float LanePos(double BeatT, double Clock, double Period, double Shift);` — `(BeatT + Shift - Clock) / (Period * LEAD_BEATS)`: 0 at the hit point, 1 at the right end, < 0 past it.
  - `float BeatNoise(TArrayView<const float> HitNoise);` — the plain sum.

- [ ] **Step 1: Write the failing tests** `Bakunawa.Logic.RhythmSpot`, `Bakunawa.Logic.LanePos`, `Bakunawa.Logic.BeatNoise` (delete `Bakunawa.Logic.Sabay`)

```cpp
// RhythmSpot
const FVector Door(10, 0, 11);
FSpotIn In; In.WakeDoors = { Door };
In.KidG = Tune::BELL_POS + FVector(2.0, 0, 1.0);               TestEqual("at the bell", Spot(In), ESpot::Bell);
In.KidG = Tune::BELL_POS + FVector(2.7, 0, 0);                 TestEqual("just past the bell", Spot(In), ESpot::None);
In.KidG = Door + FVector(0, 0, -3.5);                          TestEqual("at the door", Spot(In), ESpot::Door);
In.KidG = Door + FVector(0, 0, -4.0);                          TestEqual("just past the door", Spot(In), ESpot::None);
In.KidG = FVector(-30, 0, 2); In.bCall = true;                 TestEqual("the call, anywhere", Spot(In), ESpot::Call);
In.bCall = false; In.bLesson = true;                           TestEqual("a lesson, anywhere", Spot(In), ESpot::Lesson);
In.bLesson = false; In.bDry = false; In.KidG = Tune::BELL_POS; TestEqual("in the sea", Spot(In), ESpot::None);
TestTrue("two kids both at the bell", AtBell(Tune::BELL_POS + FVector(1, 0, 0), true) && AtBell(Tune::BELL_POS + FVector(-1, 0, 0), true));
// LanePos (Period 0.625, Shift 0.12)
TestEqual("on the hit point at beat + shift", LanePos(10.0, 10.12, 0.625, 0.12), 0.0f, 1e-4f);
TestEqual("enters LEAD_BEATS early", LanePos(10.0, 10.12 - 3 * 0.625, 0.625, 0.12), 1.0f, 1e-4f);
TestTrue("past the hit point after", LanePos(10.0, 10.3, 0.625, 0.12) < 0.0f);
// BeatNoise
const float Four[] = { 1.0f, 1.0f, 1.0f, 1.0f };
TestEqual("4 kids make 4x one kid", BeatNoise(Four), 4.0f);
```

- [ ] **Step 2: Build and run the tests to see them fail to compile / fail**

Run: `Tools/build.ps1`, then `Tools/run.ps1 -Tests`
Expected: build error "Rhythm.h not found" (or the three tests FAIL).

- [ ] **Step 3: Implement `Rhythm.h/.cpp`; add `Tune::BELL_REACH`; remove `Tune::MULT`, `SabayMult` and their includes/uses only where needed to compile (the game's uses are rewired in Task 2; a temporary `KidTotal` sum is fine)**

- [ ] **Step 4: Build, run the tests**

Expected: `TEST COMPLETE. EXIT CODE: 0`, the three new tests pass, `Bakunawa.Logic.Sabay` gone.

- [ ] **Step 5: Commit** `Rhythm rules: spots, bell reach, lane position, plain beat noise (SABAY multiplier gone)`

### Task 2: The game plays by the rules (spots, bell for everyone, no SABAY, bots)

**Files:**
- Modify: `Source/Bakunawa/BakunawaGame.h`, `BakunawaGame.cpp` (`KidAction`, `KidHit`, `AtBell`, `ResolveBeats`, `BotsShouldHit`), `BakunawaGame_Bots.cpp` (`ChoosePlan` idle position), `BakunawaHUD.h/.cpp` (remove `Sabay`, `SabayT`, `SabaySub`, `SabayScale`)

**Interfaces:**
- Consumes: Task 1's `Rhythm::Spot`, `Rhythm::AtBell`, `Rhythm::BeatNoise`.
- Produces: `Rhythm::ESpot ABakunawaGame::SpotOf(const AKid* Kid) const;` — builds `FSpotIn` from the kid (dry = `SwimT < 0`),
  `State == EMatchState::Call`, the lesson flag (Day mode: `Day.Step == EStep::DrumAlong`, or `PullBangka` within
  `Story::PULL_R` of the bangka), and the doors of houses where `WakeAllowed` is true. `AtBell` delegates to `Rhythm::AtBell`.

- [ ] **Step 1: `KidAction`** — after the story pull, swimmer pull and torch relight, call `KidHit` only when `SpotOf(Kid) != ESpot::None`; otherwise return (no hit, no MISS, no lockout).
- [ ] **Step 2: `KidHit`** — remove the `+0.5` door bonus and the `LastBeat`/`LastKid` bookkeeping it needed; `AtBell` is everyone in reach.
- [ ] **Step 3: `ResolveBeats`** — `KidPart = Rhythm::BeatNoise(...)`; remove `Hd->Sabay(...)` and `DayIn.SabayWithYou` (the field goes in Task 4; leave a compiling stub until then if needed). THE CALL's `bTogether` rule is unchanged.
- [ ] **Step 4: Bots** — `BotsShouldHit` in the match returns `SpotOf(Kid) != ESpot::None` (Warmup no longer means "anywhere"); `ChoosePlan`'s `Idle` plan goes to the bell: a position within `BELL_REACH - 0.6` of `BELL_POS`, spread by `K->Slot` so idle bots do not stand in one spot.
- [ ] **Step 5: Build; run the tests; run `Tools/run.ps1 -Sim good` once and `-Sim none` once**

Expected: tests exit 0. Record the two `SIM RESULT` lines in the ledger (balance is Task 6's; here they only show the match still runs to an end).

- [ ] **Step 6: Commit** `Taps only at rhythm spots, the bell for everyone, SABAY gone; idle bots ring the bell`

### Task 3: The lane on the HUD

**Files:**
- Modify: `Source/Bakunawa/BakunawaHUD.h/.cpp` (the beat ring block in `DrawHUD`), `BakunawaGame.cpp` (`UpdateBeat` / `KidHit` feed the HUD)

**Interfaces:**
- Consumes: `Rhythm::LanePos`, `Rhythm::LEAD_BEATS`, `ABakunawaGame::SpotOf`.
- Produces, on `ABakunawaHUD`: `bool bLane` (the player's spot is not None), `FString LaneLabel` ("Gising 2/5" at a door from that
  house's progress and need, "KAMPANA" at the bell, "I-BA-LIK!" in THE CALL, empty in a lesson), `double LaneClock`,
  `double LanePeriod`, `double LaneShift` (= `AudioLatencySeconds() + UserOffsetMs / 1000`, the same latency
  `PlayerHitTime` uses), `int32 LaneNextN`, a beat-time accessor (`TFunction<double(int32)>` or an `FBeatClock` copy), and
  `void LaneHit(int32 Beat, float Quality);` (called from `KidHit` for the player: burst gold ≥ 1, white > 0, grey 0).

- [ ] **Step 1: Draw the lane** per the spec section 2: bottom centre where the ring was (centre `H - 120`); bar about 560 × 64 px × `Ui`; hit ring at the left end; one circle per beat from `LaneNextN - 1` to `LaneNextN + LEAD_BEATS`, x from `LanePos`; accent (`N % 4 == 0`) and CALL circles bigger and gold, CALL circles carry I-BA- / LIK / ANG BU- / WAN!; a missed or unhit circle past the hit point greys and fades; fade the whole lane in/out over 0.2 s on `bLane`; `LaneLabel` at the right end; the judge word stays left of the bar. Remove the old ring and `BeatProgress` use.
- [ ] **Step 2: Build; screenshots** with `Tools/run.ps1 -Sim good -Shots "14,30,60" -ShotDir <abs>\Lane\door -CamFollow` and one `-View` at the bell (`"5.5,2.6,4.5,180,-12"`), plus a shot during THE CALL (`shot_call_a.png` comes with any `-ShotDir`).

Expected: the bar with circles at a door ("Gising n/5"), at the bell ("KAMPANA"), and the CALL's syllables; nothing over the kid or the dialogue box. Look at every shot.

- [ ] **Step 3: Tests** (exit 0), **commit** `The rhythm lane: circles slide to the hit point at the bell, the doors and THE CALL`

### Task 4: Chapter 0 — the bell lesson replaces SABAY

**Files:**
- Modify: `Source/Bakunawa/Story.h` (`EStep::Sabay` → `EStep::Bell`; `FStoryIn::SabayWithYou` → `BellHits`; `SABAY_NEEDED` → `BELL_HITS_NEEDED = 4`), `Story.cpp` (step done rule, lines, objective), `BakunawaGame_Story.cpp` (sim player position for `Bell`: within `BELL_REACH` of the bell; marker on the bell during the step), `BakunawaGame.cpp` (`KidHit`: `DayIn.BellHits += 1` for the player's good bell hits; `BotsShouldHit` Day: Ana and Ben drum only in `DrumAlong`; the sim player hits in `Bell` when `AtBell`)
- Test: `Source/Bakunawa/Tests/StoryTests.cpp` (lines 148, 173, 253 and the `Lines` test)

- [ ] **Step 1: Update the story tests first**: `Director` completes `Bell` at `BELL_HITS_NEEDED` and not at one less; no step is named `Sabay`; `Lines` covers `Bell`.
- [ ] **Step 2: Build, run tests** — Expected: FAIL (or compile error) on the new names.
- [ ] **Step 3: Implement.** Bell lesson lines (Lola), objective `"Patunugin ang kampana sa kumpas: 4 na tama · Ring the bell on the beat: 4 good hits"`; the lines say the bell is loud and wakes the houses near it; the "thunder" / SABAY lines go.
- [ ] **Step 4: Text sweep** — `grep -rn -i "sabay\|anywhere" Source/Bakunawa --include=*.cpp --include=*.h` and read every night tip, banner and prompt: none may say SABAY or tell the player to bang anywhere (Review Focus 3).
- [ ] **Step 5: Build; tests exit 0; `Tools/run.ps1 -Sim story`** — Expected: `SIM RESULT sim=story CHAPTER DONE`.
- [ ] **Step 6: Commit** `Chapter 0: the bell lesson replaces the SABAY lesson`

### Task 5: The Caloy rescue says what to press; Space pulls

**Files:**
- Modify: `Source/Bakunawa/BakunawaHUD.h/.cpp` (`DrawMarker`), `BakunawaGame.h/.cpp` (`bool PullNear(AKid* Kid)`; swimmer labels), `BakunawaPlayerController.cpp` (Space), `BakunawaGame_Story.cpp` (prompt text; the story sim uses `PullNear` for Caloy)
- Test: `Source/Bakunawa/Tests/LogicTests.cpp` (`Bakunawa.Logic.MarkerText`)

**Interfaces:**
- Produces: `static FString ABakunawaHUD::MarkerText(const FString& Label, float FlatDistM, bool bInReach);` — `"CLICK!"` when in reach, else `"<Label>  <round(FlatDistM)> m"` (just the distance when `Label` is empty); `bool ABakunawaGame::PullNear(AKid* Kid);` — pulls `SwimmerNear(Kid)` and returns true if there was one.

- [ ] **Step 1: Test** `MarkerText(TEXT("Caloy"), 3.4f, true) == TEXT("CLICK!")`, `MarkerText(TEXT("Caloy"), 3.6f, false) == TEXT("Caloy  4 m")`, `MarkerText(TEXT(""), 12.2f, false) == TEXT("12 m")`; build, run: FAIL.
- [ ] **Step 2: Implement**: `DrawMarker` uses `MarkerText` with the flat distance and `bMarkerReach` (set by the game when the marked kid is `SwimmerNear(Player)`), pulsing size when in reach; Space in the controller calls `PullNear` first and jumps only if it returns false; the prompt reads `"CLICK / SPACE: hilahin si %s · pull %s out"`; every kid in the sea (day and night) shows a world label "Tulong! · Help!" over them, shown for ~1.5 s every ~3 s, with `SSplash` at the same moment; in the match a kid in the sea within your reach shows "CLICK!" instead; the story sim's Caloy pull goes through `PullNear`.
- [ ] **Step 3: Build; tests exit 0; `-Sim story`** CHAPTER DONE; a screenshot at the PullCaloy step (`-Sim story -Shots` at the step's time, found from the story sim log) showing "CLICK!" over Caloy.
- [ ] **Step 4: Commit** `Caloy rescue: CLICK! over a swimmer in reach, Space pulls, swimmers call for help`

### Task 6: Rough retune, then a build the user plays

**Files:**
- Modify: `Source/Bakunawa/Tune.h` (only the numbers the spec allows: `K_PUSH`, `K_CALL`, `KID_CALL_SHARE`, `BELL_STRENGTH`, `VILLAGER_NOISE`, `BELL_WAKE`, `BELL_WAKE_R`, `WAKE_NEED`, `LIGHT_SLEEP_NEED`)

- [ ] **Step 1: Measure** `-Sim good` ×2, `-Sim none` ×2 on Task 5's build; note time, max_eaten, calls.
- [ ] **Step 2: Tune** until `good` saves the moon (both runs, calls = 1) and `none` loses (both runs, calls = 0); scale `K_PUSH`/`K_CALL` first by the noise ratio lost (old SABAY sums vs plain sums, from the runs). Record every tried set and result in the ledger.
- [ ] **Step 3: Tests exit 0; `-Sim story` CHAPTER DONE; commit** `Rough retune for the lane rules (good saves, none loses)`
- [ ] **Step 4: Web build for the user**: `Tools/package_web.ps1 -SkipCook` (code changed, content not), webrun boot PASS; tell the other Claude session to refresh its tunnel copy and itch zip; ask the user to play and say whether "no tapping away from the bell and houses" stays.

### Task 7 (after the user keeps the rule): full retune and the record

**Files:**
- Modify: `Source/Bakunawa/Tune.h`, `docs/sim-reference.md` (a new section "Lane rules (2026-12)" with the raw lines; the spike's section stays)

- [ ] **Step 1:** `-Sim good`, `ok`, `none` ×5 each; tune within the allowed numbers until the bands hold (spec section 4: good all saved 1:40–2:10 (may stretch to 2:20), max_eaten ≤ 0.75, calls = 1; ok a mix, lost 2:10–2:35; none all lost 1:30–1:55, calls = 0; hazards ± 3, moving with match length).
- [ ] **Step 2:** Record the 15 lines in `docs/sim-reference.md`; tests exit 0; `-Sim story` CHAPTER DONE.
- [ ] **Step 3:** `Tools/package.ps1 -Check` and `Tools/package_web.ps1 -SkipCook` + webrun boot; commit `Retune for the lane rules: good / ok / none inside the bands`.
