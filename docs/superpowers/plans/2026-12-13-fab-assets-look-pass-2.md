# Fab assets + look pass 2 (ground, dressing, effects, animation) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Use the user's Fab packs (only what fits a Filipino fishing village) to give the village a painted ground (most important), set dressing, a few spell effects, and better character animation. Gameplay rules and numbers do not change.

**Architecture:** Same as the port: the world is built at runtime in C++; materials/labels are made by editor Python scripts. Every pack asset the game uses is listed once in `Source/Bakunawa/Look.h`; `Tools/fab_assets.py` reads that list to make a PrimaryAssetLabel (so the cooker ships exactly those assets) and to set material usage flags. Dressing positions come from a pure, tested function. Character animation moves from ABP_Unarmed / single-node clips to one native C++ anim instance (`UKidAnim`): template locomotion clips + procedural IK layers (pot banging, drumming, swimming, cheering, cowering, stagger).

**Tech Stack:** Unreal Engine 5.9 C++ (AnimationCore two-bone IK, Niagara), Unreal Python editor scripting.

**Status (2026-12-13):** executed on branch `look-pass-2` (Tasks 1-7); decisions taken while building are listed under
"Execution notes" at the end. Changes from this plan: no music notes on SABAY beats (they buried the reads), no cheer during THE CALL (strikes must show).

**Spec:** `docs/design.md` (look A · Painterly glow; gameplay reads first) + the user's request of 2026-12-13: "add these assets, improve the animation, add only what you need, most important is good ground textures". The user handed every how-decision to Claude ("go ahead, will go to your recommendations").

## Decisions (Claude's calls, user delegated)

- Packs used: HandPaintedEnvironment (ground textures, rocks, bushes, trees, grass), Fantastic Village Pack (rowboats, baskets, fish, crates, barrels, buckets, cooking pot + spoon for the kids), Free Spells Niagara (shockwave, notes, level-up), StyleHex forest (macro noise only, unless its grass reads better). Not used: Fantastic buildings (European), Game Animation Sample (not downloaded; it is motion-matched locomotion, while the weak spots are the actions: banging, swimming, reactions).
- Ground zones (Godot metres, d = distance inland from the shore z=0): sand d < ~8 (villagers' banging rows are at d 4.6 and 6.7, so the crowd stands on the beach), packed painted dirt in the village, grass at the back (d > ~31), sides and in patches between houses; wet dark sand in the first ~0.8 m. Edges broken by large-scale noise.
- Docks get a world-aligned plank material; houses stay as they are (Tripo models replace them later).
- The land is extended visually and solidly beyond the 84 × 36 m play area (coast continues, trees behind); an invisible wall (ECC_Destructible, like house walls: blocks you, bots ignore it) keeps you inside the old area. Side falls into the sea become impossible; nothing else changes.
- Dressing never has collision and keeps out of gameplay spots (house doors/discs, torches, bell, drum, dock walkways, villager banging rows, kid start spots).
- No new warm lights from props (warm light = awake).

## Global Constraints

- Engine `D:\Epic Games\UE_5.9`; project `D:\Development\Bakunawa`; bulky data on D:, never C:.
- Gameplay constants in `Tune.h` and all logic stay unchanged; `-sim=good` still wins and `-sim=none` still loses (docs/sim-reference.md bands).
- Fab packs stay out of git (2.6 GB); `docs/third-party-assets.md` lists what is used, for the jam devlog disclosure.
- Packaged build cooks only `/Game/Bakunawa/Maps/Village` plus labelled assets; the ZIP must not include the packs' demo maps.
- ~115 fps at Epic on the RTX 5060 Ti today: stay ≥ 90 fps in the rendered screenshot run.

## Review Focus

1. Cooked build shows grey default materials or missing meshes (usage flags / label miss): check the packaged build's screenshots (Task 7).
2. Dressing hides gameplay reads (hazard circles, house discs, torches, Zzz): `Bakunawa.Look.DressingClear` test (Task 3) + screenshots.
3. The bang looks late: the stroke must reach the pot within 0.07 s of the press (the sound plays at the press): `Bakunawa.Anim.BangContact` test (Task 5).
4. Swimming kid sinks or floats wrong: screenshot with a flung kid (Task 6).
5. ZIP bloat from demo maps: ZIP size printed by package.ps1 stays under ~700 MB (Task 7).

---

### Task 1: Housekeeping, asset list, cook rules

**Files:** Create `Source/Bakunawa/Look.h`, `Tools/fab_assets.py`, `docs/third-party-assets.md`, `Source/Bakunawa/Tests/LookTests.cpp`. Modify `.gitignore`, `Config/DefaultGame.ini`, `Tools/run.ps1`, `Source/Bakunawa/Bakunawa.Build.cs`.

**Interfaces — Produces:** `namespace Look { inline constexpr const TCHAR* <Name> = TEXT("/Game/...Asset.Asset"); inline constexpr const TCHAR* All[] = {...}; template<class T> T* Get(const TCHAR* Path); }` (cached LoadObject + AddToRoot, logs a missing path once). `Tools/run.ps1 -FabAssets` runs `fab_assets.py`.

- [ ] Branch `look-pass-2`; ignore `Content/Fantastic_Village_Pack/ Free_Spells/ HandPaintedEnvironment/ StyleHex_Studio/ __ExternalActors__/ __ExternalObjects__/`.
- [ ] DefaultGame.ini: `+MapsToCook=(FilePath="/Game/Bakunawa/Maps/Village")`.
- [ ] fab_assets.py: regex every `"/Game/..."` path in Look.h → `/Game/Bakunawa/PAL_Fab` PrimaryAssetLabel (explicit assets, cook rule AlwaysCook); for every material of every listed mesh/Niagara system, set `used_with_instanced_static_meshes` / `used_with_skeletal_mesh` / `used_with_niagara_*` where the game needs it and save.
- [ ] Test `Bakunawa.Look.AssetsLoad`: every `Look::All` entry loads (non-null). Build, run tests: all pass.
- [ ] Commit.

### Task 2: Painted ground + planks + shore

**Files:** Modify `Tools/make_assets.py` (M_Ground, M_Planks), `Source/Bakunawa/BakunawaGame_World.cpp` (land, extension, invisible wall, dock material), `Look.h`.

- [ ] M_Ground (world-aligned, absolute world position): layers sand = Fantastic `T_ENV_TERRAIN_gravel_02_BC/_N` lightened to pale sand, dirt = HandPainted `Ground_1_texture/_normal`, grass = HandPainted `Grass_1/_normal`; masks from d = −WorldX/100 and |WorldY|/100 plus StyleHex `T_Macro_Variation` noise; texture-luminance-sharpened transitions; wet band; macro brightness variation; side faces projected sideways. Roughness ~0.95, specular ~0.2.
- [ ] M_Planks: world-aligned plank texture for the dock boxes (Fantastic wood texture).
- [ ] Land: old box keeps collision; extension boxes (x ±200, z 0..200, collision) + invisible ECC_Destructible walls at x = ±42.5 and z = 36.5. Rock clusters (HandPainted Rock_1..4) along the shore edge with gaps, off the docks.
- [ ] Screenshot run `-Sim good -Shots "8,60,100" -Speed 2 -CamFollow` + one inland-facing shot; sims good/none still in band. Commit.

### Task 3: Set dressing

**Files:** Create `Source/Bakunawa/Dressing.h/.cpp`; modify `BakunawaGame_World.cpp`, `BakunawaGame.h`, `Look.h`; test in `Tests/LookTests.cpp`.

**Interfaces — Produces:** `struct FDressItem { int32 Kind; FVector PosG; float YawDeg; float Scale; }`, `TArray<FDressItem> Dressing::Layout()` (fixed seed), `bool Dressing::IsClear(const FVector& PosG, float RadiusM)`; one instanced mesh component per kind, no collision.

- [ ] Test `Bakunawa.Look.DressingClear`: every item with radius ≥ 0.5 m is IsClear; grass tufts stay out of house discs (WAKE_R around doors), torch use radius, bell/drum 3 m, dock walkways, banging rows.
- [ ] Kinds: grass tufts (grass zones + around stilts), bushes/ferns/flowers (back, sides), trees (extension, behind houses), rowboats (beach between torches + two moored at docks), baskets/fish/crates/barrels/buckets/sacks near houses and dock heads.
- [ ] Screenshots + fps check. Commit.

### Task 4: Spell effects

**Files:** Modify `Bakunawa.Build.cs` (Niagara), `BakunawaGame.cpp`, `BakunawaGame_Hazards.cpp`, `Look.h`.

- [ ] Shockwave (NS_Free_Spells_Shockwave) at a tail slam's impact sized to SLAM_R; notes (NS_Free_Spells_Buff_Notes) on each kid in a SABAY beat (≥ 2 kids); level-up (NS_Free_Spells_LevelUp) at a door when a house wakes; level-up on every kid at a won CALL. Screenshot each once. Commit.

### Task 5: Native anim instance: locomotion + pot banging

**Files:** Create `Source/Bakunawa/KidAnim.h/.cpp`; modify `Kid.cpp/.h`, `Mannequin.cpp/.h`, `Bakunawa.Build.cs` (AnimationCore), `Look.h` (cooking pot + spoon), `Tests/LookTests.cpp`.

**Interfaces — Produces:** `struct FAnimDrive { float Speed; bool bAir, bSwim, bKnock, bCheer, bCower; EAnimHold Hold; }` (`EAnimHold { Pot, Drum, None }`), `UKidAnim::SetDrive(const FAnimDrive&)`, `UKidAnim::Strike(bool bAccent)`, pure `KidPose::StrikeOffset(float SecondsSinceStrike) -> float` (0 = ready/up, 1 = contact).

- [ ] Test `Bakunawa.Anim.BangContact`: `StrikeOffset(0.0) < 0.2`, `StrikeOffset(0.06) > 0.95`, `StrikeOffset(0.4) < 0.1`.
- [ ] FAnimInstanceProxy::Evaluate override: idle/walk/jog from the template clips blended by speed with stride-matched rate; air → MM_Fall_Loop; upper body (spine_02 up) overridden by an IK layer: left hand holds the pot in front of the chest, right hand holds the spoon, raised while banging recently, down-stroke on Strike, relaxed carry pose otherwise.
- [ ] Kids: drop ABP_Unarmed; pot + spoon meshes from the Fantastic pack attached to hand_l / hand_r. Screenshot close-up. Commit.

### Task 6: Reactions + villagers + Lolo

**Files:** Modify `KidAnim.cpp`, `Kid.cpp`, `BakunawaGame.cpp` (villager animation + Lolo), `BakunawaGame_World.cpp`.

- [ ] Kid: swim (body pitched, arm strokes, leg kick) while SwimT ≥ 0; stagger while KnockT > 0; cheer (arms up, bounce on beat) during THE CALL and after a win.
- [ ] Villagers use UKidAnim: walk/jog, banging on the beat with their pots, cower while frozen in the dark, arms-up run while fleeing.
- [ ] Lolo: drum hold, alternating two-hand strikes on the drum's side each beat, both hands on accents.
- [ ] Screenshots (bang close-up, swimmer, villagers banging, Lolo); sims in band; tests pass. Commit.

### Task 7: Package, verify, document

- [ ] `Tools/run.ps1 -FabAssets`, `Tools/package.ps1 -Check`; rendered run of the unzipped build with shots; ZIP size < ~700 MB; no grey materials.
- [ ] docs/third-party-assets.md final list; plan status; memory note. Commit.

---

## Execution notes (2026-12-13/14)

Decisions taken while building (the user delegated every how-decision), each with what it costs if wrong:

- Worked on branch `look-pass-2` in the main folder, not a worktree: the 2.6 GB packs (untracked), binaries and DDC live only there.
- Headless sims run `UnrealEditor-Cmd.exe` directly: `UnrealEditor.exe -nullrhi` via Start-Process got a console Ctrl+C ~3 s in on every run. No cost.
- Tooling not in the plan: `-shotview` / `run.ps1 -View` (fixed screenshot camera), `-Extra`, `-fxgallery`, `-animgallery`, an `fps avg/low` log line in rendered runs.
- Ground tuned brighter (Bright 1.5, DirtGrey 0.35): the first shots read too dark and orange under moonlight.
- No grass under houses (the keep-out treats roofs as gameplay spots). Cost: slightly barer ground under the stilts.
- Music notes on SABAY beats dropped: the pack system loops and SABAY fires nearly every beat, so the notes piled up and hid the hazard circles. The HUD's SABAY text stays.
- Every effect is unpooled and stopped after a lifetime; the effects preload at start (the first spawn stalled a frame).
- Pot and spoon recoloured light aluminium (the pack's dark iron went black at night); spoon 1.75×. The pot is held upside down by its lug, and the spoon is raised above the head while banging (the raise and drop read from behind).
- Kids cheer only after a won CALL, not during it: the CALL's four strikes must show.
- Fleeing villagers run with their arms up; frozen ones crouch behind the pot (no new drive flag).
- Lolo moved from z 11.2 to 10.95 so his palms reach the drum (decorative). Villager hop cut from 0.35 m to 0.1 m.
- Final review fixes (each with a test that failed first):
  - the first bang after a pause now reaches the pot (`Bakunawa.Anim.FirstBangReaches`);
  - dock planks end at the shore, so there is no z-fight with the ground (`Bakunawa.Look.DockMeetsShore`);
  - trees are kept out of the follow camera's reach (`Bakunawa.Look.TreesOutOfCamera`); bushes replace the edge trees.
- Accepted:
  - anim start offsets use the global random stream (sims are unseeded, still in band);
  - props have no collision (gameplay unchanged);
  - normal-map signs were checked by eye only;
  - ±1 frame strike latency.

Deferred minors (not fixed):
- The shore-rock dock check only tests each cluster's start.
- Unused mannequin clips (ABP_Unarmed, attacks) are still cooked.
- `fab_assets.py` sets only the instanced-mesh usage flag and ignores save results.
- A mesh coming back on screen replays one stale stroke.
- Per-frame bone-name lookups.
- Grass near doors can break up a slam disc's rim.
- Small code nits.
