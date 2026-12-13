# Shore and Docks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the straight vertical shore wall with a sloping sand bank, foam and rolling waves, stylized rocks,
and rebuild the docks from the Fantastic Village bridge pieces and posts — gameplay unchanged.

**Architecture:** Pure layout functions (`Shore`, `DockLayout` namespaces, Godot space) are unit-tested; `ABakunawaGame`
turns them into a procedural bank mesh and instanced meshes. Foam lives in the script-made `M_Sea`; wet sand moves
to the waterline in `M_Ground`. Existing dock collision boxes stay, hidden.

**Tech Stack:** UE 5.9 C++, editor Python (`Tools/make_assets.py`, `Tools/fab_assets.py`), automation tests.

**Spec:** `docs/superpowers/specs/2026-12-14-shore-and-docks-design.md`

## Global Constraints
- No Tune.h value changes; walkway 4.4 x 11.5 m and platform 10 x 8 m footprints unchanged; sims stay in band
  (good: SAVED, max_eaten < 0.75; none: LOST).
- Every Fab asset used is a `TEXT("/Game/...")` literal in `Look.h` (cooked via PAL_Fab; rerun `-FabAssets`).
- Rendered fps avg >= 90; ZIP < ~700 MB; no grey/default materials in the packaged build.
- Godot space: metres, Y up, -Z = toward the sea; `G2U(G) = FVector(-G.Z, G.X, G.Y)*100`.

## Review Focus
1. A kid knocked off the land edge must still end up swimming (bank steeper than walkable, no ledge to stand on).
2. Swimmers held off the bank by its collision must still count as "at the edge" and climb out after SELF_CLIMB.
3. The bank must not block the follow camera or cover the hazard circles near the shore.
4. Dock decks must sit at walk height (y = 0 ± 0.08) so feet don't sink or float on the visible planks.
5. Rocks must never sit on a dock walkway (deferred minor from look pass 2).

---

### Task 1: Sand bank + swimmer edge rule + wet sand at the waterline

**Files:** Create `Source/Bakunawa/Shore.h/.cpp`; modify `BakunawaGame_World.cpp` (`BuildBank()`), `BakunawaGame.h`,
`VillageGeo.h/.cpp`, `Kid.cpp` (bAtEdge), `Tools/make_assets.py` (GROUND_MASKS wet); test `Tests/LookTests.cpp`.

**Interfaces — Produces:**
- `float Shore::BankScale(float X)` in [0.8, 1.2] (outline wobble, sum of sines).
- `void Shore::BankProfile(float X, TArray<FVector2D>& Out)` — (z, y) points from the land's top edge (0, 0) down to
  below `SEA_Y - 1.2`, z and y strictly decreasing.
- `int32 Shore::DryPoints` — how many profile points (from the top) are above the water and get collision.
- `float Shore::Waterline(float X)` — z where the profile crosses `SEA_Y`.
- `bool VillageGeo::AtEdge(const FVector& SwimmerG)` — climb-out reach: near a dock climb point (< 1.6 m) or on the
  land side within 0.7 m of the waterline.

- [ ] **Step 1: Write failing tests** `Bakunawa.Look.BankProfile` (for X in -200..200 step 0.7: first point (0,0);
  strictly decreasing; last y < SEA_Y - 1.2; every segment below 0.15 m depth steeper than 46°) and
  `Bakunawa.Logic.SwimEdge` (AtEdge true at (x, SEA_Y-1, Waterline(x) - 0.4 - 0.25) for x in -40..40; false at
  (x, _, -4.5); dock rule unchanged: true 1.0 m off a walkway side).
- [ ] **Step 2: Run** `Tools/run.ps1 -Tests` — Expected: both FAIL (stubs).
- [ ] **Step 3: Implement** Shore + AtEdge; `Kid.cpp` uses `VillageGeo::AtEdge`; `BuildBank()` makes a
  `UProceduralMeshComponent` (0.5 m segments, x -200..200): section 0 = dry points with collision, unwalkable
  (`WalkableSlope_Unwalkable`), ignores the camera; section 1 = underwater points, no collision; material M_Ground.
  M_Ground wet = by height (dark below y ≈ -0.35, dry above).
- [ ] **Step 4: Run tests** — PASS; **sims** good + none in band; **shots** of the shore from the follow camera and a
  low view: no vertical wall visible.
- [ ] **Step 5: Commit.**

### Task 2: Foam and rolling waves in M_Sea

**Files:** `Tools/make_assets.py` (`make_sea`), regenerate with `Tools/run.ps1 -MakeAssets`.
- [ ] Foam band strong for Godot z > -1.5 fading by -2.4 (the bank hides the parts inside the sand, so the visible
  foam hugs the real, swell-moving waterline); 2–3 broken foam stripes rolling in from z ≈ -6 at ~0.4 m/s; foam
  rougher and pale moonlit white. No foam beyond 7 m from shore.
- [ ] Verify by shots (shore close-up, overview) and fps; tests stay green. Commit.

### Task 3: Docks from Fantastic pieces

**Files:** Create `Source/Bakunawa/DockLayout.h/.cpp`; modify `Look.h` (BridgeWood01, Walkway, Post01, Post03),
`BakunawaGame_World.cpp` (dock block), run `-FabAssets`; test `Bakunawa.Look.DockPieces`.

**Interfaces — Produces:** `struct DockLayout::FPiece { int32 Kind; FVector PosG; float YawDeg; FVector Scale; }`,
`TArray<FPiece> DockLayout::Pieces(float DockX)`; kinds `Bridge, Deck, Piling, Mooring`; measured mesh facts as
constants (bridge 2.0 x 4.42 m, deck top 0.45 m above origin; walkway deck 2.9 x 5.8 m, top 0.2 m; posts).
- [ ] Failing test: bridge pieces cover z 0..-11.5 without gaps (±0.05) at 4.4 m width; deck tops within y 0 ± 0.08;
  platform decks cover x ±5, z -11.5..-19.5; every piling inside the footprint (±0.3 m) with bottom < SEA_Y - 0.8;
  4 mooring posts at the platform corners rising 0.6–1.0 m above the deck.
- [ ] Implement; the existing walkway/platform boxes stay as hidden collision; the old box supports go.
- [ ] Shots (dock close-up from the shore, overview); tests; commit.

### Task 4: Stylized rocks + Chromisu ground on the bank

Needs both packs in `Content/`. If they are still missing, keep the HandPainted rocks (moved onto the bank) and log a
ruling.
- [ ] Failing test `Bakunawa.Look.ShoreRocks`: a pure `Shore::Rocks()` layout — every rock on the bank band
  (z between Waterline-0.8 and 0.3), none within 2.6 m of a dock centre line (each rock's own x), at least 40.
- [ ] Implement, add the rock meshes / textures to `Look.h` (and `FAB_TEX`), rerun `-FabAssets` / `-MakeAssets`.
- [ ] Try the Chromisu sand/grass in M_Ground; keep whichever reads better in shots (ruling).
- [ ] Shots, tests, commit.

### Task 5: Verify and ship
- [ ] Sims good + none; rendered fps; `Tools/package.ps1 -Check`; packaged rendered shot; `docs/third-party-assets.md`;
  plan execution notes; memory note. Commit. Final whole-branch review of this plan's range; fix pass.
