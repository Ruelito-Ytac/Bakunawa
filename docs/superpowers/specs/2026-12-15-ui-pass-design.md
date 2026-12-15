# UI pass: "Genshin clarity, Filipino materials"

Approved direction (user, 2026-12-15). Mockups: `.superpowers/brainstorm/4563-1797345059/content/hud-v1.html`, `settings-v1.html`
(screenshots of real game frames with the planned UI drawn over them).

## Why

The user wants Bakunawa to look professional and "industry standard" for its jam entry (Tripo "Chapter Zero" jam, submit
January 2027). Their quality reference is Genshin Impact. Today every piece of UI is drawn from flat rectangles, triangles
and the engine's Roboto font. Only the logo and the story pictures are real art. The user called out three things:
- the quest marker and its edge arrow;
- the rhythm lane ("it became worse" after the wood restyle);
- no controller support.

They asked for UI art made in their ChatGPT, checked hard ("grilled") and regenerated until it passes.

## Goals

- Every on-screen element gets real art in one consistent style. The style takes Genshin's clarity (thin gold lines,
  dark see-through panels, little text, clean hierarchy) and builds it from Filipino materials: capiz shell, banig weave,
  narra wood, brass, and the sun rays from the logo.
- The layout from the mockups (below), which the user approved.
- Three rhythm-lane styles (A banig weave, the default; B carved narra wood; C night glass), picked in a new Settings screen.
- A Settings screen and a Pause menu, with choices saved between runs.
- Full controller play. Button prompts switch automatically to whichever device the player used last.
- A loading cover on the web page that matches the new look.
- A "grill" loop at two levels: every ChatGPT asset before it is used, and the finished screens from game screenshots.

## Non-goals

- No new gameplay. Timing, rules and balance stay as they are (the phase 2 balance retune is separate).
- No UMG rewrite (see Approaches).
- No new story lines. Lola's lines stay the same. Only new short labels are added: tracker titles, Settings and Pause.
- No PlayStation-specific glyphs. Controller prompts use the Xbox layout (A/B/X/Y, LT/RT), which the web's standard
  gamepad mapping also reports.

## Anti-goals (fails even if it "works")

- Copying Genshin's actual art (icons, frames, fonts, menu layouts pixel-for-pixel). Ours must be original.
- Text baked into images. All words are drawn by the game, so Tagalog and English stay editable and sharp.
- Losing readability: anything a player must read in play (lane, judge word, prompts, warnings) must read on bright
  day sand and on the dark night beach.
- Breaking the beat: the lane's circles must keep sliding by `Rhythm::LanePos` with `InputShift()`, so
  `Bakunawa.Logic.LaneMatchesJudge` still holds.
- A web build too big for itch (any single file at or above 200 MB). Today the largest file is the 165.9 MB ucas.

## Constraints

- The HUD is a Canvas HUD (`ABakunawaHUD`, about 860 lines). The title menu is `Menu.*`; story pages and corner lines are
  `Dialogue.*`. Text is drawn by `ABakunawaHUD::Text`.
- Design space: the HUD scales to `DESIGN_H = 900` high, with width following the window's aspect.
- The web build (UE 5.9 Wasm) reads gamepads through the browser's standard mapping as XInput keys
  (`Engine/Platforms/Wasm/.../WasmGamepad.*`).
- On the web, the browser takes Esc first to release pointer lock. Losing pointer lock must also open Pause.
- Movement and look are gated on mouse capture today (`bFocus = IsMouseCaptured()` in
  `BakunawaPlayerController.cpp`). Controller input must work without the mouse being captured.
- Night pause can reuse `HoldMatch` (story pages already hold the match: no clock, no beats).
- Assets come in through `Tools/make_assets.py` steps (headless editor: `Tools/run.ps1 -MakeAssets -Only <step>`).
- ChatGPT runs in the user's Chrome, through Claude in Chrome. Capture tips are in memory: Chrome is "Browser 1" on
  Windows; read `devicePixelRatio` first; capture strips at scale 1; `stitch2.py` and `cutout.py` live in
  `D:\BakunawaCheck\storyart_tools`. Uploads go from the session scratchpad, at most 10 MB per call. Generate about 5
  images at a time; the account may have image limits.
- A second Claude session works in the same folder. It has no UI files open. Message it before every Unreal run and
  before touching `Dialogue.*` or `Story.*`.
- Never push to GitHub without the user's OK.

## Approaches

1. **Canvas HUD with generated art (chosen).** Keep the drawing code; replace flat shapes with textures (sprites, and
   9-slice panels drawn through Canvas tiles). Keeps the tests and the web build; the smallest risk.
2. UMG rebuild. It's the studio standard, but it means rewriting the HUD, menu and pages and re-proving the web build.
   It brings no gain here, since nobody edits UI by hand.
3. Code-drawn only. Crisp, but it can't reach the painted look the user asked for.

The user handed over the "how"; option 1 is my call.

## The design (as approved in the mockups)

### Day and story HUD
- **Quest tracker, top left.** A small brass diamond, a small-caps gold title, the objective in English with its count
  in gold, and the Tagalog line in italics under it.
  - **Title** (my call, new short text; the user sees it at the screenshot review): "KABANATA 0" plus a short step
    name from a new pure table `Dialogue::StepTitle(EStep)` (e.g. "ANG KAMPANA", "ANG MGA ILAW"). It's
    "ANG GABI NG EKLIPSE" on the Chapter 0 night and "BANTAY BUWAN" in the match.
  - **Lines:** the tracker splits today's "Tagalog · English" Objective on " · ". A trailing count, "(2/4)" or
    ": 4 good hits", becomes the gold count.
  - **Key names:** any key name inside an objective (e.g. "(J / click)") comes from the glyph function. This needs a
    small edit in `Story.cpp`, coordinated with the other session. The background is a dark
  gradient that fades to the right, with a thin brass line on its left edge. Width at most ~300 design px; it wraps.
- **Quest marker in the world.** A brass diamond with a capiz centre and a slowly turning sun-ray halo, a short tick
  under it, then "Name  3 m" (the distance in gold). In reach, the distance is replaced by the input glyph and the
  action ("Hilahin si Caloy").
- **Off-screen arrow.** When the target is off screen, the diamond sits in a round dark badge clamped inside the screen
  edge, with a brass chevron pointing toward the target and "Lola · 24 m" under it.
- **Names.** Cream text with a dark outline and no box (no role lines).
- **Place labels** (bell, Lolo's drum). They stay, restyled small: a 128 px icon plus the name. They fade out beyond
  ~12 m and hide while the quest marker points at the same place. My call: the marker only shows when the game sets
  one, so these labels are still the bell's only pointer when no marker is set.
- **The marker at night.** It draws whenever the game sets `bMarker`, by day or night (today `DrawMarker` runs only
  under `bStory`). The other session's night guidance feeds `bMarker`, `MarkerG`, `MarkerLabel`, `bMarkerReach` and
  the Objective (agreed 2026-12-15), and this pass draws them.
- **Sleeping houses.** A round night-blue "Zz" badge with a brass rim and a pointer, instead of the "Zzz" text.
- **Lola's corner line.** A round portrait in a brass/capiz ring that overlaps a dark panel with a brass top line, a gold
  "LOLA" name in small caps, the Tagalog line, and the English line in muted italics.
- **The lane** (bottom centre, same size and hit point as today):
  - the base is the chosen style (A/B/C) in a capsule with a brass rim and a dark groove;
  - the hit point is a brass gong ring that pulses on each beat;
  - notes are capiz discs; accent beats are bigger with a gold sun star; THE CALL's notes are gold, with their
    syllables above;
  - the label and count sit on a dark end plaque at the right;
  - the judge word (PERFECT gold, GOOD cream, MISS grey-red) shows above the gong;
  - the input glyph(s) and "on the beat" sit in a dark pill under the lane's left end.

### Night match HUD
- **Boss bar, top centre:** "BAKUNAWA" in spaced gold small caps between two fading gold lines. Under it is a bar whose
  moonlight fill shrinks from the right as the moon is eaten, over a dark-red serpent part. Under that: "Buwan 93% ·
  Eklipse 0:06".
- **IBALIK, bottom right:** a round bell emblem in a brass ring that fills clockwise with gold. When full it glows and
  its label becomes "THE CALL".
- **Quest tracker, top left:** the night goal and a small house icon with "Gising 10/24".
- **Warnings** (TAIL SLAM…): a short red band across the upper middle that fades at both ends.
- **Pops** ("GISING! +2 villagers"): a toast on the left under the tracker, with a green edge line.
- **Interaction prompt** ("Pull Caloy out · Hilahin si Caloy"): glyph(s) plus text on a dark fading pill, right of the
  centre, near the kid.
- **THE CALL:** the four big boxes give way to the lane's gold notes with syllables; each note turns gold or grey as it
  succeeds or fails.
- The ms number under the judge word is not shown in play; it appears only in Settings' test tap.

### Settings (new)
Opened from a gear on the title menu and from Pause. It's a night-glass panel with a brass frame, titled
"MGA SETTING". Each row has an English label with a Tagalog line under it:
- **Lane style:** three cards showing the real bases. "A · Banig (default)", "B · Narra wood", "C · Night glass".
- **Button prompts:** Auto (default) / Keyboard & mouse / Controller.
- **Beat timing:** a slider for today's `UserOffsetMs` (±200 ms in 10 ms steps), with a "Test tap" that plays beats
  and shows the ms per tap so players can set it by ear and eye. The `[ ]` keys keep working.
- **Volume:** master, 0–100%.
- **Footer:** glyph hints "Esc / B Back", "Enter / A Select".
- **Saved** to `Saved/SaveGames/Settings.txt` (key=value). A missing or garbled file reads as the defaults, the same
  pattern as `Progress`.

### Story pages, cards and end screen (restyle, same layout)
The user asked for all of the UI. These screens keep their geometry (`Dialogue::PageLayout`, so
`Bakunawa.Dialogue.Layout` stays as it is) and change their art only:
- **Story page box:** a cream parchment panel with a brass edge (9-slice), replacing the flat cream box and brown
  frame.
- **Name ribbon:** a red-lacquer ribbon with brass ends, replacing the flat red rectangle.
- **Page-turn arrow:** a small brass sun-arrow that bobs gently, replacing the triangle.
- **Day cards** (Umaga/Hapon/Takipsilim) and the unlock card: Cinzel title between gold rule lines on a soft dark
  band.
- **End and stats screen:** a night-glass panel with a brass frame.

New kit art for this: parchment 9-slice 512², ribbon 512×96, sun-arrow 128².

The page code is the other session's file. Message it before touching `Dialogue.cpp`/`Story.cpp`.

### Pause (new)
Esc (keyboard), Menu (controller), or losing pointer lock on the web, during play. The game holds (clock, beats,
serpent and music) and the scene dims. Today `HoldMatch` only holds the night under a page
(`Mode == EPlayMode::Night && PageUp()`); Pause extends the hold to the day, the night and the match.
**Ulitin · Restart** only shows where R restarts today (the night and the match, not lost-or-won-locked states); in the
Chapter 0 day and after a won night it's hidden (my call). A list on the left: "Ituloy · Resume",
"Mga Setting · Settings", "Ulitin · Restart", "Bumalik sa Menu · Title". The mouse is freed while paused. The title
menu gets the same panel style and a gear.

### Controller
Mapping (my call; the user can change it later):

| Action | Controller |
|---|---|
| Move | left stick |
| Camera | right stick |
| Bang on the beat (and relight a torch) | X or RT |
| Jump, or pull a swimmer when one is in reach (like Space) | A |
| Turn a story page | A |
| Pause | Menu |
| Menus | D-pad or left stick to move, A select, B back |

- **Glyph switch:** the last device that sent input decides the prompts when Settings says Auto. Any gamepad key or
  stick past its dead zone means controller; any keyboard key or mouse movement or click means keyboard & mouse.
- **On the web, sound needs one click or key.** Browsers don't count controller presses as the gesture that unlocks
  sound or pointer lock. The cover keeps lifting by itself (the user's choice). A controller player sees a clear
  "Click or press any key for sound" toast with a keyboard/mouse glyph until the first gesture. The Windows build
  doesn't need this. My call; it's standard for web games.
- Every text that names a key comes from one function, so nothing is missed. There are about 13 such texts today
  ("CLICK / SPACE", "J", "Esc", the web page's key hint).

### Loading cover (web page)
- The sharp logo (from `docs/brand/bakunawa-logo.png`, not the 800×450 splash) on a night-sky backdrop.
- No second plain-text title over it.
- A night-glass progress bar with a brass rim. A capiz bead rides the fill, and a small moon fills back in as loading
  advances (IBALIK: the moon returns).
- The "Downloading x of y MB" line reads clearly under the bar.
- The browser note becomes a small toast at the bottom.
- Gentle motion only: a slow glow, the moon filling. Respect `prefers-reduced-motion`.
- My call, since the user's earlier question about the cover went unanswered; the user can veto it at the screenshot
  review.

### Fonts
Open-licence (SIL OFL) fonts, imported into Unreal with their licence files in the repo:
- titles and small caps: **Cinzel**;
- body text: **Nunito**, with Nunito Italic for the Tagalog/English second lines.

This replaces Roboto everywhere the HUD draws text. My call.

## The art kit (ChatGPT, then grilled)

Each asset is generated with a transparent background (or plain white, then `cutout.py`), with no text in it.
Sizes are the import sizes:
- notes: capiz note 256², accent note with a sun star 256², CALL gold note 256²;
- lane: gong hit ring 256²; lane bases A/B/C as capsules 1024×128, drawn as 9-slice (end caps plus a stretched
  middle); end plaque 256×128;
- marker: quest diamond with a sun-ray halo 256²; edge badge with a chevron 256²;
- bars: boss bar frame 1024×96; serpent-scale "eaten" tile 512×64; IBALIK bell emblem 256²; bell ring frame 256²;
- panels: night-glass panel with brass corners, 9-slice 512²; portrait ring 256²; "Zz" moon badge 128²;
  warning-band end ornament 512×64;
- glyphs: keycap blank 128², mouse with left button lit 128², round controller button blank 128², trigger blank 128²
  (letters drawn by the game);
- small icons, 128² each: house, bell, gear, moon.

Imported by a new `make_assets.py` step `ui` into `/Game/Bakunawa/UI/Kit` as `T_UI_*`, uncompressed UI textures
(no mips). Budget: the kit adds at most ~10 MB to the web build.

**Grill rubric:** a bad asset is regenerated, at most 3 tries, then the best one is touched up by hand in Python/PIL.
An asset passes when:
- it reads at its smallest on-screen size (e.g. a note at 26 px);
- it is the same brass tone as the rest of the kit;
- it has no baked text, no watermark and no stray background;
- its edges are clean after cutout;
- it is symmetric where the code mirrors or 9-slices it;
- it looks like ours, not like Genshin's.

**Screen grill:** game screenshots at 16:9, 4:3 and 21:9, day and night, keyboard and controller prompts. Each is
checked for contrast on sand and night, overlap, alignment to the 8 px grid, and text size at least 13 design px.

## Order of work

1. **Fonts and the art kit.** Generate in ChatGPT, grill, import (step `ui`), and show the user a contact sheet of
   the kit.
2. **HUD restyle in game:** tracker, marker and edge arrow, names, Zz, Lola line, lane with 3 styles, judge, boss
   bar, IBALIK, warnings, toasts, prompt, THE CALL.
3. **Settings + Pause + `Settings.txt`**, and the title-menu gear and restyle.
4. **Controller input and the glyph switch.**
5. **The loading cover**, on the web page.
6. **Screen grill:** fix, then a web build, a tunnel swap and the itch zip. A Windows ZIP only if asked.

## Tests (pure functions, Automation)

- **Edge arrow:** a target in front stays on screen; off screen, it clamps inside the edge margin, and the chevron
  angle points toward the target, including behind the camera.
- **Boss bar:** the fill fraction = 1 − Eaten, clamped.
- **Settings file:** a round trip; a missing or garbled file gives the defaults (lane A, prompts Auto, offset 0,
  volume 100%); an out-of-range offset is clamped.
- **Glyph text:** each action's prompt names the right key for keyboard & mouse and for controller; Auto follows the
  last device.
- **Pause:** pausing holds the clock (no beats while paused), and resuming continues from the same beat.
- **Lane:** `LanePos` and `LaneMatchesJudge` still pass for all three styles (style changes art only).
- **Menu hit tests:** the gear, the Settings rows and the Pause items.
- **Dialogue:** `Bakunawa.Dialogue.Layout` changes together with any layout constant it pins.

## Left to the builder

- Exact pixel sizes and paddings beyond the mockups, the 9-slice margins, and the animation curves.
- How Canvas draws 9-slice panels (`FCanvasTileItem` per slice is fine).
- Camera speed on the right stick.
- The wording of the Tagalog second lines in Settings and Pause, kept short (the user's earlier rule is at most 90
  characters per line).
