# Storybook dialogue for Chapter 0: design

Date: 2026-12-15. Branch base: `look-pass-5` (1faaf9e). Game: Bakunawa (UE 5.9 C++, Tripo "Chapter Zero" jam).

## Intent

The user wants Chapter 0 ("Ang Ikapitong Buwan", Lola's story) to look and read like a storybook visual novel. They
showed screenshots of a game they like and asked for its layout: a painted picture behind, the speaker's portrait
cut out at the bottom left with a name ribbon, and a big cream dialogue box with a continue arrow. We copy only that
layout and those genre conventions. We copy none of that game's art, names or look.

Today Lola's lines are small dark subtitles that change by themselves after 3–4 s, often while you play. The three
time-of-day cards are black screens with one word, and the legend is a 24-second shadow-puppet animation drawn in
code. The 22 story pictures for the new look now exist in `StoryArt/` (made in ChatGPT, prompts in
`docs/story-art-prompts.md`).

What success looks like: a judge playing Chapter 0 sees painted story pages at the big moments, reads Lola's words
at their own pace there, and is never stopped mid-play by a page.

## Goals

1. **Story pages**: at the chapter's big moments, the game stops and shows a full-screen painted picture, Lola's
   portrait bottom left with a name ribbon, and her line in a big cream box. Space, Enter or a click turns the page.
2. **Corner lines**: every other line of Lola's (said while you play) shows in a smaller cream box with her face at
   the bottom left. These lines still change by themselves, so play never stops.
3. **One face per line**: each line names which of Lola's 6 portraits shows with it.
4. The legend becomes **6 painted pages**, one per line, replacing the shadow-puppet animation.
5. The chapter still finishes headless (`Tools/run.ps1 -Sim story` → `CHAPTER DONE`), and all tests pass.
6. Windows and web builds show the pictures. The web download grows by about 20 MB at most.

## Non-goals

- No change to Lola's words (other than which kind of line each one is), the step order or the rhythm rules.
- No typewriter text reveal, no animated portraits, no voice, no new font.
- No dialogue in Bantay Buwan (the match), which has no Lola.
- No portraits for Ana, Ben, Caloy or Lolo (only Lola talks). `Bakunawa_Sheet.png` is a design reference and is not
  shown in the game.
- The unlock card ("Bantay Buwan — bukas na!") and the end-of-night stats screen keep their current look.

## Anti-goals

- A click or a J / K press meant for the beat must never skip a page the player has not seen.
- A page must never stop play in the middle of a rhythm task, and a corner line must never cover the rhythm lane,
  the judge word, the click prompt or the objective.
- A headless run (`-nullrhi`, sims, shot runs) must never wait forever on a page.
- The night's match must not run on behind a page (the serpent cannot eat the moon while you read).

## Constraints

- The whole HUD is drawn on the UE Canvas in `ABakunawaHUD` (`BakunawaHUD.cpp`); the project has no UMG. Layout is
  in design units: `DESIGN_H` = 900 high, the width follows the window's aspect (`Menu.h`).
- Existing HUD positions (design units): the rhythm lane is bottom centre, 560 wide, its bar y 748–812 and THE CALL's words above it, so
  y 718–812 in all (`H-182..H-88`); the
  judge word is left of the lane at y `H-138`; the click prompt is centred at `H-40`; the objective bar is top left
  (14..834 × 14..54); banners and pops are centred at y 150 and 196; THE CALL's boxes are centred at y 200.
- Story data is pure and tested (`Story.h` / `Story.cpp`, `Tests/StoryTests.cpp`); the game (`BakunawaGame_Story.cpp`)
  plays lines from a queue (`LineQ`) through `ABakunawaHUD::Say`, one after another.
- Input goes through a Slate pre-processor (`BakunawaPlayerController.cpp`): left clicks while the mouse is captured
  and J / K are both beat hits (`HitPresses`); Space / Enter are read with `WasInputKeyJustPressed`.
- Existing test rules on lines stay: each line ≤ 90 characters per language, 2.5–6 s; no line contains "sabay".
- Pictures load like the title logo: imported by `Tools/make_assets.py` (step `logo`), loaded with `LoadObject` by
  path; everything under `/Game/Bakunawa` is always cooked (`Config/DefaultGame.ini`).
- Scenes are 1536×1024 (3:2), with the important content inside the middle 16:9 band. Portraits are 1024×1536
  transparent PNGs, full body.
- Ships to Windows (`Tools/package.ps1`) and the web (`Tools/package_web.ps1`, about 232 MB today).

## Approaches

| | How | Trade-off |
|---|---|---|
| **A. Canvas, in the existing HUD** (chosen) | Draw pictures with `FCanvasTileItem`, boxes and text with the HUD's `Rect` / `Frame` / `Text` helpers; layout as pure functions | Matches the menu, cards, lane and legend; nothing new on the web; layout testable like `Menu::Rect`. Needs a small word-wrap helper |
| B. UMG widgets | Widget blueprints or C++ `UUserWidget`s | Text wrapping and layout for free, but a second UI system beside the canvas, editor-made assets, harder to test headless |
| C. Slate in C++ | An `SCompoundWidget` overlay | Code-only and wraps text, but still a second UI system layered over the canvas, more code |

The user picked the pause behaviour (story pages stop the game, play-time lines do not) and approved A.

## The design

### 1. Which line is which (the user approved this table)

| When | Kind | Picture | Lola's face | Lines |
|---|---|---|---|---|
| Morning card | page | `Card_Umaga` | none (narrator) | the card's line |
| Find Lola | corner | — | Smile | "Apo! Dito ako…" |
| Start of the boat pull | page ×3 | `Beat_PullBangka` | Determined | the 3 `PULL_BANGKA` lines |
| Missed beat at the boat | corner | — | Smile | "Sa kumpas, apo!…" |
| The legend | page ×6 | `Legend_1_SevenMoons` … `Legend_6_SpatOut`, one per line in order | Legend | the 6 `LEGEND` lines |
| Afternoon card | page | `Card_Hapon` | none (narrator) | the card's line |
| Take the pot, drum, bell, wake, torch | corner | — | Determined (take pot), Smile (drum, bell, wake), Alarmed (torch) | their lines |
| Caloy falls in | page ×2 | `Beat_Caloy` | Alarmed | the 2 `PULL_CALOY` lines |
| The shadow passes | corner | — | Alarmed | `SHADOW` line 1 ("Sandali…"), at the step's start |
| After the shadow has passed | page ×2 | `Beat_Shadow` | Alarmed, then Determined | `SHADOW` lines 2–3, once the shadow's 9 s are over |
| Dusk card | page | `Card_Takipsilim` | none (narrator) | the card's line |
| The serpent rises (first night only) | page | `Night_Eclipse` | Alarmed | tip `Rise` |
| The serpent rises (a retried night) | corner | — | Alarmed | tip `Rise` |
| Night warnings | corner | — | Alarmed (slam, tongue), Determined (roar, call) | tips `Slam`, `Tongue`, `Roar`, `Call` |
| The moon is spat out | corner | — | Joy | tip `Win1`, during the camera's tilt |
| After the moon's spots have faded in | page ×2 | `Night_Win` | Legend, then Smile | tips `Win2`, `Win3` |
| A lost night | page | `Night_Lose` | Sad | tip `Lost`, shown when the night ends (before the stats screen), not when the moon is swallowed |

Narrator pages show no portrait and no name ribbon; the card's big word and its English ("Umaga · Morning") sit at
the top centre of the picture.

### 2. The data (pure, in `Story.h` / `Story.cpp`)

Each `FLine` gains: its kind (page or corner), its face (one of the 6 portraits, or none for the narrator), its
picture (pages only), and an optional "not before" time in seconds from the step's start (used by the shadow's pages,
and by the win pages counted from the spit). Lookups give a picture's and a face's asset path. The tables in
`Story.cpp` carry this per line, as in the table above. Every rule in section 1 must be readable from these tables
alone, so the tests can check them.

### 3. Story pages

- **Look** (design units; the builder tunes the numbers against screenshots):
  - The picture covers the whole screen (scaled to cover, cropped evenly by UVs: top and bottom at 16:9, the sides
    at 4:3). A soft dark band behind the box keeps the text readable.
  - **Never crop into the middle 16:9 band** *(builder check; my call)*: on windows wider than 16:9 (a maximised
    browser is often about 2:1, ultrawide 21:9), the picture is scaled so the whole band fits the screen's height,
    and the strips left at the sides are filled dark (fading from the picture's edge into near-black). The moons,
    the serpent's arc and the faces stay whole at every aspect.
  - The cream box runs along the bottom, from about x 300 to the right edge minus 40, about 180 high, with a dark
    brown frame.
  - Lola's portrait stands at the bottom left, about 600 high, cut off below the knees by the screen's bottom edge,
    in front of the box's left end.
  - A dark red name ribbon reading "LOLA" sits on the box's top-left corner.
  - Tagalog line big, English under it smaller, both word-wrapped inside the box (as today: Tagalog first).
  - The legend's pages carry "Ang Alamat ng Bakunawa · The Legend of the Bakunawa" small at the top and "3 / 6" by
    the arrow.
  - A page fades in over about 0.3 s; the continue arrow (▶) shows after 0.8 s and bobs.
- **Turning the page**: Space, Enter or a left click, whether or not the mouse is captured, but only once the arrow
  shows (0.8 s after the page opened). Earlier presses are dropped, not saved. J and K never turn a page. The press
  that turns a page does nothing else (no jump, no hit, no recapture side effects beyond taking the mouse back).
- **Beat clicks never turn pages** *(builder check; my call)*: the drum is at 96 BPM (a beat every 0.625 s), and the
  legend opens on the same frame as the 4th good pull. So a left click also needs a quiet gap: it turns the page
  only if no click and no J / K press came in the 0.8 s before it. A player still clicking along on the beat never
  turns a page. One deliberate click after a pause does. Space and Enter are not beat keys and need only the 0.8 s
  from the page opening. This keeps the final review's fix (12e1688: "the hit keys never skip the legend") and its
  test.
- **What stops**: while a page is up, the player cannot move or hit, and the story step cannot end. In the day, the
  world behind keeps idling. At night, the match stands still: its state timers, the serpent, hazards, bots and the
  eclipse clock do not advance (the drum may keep playing).
- **Headless runs** (sims, `-nullrhi`, shot runs): a page turns by itself after its line's seconds. The story sim's
  existing legend shortcut (skip after 2 s) skips all 6 legend pages.

### 4. Corner lines

- A cream box about 620 × 120 at the bottom left, above the lane's height (about y 570–700), with Lola's head and
  shoulders (the top of her portrait) in a small frame at its left end. Tagalog big, English small, word-wrapped.
- They play as subtitles do today: one after another from the queue, each for its seconds, fading in and out.
- A test checks the corner box never overlaps the lane, the judge word, the prompt or the objective bar at 16:9,
  4:3 and 21:9.

### 5. The story director

- The line queue plays in order. A page line opens a page and waits for it to be turned; a corner line plays as a
  subtitle. A line with a "not before" time waits until then.
- A day step can only end once all of its page lines have been read (`FStory` gets that as an input, so the existing
  director tests can cover it). The cards end when their page is turned (the old 3 s timer goes). The legend ends
  when its last page is turned (the old 24 s timer and its skip key go).
- At night: the `Rise` tip is a page on the first night only; `Win2` and `Win3` wait for the moon's spots
  (`SPOTS_FROM + SPOTS_SECS` after the spit); the `Lost` page opens when a lost chapter night ends, and the stats
  screen comes after it is turned. The unlock card waits until no page is up.
- *(builder check; my calls)*:
  - "First night" means the first try of the night in this play-through. Today only sims count lost nights
    (`NightsLost`); a player's R restart must carry the count too, so the Rise page does not come back on every
    retry.
  - A page that opens while a corner line is showing ends that corner line.
  - The "Bakunawa rises" banner is raised when the first-night page is turned, not behind it.

### 6. Pictures in the game

- A new `storyart` step in `Tools/make_assets.py` imports the 21 shown PNGs from `StoryArt/` into
  `/Game/Bakunawa/UI/Story/` as `T_Story_<Name>`: UI texture group, no mips, never streamed, sRGB. Scenes have no
  alpha; portraits keep theirs.
- Expected cost: about 12 MB for the 15 scenes and 9 MB for the 6 portraits before pak compression. If the web
  build grows by more than about 25 MB, the scenes are imported at 1280 wide instead.
- `StoryArt/raw/` (the ChatGPT originals) stays out of git; the 22 finals in `StoryArt/` (57 MB) are committed as
  the import's source, like `docs/brand/bakunawa-logo.png` is for the logo.

### 7. Removed

The legend's shadow-puppet drawing (`DrawLegend`, `LegendT`), its skip rule (`LegendSkipped`, `LEGEND_SKIP_AFTER`),
`LEGEND_SECS`, and the black-screen card drawing for the three time-of-day cards. Tests that check those are
replaced by tests of the new rules.

## Tests and checks

- Pure tests (in `StoryTests.cpp` or a new file):
  - Every line has a kind and a face rule as in the table, and every page line has a picture.
  - The legend has 6 pages with the 6 legend pictures in order.
  - Every picture and face maps to an asset path under `/Game/Bakunawa/UI/Story/`.
  - The page layout stays on screen, and the corner box clears the lane, judge word, prompt and objective, at
    16:9, 4:3 and 21:9.
  - The page-turn guard: a press before 0.8 s does nothing, a press after turns the page, J / K never do.
  - The 96 BPM case: clicks every 0.625 s from the moment a page opens never turn it; one click after a 0.8 s pause
    does.
  - The picture's fit: at 16:9, 4:3, 2:1 and 21:9 the middle 16:9 band is never cropped.
  - `FStory` does not end a step while its pages are unread.
- In-editor test: every story texture loads.
- `Tools/run.ps1 -Tests` all pass; `Tools/run.ps1 -Sim story` reports `CHAPTER DONE`; the match sims are unchanged.
- Screenshots (shot runs, `-storystep=N`) of: a narrator card page, a Lola page, a legend page, a corner line next to
  the rhythm lane, the first-night page, the win page and the lost page. Look at each at 16:9, one narrow window and
  one wide (2:1) window.
- Windows ZIP and web build, then the user plays the chapter.

## Left to the builder

Exact sizes, colours, font sizes and fade times (tuned on screenshots); the word-wrap method (the engine's canvas
word wrapper or a small helper); how the night's freeze is wired into `Tick`; file and function names; whether the
layout lives in a new `Dialogue.h` or in `Story.h`.
