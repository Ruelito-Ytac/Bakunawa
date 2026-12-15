# Storybook Dialogue Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Chapter 0 shows Lola's big moments as full-screen painted story pages, which the player turns, and her play-time lines in a small corner box with her face. The legend becomes 6 painted pages.

**Architecture:**
- Each `FLine` in `Story.cpp` says which kind of line it is (page or corner), which of Lola's faces shows with it, which picture it uses, and a "not before" time.
- A new pure module, `Dialogue.h/.cpp`, holds:
  - the layout (page, corner box, picture fit),
  - the page-turn guard,
  - the word wrap,
  - `FLinePlayer`, the queue that decides what is on screen.
- `ABakunawaGame` owns an `FLinePlayer` and ticks it. Headless runs never draw, so it must tick in the game.
- `ABakunawaHUD` only draws the `FShown` snapshot the game hands it each tick.
- The controller feeds page presses through `Dialogue::FPageInput`.

**Tech Stack:** UE 5.9 C++, Canvas HUD (`FCanvasTileItem`, the HUD's `Rect` / `Frame` / `Text`), UE automation tests, the Python editor commandlet (`Tools/make_assets.py`).

**Spec:** `docs/superpowers/specs/2026-12-15-story-dialogue-design.md` (commit 46c75ad). Read its section 1 table before Task 1.

## Global Constraints

- **Branch.** Work on `look-pass-5`.
  - Another Claude session ("Unreal Engine Bakunawa game access") works in the same folder on rhythm-lane phase 2: `Tune.h`, `docs/sim-reference.md`, maybe `Tools/package.ps1`.
  - Commit only this plan's files, with `git commit -m ... -- <paths>`. Never stage that session's files.
- **No push.** The GitHub remote is public; ask the user before any push.
- **One Unreal process at a time.** The two sessions share `Binaries/`.
  - Before any build, test run, sim, `-MakeAssets` or package, message that session (SendMessage to its pipe address) or check `tasklist` for an `UnrealEditor*` process this session did not start.
  - Never stop the other session's processes.
- **HUD.** Canvas only, no UMG.
  - Design units are 900 high (`Menu::DESIGN_H`); the width W follows the window's aspect.
  - Font: Roboto only (no new font).
- **Lola's words do not change.** The existing line rules stay: at most 90 characters per language, 2.5–6 s each, and no "sabay".
- **Timing.** Every timer that gates logic ticks from `ABakunawaGame::Tick`, never from `DrawHUD`. A `-nullrhi` run never draws.
- **Pictures.**
  - Asset path: `/Game/Bakunawa/UI/Story/T_Story_<Name>`, where `<Name>` is the PNG name in `StoryArt/`.
  - Settings: UI texture group, no mips, never streamed, sRGB.
  - `Bakunawa_Sheet.png` is never imported.
- **Commands.**
  - Build: `Tools/build.ps1` (about 10 min).
  - Tests: `Tools/run.ps1 -Tests` (log in `Saved/tests.log`). A pass prints `TEST COMPLETE. EXIT CODE: 0`. `-Filter Bakunawa.Dialogue` runs one group.
  - Story sim: `Tools/run.ps1 -Sim story` prints `SIM RESULT sim=story CHAPTER DONE ...`.
  - Shot runs need an absolute `-ShotDir`.
  - Assets: `Tools/run.ps1 -MakeAssets -Only storyart`. The import lines go to `Saved/Logs/BakunawaAssets.log`.
- **Web size budget.** The baseline `Bakunawa-Wasm.ucas` (1faaf9e) is 149,622,864 bytes.
  - Growth of about 20 MB is fine.
  - Over 25 MB: set `max_texture_size` 1280 on the 15 scenes and repackage.

## Review Focus

1. **Long lines in narrow windows.** A wrapped line must never spill out of its box. The box grows upward and stays on screen. The corner box must still clear the lane, judge word, prompt and objective. (Task 2: every line of the game, wrapped at 16:9, 4:3, 21:9 and 8:9.)
2. **A browser window snapped to half a screen** (about 8:9, W ≈ 800). The page text column must stay readable: the portrait shrinks and the text is at least 380 wide. (Task 2.)
3. **A headless run that loses nights** (`-storyidle`). The Lost page must turn by itself, and the run must end `CHAPTER FAILED ... nights=3`, never hang. The Rise page shows on the first night only. (Task 7, step 6.)
4. **A click on a page while the mouse is free** (web pointer lock, or after Esc). It turns the page if the guard allows, takes the mouse back, and is never replayed later as a beat hit. (Task 6 step 5 sets the order; the `FPageInput` test covers presses across frames; the user checks it by hand in Task 8 step 7.)
5. **R pressed on a night page** (Rise or Lost). The night restarts with the count carried, and the next Rise is a corner line. (Task 1 tests `NightsForRetry` and `RetryOptions`; Task 7 wires and checks them.)

---

## File Structure

| File | Change | Responsibility |
|---|---|---|
| `Source/Bakunawa/Story.h/.cpp` | modify | line kinds, faces, pictures per line; asset paths; night-line rules; `FStory` waits for pages |
| `Source/Bakunawa/Dialogue.h/.cpp` | create | layout, picture fit, page-turn guard, word wrap, `FLinePlayer` (pure, no UObjects) |
| `Source/Bakunawa/Tests/DialogueTests.cpp` | create | `Bakunawa.Dialogue.*` tests |
| `Source/Bakunawa/Tests/StoryTests.cpp` | modify | line-table tests, picture load test, director test for pages |
| `Tools/make_assets.py` | modify | `storyart` import step |
| `.gitignore`, `StoryArt/*.png`, `docs/story-art-prompts.md` | add | the 22 finals (the import source) and their prompts; `StoryArt/raw/` ignored |
| `Source/Bakunawa/BakunawaHUD.h/.cpp` | modify | draws pages and corner lines from `FShown`; old subtitle and legend drawing removed |
| `Source/Bakunawa/BakunawaGame.h`, `BakunawaGame_Story.cpp`, `BakunawaGame.cpp` | modify | owns `FLinePlayer`, night hold, Lost page before the stats, R carry |
| `Source/Bakunawa/BakunawaPlayerController.h/.cpp` | modify | page presses through `FPageInput`; legend-skip code removed |

---

### Task 1: Story data: kind, face and picture per line

**Files:**
- Modify: `Source/Bakunawa/Story.h`, `Source/Bakunawa/Story.cpp`
- Test: `Source/Bakunawa/Tests/StoryTests.cpp`

This task only adds. The game still compiles unchanged, because every new `FLine` field has a default.

**Interfaces:**
- Produces, in `Story.h`:

```cpp
enum class ELineKind : uint8 { Corner, Page };
enum class ELolaFace : uint8 { None, Smile, Legend, Determined, Alarmed, Joy, Sad, Count };   // None = the narrator
enum class EStoryPic : uint8 { None, Card_Umaga, Card_Hapon, Card_Takipsilim, Beat_PullBangka, Beat_Caloy, Beat_Shadow,
	Legend_1_SevenMoons, Legend_2_Rises, Legend_3_Swallows, Legend_4_Noise, Legend_5_Together, Legend_6_SpatOut,
	Night_Eclipse, Night_Win, Night_Lose, Count };
struct FLine
{
	const TCHAR* Tl; const TCHAR* En; float Secs;
	ELineKind Kind = ELineKind::Corner;
	ELolaFace Face = ELolaFace::Smile;
	EStoryPic Pic = EStoryPic::None;   // pages only
	float NotBefore = 0.0f;            // seconds from the step's start (the day) or from the spit (the win)
};
namespace Story {
	constexpr float WIN_PAGES_AT = SPOTS_FROM + SPOTS_SECS;   // 5.5 s: Win2 / Win3 wait for the moon's spots
	constexpr int32 LEGEND_PAGES = 6;
	const TCHAR* PicName(EStoryPic P);    // "Card_Umaga" ...; TEXT("") for None
	FString PicPath(EStoryPic P);         // "/Game/Bakunawa/UI/Story/T_Story_Card_Umaga.T_Story_Card_Umaga"; empty for None
	const TCHAR* FaceName(ELolaFace F);   // "Lola_Smile" ...; TEXT("") for None
	FString FacePath(ELolaFace F);        // same pattern as PicPath
	int32 LegendPage(EStoryPic P);        // Legend_k -> k (1..6); anything else -> 0
	EStep CardStep(EStoryPic P);          // Card_Umaga -> MorningCard, Card_Hapon -> AfternoonCard, Card_Takipsilim -> DuskCard; else EStep::Done
	FLine MissLine();                     // the boat pull's missed-beat line (moved here from BakunawaGame_Story.cpp:273)
	FLine NightLine(ETip T, int32 NightsLost);       // Tip(T), but Rise becomes a corner line (Pic None) when NightsLost > 0
	int32 NightsForRetry(int32 NightsLost, bool bRiseTold);   // NightsLost + (bRiseTold ? 1 : 0)
	FString RetryOptions(float DaySecs, int32 Nights);         // "day=%.1f?nights=%d"
}
// FTips gains:  bool Told(ETip T) const;   // already said (does not mark it)
```

- [ ] **Step 1: Write the failing test `Bakunawa.Story.LineKinds` in `StoryTests.cpp`.**

  It holds a `Want` table that copies the spec's section 1. Each row is `{ EStep, line index, Kind, Face, Pic, NotBefore }`:
  - MorningCard 0 → Page, None, Card_Umaga.
  - FindLola 0 → Corner, Smile.
  - PullBangka 0–2 → Page, Determined, Beat_PullBangka.
  - Legend 0–5 → Page, Legend, Legend_1_SevenMoons … Legend_6_SpatOut, in order.
  - AfternoonCard 0 → Page, None, Card_Hapon.
  - TakePot 0–1 → Corner, Determined.
  - DrumAlong, Bell and Wake 0–1 → Corner, Smile.
  - Torch 0–1 → Corner, Alarmed.
  - PullCaloy 0–1 → Page, Alarmed, Beat_Caloy.
  - Shadow 0 → Corner, Alarmed, NotBefore 0.
  - Shadow 1 → Page, Alarmed, Beat_Shadow, NotBefore `SHADOW_SECS`.
  - Shadow 2 → Page, Determined, Beat_Shadow, NotBefore `SHADOW_SECS`.
  - DuskCard 0 → Page, None, Card_Takipsilim.

  Assertions:
  - Every line of every step has exactly one `Want` row, and it matches.
  - Tips:
    - Rise → Page, Alarmed, Night_Eclipse.
    - Slam and Tongue → Corner, Alarmed.
    - Roar and Call → Corner, Determined.
    - Lost → Page, Sad, Night_Lose.
    - Win1 → Corner, Joy.
    - Win2 → Page, Legend, Night_Win, NotBefore `WIN_PAGES_AT`.
    - Win3 → Page, Smile, Night_Win, NotBefore `WIN_PAGES_AT`.
  - Rules over all lines and tips:
    - Page ⇔ Pic != None.
    - Face None only on the 3 card pages.
    - Corner lines never have NotBefore > 0.
  - `NightLine(Rise, 0).Kind == Page`.
  - `NightLine(Rise, 1)` is a Corner with Pic None, Face Alarmed, and the same `Tl` pointer as `Tip(Rise)`.
  - `NightLine(Slam, 0)` equals `Tip(Slam)` field by field.
  - `MissLine()` is a Corner with Face Smile, and `FString(Tl).StartsWith("Sa kumpas")`.
  - Paths and files:
    - For each `EStoryPic` other than None, `PicPath(P) == "/Game/Bakunawa/UI/Story/T_Story_" + Name + ".T_Story_" + Name`.
    - `FPaths::FileExists(FPaths::ProjectDir() / "StoryArt" / Name + ".png")`.
    - The same two checks hold for the 6 faces.
    - All 21 names are unique.
  - `LegendPage(Legend_3_Swallows) == 3`, `LegendPage(Night_Win) == 0`.
  - `CardStep(Card_Hapon) == AfternoonCard`, `CardStep(Beat_Caloy) == Done`.
  - `FTips Ts;` `Told(Rise)` is false; after `First(Rise)` it is true, and `Told` never marks.
  - `NightsForRetry(0,true) == 1`, `NightsForRetry(0,false) == 0`, `NightsForRetry(2,true) == 3`.
  - `RetryOptions(70.0f, 1) == "day=70.0?nights=1"`.

- [ ] **Step 2: Build and run it to see it fail.**

  Run `Tools/build.ps1`. Expected: a compile error, because `ELineKind` / `EStoryPic` are not defined. That failure is the red step.

- [ ] **Step 3: Implement in `Story.h/.cpp`.**
  - Add the enums, fields and functions above.
  - Fill the tables with the new fields per the `Want` table. Only `Kind`, `Face`, `Pic` and `NotBefore` are added; the words stay byte for byte.
  - `PicName` / `FaceName` are `switch`es.
  - Make the sim retry in `BakunawaGame.cpp` (`End()`, the `Go(EPlayMode::Night, ...)` line) use `Story::RetryOptions(StoryDaySecs, NightsLost)`.

- [ ] **Step 4: Build and run the tests.**

  Run `Tools/build.ps1`, then `Tools/run.ps1 -Tests`. Expected: `TEST COMPLETE. EXIT CODE: 0`, and every `Bakunawa.*` test passes, the new one included.

- [ ] **Step 5: Commit.** The art is not committed until Task 4, so this test's `FileExists` checks pass only on this machine until then. That is fine because Task 4 lands next.

```bash
git commit -m "Story lines know their kind, Lola's face and their picture" -- Source/Bakunawa/Story.h Source/Bakunawa/Story.cpp Source/Bakunawa/BakunawaGame.cpp Source/Bakunawa/Tests/StoryTests.cpp
```

---

### Task 2: Dialogue layout, picture fit, page-turn guard, word wrap

**Files:**
- Create: `Source/Bakunawa/Dialogue.h`, `Source/Bakunawa/Dialogue.cpp`
- Test: `Source/Bakunawa/Tests/DialogueTests.cpp` (new; same `#if WITH_AUTOMATION_TESTS` / flags pattern as `StoryTests.cpp`)

**Interfaces:**
- Consumes: `FLine`, `ELolaFace`, `Story::Lines`, `Story::Tip`, `Story::MissLine`, `Story::NightLine` (Task 1).
- Produces, in `namespace Dialogue` (all design units; H is always 900):

```cpp
constexpr float FADE_IN = 0.3f, ARROW_AFTER = 0.8f, QUIET_GAP = 0.8f;
constexpr float LANE_W = 560.0f, LANE_H = 64.0f, LANE_UP = 120.0f;   // the lane's centre is at y H - LANE_UP (BakunawaHUD.cpp uses these from Task 5)
constexpr float PAGE_TL = 30.0f, PAGE_EN = 22.0f, CORNER_TL = 24.0f, CORNER_EN = 18.0f, LINE_H = 1.3f;   // starting sizes; tune on shots
constexpr float PIC_ASPECT = 1.5f;                                  // the scenes are 1536x1024
constexpr float BAND_V0 = 0.5f * (1.0f - PIC_ASPECT * 9.0f / 16.0f); // 0.078125: the picture's middle 16:9 rows are v BAND_V0 .. 1-BAND_V0
enum class EPress : uint8 { Key, Click, Beat };                      // Space/Enter, a left click, J/K
bool TurnsPage(EPress P, float SinceOpen, float SincePrev);
struct FPageInput
{
	double LastBeatAt = -1.0e9;                 // the latest click or J/K press, pages or not (real seconds)
	struct FPress { EPress Kind; float SincePrev; };
	TArray<FPress> Presses;                     // this frame's clicks and J/K presses, in order
	void Add(EPress Kind, double At);           // Click or Beat: SincePrev = At - LastBeatAt; then LastBeatAt = At
	bool TakeTurn(float PageT, bool bKey);      // any press this frame turns a page up PageT s? Clears Presses
};
struct FFit { FBox2D Dest; FVector2D UV0, UV1; };
FFit FitPicture(float W, float H);
struct FPageLayout { FBox2D Box, Text, Portrait, Ribbon, Arrow; FVector2D PortraitUV1; };   // Portrait empty for a narrator page
FPageLayout PageLayout(float W, float H, float TextH, bool bNarrator);
struct FCornerLayout { FBox2D Box, Face, Text; FVector2D FaceUV0, FaceUV1; };
FCornerLayout CornerLayout(float W, float H, float TextH);
TArray<FBox2D> HudKeepOut(float W, float H);   // the lane + THE CALL's words, the judge word, the click prompt, the objective bar
TArray<FString> Wrap(const FString& S, float MaxW, TFunctionRef<float(const FString&)> Measure);
float RoughWidth(const FString& S, float Size);   // Len * Size * 0.6: a conservative Roboto width (tests, and the HUD's fallback)
float LinesHeight(int32 NTl, float TlSize, int32 NEn, float EnSize);   // N * Size * LINE_H each, plus a 6-unit gap
```

`TakeTurn` uses `PageT` as every press's SinceOpen, which is accurate to a frame.

- [ ] **Step 1: Write the failing tests.**
  - **`Bakunawa.Dialogue.PageTurn`**:
    - `TurnsPage(Key, 0.79, 1e9)` false; `TurnsPage(Key, 0.8, 0.0)` true (Space ignores the gap).
    - `TurnsPage(Click, 0.5, 1e9)` false; `TurnsPage(Click, 0.9, 1e9)` true; `TurnsPage(Click, 2.0, 0.625)` false.
    - `TurnsPage(Beat, 5.0, 1e9)` false.
    - The 96 BPM case through `FPageInput`:
      - The 4th pull's click is at t = 0, the same frame the page opens.
      - Clicks follow every 0.625 s up to t = 10. Each "frame" calls `TakeTurn(t, false)` after `Add(Click, t)`. All return false.
      - Then one click at the last click + 0.9 returns true.
    - J/K presses interleaved with a click 0.5 s before it block that click.
    - `TakeTurn` empties `Presses`.
  - **`Bakunawa.Dialogue.Fit`**, at W = 1600, 1200, 1800, 2100 and 800 (16:9, 4:3, 2:1, 21:9, 8:9):
    - `UV0.Y <= BAND_V0 + 1e-4` and `UV1.Y >= 1 - BAND_V0 - 1e-4` (the band is never cropped).
    - `Dest` lies inside the screen.
    - At aspects ≤ 16:9, `Dest` is the whole screen.
    - At 2:1 and 21:9, `Dest` is H high and `H * 16/9` wide, centred, with u 0..1.
    - At 4:3, u is cropped evenly (`UV0.X == 1 - UV1.X`) and v is 0..1.
  - **`Bakunawa.Dialogue.Layout`**, at the same 5 widths:
    - Page (Lola and narrator): `Box`, `Text`, `Ribbon` and `Arrow` lie inside [0,W]×[0,H]. The portrait's top is ≥ 0 and its left ≥ 0; its bottom may pass H.
    - Portrait height is 600 at W ≥ 1200 and never below 300.
    - `Text` width is ≥ 820 at 1600, ≥ 500 at 1200 and ≥ 380 at 800.
    - The ribbon lies on the box's top edge (`Ribbon.Min.Y < Box.Min.Y < Ribbon.Max.Y`).
    - Corner: the box lies inside the screen with bottom ≤ 700 and clears every `HudKeepOut` box (`!Intersect`).
    - **Every line of the game:**
      - Wrap each corner-kind line with `RoughWidth` at its size and the layout's text width: all step lines, all tips, `MissLine()` and `NightLine(Rise, 1)`. The grown corner box stays on screen and clears the keep-outs.
      - Wrap every page-kind line the same way. The grown page box keeps `Box.Min.Y >= H * 0.5`.
  - **`Bakunawa.Dialogue.Wrap`**, with a measure of 10 per character:
    - `"aa bb cc"` at 50 → `{"aa bb","cc"}`.
    - `"aaaaaaaaaa"` at 50 → `{"aaaaaaaaaa"}`.
    - `""` → `{}`.
    - No line starts or ends with a space, and the words joined back with spaces equal the input.

- [ ] **Step 2: Run them to see them fail.**

  Run `Tools/build.ps1`. Expected: a compile error (`Dialogue.h` not found).

- [ ] **Step 3: Implement `Dialogue.h/.cpp`.**
  - **Click rule:** a click turns the page only when `SinceOpen >= ARROW_AFTER && SincePrev >= QUIET_GAP`. Key: `SinceOpen >= ARROW_AFTER`. Beat: never.
  - **FitPicture:**
    - Screen aspect ≤ 16:9: cover. Fill the screen and crop the longer axis evenly by UVs.
    - Wider than 16:9: `Dest` is H high and `H*16/9` wide, centred, with UV v from `BAND_V0` to `1 - BAND_V0`.
  - **Page layout, starting values (tuned in Task 8):**
    - Portrait: the image's top 75 % (`PortraitUV1 = (1, 0.75)`) at x 20, bottom at H. It is 600 high, shrinking with narrow W down to 300 so that the text stays ≥ 380.
    - Box: from about portrait-right × 0.55 to `W - 40`. Its bottom is at `H - 30`. Height is `max(180, TextH + 48)`, growing upward.
    - Text: from the portrait's right + 16 to `Box.Max.X - 70`.
    - Ribbon: 140×40 at the text column's left, straddling the box's top edge.
    - Arrow: 36×36 inside the box's bottom-right.
    - Narrator page: no portrait or ribbon; the box runs from x 120 to `W - 120`.
  - **Corner layout:**
    - Box: x 20 .. `20 + min(640, W - 40)`, bottom 700. Height is `max(120, TextH + 32)`, growing upward.
    - Face: 104×104 at the box's top-left + 8. `FaceUV0 = (0.25, 0.02)`, `FaceUV1 = (0.75, 0.35)`: the portrait's head and shoulders.
    - Text: from `Face.Max.X + 16` to `Box.Max.X - 16`.
  - **HudKeepOut:**
    - Lane plus CALL words: `(W/2 - LANE_W/2, H - LANE_UP - LANE_H/2 - 30) .. (W/2 + LANE_W/2, H - LANE_UP + LANE_H/2)`, which is y `H-182..H-88`.
    - Judge word: `(W/2 - LANE_W/2 - 236, H - 138) .. (W/2 - LANE_W/2 - 16, H - 99)`.
    - Prompt: `(W/2 - 450, H - 40) .. (W/2 + 450, H - 10)`.
    - Objective: `(14, 14) .. (14 + min(W - 28, 820), 54)`.
  - **Wrap:** greedy fill at spaces; a word longer than `MaxW` gets a line of its own.

- [ ] **Step 4: Run the tests.**

  Run `Tools/build.ps1`, then `Tools/run.ps1 -Tests -Filter Bakunawa.Dialogue`. Expected: the 4 tests pass. A full `-Tests` run should still give `EXIT CODE: 0`.

- [ ] **Step 5: Commit.**

```bash
git add Source/Bakunawa/Dialogue.h Source/Bakunawa/Dialogue.cpp Source/Bakunawa/Tests/DialogueTests.cpp
git commit -m "Dialogue: page and corner layout, picture fit, page-turn guard, word wrap" -- Source/Bakunawa/Dialogue.h Source/Bakunawa/Dialogue.cpp Source/Bakunawa/Tests/DialogueTests.cpp
```

---

### Task 3: `FLinePlayer`, the line queue

**Files:**
- Modify: `Source/Bakunawa/Dialogue.h/.cpp`
- Test: `Source/Bakunawa/Tests/DialogueTests.cpp`

**Interfaces:**
- Produces, in `namespace Dialogue`:

```cpp
struct FShown
{
	bool bPage = false;      // a story page is up
	bool bCorner = false;    // a corner line is showing (never both)
	bool bFollows = false;   // this page opened within 0.1 s of the last one closing: the HUD skips the picture's fade
	FLine Line = { TEXT(""), TEXT(""), 0.0f };
	float T = 0.0f;          // seconds it has been up
};
struct FQueuedLine { FLine Line; double At = 0.0; };
struct FLinePlayer
{
	TArray<FQueuedLine> Queue;
	FShown Shown;
	void Add(const FLine& L, double Clock);           // At = Clock + L.NotBefore
	void Reset();                                     // drops the queue and closes a page; a corner line plays on
	bool SayNow(const FLine& L);                      // shows a corner line now if nothing is showing; false otherwise
	void Turn();                                      // closes the page (no-op without one)
	bool Tick(float Dt, double Clock, bool bAutoTurn);   // true on the tick a page opens
	bool PagesLeft() const;                           // a page is up or a page line is queued
	bool Busy() const;                                // anything showing or queued
};
```

Each `Tick`, in order:
1. `Shown.T += Dt`, and the time since the last page closed grows.
2. A corner line ends when `T >= Line.Secs`.
3. With `bAutoTurn`, a page turns when `T >= Line.Secs`.
4. If no page is up and `Queue[0].At <= Clock`:
   - A page line opens at once, ending any corner line. `T` starts at 0, and `bFollows` is set if a page closed less than 0.1 s ago.
   - A corner line starts only when no corner line is showing.

   At most one line starts per tick.

- [ ] **Step 1: Write the failing test `Bakunawa.Dialogue.LinePlayer`.** Tick at 1/60 s.
  - Two corner lines play one after the other: the first for its `Secs`, then the second.
  - A page with `bAutoTurn` false is still up after 100 s. `Turn()` closes it, and the next queued line starts on the next tick.
  - With `bAutoTurn` true, a 3.0 s page closes between 3.0 and 3.05 s.
  - A line with `NotBefore = 9`, added at Clock 0, has not started at Clock 8.9 and has started by 9.05.
  - `SayNow(corner)`, then `Reset()`, then `Add(page)`: the page opens on the next tick and `bCorner` is false.
  - `SayNow` returns false while a page is up.
  - `PagesLeft()` is true while a page line is queued or up, and false after the last `Turn()`. `Reset()` makes it false.
  - The 6 legend lines (`Story::Lines(EStep::Legend)`), each turned with `Turn()` as soon as it opens, show `Legend_1` … `Legend_6` in order. Pages 2–6 have `bFollows` true; page 1 has it false.
  - `Tick` returns true exactly on the tick each page opens, and false on every other tick.

- [ ] **Step 2: Run it to see it fail.** Expected: a compile error (no `FLinePlayer`).

- [ ] **Step 3: Implement `FLinePlayer` in `Dialogue.cpp`.**

- [ ] **Step 4: Run the tests.**

  Run `Tools/build.ps1`, then `Tools/run.ps1 -Tests -Filter Bakunawa.Dialogue`. Expected: all pass.

- [ ] **Step 5: Commit.**

```bash
git commit -m "Dialogue: the line player (pages wait to be turned, corner lines time out)" -- Source/Bakunawa/Dialogue.h Source/Bakunawa/Dialogue.cpp Source/Bakunawa/Tests/DialogueTests.cpp
```

---

### Task 4: The story pictures in the game

**Files:**
- Modify: `Tools/make_assets.py` (new `import_storyart()` after `import_logo()`, and a `("storyart", lambda: import_storyart())` entry in `STEPS` after `"logo"`)
- Modify: `.gitignore` (add `StoryArt/raw/`)
- Add: `StoryArt/*.png` (22 files), `docs/story-art-prompts.md`
- Test: `Source/Bakunawa/Tests/StoryTests.cpp`

**Interfaces:**
- Consumes: `Story::PicPath`, `Story::FacePath` (Task 1).
- Produces: 21 assets `/Game/Bakunawa/UI/Story/T_Story_<Name>`, where Name is every `StoryArt/*.png` except `Bakunawa_Sheet`.

- [ ] **Step 1: Write the failing test `Bakunawa.Story.Pictures`.**

  For every `EStoryPic` other than None, and for every `ELolaFace` other than None:
  - `LoadObject<UTexture2D>(nullptr, *Path)` is not null.
  - `LODGroup == TEXTUREGROUP_UI`, `MipGenSettings == TMGS_NoMipmaps`, `NeverStream`, `SRGB`.
  - Source size (`Tex->Source.GetSizeX()/GetSizeY()`, editor data): scenes are 1536×1024, portraits 1024×1536.

- [ ] **Step 2: Run it to see it fail.**

  Run `Tools/run.ps1 -Tests -Filter Bakunawa.Story.Pictures`. Expected: FAIL with null textures.

- [ ] **Step 3: Implement `import_storyart()`.**
  - The source is `StoryArt/` next to `Tools/`, every `*.png` except `Bakunawa_Sheet.png`.
  - The destination is `/Game/Bakunawa/UI/Story`, named `T_Story_<stem>`.
  - Import one `AssetImportTask` per file, exactly like `import_logo()`, with the same 4 properties, then `save_loaded_asset`.
  - Log one line per asset.
  - Add `StoryArt/raw/` to `.gitignore`.

- [ ] **Step 4: Import, then run the test.**
  - Run `Tools/run.ps1 -MakeAssets -Only storyart`. Expected: `Saved/Logs/BakunawaAssets.log` has 21 `imported /Game/Bakunawa/UI/Story/T_Story_...` lines.
  - Run `Tools/run.ps1 -Tests`. Expected: `EXIT CODE: 0`.

- [ ] **Step 5: Commit** the import step, the art, the prompts and the 21 `.uasset` files:

```bash
git add .gitignore Tools/make_assets.py StoryArt/*.png docs/story-art-prompts.md Content/Bakunawa/UI/Story Source/Bakunawa/Tests/StoryTests.cpp
git commit -m "Story pictures: StoryArt finals, the storyart import step, T_Story_* textures" -- .gitignore Tools/make_assets.py StoryArt docs/story-art-prompts.md Content/Bakunawa/UI/Story Source/Bakunawa/Tests/StoryTests.cpp
```

  Check that `git status` shows `StoryArt/raw/` as ignored and that nothing else was staged.

---

### Task 5: The HUD draws pages and corner lines

**Files:**
- Modify: `Source/Bakunawa/BakunawaHUD.h`, `Source/Bakunawa/BakunawaHUD.cpp`

This task only adds. The old subtitle and legend drawing stay until Task 6. Nothing sets `Shown` yet, so nothing new shows.

**Interfaces:**
- Consumes: `Dialogue::FShown`, the layout functions, `Wrap`, `RoughWidth`, `LinesHeight`, the `LANE_*` constants (Task 2); `Story::PicPath`, `FacePath`, `LegendPage`, `CardStep`, `CardTl`, `CardEn` (Task 1).
- Produces on `ABakunawaHUD`:
  - `Dialogue::FShown Shown;` (public). The game sets it every tick.
  - Private: `DrawPage(float W, float H)`, `DrawCorner(float W, float H)`, `UTexture2D* StoryTexture(const FString& Path)`, cached in `UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> StoryTex` and loaded once (a missing texture is cached as null).
  - `Text(...)` gains a trailing `bool bOutline = true`.
  - `float TextWrapped(const FString& S, float X, float Y, float W, float Size, const FLinearColor& Col, float Alpha, bool bOutline)` returns the height used. It measures with the Slate font measure that `Text` uses, in design units, falling back to `Dialogue::RoughWidth`.

- [ ] **Step 1: Replace the file-level `LANE_W` / `LANE_H` with `Dialogue::LANE_W` / `LANE_H`, and the lane's `H - 120` with `H - Dialogue::LANE_UP`.** No visible change.

- [ ] **Step 2: Draw a page.** In `DrawHUD`, right after the menu branch and before the judge/banner/pop countdown, add `if (Shown.bPage) { DrawPage(W, H); return; }`. Returning before the countdown means a banner raised on the page's frame (the Rise banner) shows after the page.

  `DrawPage` draws, in order:
  1. **Picture.** Near-black over the screen, then the picture from `FitPicture`. Use `FCanvasTileItem` with UV0/UV1 and `SE_BLEND_Translucent`; alpha is `bFollows ? 1 : clamp(T / FADE_IN)`. When `Dest` is narrower than the screen, add a 120-unit fade from the picture's edges into the dark strips (e.g. 24 rects of rising alpha).
  2. **Dark band.** A soft dark gradient behind the box.
  3. **Header.**
     - Narrator page (`Face == None`): `CardTl(CardStep(Pic))` at size 72 and `CardEn` at size 28, top centre, outlined white.
     - Legend page (`LegendPage(Pic) > 0`): "Ang Alamat ng Bakunawa · The Legend of the Bakunawa" small at the top centre.
  4. **Portrait.** `FacePath(Face)`, UV (0,0)..`PortraitUV1`, in the layout's `Portrait` box.
  5. **Box.** Cream fill (0.96, 0.91, 0.80) with a dark brown frame (0.30, 0.18, 0.10) 4 thick.
  6. **Ribbon.** Dark red (0.55, 0.10, 0.08) reading "LOLA" in cream. Not on narrator pages.
  7. **Text.** Tagalog at `PAGE_TL`, then English at `PAGE_EN`, wrapped at `Text` width, dark brown, `bOutline = false`. The box height comes from `LinesHeight` of the wrapped counts.
  8. **Arrow.** "▶", or a `Tri`, once `T >= ARROW_AFTER`, bobbing 4 units at about 4 rad/s. A legend page also shows "n / 6" left of it.

  The box, text and portrait fade in with `clamp(T / FADE_IN)`. These colours and sizes are starting values.

- [ ] **Step 3: Draw a corner line.** In `DrawStory`, add `if (Shown.bCorner) DrawCorner(W, H);`.

  `DrawCorner` draws the cream box, the face crop (`FaceUV0..FaceUV1` of `FacePath(Face)`) in a brown-framed square, and Tagalog at `CORNER_TL` with English at `CORNER_EN`, wrapped.

  Alpha is `clamp(T / 0.2) * clamp((Secs - T) / 0.3)`.

- [ ] **Step 4: Build and run the tests.**

  Run `Tools/build.ps1`, then `Tools/run.ps1 -Tests`. Expected: `EXIT CODE: 0`. A normal `Tools/run.ps1 -Sim story` still prints `CHAPTER DONE`; nothing has changed yet.

- [ ] **Step 5: Commit.**

```bash
git commit -m "HUD: story pages and corner lines drawn from the game's FShown" -- Source/Bakunawa/BakunawaHUD.h Source/Bakunawa/BakunawaHUD.cpp
```

---

### Task 6: The game plays Lola's lines through the line player

**Files:**
- Modify: `Source/Bakunawa/Story.h/.cpp` (`FStory` waits for pages; removals)
- Modify: `Source/Bakunawa/BakunawaGame.h`, `Source/Bakunawa/BakunawaGame_Story.cpp`
- Modify: `Source/Bakunawa/BakunawaPlayerController.h/.cpp`
- Modify: `Source/Bakunawa/BakunawaHUD.h/.cpp` (old subtitle and legend removed)
- Test: `Source/Bakunawa/Tests/StoryTests.cpp`, `Source/Bakunawa/Tests/DialogueTests.cpp`

**Interfaces:**
- Consumes: `FLinePlayer`, `FShown`, `FPageInput`, `TurnsPage` (Tasks 2–3); `MissLine`, `NightLine` (Task 1); `ABakunawaHUD::Shown` (Task 5).
- Produces:
  - `FStoryIn::bPagesRead` (default `false`), which replaces `bSkip`.
  - On `ABakunawaGame`:
    - `Dialogue::FLinePlayer Lines;`, which replaces `TArray<FLine> LineQ`.
    - `bool PageUp() const` (`Lines.Shown.bPage`).
    - `void TurnPage()`.
    - `bool AutoTurnPages() const` (`!Sim.IsEmpty() || !FApp::CanEverRender()`).
    - `uint32 ShotPics = 0;` and `void ShootPages()`.
  - On the controller: `Dialogue::FPageInput PageIn;`.
- Removed:
  - `Story::CARD_SECS`, `LEGEND_SECS`, `LEGEND_SKIP_AFTER`, `LegendSkipped`, `FStoryIn::bSkip`.
  - `ABakunawaGame::bSkipPressed`, `LineQ`.
  - `ABakunawaHUD::Say`, `IsSaying`, `SubTl/SubEn/SubT/SubDur`, `LegendT`, `DrawLegend`, and the subtitle drawing.
  - `ShowCard` and the card drawing stay for the unlock card only.

- [ ] **Step 1: Rewrite the tests.**
  - **`Bakunawa.Story.Director`:**
    - For every step before Done, with every task met: `bPagesRead = false` never moves on, even after `Tick(100)`.
    - With `bPagesRead = true`:
      - The cards and the legend move on at the first tick.
      - The task steps still wait while their own condition is short (the existing `Short` cases).
      - The shadow waits until `SHADOW_SECS`.
    - A whole day with everything met and pages read passes every step once, with fixed waits ≤ `SHADOW_SECS + 1`.
  - **`Bakunawa.Story.Lines`:** delete the legend-fills-`LEGEND_SECS` check.
  - **`Bakunawa.Story.ReviewFixes`:** delete the 4 `LegendSkipped` asserts (now covered by `Dialogue.PageTurn`) and keep the bamboo asserts.
  - **`Bakunawa.Dialogue.PageTurn`:** add the controller's case. A press added on a frame with no page up still sets `LastBeatAt`, so a click 0.3 s later on a new page is blocked.

- [ ] **Step 2: Build and see it fail.**

  Run `Tools/build.ps1`. Expected: a compile error on `bPagesRead`.

- [ ] **Step 3: `FStory::Tick`.**
  - Cards and legend: `bDone = In.bPagesRead`.
  - Shadow: `StepT >= SHADOW_SECS && In.bPagesRead`.
  - Every other step: its current condition `&& In.bPagesRead`.
  - Delete the removed constants and functions.
  - Check that `Story::ShadowSeg(T, I)` stays sensible for `T > SHADOW_SECS`, since the step can now last longer. Clamp `T` there if it does not.

- [ ] **Step 4: Game wiring in `BakunawaGame_Story.cpp`.**
  - **`EnterStep`:** `Lines.Reset()`, then `Lines.Add(L, Clock)` for each `Story::Lines(S)`. No `ShowCard`.
  - **`TickDay`:**
    1. `Lines.Tick(Dt, Clock, AutoTurnPages())`.
    2. The story sim's legend shortcut, unchanged in condition (`sim && Shots empty && Legend && StepT > 2 && Lines.PagesLeft()`), becomes `Lines.Reset()`.
    3. `DayIn.bPagesRead = !Lines.PagesLeft()`.
    4. `Day.Tick`, as today.
    5. Delete the old `LineQ` pop.
    6. `H->Shown = Lines.Shown`.
    7. `ShootPages()`.
  - **`StoryPull`'s miss:** `Lines.SayNow(Story::MissLine())`, keeping the `bMissSaid` once-only flag.
  - **`DayHud`:** drop `LegendT`.
  - **`InputLocked()`:** true whenever `PageUp()`, in any mode, plus the existing day steps.
  - **`NightTip`:** `Lines.Add(Story::NightLine(T, NightsLost), Clock)`.
  - **`BeginNightWin`:** `Lines.Reset()`, then `Add(Tip(Win1/2/3), Clock)`. Win2 and Win3 carry `WIN_PAGES_AT`.
  - **`TickNight`:** `Lines.Tick(Dt, Clock, AutoTurnPages())`, `H->Shown = Lines.Shown`, `ShootPages()`. The unlock card waits for `bOver && !Lines.Busy()`.
  - **`TurnPage()`:** `Lines.Turn()` plus `UE_LOG(LogBakunawa, Display, TEXT("story: page turned"))`.
  - **When a page opens** (`Lines.Tick` returns true, in both ticks): log `story: page <PicName>`.
  - **`ShootPages()`:** with `ShotDir` set, a page up for ≥ 1.0 s, and its picture's bit clear in `ShotPics`, set the bit and `Capture("page_<PicName>.png")`.

- [ ] **Step 5: The controller.**
  - Pre-processor:
    - J/K: `P->PageIn.Add(EPress::Beat, Now)` next to `HitPresses.Add`.
    - A left click when not in the menu or awaiting the menu: `P->PageIn.Add(EPress::Click, Now)` before the existing captured/free branches. Those stay as they are, so a free click still takes the mouse back.
  - `PlayerTick`, once per frame after the menu block:
    - `const bool bTurn = G && G->PageUp() && PageIn.TakeTurn(G->Lines.Shown.T, WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::Enter));`
    - Then `PageIn.Presses.Reset()`. This must happen on every path, so it goes before the first early return.
    - Order matters for Review Focus 4: the click reaches `PageIn` before the captured/free branches, and `HitPresses` is reset on every page frame. A page click therefore never becomes a hit later.
  - After the Player check, if `G->PageUp()`:
    - If `bTurn`, call `G->TurnPage()`.
    - Zero `MoveInput` and `MouseDelta`, reset `HitPresses`, return.
  - Delete the legend-skip block (`Story::LegendSkipped`, `bSkipPressed`).

- [ ] **Step 6: HUD removals** (listed under Interfaces). `TickStory` keeps counting `CardT`.

- [ ] **Step 7: Build, test and run the story sim.**
  - `Tools/build.ps1`, then `Tools/run.ps1 -Tests` → `EXIT CODE: 0`.
  - `Tools/run.ps1 -Sim story` → `SIM RESULT sim=story CHAPTER DONE ... nights=1`.
  - The run's log has `story: page` lines in this order: Card_Umaga, Beat_PullBangka ×3, Legend_1_SevenMoons (then the sim's shortcut), Card_Hapon, Beat_Caloy ×2, Beat_Shadow ×2, Card_Takipsilim. At night: Night_Eclipse, Night_Win ×2.

- [ ] **Step 8: First look.**
  - Run `Tools/run.ps1 -Sim story -Shots "600" -ShotDir D:/BakunawaCheck/dialogue_169`.
  - Expected: one `page_<Name>.png` per picture, 14 in a won chapter (`Night_Lose` comes from the lost run in Task 8), plus `shot_end_*`.
  - Open 3 of them (a card, a Lola page, a legend page) and check: the picture is whole, the portrait is cut at the bottom, the text sits inside the box, and the arrow shows.

- [ ] **Step 9: Commit.**

```bash
git commit -m "Chapter 0 plays Lola's lines as story pages and corner lines" -- Source/Bakunawa/Story.h Source/Bakunawa/Story.cpp Source/Bakunawa/BakunawaGame.h Source/Bakunawa/BakunawaGame_Story.cpp Source/Bakunawa/BakunawaPlayerController.h Source/Bakunawa/BakunawaPlayerController.cpp Source/Bakunawa/BakunawaHUD.h Source/Bakunawa/BakunawaHUD.cpp Source/Bakunawa/Tests/StoryTests.cpp Source/Bakunawa/Tests/DialogueTests.cpp
```

---

### Task 7: The night stands still behind a page; Lost page; R carries the night count

**Files:**
- Modify: `Source/Bakunawa/BakunawaGame.cpp` (`Tick`, `RunState`'s Lost branch, `End`, `Restart`), `Source/Bakunawa/BakunawaGame_Story.cpp` (`TickNight`), `Source/Bakunawa/BakunawaGame.h`

**Interfaces:**
- Consumes: `Lines`, `PageUp()` (Task 6); `NightLine`, `NightsForRetry`, `RetryOptions`, `FTips::Told` (Task 1).
- Produces on `ABakunawaGame`:
  - `void HoldMatch(bool bHold)` with a `bool bHeld = false;` member.
  - `FString PendingEnd;`
  - `void EndScreen(const FString& Title)`: the old body of `End()` after the won-night branch.

- [ ] **Step 1: Hold the night.** In `Tick`:
  - `const bool bHold = Mode == EPlayMode::Night && PageUp();`
  - `Clock` and `StateT` advance only when `!bHold`.
  - `HoldMatch(bHold)`: when the value changes, set `CustomTimeDilation` to 0 or 1 on `Serpent` and every `AKid` in `Kids`.
  - In the match path, before `UpdateBeat()`: `if (bHold) { UpdateLook(Dt); TickNight(Dt); Automation(); return; }`.
  - Because `Clock` stands still, no drum beats pile up for when the page closes.
  - Log the hold: on each change, `story: hold %d (eaten %.3f, state t %.2f)`.

- [ ] **Step 2: The Lost page comes before the stats screen.**
  - `RunState`'s Lost branch no longer calls `NightTip(ETip::Lost)` (`BakunawaGame.cpp:1055`). The banner stays.
  - `End(Title)` for `Mode == Night && !bNightWon`:
    - `bOver = true`, `H->Prompt.Empty()`, `PendingEnd = Title`.
    - `Lines.Reset()`, then `Lines.Add(Story::NightLine(ETip::Lost, NightsLost), Clock)`.
    - Return.
  - Move the rest of today's body into `EndScreen(Title)`.
  - `TickNight`: `if (!PendingEnd.IsEmpty() && !Lines.PagesLeft()) { const FString T = PendingEnd; PendingEnd.Empty(); EndScreen(T); }`.

- [ ] **Step 3: R carries the count.** `Restart()` for `Mode == Night` calls `Go(EPlayMode::Night, Story::RetryOptions(StoryDaySecs, Story::NightsForRetry(NightsLost, Tips.Told(ETip::Rise))))`. Other modes are unchanged.

- [ ] **Step 4: Build and test.** `Tools/build.ps1`, then `Tools/run.ps1 -Tests` → `EXIT CODE: 0`.

- [ ] **Step 5: Win run.**
  - `Tools/run.ps1 -Sim story` → `CHAPTER DONE ... nights=1`.
  - In the log, `story: page Night_Eclipse` appears once. Around it, two `story: hold` lines show the same `eaten` and `state t`.
  - The Rise banner showing after the page is checked on screen in Task 8 (`shot_009.png`).

- [ ] **Step 6: Lost run.**
  - `Tools/run.ps1 -Sim story -Extra "-mode=night -storyidle"` → `SIM RESULT sim=story CHAPTER FAILED ... nights=3`. It finishes and does not hang.
  - The log shows `story: page Night_Eclipse` on the first night only, and `story: page Night_Lose` on each of the 3 nights, each before its `story: night N lost` line.

- [ ] **Step 7: Match sims unchanged.**
  - Run `Tools/run.ps1 -Sim good`, then `-Sim ok`, then `-Sim none` (one at a time).
  - Expected: no `story: page` lines, and results in line with `docs/sim-reference.md`: good and ok save the moon, none loses.

- [ ] **Step 8: Commit.**

```bash
git commit -m "Night pages hold the match still; the Lost page comes before the stats; R carries the night count" -- Source/Bakunawa/BakunawaGame.h Source/Bakunawa/BakunawaGame.cpp Source/Bakunawa/BakunawaGame_Story.cpp
```

---

### Task 8: Look pass on shots, then Windows and web builds

**Files:**
- Modify (tuning only): `Source/Bakunawa/Dialogue.h/.cpp` constants, `Source/Bakunawa/BakunawaHUD.cpp` colours

- [ ] **Step 1: Shots at three aspects.** For each of 1600×900, 1200×900 and 1800×900, run `Tools/run.ps1 -Sim story -Shots "9,11,600" -ResX <x> -ResY 900 -ShotDir D:/BakunawaCheck/dialogue_<x>`.
  - Each run gives the 14 page shots plus `shot_end_*`.
  - The shot list restarts with each level, so the night's `shot_009.png` and `shot_011.png` fall just after the Rise page: the night clock stands still while the page is up, and the Rise comes at `WARMUP_TIME` 8 s.
  - The pending 600 keeps the run going until the chapter ends.

- [ ] **Step 2: Lost page and corner line.**
  - Lost page: `Tools/run.ps1 -Sim story -Shots "600" -Extra "-mode=night -storyidle" -ShotDir D:/BakunawaCheck/dialogue_lost`.
  - Corner line next to the lane: `Tools/run.ps1 -Sim story -Shots "3,6,9" -Extra "-storystep=6" -ShotDir D:/BakunawaCheck/dialogue_corner`. Step 6 is DrumAlong.
  - Expected: `page_Night_Lose.png`, and one shot with the corner box above the lane.

- [ ] **Step 3: Grill every shot and tune.** Check each against the spec's section 3 and 4 lists:
  - The picture is whole in its 16:9 band, with dark sides at 2:1.
  - Portrait cut near the knees, the right face per line, the ribbon on the box edge.
  - Text inside the box, with no outline on cream.
  - The arrow, and "n / 6" on legend pages.
  - Narrator pages show the word and its English at the top.
  - The corner box is clear of the lane, judge word and objective.
  - The Rise banner shows after the page.

  Tune the constants, rebuild, and re-shoot the aspects that changed. Then run `Tools/run.ps1 -Tests` → `EXIT CODE: 0`, since the layout tests guard the tuning.

- [ ] **Step 4: Windows ZIP.**
  - Run `Tools/package.ps1` → `Dist\Bakunawa-Win64.zip` (baseline 481.9 MB).
  - Run the packaged story sim once if the script offers it. Otherwise check that the packaged exe opens to the menu.

- [ ] **Step 5: Web build.**
  - Run `Tools/package_web.ps1`. This is a full cook, because the content changed.
  - Compare `Dist\Web\Wasm\Bakunawa\Content\Paks\Bakunawa-Wasm.ucas` with the baseline of 149,622,864 bytes. If it grew by more than 25 MB, set `max_texture_size` 1280 on the 15 scenes in `import_storyart()`, re-import, and repackage.
  - Run the boot check with webrun (`--fixture boot`). Expected: PASS.

- [ ] **Step 6: Commit the tuning.**

```bash
git commit -m "Story dialogue: look tuned on shots (16:9, 4:3, 2:1)" -- Source/Bakunawa/Dialogue.h Source/Bakunawa/Dialogue.cpp Source/Bakunawa/BakunawaHUD.cpp Tools/make_assets.py
```

- [ ] **Step 7: Hand over to the user.**
  - Refresh the tunnel copy: stop this session's `serve.py`, copy `Dist\Web\Wasm` to `D:\BakunawaCheck\web`, and restart it with the same `--allow-host`.
  - Remake `Dist\Bakunawa-Web-itch.zip` with the scratchpad's `make_itch_zip.py`.
  - Send the user the play link and the shots. The user plays the chapter.
  - Ask them to try Review Focus 4 by hand: on a page, press Esc and then click. The page should turn once its arrow shows, the mouse should be captured again, and no hit should register.
  - Ask before any push.
