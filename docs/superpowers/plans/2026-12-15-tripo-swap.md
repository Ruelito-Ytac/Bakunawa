# Tripo Swap Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Put the user's 11 Tripo models in the game in place of the pack/graybox things they stand for, put Vefects
Free Fire flames on the torches, and drop the two European mills.

**Architecture:** A new `tripo` step in `Tools/make_assets.py` imports `Tripo/*.fbx` into `/Game/Bakunawa/Models/`
under the `docs/tripo-assets.md` names and logs each mesh's bounds (and each house's ladder foot). The C++ swaps are path
changes in `Look.h` plus refits where the shape changed: `HouseKit` (4 bahay kubo), the drum/bell/frame in
`BakunawaGame_World.cpp`, the bangka (`BakunawaGame_Story.cpp`, `Story.h`, `Dressing`), new palm/banana dressing kinds.
`Tools/run.ps1 -FabAssets` then cooks everything listed in `Look.h`.

**Tech Stack:** UE 5.9 C++, editor Python (commandlet), Niagara.

**Spec:** the conversation of 2026-12-15 (no separate spec; the user said "please start"). Decisions:
- Trees, option A: palms + bananas along the beach ends and around the houses; the StyleHex broadleaf/birch forest
  and its red/pink/gold groves stay further back.
- Mapping: `0d43c436` SM_BahayKubo_A, `34c7a690` SM_BahayKubo_B, `696a9bbb` SM_BahayKubo_C, `a5cf5694` SM_BahayKubo_D,
  `18a36af2` SM_Drum, `cdee4ab6` SM_Bell, `50fa0cf0` SM_BellFrame, `3a2daf3f` SM_Bangka, `cd92c2a5` SM_CoconutPalm_A,
  `dc9dab62` SM_CoconutPalm_B, `415bcc0a` SM_BananaPlant.
- Torches: Vefects `NS_Fire_Small` replaces the flame ball; douse = off, relight = on, day = off (as now).
- The windmill + woodmill go (they read European next to bahay kubo).

## Global Constraints

- Gameplay numbers in `Tune.h` (house spots, torch spots, bell pos, WAKE_R, ...) do not change.
- Houses: one scale for all, footprint Half <= 4.2 x 4.8 m, door point >= 1 m outside, yaw multiple of 90.
- Trees >= 3 m tall stay out of the camera's reach (`Dressing::CAMERA_SIDE_X/BACK_Z` + 0.45 x height).
- Packs stay out of git (`Content/Vefects/` goes in `.gitignore`); Tripo sources (`Tripo/`) and imported
  `/Game/Bakunawa/Models` assets go in git.
- Work on branch `tripo-swap` off `look-pass-5`.

## Review Focus

1. A bahay kubo's ladder must land inside its wake ring: a kid at the door point sees the ladder, not a side wall.
2. A torch doused by the roar must show no flame at once (Niagara deactivate leaves live particles: use an immediate stop).
3. Cooked build: Tripo materials on instanced meshes (palms, bananas, bangkas) need the ISM usage flag, or the package
   draws the default material (`-FabAssets` sets it for every Look.h static mesh).
4. The bangka's outriggers make it ~as wide as long: the pull lane keep-out (`BANGKA_HALF_W`) and the moored boats by
   the docks must not overlap the walkways.
5. Lolo's palms (KidAnim drum hold, 36 cm reach, ~24 cm below the chest) must land on the new drum's head.

---

### Task 1: Import the Tripo models

**Files:** Modify `Tools/make_assets.py` (new step `tripo`), `.gitignore`; add `Tripo/` to git.

- [ ] Create branch `tripo-swap`.
- [ ] `import_tripo()`: one `AssetImportTask` per FBX (mapping above), destination `/Game/Bakunawa/Models`, static mesh,
      combine meshes, no auto collision, materials + textures imported; then log each mesh's bounds (cm) and, for the
      houses, the ladder foot (centroid of the vertices in the lowest 10% that stick out furthest horizontally).
- [ ] Run `Tools/run.ps1 -MakeAssets -Only tripo`; expected: 11 `imported` lines + bounds in `Saved/make_assets.log`.
- [ ] Commit (`Tripo/`, `Content/Bakunawa/Models/`, script, `.gitignore` with `Content/Vefects/`).

### Task 2: Bahay kubo village, no mills

**Files:** `HouseKit.h/.cpp`, `Look.h`, `Dressing.cpp` (Landmarks empty), `BakunawaGame_World.cpp` (BuildLandmarks /
mill wings), `Tests/LookPass3Tests.cpp` (HouseFit: no witch rule; DressingClearOfHouses: no landmarks).

- [ ] `EModel { KuboA, KuboB, KuboC, KuboD, Count }`; RAW from Task 1's bounds and ladder foot; one scale so the roof
      peak is ~7.2 m; yaw so the ladder faces the sea; DoorX = ladder foot x; pattern of 12, neighbours differ.
- [ ] Tests: update HouseFit (drop the witch count, keep every other check); DressingClearOfHouses expects 0 landmarks.
- [ ] Run `Tools/run.ps1 -Tests` -> `TEST COMPLETE. EXIT CODE: 0`; shots day + night show the ladders in the rings.
- [ ] Commit.

### Task 3: Drum, bell and bell frame

**Files:** `BakunawaGame_World.cpp` (drum, BuildBell), `BakunawaGame_Look.cpp` (drum punch scale, bell swing),
`BakunawaGame.h` (`FBell::Mesh` becomes the swing pivot `USceneComponent*`), `Look.h`.

- [ ] Drum: SM_Drum ~1.2 m tall at (0, 0, 9.5); punch scales around its base; Lolo moved so he stands 0.35 m from the
      drum's side; the skin disc goes.
- [ ] Bell frame: SM_BellFrame 3.4 m tall, wide axis along Godot z like the old posts; bell hangs from the beam on a
      pivot at its hook, swinging as now.
- [ ] Shots of the drum with Lolo drumming (`-Extra -animgallery` or the plaza view) and the bell; tests pass; commit.

### Task 4: Bangka

**Files:** `Look.h`, `Story.h` (BANGKA_HALF_W), `BakunawaGame_Story.cpp` (scale by hull length, fixed yaw),
`Dressing.h/.cpp` (Rowboat kind -> Bangka, radius, size).

- [ ] Story bangka and the beach/dock boats use SM_Bangka; hull 3.6 m long along the beach; BANGKA_HALF_W = half the
      outrigger span; the Story tests still pass (lane keep-out from `BANGKA_HALF_W`).
- [ ] Shots of the beach in the day; commit.

### Task 5: Palms and bananas (option A)

**Files:** `Dressing.h/.cpp` (kinds Palm1, Palm2, Banana inside the IsPlant range, not IsTree), `Look.h`,
`Tests/LookTests.cpp`.

- [ ] Test `Bakunawa.Look.Palms`: >= 30 palms, all out of the camera's reach, >= 6 on the beach ends (|x| >= 50,
      sand), bananas < 3 m tall with >= 8 beside houses, no palm/banana tinted.
- [ ] Layout: palms on both beach ends and in a band just outside the camera's reach around the village; bananas at
      house sides/backs (2.2-2.8 m); the broadleaf forest pushed back (z >= 55, |x| >= 62) so palms stand in front.
- [ ] Tests pass (ColourTrees and TreesOutOfCamera still hold); shots; commit.

### Task 6: Torch fire

**Files:** `BakunawaGame.h` (`FTorch::Flame` -> `UNiagaraComponent*`), `BakunawaGame_World.cpp` (BuildTorches),
`BakunawaGame.cpp` (Relight/Douse), `BakunawaGame_Look.cpp` (day visibility), `Look.h` (FxTorch).

- [ ] `NS_Fire_Small` on each pole top, scaled to the pole; Relight = Activate(true); Douse/day = DeactivateImmediate.
- [ ] Night shots: 9 flames; a roar shot with doused torches dark; commit.

### Task 7: Ship check

- [ ] `Tools/run.ps1 -FabAssets` (label + ISM flags), tests, `-Sim good` wins, `-sim=story` CHAPTER DONE.
- [ ] `Tools/package.ps1 -Check`: packaged run, no default-grey materials.
- [ ] `docs/tripo-assets.md` (which are in), `docs/third-party-assets.md` (Vefects Free Fire); commit.
