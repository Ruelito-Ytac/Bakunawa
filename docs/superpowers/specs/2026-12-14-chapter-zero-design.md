# Chapter Zero: a day in the village — design

Date: 2026-12-14 · Branch `chapter-zero` (from `look-pass-2`) · User: "go ahead, all to your recommendations,
proceed until it's done and surprise me".

## Intent and why
Judges play 3–5 minutes alone. The match alone lasts about 2 minutes and starts cold. Chapter 0 was always the plan
(2026-12-12): a story chapter played once, which teaches the game, after which the match ("Bantay Buwan") unlocks.

The user wants that chapter as a whole day:
- **Morning and afternoon** in daylight.
- **Night**, when the Bakunawa comes.

The user also wants:
- Better lighting, with fog.
- The houses from the Lowpoly Handpainted Environment pack.
- Plants only from the FREE Stylized Forest Sample, packed densely on the green ground like StyleHex's screenshot.

The story is the earlier plan "Ang Ikapitong Buwan" (Lola tells the legend; noise made together, on the beat, forces
the Bakunawa to give the moon back), moved onto the morning / afternoon / night the user asked for.

## Goals
### Part 1: look (lighting, fog, houses, plants)
- **Times of day.** Four looks: morning, afternoon, dusk and night.
  - Night keeps today's eclipse shift: silver-blue light turning blood red as the moon is eaten.
  - By day the painted sky has a sun and painted clouds; at night it has stars and the moon.
- **Fog you can see.**
  - Morning: mist low over the sea and the land.
  - Afternoon: a light haze, with sunbeams through the trees.
  - Night: moonbeams through the fog, and a glowing haze around torches and lit lanterns.
- **Houses.** The pack's houses stand on the 12 house spots, doors facing the sea.
  - A lantern by each door lights up when the family wakes. It is the "awake" read, and replaces today's window box.
  - "Zzz" floats above each roof.
  - The pack's windmill and woodmill stand outside the play area as landmarks.
- **Plants.** Only StyleHex grass clumps, flower clumps, bushes and trees.
  - Thick grass-and-flower carpets on the green ground outside the play area.
  - Low, sparse tufts inside it.
  - The ground material's grass patches and the plant layout share one formula, so 3D grass stands on painted
    green.
  - The other packs' plants go (HandPainted grass, fern, plant, flowers, trees; Fantastic tall grass, leafy plant).
- **Budget.** Rendered runs average ≥ 90 fps, and the packaged ZIP stays well under ~700 MB.

### Part 2: Chapter 0
- **Title menu.**
  - "Kabanata 0 · Ang Ikapitong Buwan".
  - "Bantay Buwan", the match with bots, locked until Chapter 0 is finished once (saved on disk).
  - Coming-soon cards: Manananggal, Tikbalang, Kapre.
- **The chapter.** A title card opens each part ("Umaga · Morning", "Hapon · Afternoon", "Gabi · Night"), and the
  light changes with it.
  - Lola talks in subtitles, one short line at a time: Tagalog first, English under it.
  - An objective line and a marker show where to go.
- **Morning.**
  - Find Lola at the shore and help her pull the bangka in.
  - She tells the legend as a shadow-puppet scene drawn on screen (skippable): seven moons, the serpent eats six.
- **Afternoon.** Lola gives you the pot and ladle. Then:
  - Bang along with Lolo's drum.
  - Make "Sabay" with Ana and Ben.
  - Wake a napping neighbour.
  - Relight a torch the wind blew out.
  - Pull Caloy out of the sea.
  - At the end, a huge shadow passes under the water.
- **Dusk to night.** Everyone goes to sleep, and the night is the real match.
  - Lola calls out a tip the first time each thing happens: the rise, slam, roar, tongue and THE CALL.
  - Losing offers "try the night again".
  - Winning plays the ending: the moon is spat out, Lola points at its dark spots (the bamboo) and says
    "Babalik siya" ("It will come back"). Then Bantay Buwan unlocks.
- **Pace.** For a player who follows the marker, morning + afternoon take ≤ ~3 minutes, so the chapter is ~5–6
  minutes.
- **Proof it can be finished.** A headless run (`-sim=story`) plays the whole chapter with the player driven by the
  bot brain, and finishes it.

## Non-goals
- Voice acting, music, Tripo models (still their own task), network multiplayer, the Rocks Stylized pack.
- New attacks, or any change to the match rules or `Tune.h` numbers.

## Anti-goals
- Fog, plants or lighting that hide a gameplay read: hazard circles, torches, house state, kids, the beat ring.
- A day that drags, or walls of text.
- Daylight that makes the night feel less special: the night stays the showpiece.

## Constraints
- Claude cannot click in the editor: everything is C++, plus Python editor scripts run from the command line.
- The packs are git-ignored. Every asset the game uses is listed in `Look.h` and cooked through `PAL_Fab`
  (`run.ps1 -FabAssets`).
- C: is nearly full; caches and builds stay on D:.
- `-sim good|ok|none` must still run the match directly, with no menu and no chapter, so balance checks stay
  comparable.

## Approaches
**How the day plays**
- **A. Guided day with title cards (chosen by the user):** small tasks, Lola's lines and a marker, and a fade plus
  title card between parts.
- **B. One running clock:** smooth, but pacing breaks when a player wanders.
- **C. Cutscene day, played night only:** teaches less.

**Lighting**
- **A. Painted sky plus fog presets per time of day (chosen by the user):** cheap, and fits the painted look.
- **B. Unreal's SkyAtmosphere plus volumetric clouds:** costs frame rate and clashes with the painted style.

**Houses (Claude's call)**
- **On the ground (chosen):** this is the picture the user showed. The player is blocked by each house. Bots and
  villagers steer around house footprints (they ignore house collision, so they never get stuck).
- **On today's stilts (rejected):** stone European houses on bamboo stilts look wrong.

## Decided by the user
- The day: morning (bangka, legend), afternoon (pot, drum, Sabay, wake, torch, pull), night (the match with Lola),
  the bamboo-moon ending, then Bantay Buwan unlocks.
- Approach A for the day and A for the light.
- The houses from the Lowpoly Handpainted Environment pack, and only Stylized Forest Sample plants, dense on green
  ground.

## Claude's calls (marked so they can be checked)
- **Houses.**
  - Houses stand on the ground. A door lantern is the awake read.
  - House size: today's 5 × 4 m huts become pack houses scaled to at most ~7.5 m wide and ~7 m deep, so the gaps
    between houses stay walkable.
  - The windmill and woodmill are background landmarks.
- **Plants.**
  - Grass inside the play area is low and sparse, so a hazard circle is never hidden.
  - The dense carpets sit outside the play area, and trees stay out of the camera's reach as today.
  - The Birch trees are used sparingly at the back. Broadleaf trees are the main tree.
- **Story.**
  - Lola is a tinted, shorter mannequin (no Tripo model yet).
  - Subtitles only, no voice.
- **Progress** is saved in a small save-game slot.

## Left to the builder
- Every preset number, tuned from screenshots.
- Which pack house goes on which spot.
- The lantern's look.
- Lola's exact lines.
- Task counts within the time budget.
- How the legend animation looks.
- How the marker is drawn.

## Look direction, 2026-12-14 (user, after look pass 3)
The user showed a reference picture: a stylized 3D world with crisp detail, saturated colour, soft real light, clear
water with pebbles under it, pebble shores, lush grass, colourful trees and a hazy glowing sky. They said: "i dont
like the painted effects to my game what i want now is something realistic stylized".

So:
- the painterly post filter goes;
- colour comes from a clean grade per time of day;
- the clouds go soft and sun-lit;
- hazy hills give depth;
- the sea becomes clear water over a sandy seabed with a pebble shore;
- some trees get red, pink or golden leaves.

Plan: `docs/superpowers/plans/2026-12-14-look-pass-4.md`. Approach A for light (painted sky dome + fog presets)
stays: the dome now draws a clean sky, not a painted one. Unreal's SkyAtmosphere would lose the night's eclipse
colours and cost frame rate.

## Build order
1. **Part 1 (look)**, its own plan. The day story needs the daytime light and the finished village.
2. **Part 2 (Chapter 0)**, its own plan, written once Part 1 is in, so it can name real code.
