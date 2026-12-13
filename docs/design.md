# Bakunawa: Wake the Village (Unreal 5.9): design

Date: 2026-12-13 · Jam: Tripothon S1.5 "Chapter Zero" (submit 2027-01-01 to 01-31, UTC+8)

## Intent
Rebuild the Godot feel-test spike v2 "Wake the Village"
(`C:\Users\63923\Documents\Development\Bakunawa-Spike`) in Unreal Engine 5.9,
**for better visuals**: judges play 3–5 minutes and peer reviewers mostly see the video,
so the eclipse has to look striking. Shipped as a Windows ZIP (Unreal 5.9 has no web export).

## Goals
- Same match as spike v2, same rules and numbers (beat timing, bite speed, wake hits,
  attacks, THE CALL, bots Ana / Ben / Caloy). Tune only after the user has played it.
- Look **A · Painterly glow** (user's pick): dark moonlit Filipino fishing village,
  stylized, red eclipse glow. Soft painted shading, mist on the water, warm windows
  and torches, red rim light on the serpent.
- Light tells the story (my call): silver-blue moonlight while the village sleeps →
  violet as the moon is eaten → blood red at ~1:50 when the drum speeds up. Sky and
  moon follow the MOON bar.
- Warm light = awake (my call): sleeping houses dark with "Zzz", woken houses glow;
  torchlight readable because the roar puts torches out and villagers in the dark freeze.
- Windows build that runs from a ZIP.

## Non-goals (this build)
Chapter 0 story, main menu with "coming soon" creatures, multiplayer, real sound design,
final character animation. Those come after the match looks and feels right.

## Anti-goals
- Visuals that hide gameplay reads (torch light, house state, hazard circles, the beat).
- Drifting from the spike's rules while porting (a port bug must not pass for a design change).

## Constraints
- Tripo use is mandatory with proof (jam rules); other assets allowed with rights + devlog disclosure.
- Claude cannot click in the Unreal editor: everything is C++ plus Python editor scripts
  run from the command line, like the spike which builds its world in code.
- C: drive nearly full: project, caches and builds live on D:.

## Approach (decided)
- **Code:** one C++ game module. The world is built at runtime from code (as in the spike), so
  game logic keeps the spike's coordinates and constants; a single helper converts Godot space
  (Y up, metres, −Z = towards the sea) to Unreal space (Z up, cm, +X = towards the sea).
- **Assets made by script:** a Python editor script (run headless) creates the materials
  (lit master, translucent, moon with bite, sea with waves, sky gradient, painterly post-process)
  and the empty map; a plain Python script synthesizes the spike's sounds as WAVs, imported as assets
  (swap for real sounds later without code changes).
- **Look first, models later:** graybox shapes with the final lighting, sky, fog, mist and
  post-process from the start; Tripo models (kids, villagers, serpent, houses, props) replace
  shapes as the user makes them. Claude supplies the Tripo prompt list and size specs.
- **Testing:** the spike's auto-player is ported (`-sim=good|ok|none`), runs headless fast,
  prints the same per-15-second lines and a SIM RESULT, so balance can be compared with the
  Godot numbers (good wins ~1:50, ok usually wins close, idle always loses). Screenshot runs
  (`-shots=20,45`) check the look.

Rejected: Blueprint-only (Claude can't author Blueprints reliably without the editor UI);
assets-first (nothing playable until every model exists); port-then-visuals (the visuals are the
reason for the move and would get squeezed by the deadline).

## Left to the builder
HUD styling details, exact post-process strength, light intensities (tuned by screenshots).
