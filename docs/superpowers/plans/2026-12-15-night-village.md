# The Living Village at Night Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task by task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make the night a fight the whole village is in:
- people get injured and you heal them;
- villagers dodge and wander;
- drum waves hit the Bakunawa;
- guidance tells you to wake houses and then go to the bell;
- a balance grill proves the numbers.

**Architecture:**
- Three new pure-logic modules (`Village`, `Waves`, `Guide`), plus small additions to `Rhythm` and `Story`. They hold
  every rule and are pinned by automation tests.
- `ABakunawaGame` (BakunawaGame*.cpp) wires them into the match, the bots and the sims.
- Effects run only when rendering, so headless sims play the same logic.
- The grill is a set of headless sim batches whose results are written into `docs/sim-reference.md`.

**Tech Stack:** UE 5.9 C++, Niagara (the Free Spells pack in `Content/Free_Spells`), UE automation tests
(`Bakunawa.*`), PowerShell tools.

**Spec:** `docs/superpowers/specs/2026-12-15-night-village-design.md` (63657ba)

## Global Constraints

**Commands:**
- Build: `powershell -File Tools/build.ps1`. Expected: a line ending `Succeeded` (no `error`).
- Tests: `powershell -File Tools/run.ps1 -Tests -Filter "Bakunawa"`. Results go to `Saved/tests.log`; count
  `Test Completed. Result={Success}` against `Result={Fail}` lines.
- Sim: `powershell -File Tools/run.ps1 -Sim <skill> -Extra "-simout=Saved/grill/<file>.txt"`. Each run appends one
  `SIM RESULT` line.

**Coordination with the other session:**
- Before every build, test, sim or packaged run, message the other session (`uds:\\.\pipe\LOCAL\cc-msg-93bba43dca6c36ad655f5d9d23e73862`).
  Wait if it holds Unreal.
- Message it with the function names before editing `BakunawaGame*.cpp/.h` or `Story.*`. Commit those edits
  promptly.
- Stage named files only. Never stage its files: `BakunawaHUD.*`, `Dialogue.*`, `BakunawaPlayerController.*`,
  `Menu.*`, `UiKit.*`, `BakunawaToolLib.*`, `Tests/UiTests.cpp`, `Content/Bakunawa/UI`, `Build/Wasm/Template`.
- `PulseMoon(float Strength)` comes from the other session's Task 7. Call it only if it exists in
  `BakunawaHUD.h` at build time; otherwise leave a `// TODO PulseMoon` and ledger it.

**Rules from the spec:**
- The player is never injured.
- Only the player wakes houses at night. The bell's wake nudge counts only the player's bell hits.
- Woken houses never go back to sleep at night (no `ScareHome` from slams).
- A heal hit still counts as pot noise.
- At most 14 wave effects in flight; logic waves are never dropped.
- A wave that lands after the Bite has ended does nothing.
- The guidance holds each objective ≥ 1.5 s; the CALL takes over at once.
- Objective text is "Tagalog · English", with counts as a trailing "(n/m)".
- The pack's assets stay untouched; any modified copy goes to `Content/Bakunawa/FX`.
- The web download grows by ≤ 15 MB.
- No pushes or publishes. Commit attribution: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Review Focus

1. **Someone injured at a CALL, a win or a loss.** Injured people must stay consistent. A friend injured when the
   CALL starts can't drum, and `DryKids()`/`Need` must not count them, or the CALL becomes unwinnable. At the end,
   injured people may stay down, but no effect keeps spawning. (Task 5 test: `Village.InjuredNotDry`; Task 6 sim
   check.)
2. **Healing someone who self-recovers on the same beat.** It must not count twice or leave a stale label.
   (Task 1 test: `Village.HealAfterRecover`.)
3. **A kid knocked into the sea by a slam is not also injured** when they climb out. (Task 5.)
4. **Dodge targets inside a house or the sea.** The dodge point must be walkable: clamp to the shore line
   z ≥ 1.6, keep x within ±40, and stay off footprints. (Task 1 test: `Village.DodgeTarget`.)
5. **Guidance flapping** when an injured person stands right at 14 m, or houses wake while you're at the bell.
   (Task 3 test: `Guide.Hold`.)

---

### Task 1: Village rules (dodge, injury, healing, drift, stand spots)

**Files:**
- Modify: `Source/Bakunawa/Tune.h` (new constants)
- Create: `Source/Bakunawa/Village.h`, `Source/Bakunawa/Village.cpp`
- Test: `Source/Bakunawa/Tests/VillageTests.cpp`

**Interfaces:**
- Produces (Tune.h):
  - `HEAL_R = 2.2f`, `HEAL_HITS = 2`, `INJURY_SECS = 25.0f`;
  - `DODGE_SENSE = 0.5f` (extra over `SLAM_R`), `DODGE_OUT = 1.5f`, `DODGE_SPEED = 6.0f`;
  - `DODGE_REACT_MIN = 0.15f`, `DODGE_REACT_MAX = 0.9f`;
  - `DRIFT_MIN = 8.0f`, `DRIFT_MAX = 16.0f`, `DRIFT_R = 8.0f`;
  - `BELL_STRENGTH` changes 2.2f → 3.0f.
- Produces (Village.h, `namespace Village`):
  - `struct FInjury { bool bOn = false; float T = 0.0f; int32 Pips = 0; };`
  - `void Hurt(FInjury& I);` turns it on and resets T and Pips.
  - `bool HealHit(FInjury& I);` adds a pip when on; returns true (and turns it off) when Pips reaches `HEAL_HITS`.
    Returns false when off.
  - `bool TickInjury(FInjury& I, float Dt);` returns true (and turns it off) when T reaches `INJURY_SECS`.
  - `bool ShouldDodge(const FVector& Pos, const FVector& SlamC, bool bFrozen, bool bInjured);`
  - `bool Caught(const FVector& Pos, const FVector& SlamC);` (FlatDist < `SLAM_R`)
  - `FVector DodgeTarget(const FVector& Pos, const FVector& SlamC, const FVector& FallbackDir);` returns the point
    `SLAM_R + DODGE_OUT` from SlamC, along SlamC→Pos (FallbackDir if closer than 0.3 m). It's then clamped to
    z ∈ [1.6, 34], x ∈ [−40, 40], and pushed out of house footprints (`HouseKit::InFootprint(P, 0.4f)`) by
    stepping further out in 0.5 m steps, up to 6 tries.
  - `float ReactDelay(float U);` is Lerp(`DODGE_REACT_MIN`, `DODGE_REACT_MAX`, U).
  - `float DriftDelay(float U);` is Lerp(`DRIFT_MIN`, `DRIFT_MAX`, U).
  - `int32 PickSpot(TArrayView<const FVector> Spots, TArrayView<const bool> Taken, const FVector& From, float MaxR, float U);`
    returns the index of a free spot within MaxR (U picks among them), or −1.
  - `TArray<FVector> StandSpots();` covers today's two shore rows (z 4.6 and 6.7, as `BuildSpots`) plus clusters
    near the bell plaza and the three inland torches. Every spot is within `TORCH_LIGHT_R` − 1 of a `TORCH_SPOTS`
    entry, off footprints (margin 0.6), and ≥ 1.4 m from every other spot.

- [ ] **Step 1: Write the failing tests** `Tests/VillageTests.cpp`, all with the `Bakunawa.Village.*` prefix:
  - **`Injury`:**
    - after Hurt, `HealHit` is false once, then true, and bOn is false;
    - `TickInjury(24.9)` is false, then `TickInjury(0.2)` is true;
    - `HealHit` on an off injury is false.
  - **`HealAfterRecover`:** a recovery that returned true means a later `HealHit` returns false and Pips stay 0.
  - **`Dodge`:**
    - `ShouldDodge` is true at 5.9 m from the centre, false at 6.1 m, false when frozen, false when injured;
    - `Caught` is true at 5.4 m and false at 5.6 m.
  - **`DodgeTarget`:**
    - from (3, 0, 12) with C = (0, 0, 12), the result is 7.0 ± 0.01 m from C, along +x;
    - at the centre, it follows FallbackDir;
    - for C = (0, 0, 2) and Pos (0, 0, 1), the result has z ≥ 1.6;
    - for every C on a 4 m grid over x −36..36, z 3..30, and Pos = C + (1, 0, 1), the result is not
      `InFootprint(.., 0.4)` and is in bounds.
  - **`Delays`:**
    - `ReactDelay(0)` = 0.15 and `ReactDelay(1)` = 0.9;
    - `DriftDelay(0)` = 8 and `DriftDelay(1)` = 16.
  - **`PickSpot`:**
    - it returns −1 when all are taken or all are farther than MaxR;
    - it never returns a taken index;
    - U = 0 and U = 0.999 both give valid, in-range indices.
  - **`StandSpots`:**
    - more than today's 48;
    - every spot is lit, off footprints and ≥ 1.4 m apart;
    - at least 6 spots have z > 9 (off the shore rows).
- [ ] **Step 2: Run the tests.** Expected: the build fails (`Village.h` not found). That's the RED for a new module.
- [ ] **Step 3: Implement** `Village.h/.cpp` and the Tune constants above.
- [ ] **Step 4: Build and run the tests.** Expected: every `Bakunawa.Village.*` test passes, and the full suite stays
  green (61 + new).
- [ ] **Step 5: Commit** `Tune.h Village.h Village.cpp Tests/VillageTests.cpp` with the message
  "Village rules: injury, healing, dodge, drift, stand spots".

### Task 2: Drum waves (logic)

**Files:**
- Modify: `Source/Bakunawa/Tune.h` (`WAVE_FLIGHT = 0.6`, `WAVE_FX_MAX = 14`)
- Create: `Source/Bakunawa/Waves.h`, `Source/Bakunawa/Waves.cpp`
- Test: `Source/Bakunawa/Tests/WavesTests.cpp`

**Interfaces:**
- Produces (`namespace Waves`):
  - `enum class EKind : uint8 { Pot, Bell, Village };`
  - `enum class ESource : uint8 { Player, Friend, Villagers };`
  - `struct FHitIn { FVector From; float Noise; bool bBell; bool bPlayer; };`
  - `struct FWave { EKind Kind; ESource Source; FVector From; float Noise; float Push; float Call; float Flinch; double LandT; };`
  - `TArray<FWave> FromBeat(TArrayView<const FHitIn> Hits, int32 Banging, const FVector& CrowdFrom, double Now);`
    - One wave per kid hit: `Push = Noise × K_PUSH`, `Call = Noise × KID_CALL_SHARE × K_CALL`,
      `Flinch = Noise × K_PUSH × 20`.
    - Plus one Village wave when Banging > 0: `Noise = Banging × VILLAGER_NOISE`, `Push = Noise × K_PUSH`,
      `Call = Noise × K_CALL`, `Flinch = Noise × K_PUSH × 20`.
    - `LandT = Now + WAVE_FLIGHT`.
  - `FVector ArcPoint(const FVector& From, const FVector& To, float U);` is a quadratic arc. Its peak is
    max(From.Y, To.Y) + 0.25 × the flat distance, capped at 14 m, at U = 0.5.
  - `struct FShare { float Player = 0, Friends = 0, Villagers = 0, Bell = 0, PlayerBell = 0, Total = 0; void Add(const FWave&); };`
    (`Bell` counts every bell wave, `PlayerBell` only the player's).

- [ ] **Step 1: Write the failing tests**, all `Bakunawa.Waves.*`:
  - **`SumMatchesToday`:** for hits {pot 1.0, bell 3.0 × 0.6} and Banging 10, the sums of Push, Call and Flinch
    equal today's `ResolveBeats` formulas (KidPart = 2.8, Village = 3.5), within 1e-6.
  - **`NoVillageWave`:** with Banging 0, there's only kid waves.
  - **`LandT`:** every wave lands at Now + 0.6.
  - **`Arc`:** U = 0 is From, U = 1 is To; the U = 0.5 height is ≥ both ends and ≤ max end + 14.
  - **`Share`:** adding a player bell wave, a friend pot wave and a village wave gives the right buckets and
    `PlayerBell`.
- [ ] **Step 2: Run them.** Expected: the build fails (`Waves.h` missing).
- [ ] **Step 3: Implement** `Waves.h/.cpp`.
- [ ] **Step 4: Build and test.** Expected: all `Bakunawa.Waves.*` tests pass and the suite is green.
- [ ] **Step 5: Commit** "Drum waves: per-beat waves that land on the Bakunawa".

### Task 3: Night guidance (logic)

**Files:**
- Modify: `Source/Bakunawa/Tune.h`:
  - `WAKE_TARGET = 6` (houses; the grill sets the final value);
  - `GUIDE_HOLD = 1.5`, `GUIDE_HEAL_R = 14.0f`, `GUIDE_TORCH_R = 18.0f`.
- Create: `Source/Bakunawa/Guide.h`, `Source/Bakunawa/Guide.cpp`
- Test: `Source/Bakunawa/Tests/GuideTests.cpp`

**Interfaces:**
- Produces (`namespace Guide`):
  - `enum class EGuide : uint8 { None, Call, Heal, Torch, Wake, GoBell, RingBell };`
  - `struct FGuideIn`, with fields:
    - `bool bCall`, `bool bBite`;
    - `int32 Awake`, `int32 Houses`, `int32 Target`;
    - `bool bInjured`, `float InjuredDist`, `FVector InjuredG`, `FString InjuredName`;
    - `bool bFrozenTorch`, `float TorchDist`, `FVector TorchG`;
    - `bool bWakeDoor`, `FVector WakeDoorG`;
    - `bool bAtBell`, `FVector PlayerG`.
  - `EGuide Pick(const FGuideIn& In);` follows the spec's priority:
    1. Call;
    2. Heal (injured within `GUIDE_HEAL_R`);
    3. Torch (a frozen torch within `GUIDE_TORCH_R`);
    4. Wake (Awake < min(Target, Houses) and a door exists);
    5. RingBell if at the bell, else GoBell.

    It returns None when neither bCall nor bBite.
  - `struct FGuideOut { EGuide Kind; FString Objective; bool bMarker; FVector MarkerG; FString MarkerLabel; bool bReach; };`
  - `FGuideOut Describe(EGuide G, const FGuideIn& In);` uses these exact texts:
    - Heal: "Tulungan ang sugatan · Help the injured". Marker on InjuredG, label InjuredName,
      reach = InjuredDist ≤ `HEAL_R`.
    - Torch: "Sindihan ang sulo · Relight the torch". Marker TorchG, label "Sulo", reach = TorchDist ≤ `TORCH_USE_R`.
    - Wake: "Gisingin ang mga bahay · Wake the houses (%d/%d)" with Awake and min(Target, Houses). Marker
      WakeDoorG, label "Bahay", reach = FlatDist(PlayerG, WakeDoorG) < `WAKE_R`.
    - GoBell: "Pumunta sa kampana · Go to the bell: it hits the Bakunawa hardest". Marker `BELL_POS`, label
      "Kampana".
    - RingBell: "Patunugin ang kampana sa kumpas · Ring the bell on the beat". Marker `BELL_POS`, reach true.
    - Call and None: an empty objective, no marker.
  - `struct FHold { EGuide Shown = EGuide::None; double Since = -100.0; };`
  - `EGuide Hold(FHold& H, EGuide Want, double Now);` changes Shown only when Now − Since ≥ `GUIDE_HOLD`, or when
    Want is Call or None. It returns Shown.

- [ ] **Step 1: Write the failing tests**, all `Bakunawa.Guide.*`:
  - **`Priority`:** one case per rung. Call beats Heal; Heal at 13.9 m beats Wake; injured at 14.1 m → Wake;
    Torch beats Wake; Awake = Target → GoBell; at the bell → RingBell; not bBite and not bCall → None.
  - **`Texts`:** each Describe objective contains " · ", and Wake ends with "(2/6)" for Awake 2, Target 6.
  - **`Hold`:**
    - Wake shown at t = 0; a Heal wanted at t = 1.0 is still Wake, and at t = 1.6 is Heal;
    - Call at any time switches at once;
    - an injured person flickering in and out of range every 0.5 s never changes Shown more than once a 1.5 s.
- [ ] **Step 2: Run them.** Expected: the build fails (`Guide.h` missing).
- [ ] **Step 3: Implement** `Guide.h/.cpp`.
- [ ] **Step 4: Build and test.** Expected: green.
- [ ] **Step 5: Commit** "Night guidance: wake, bell, heal, torch, with a 1.5 s hold".

### Task 4: Heal spot and Lola's new tips

**Files:**
- Modify: `Source/Bakunawa/Rhythm.h`, `Source/Bakunawa/Rhythm.cpp`
- Modify: `Source/Bakunawa/Story.h`, `Source/Bakunawa/Story.cpp` (message the other session first)
- Test: `Source/Bakunawa/Tests/LogicTests.cpp` (the Rhythm spot test), `Source/Bakunawa/Tests/StoryTests.cpp`

**Interfaces:**
- Rhythm:
  - `ESpot` gains `Heal`, inserted after `Lesson`: { None, Bell, Door, Call, Lesson, Heal }, with Heal last so the
    existing values keep their numbers.
  - `FSpotIn` gains `TArray<FVector> Injured`.
  - The order in `Spot()`: not dry → None, then Call, Lesson, Bell, Heal (FlatDist ≤ `HEAL_R` to any Injured),
    Door.
- Story:
  - `ETip` gains `Hurt`, `Healed`, `GoBell`, inserted before `Count`.
  - `Story::Tip`/`NightLine` return a Lola corner line for each:
    - Hurt: {"May nasaktan! Tulungan natin sila sa kumpas.", "Someone is hurt! Help them on the beat."}, face
      Worried.
    - Healed: {"Ayan, nakatayo na ulit. Tambol pa!", "There, they're up again. Keep drumming!"}, face Smile.
    - GoBell: {"Gising na ang baryo. Sa kampana ka na, apo!", "The village is awake. To the bell, child!"},
      face Determined.

    Each lasts 3.5 s, in the corner. Use the face names the existing enum has; if Worried doesn't exist, use the
    nearest existing face, and ledger the choice.

- [ ] **Step 1: Write the failing tests.**
  - Extend the Rhythm spot test:
    - an injured person 2.0 m away → Heal;
    - at the bell with an injured person 1 m away → Bell;
    - a door and an injured person both in reach → Heal;
    - not dry → None.
  - Extend the StoryTests line checks: the new tips have non-empty Tagalog and English, a corner kind, and the
    LineKinds rows.
- [ ] **Step 2: Run them.** Expected: compile errors (`ESpot::Heal`, `ETip::Hurt` missing).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Build and test.** Expected: green.
- [ ] **Step 5: Commit** "Heal rhythm spot; Lola's tips for injuries, heals and the bell".

### Task 5: Injuries, healing, dodging and only-the-player-wakes in the match

**Files:**
- Modify: `BakunawaGame.h`:
  - `EVillagerState` gains `Dodging`, `Injured`;
  - `FVillager` gains `Village::FInjury Hurt`, `float DriftT`, `float ReactT`, `FVector DodgeTo`, `int32 HurtMark`;
  - new members: `TMap<AKid*, Village::FInjury> KidHurt`, a function `bool KidInjured(const AKid*) const`, and a
    stats block.
- Modify:
  - `BakunawaGame.cpp`: `KidHit`, `AddWake`, `Wake`, `UpdateVillagers`, `BangingCount`, `DryKids`, `SpotOf`,
    `BotsShouldHit`, `KidAction`;
  - `BakunawaGame_Hazards.cpp`: `SlamHit`, plus the slam spawn (to start dodges);
  - `BakunawaGame_World.cpp`: `BuildSpots` uses `Village::StandSpots()`.
- Modify: `Kid.cpp`/`Kid.h` so an injured kid can't move or act. It reads `Game->KidInjured(this)`.
- Modify: `KidAnim.h/.cpp`: `FAnimDrive::bHurt`, a hurt pose (low crouch or sitting, head down, pot lowered).
- Test: `Tests/VillageTests.cpp`: `Bakunawa.Village.InjuredNotDry` (a world-free check on the helper below).

**Interfaces:**
- Consumes: Task 1's `Village::*` and the Task 4 Heal spot.
- Produces:
  - `bool ABakunawaGame::KidInjured(const AKid* K) const`;
  - `int32 ABakunawaGame::ActiveKids() const` (dry and not injured). It replaces `DryKids()` in the CALL's `Need`.
  - Stats: `int32 Injured, HealedByPlayer, HealedByFriends, SelfHealed, Dodged, Caught; float MaxHurtT;`.

**Behaviour:**
- **The slam's spawn** starts every villager for whom `ShouldDodge` holds on a `ReactT` from `ReactDelay(FRand())`,
  with `DodgeTo` from `DodgeTarget`.
- **`UpdateVillagers`:**
  - Dodging villagers run at `DODGE_SPEED` (cower drive with speed) after `ReactT`.
  - After the hit they walk back to `PickSpot` within `DRIFT_R`, or `FreeSpot`.
  - Banging villagers count `DriftT` down from `DriftDelay(FRand())`, then `PickSpot` within `DRIFT_R`, and walk.
  - The beat bob: on each beat the drumming villager hops (V.Hop = 1) and turns ±8° (alternating per beat).
- **`SlamHit`:**
  - The `ScareHome` loop is removed.
  - Villagers `Caught` (any state but Home or Injured) → `Hurt`, `State = Injured`, the spot freed. A "Sugatan"
    label (Alert style, Pips 0 of `HEAL_HITS`) goes above them.
  - Friend kids inside `SLAM_R` are knocked as today and get `KidHurt[K]` on. A kid who is swimming when their
    knock ends is cleared, so no injury on top of the sea (Review Focus 3).
  - The player is only knocked.
  - `Dbg.Scared` stays 0; add `Dbg`-style counters to the stats instead.
- **`KidHit`:**
  - A good hit by any kid heals: one pip to the nearest injured villager or kid (not themselves) within `HEAL_R`.
    On a heal, play the healing burst (Task 7 names it; until then `Look::FxLevelUp` at 0.5 scale), count
    who healed, show Pop "GALING! · HEALED!", and a villager walks back to a spot.
  - Wake progress is added only when `Kid == Player`. The bell nudge loop runs only for the player.
- **Every frame**, `TickInjury` runs for villagers and kids. On recovery: a smaller effect, `SelfHealed++`.
- **`BangingCount`** excludes Dodging and Injured.
- **`BotsShouldHit`** / **`SpotOf`** fill `FSpotIn::Injured`.
- **An injured friend:** no hits, no moves, `bHurt` anim.
- **`KidAction`:** an injured kid does nothing. The player is never injured.

- [ ] **Step 1: Write the failing test** `Bakunawa.Village.InjuredNotDry`, as a pure helper:
  `int32 Village::ActiveCount(TArrayView<const bool> Dry, TArrayView<const bool> Hurt)`. With Dry
  {1, 1, 1, 0} and Hurt {0, 1, 0, 0} it gives 2. (Add the helper to `Village.h`; `ActiveKids()` uses it.)
- [ ] **Step 2: Run it.** Expected: FAIL to compile (helper missing).
- [ ] **Step 3: Message the other session** with the function list above. Then implement the behaviour.
- [ ] **Step 4: Build and run the whole suite.** Expected: green.
- [ ] **Step 5: Run the sims** `-Sim good` ×2 and `-Sim none` ×1. Expected: they finish (a SIM RESULT line each),
  with Injured > 0 and no crash. The balance isn't judged yet.
- [ ] **Step 6: Commit** "Night: injuries + healing replace running home; villagers dodge and drift; only you wake
  houses".

### Task 6: Friends' new jobs, guidance in the HUD, the grill's sim skills

**Files:**
- Modify: `BakunawaGame_Bots.cpp`: `ChoosePlan`, `BotQuickActions`. `EPlanType` gains `Heal` (BakunawaGame.h).
- Modify:
  - `BakunawaGame.cpp`: the night HUD update (where `H->Prompt` is set, ~1264), to feed the `Guide` result;
  - `RunState`: the bell glow;
  - the SIM RESULT line.
- Modify:
  - `BakunawaGame_World.cpp`: `SpawnKids`, for the sim skills `bellonly` and `wakeall`, `good`/`ok` following the
    guide, and the `-waketarget=` parse;
  - the bell glow component.
- Modify: `BakunawaGame_Story.cpp`: `NightTip` calls for Hurt, Healed and GoBell (first time each).

**Interfaces:**
- Consumes: `Guide::Pick/Describe/Hold`, `KidInjured`, `Village::FInjury`, and the stats from Task 5.
- Produces:
  - `int32 ABakunawaGame::WakeTarget` (default `Tune::WAKE_TARGET`; `-waketarget=N` overrides it);
  - `FString ABakunawaGame::PlayerStyle` ("guide", "bellonly", "wakeall", "none");
  - `Guide::FHold GuideHold`.
  - The SIM RESULT line gains:
    `share={ "player": %.0f, "friends": %.0f, "villagers": %.0f, "bell": %.0f, "player_bell": %.0f }`
    (percent of total push) and
    `life={ "injured": %d, "healed_player": %d, "healed_friends": %d, "self": %d, "dodged": %d, "caught": %d, "max_hurt": %.1f }`.
    It also gains `waketarget=%d style=%s` (the share fields are filled by Task 7's waves; until then they come
    from `ResolveBeats`' sums).

**Behaviour:**
- **`ChoosePlan` order:**
  1. Pull;
  2. heal an injured kid (`EPlanType::Heal`, RefKid);
  3. torch;
  4. heal an injured villager within 10 m (Heal, Ref = villager index);
  5. Idle at the bell.

  No House plans at night. `Claimed` stops two healers on the same person.
- **`BotsShouldHit`** allows Heal plans when in `HEAL_R`.
- **The auto-player** (`bAuto`), by style:
  - `guide`: the plan follows `Guide::Pick` (Heal → the injured, Torch → the torch, Wake → the guide's door,
    GoBell/RingBell → the bell spot);
  - `bellonly`: the bell from the start;
  - `wakeall`: wake until all houses are awake, then the bell;
  - `none`: PHit 0, as today.

  `good` and `ok` use `guide`.
- **The guide input** is built each frame from the match. The nearest sleeping door is the one nearest the player.
  The injured are the nearest injured villager or friend. A frozen torch is an unlit torch with a frozen villager
  within `TORCH_LIGHT_R`.
- **The HUD fields** (`Objective`, `bMarker`, `MarkerG`, `MarkerLabel`, `bMarkerReach`) are set from
  `Describe(Hold(..))`, in night match and story night. The day story keeps its own.
- **The bell glow:** while the guide shows GoBell or RingBell, the bell's reach ring brightens and pulses on the
  beat (alpha 0.9 → 1, glow ×1.6), and a warm point light (intensity 6000, radius 600 cm) above the bell fades in.
- **`NightTip`:** Hurt on the first injury, Healed on the first heal, GoBell the first time the guide shows GoBell.

- [ ] **Step 1: Write the failing test.** Add to `GuideTests`: `Bakunawa.Guide.WakeTargetClamp`. With Target 6 and
  Houses 4, Wake shows "(n/4)", and GoBell once Awake = 4.
- [ ] **Step 2: Run it.** Expected: FAIL if Task 3 didn't clamp (else it passes; ledger "already covered").
- [ ] **Step 3: Message the other session** with the functions above. Then implement.
- [ ] **Step 4: Build and run the whole suite.** Expected: green.
- [ ] **Step 5: Run the sims** good, bellonly, wakeall and none, ×1 each. Expected: each SIM RESULT line has
  `style=`, `waketarget=`, `share=` and `life=`; healed_friends > 0 in good.
- [ ] **Step 6: Run the story sim.** Expected: `-Sim story` → `CHAPTER DONE`.
- [ ] **Step 7: Commit** "Night: friends heal and ring, guidance to wake then bell, grill sim styles".

### Task 7: Drum waves in the match, and their look

**Files:**
- Modify: `Serpent.h/.cpp`: store `HeadG` (the Godot head position) each Tick; add `FVector HeadG() const`.
- Modify:
  - `BakunawaGame.cpp`: `ResolveBeats` builds `Waves::FromBeat`. The push, IBALIK fill and Flinch move to the
    waves' landing (`TickWaves(float Dt)`, new). The CALL's marks stay in `ResolveBeats`.
  - `BakunawaGame.h`: `TArray<Waves::FWave> InFlight`, `Waves::FShare Share`, a wave-effect list.
- Modify:
  - `BakunawaGame_Fx.cpp`: `WaveFx` (spawn and carry along `ArcPoint`), the impact burst, and the heal effects;
  - `FxGallery` shows the candidates.
- Modify: `Look.h`: new paths `FxNotes`, `FxNotesBuff`, `FxHealAura`, `FxHealBuff`, `FxImpact`, plus
  `FxBellWave` if a different system is picked. Add each to `Look::All`.

**Interfaces:**
- Consumes: Task 2's `Waves::*`; `ABakunawaHUD::PulseMoon(float)` if present.
- Produces:
  - `void ABakunawaGame::TickWaves(float Dt)`, which applies landed waves when `State == Bite` and drops their
    effect otherwise;
  - `Share` feeds the SIM RESULT share fields.

**Behaviour:**
- **Landing** applies `Eaten −= Push`, `CallMeter += Call` (clamped as today) and `Flinch += Flinch`.
- **The look:**
  - Each kid wave carries an effect along `ArcPoint(From + (0, 1.2, 0), Serpent->HeadG(), U)`, with
    U = (Clock − launch)/`WAVE_FLIGHT`.
  - Pot waves use Notes at scale 0.6.
  - Bell waves use a bigger, gold system at scale 1.4.
  - Village waves launch from up to 3 drumming villagers per beat (rotating), plus a chorus wave every 4th beat
    from the crowd's centre, scaled 0.8 + 0.05 × Banging (≤ 2.0).
  - At most `WAVE_FX_MAX` effects; the oldest is stopped first.
  - On landing: an impact burst at the head (scale by strength, ≤ 1.5), and `PulseMoon(min(1, Push / 0.01))`.
  - Effects only when `FApp::CanEverRender()`.
- **Pick the systems:**
  1. Run `-Extra "-fxgallery"` with shots of the candidates by the drum.
  2. Pick Notes for pots. For the bell, pick whichever of Lightning, Mana, Notes or Circle reads gold and as an
     attack at game distance.
  3. Tint through the component's colour user parameter if the system has one (list it with
     `UNiagaraSystem::GetExposedParameters`). Otherwise keep the pack colour, and ledger it.
- **Heals:** the healing aura plays on the injured person while their pips > 0; a healing buff bursts on the heal.

- [ ] **Step 1: Write the failing test** `Bakunawa.Waves.LateWaveDoesNothing`, for a new pure helper in
  `Waves.h`: `float Waves::LandPush(const FWave& W, bool bBite)` returns W.Push when bBite, else 0. The test covers
  both cases.
- [ ] **Step 2: Run it.** Expected: FAIL to compile.
- [ ] **Step 3: Message the other session** about `ResolveBeats` and the new `TickWaves`. Then implement the
  helper, the game wiring and the effects.
- [ ] **Step 4: Build and run the whole suite.** Expected: green.
- [ ] **Step 5: Run the sims** `-Sim good` ×2. Expected: they're still saved with time in 1:30–2:30, meaning the
  wave delay didn't break the match.
- [ ] **Step 6: Take rendered shots** of a good sim at 20, 40, 60 and 80 s, with `-Shots`. Expected: waves visible
  between the drummers and the head, the moon not covered, the bell wave gold and bigger. Look at every shot.
- [ ] **Step 7: Commit** "Drum waves: visible waves land on the Bakunawa and push the moon".

### Task 8: The balance grill

**Files:**
- Modify: `Source/Bakunawa/Tune.h` (values only)
- Modify: `docs/sim-reference.md` (a new section, "Night village grill, 2026-12-15")
- Create: `Tools/grill.ps1`. It runs N headless sims per skill and wake target into `Saved/grill/<tag>/`, then
  prints a summary table: saved/lost, time min–max, max_eaten mean, the share means, and the life means.

**Targets (from the spec; the order of give is spec §Balance):**

| skill | target |
|---|---|
| `good` | 5/5 saved, 1:40–2:10, max_eaten ≤ 0.75, calls = 1 |
| `ok` | a mix |
| `none` | 5/5 lost (1:30–2:40) |
| `bellonly` | ≤ 1/5 saved |
| `wakeall` | later and closer than `good` on average, or some lost |

- In `good`: villagers ≥ 35 % of the push, all bell ≥ 25 %, player_bell ≥ 30 % of the player's push.
- Dodged ÷ (dodged + caught) between 60 % and 80 %.
- Injured 6–14 per night, with ≥ half healed by someone.
- Drift loss ≤ 5 % (measure: walking-villager seconds ÷ drumming-villager seconds, printed by the grill).

**Loop** (iterate until the targets pass, or stop after 8 rounds and report the closest):
1. Baseline: all 5 skills × 5 runs.
2. Change one or two knobs per round, from the starting order: `VILLAGER_NOISE`, `BELL_STRENGTH`, `WAKE_NEED`,
   `INJURY_SECS`, the dodge reaction, then `BITE_*`/`K_PUSH`/`K_CALL`. Write why in the round's note.
3. Wake-target sweep: `-waketarget=` 0, 3, 6, 9, 12 × 5 runs with `good`. The value with the best saves, then the
   best mean max_eaten, becomes `WAKE_TARGET`.
4. Re-run the 5 skills with the final values.

- [ ] **Step 1: Write `Tools/grill.ps1`** and run the baseline. Expected: a summary table for 25 runs.
- [ ] **Step 2: Iterate the rounds.** Each round: message the other session, run, read the table, change Tune.
- [ ] **Step 3: Run the sweep**, set `WAKE_TARGET`, and do a final run of all skills.
- [ ] **Step 4: Run the whole test suite** (the Tune values feed tests). Expected: green; fix any test that pinned
  an old value by updating its expected value, with the reason in the ledger.
- [ ] **Step 5: Write the results** into `docs/sim-reference.md`: every round's table, the final targets
  pass/fail, and the raw final SIM RESULT lines.
- [ ] **Step 6: Run the story sim.** Expected: `CHAPTER DONE`.
- [ ] **Step 7: Commit** "Balance grill: night village tuned (results in sim-reference)".

### Task 9: Look check, package and wrap-up

**Files:**
- Modify: anything the shots show broken, within this plan's files.
- Modify: `docs/third-party-assets.md` (the Free Spells systems now used).

- [ ] **Step 1: Take rendered shots** of: a slam with villagers dodging; an injured villager with the tag; the
  player healing (aura); a friend healing; the guidance at Wake, at GoBell with the glowing bell, and at Heal; and
  drum waves. Expected: each reads at game distance, no effect hides the moon or the red circles, the injured pose
  reads as hurt, and the labels aren't cluttered. Fix and re-shoot until it does.
- [ ] **Step 2: Package Windows** (`Tools/package.ps1 -Check`). Expected: the packaged sim is saved. Note the zip
  size versus 498,297,934 bytes; the cooked growth from the new effects must be ≤ 15 MB. If it's more, drop the
  biggest effect.
- [ ] **Step 3: Run the full suite one last time.** Expected: green.
- [ ] **Step 4: Commit** the asset notes and fixes.
- [ ] **Step 5: Message the other session** that the web build can be rebuilt when its UI pass allows.
