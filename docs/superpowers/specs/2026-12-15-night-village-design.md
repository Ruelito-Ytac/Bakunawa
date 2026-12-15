# The living village at night: injuries, healing, drum waves, guidance and a balance grill

Date: 2026-12-15. Branch: `look-pass-5` (cbcab51; the other session's UI-pass docs 46aa936 and 34f80ba sit on top).
Game: Bakunawa (UE 5.9 C++, Tripo "Chapter Zero" jam, submit Jan 1–31 2027).

## Intent

The user plays the night and doesn't feel the village helping. The kapitbahay walk to a drum spot, stand there, and
run home when a tail slam lands near them. Nothing shows what their drumming does: the moon bar just moves. The user
wants the night to feel like a fight the whole village is in:

1. When the Bakunawa's attack hits the other kids (Ana, Ben, Caloy) or the kapitbahay, they get **injured**. You can
   **heal or help them** so they drum again.
2. **Balance** the match so the villagers' help is felt.
3. The villagers **move around** instead of standing and drumming.
4. Every tambol sends a visible **drum wave** to the Bakunawa, so you see it get distracted. Use the "[18] Free
   Spells Niagara" pack (UrtanoVFX, already in `Content/Free_Spells`), overriding a spell so it looks like an attack
   where needed.
5. **The player must know where to go.** The user's own realisation: nothing tells the player to go to the bell,
   which should be the main attack. The player must also wake villagers first. That trade-off needs balancing.
6. An in-depth **grill** of these mechanics and the balance.

The user picked "alive and dodging" villagers (below) and approved the whole night playback ("its all good please
proceed").

## How the night works today (the grill's starting point)

The numbers, from `Tune.h` and `ResolveBeats`:

- **Noise per beat.** Each kid's good hit is a pending hit: pot 1.0 × quality, bell 2.2 × quality. Door hits count
  as pot noise, so waking costs nothing but the walk. On top, every banging, unfrozen villager adds
  `VILLAGER_NOISE` 0.35. 12 houses × 2 = 24 villagers, so a full village is 8.4 per beat. Four kids on pots make
  4.0; four kids at the bell make 8.8.
- **Noise pushes the moon back** (`K_PUSH` 0.0016 per unit) and fills IBALIK (`K_CALL` 0.0011 per unit; kids count
  only 0.4). The bite is 0.018/s + 0.0001/s per second since the rise. At 96 BPM (1.6 beats/s), a full village alone
  pushes 0.0215/s, about the bite at 40 s after the rise.
- **Waking.** `WAKE_NEED` 5 hit-qualities at a door, `WAKE_R` 3.8. The bell also nudges every sleeping house within
  16 m by 0.35 per hit.
- **Why the village isn't felt:**
  - Every slam that lands near villagers sends their **whole family home** (`ScareHome`). The house goes back to
    light sleep and must be woken again. In the spike's good runs that happened **23–37 times a match**, so the
    village is half-asleep most of the night.
  - Roars douse torches, and villagers in the dark **freeze** (no noise). That's 10–17 douses a match.
  - Their help is a silent number. Nothing travels, nothing flinches per source, and the moon bar is the only
    feedback.
  - Nothing at night tells you what to do. The HUD draws the objective and marker only in the day story
    (`bStory`), and the night has only Lola's first-time tips (`NightTip`).
- **Why the bell isn't chosen:** waking a house takes about 5 beats and yields +0.7 noise per beat forever. Standing
  at the bell yields +1.2 per beat over a pot. So the right play is "wake, then bell", but nothing says so, and the
  bell is a small step up (2.2 vs 1.0).

## Goals

1. **Injury replaces "scared home".** A slam no longer sends families home or houses back to sleep. Anyone still
   inside the slam's red circle when the tail lands is **injured**: the kapitbahay and the friend kids Ana, Ben and
   Caloy. Woken houses stay woken.
2. **Injured people** sit down hurt, stop drumming, and show a red "Sugatan" tag with heal pips above them.
3. **Healing.** Stand beside an injured person and hit **2 good beats**; they get up and drum again. The pack's
   healing effects play. Your friends heal too. Unhealed, anyone gets up by themselves after **25 s**.
4. **The player is never injured.** A slam knocks you away as today (the user approved this), so you're never stuck
   waiting.
5. **Villagers alive and dodging (the user's pick, "A"):**
   - while drumming they bob and step on the beat;
   - now and then a few walk to another drum spot;
   - when a red circle appears, they run out of it after a short, varied reaction time;
   - most escape; anyone slow, or frozen in the dark, is caught and injured.
6. **Drum waves.** Every resolved beat launches visible waves at the Bakunawa's head:
   - a small notes wave from each kid's pot hit;
   - a big golden wave from a bell hit;
   - a crowd wave from the drumming villagers that grows with their number.

   The waves **land** about 0.6 s later. Their push on the moon and the serpent's flinch happen **on landing**, with
   a hit burst at the head and a moon-bar pulse.
7. **Night guidance.** An objective line plus the world marker, through the night (match and story):
   - "Wake the houses (n/target)", marker on the best sleeping door;
   - once enough are awake, "Go to the bell: it hits the Bakunawa hardest", marker on the bell, and the bell glows;
   - at the bell, "Ring on the beat";
   - overrides: "Help the injured" when someone injured is near, "Relight the torch" when a family is frozen in the
     dark;
   - the CALL keeps its own prompt.
8. **Balance:** the bell is the main attack, but waking comes first: a sleeping village can't win. The grill (below)
   proves the numbers with auto-played nights, and its results are written down.

## Non-goals

- No new attack types. The roar still douses torches (frozen villagers in the dark), and the tongue still throws a
  kid into the sea, with today's rescue.
- No injuries in the day story. The day has no hazards, and the night's rules apply only at night.
- No player injury, health bar or game over by injury.
- No change to the rhythm judge (windows, BPM, lane).
- No new art beyond the Free Spells effects and the injured pose.

## Anti-goals (a failure even if it works)

- **Healing becomes a chore** that keeps the player from the bell all night. Heals take 2 beats, friends help, and
  people get up alone.
- **Villagers look busy but don't matter.** The grill must show their share of the push.
- **The bell is a trap or a no-brainer.** Ringing it before waking anyone must lose. Never ringing it must win
  later and closer, or lose.
- **Effects that tank the web build.** The web build must keep a steady frame rate with every wave in flight.
- **Hiding the moon or the red circles** behind waves.
- **Guidance that nags,** e.g. a marker flipping between targets every second.

## Approaches considered

- **A. Alive and dodging (picked by the user).** Villagers bob, drift between spots and run out of red circles;
  the slow ones get injured. Movement matters, and the player's role stays the same.
- **B. A parade behind the player.** Woken villagers follow you as a procession, so their noise comes from wherever
  you are. You'd feel them most, but it rewrites the whole night and its balance, and it fights the bell as a fixed
  main attack.
- **C. Cosmetic only.** Villagers wander and dance, with no effect on play. Rejected: the user wants the help
  *felt*, and injuries need movement to matter.

## Design

### Villager life (pure logic + `UpdateVillagers`)

- **States:** Home, Walking, Banging, Fleeing (kept for the end and any leftover use), plus new **Dodging** and
  **Injured**.
- **Beat life:** a banging villager hops and steps a little on each beat (`V.Hop`, a small sway or turn). That's
  animation only.
- **Drift:** each banging villager gets a timer of 8–16 s (random). When it runs out, they walk to a free spot within
  8 m (taking their spot changes) and bang again on arrival. A walking villager makes no noise, so drift must cost
  the village ≤ 5 % of its noise (checked in the grill).
- **More places to stand.** The two shore rows (`BuildSpots`) are joined by small clusters near the bell plaza and
  the inland torches, so the crowd isn't a line. Every spot must be within a torch's light (`TORCH_LIGHT_R`) and
  clear of house footprints.
- **Dodge:**
  - When a slam ring appears, each villager within `SLAM_R + 0.5` who isn't frozen or injured gets a reaction delay
    of 0.15–0.9 s (random).
  - They then run at 6 m/s, arms up, to the nearest point `SLAM_R + 1.5` from the centre, going round houses
    (`HouseKit::Detour`).
  - After the hit they walk back to a free spot.
  - **Caught** = inside `SLAM_R` when the tail lands → Injured.
  - Frozen villagers don't dodge. The dark is dangerous.

### Injury and healing

- **Who can be injured:** a villager, or Ana, Ben or Caloy, inside `SLAM_R` at the hit.
  - A friend kid is knocked as today and becomes Injured where they land.
  - A kid knocked into the sea swims instead (today's rescue), with no injury on top.
  - The player is only knocked.
- **While injured:**
  - no drumming, no waking, no noise;
  - kids can't move or act;
  - the injured pose (a new `bHurt` drive in `KidAnim`: down on one knee or sitting, head low; the builder picks
    the pose that reads at game distance);
  - an Alert-style world label "Sugatan" with pips 0/2 (the existing `FWorldLabel` Pips).
- **Healing:**
  - A kid (player or bot) within `HEAL_R` 2.2 m of an injured person hits on the beat. That's a new rhythm spot,
    `Rhythm::ESpot::Heal`, so the lane shows tap marks there.
  - Each good hit adds one pip; 2 pips heal.
  - A heal hit still counts as pot noise, so helping never costs the moon anything.
  - The pack's healing aura plays while a heal is under way, and its healing buff bursts on the heal.
  - A healed villager walks to a free spot; a healed kid goes back to their plan.
- **Self-recovery:** after `INJURY_SECS` 25 s, anyone injured gets up alone, with a smaller effect.
### Only the player wakes houses (the user's pick, "A", after the builder check)

- At night only the player wakes houses: the villagers open their doors to Lola's grandchild.
- The friends never wake. They ring the bell, heal and relight torches.
- The bell's wake nudge (`BELL_WAKE`) counts only the player's bell hits *(my call)*, so friends at the bell don't
  wake houses either.
- A friend's hit at a door is still pot noise if a friend ever stands there, but it adds no wake progress.
- This makes the user's trade-off real: every minute spent waking is a minute away from the bell.
- In `none` runs nobody wakes anyone.
- The day story is unchanged. Friends already only bang pots by day.
- **Friends' priorities** (`ChoosePlan`):
  1. pull a friend out of the sea;
  2. heal an injured kid;
  3. relight a torch that leaves families in the dark;
  4. heal an injured villager within 10 m;
  5. ring the bell (today's spots around it).

  Claims stop two friends from healing the same person.
- **The auto-player** in the sims (`bAuto`) follows the guidance instead of the friends' list, so `good` and `ok`
  play the way a guided player would.

### Drum waves

- **Logic** (pure, tested, runs headless so the sims keep their timing):
  - When a beat resolves, today's push becomes a list of waves: per kid hit (pot or bell, with its strength) and one
    village wave (`BangingCount × VILLAGER_NOISE`).
  - Each wave lands `WAVE_FLIGHT` ≈ 0.6 s later. On landing it applies its share of `Eaten` push, IBALIK fill and
    `Flinch`, with today's formulas.
  - A wave that lands after the Bite has ended (CALL, win, loss) does nothing. It's visual only.
- **Look** (only when rendering):
  - Each wave is an effect carried along an arc from its source to the serpent's head. `HeadPos` is a local in
    `ASerpent::Tick` today, so the serpent stores it and exposes a getter (my call). The builder moves the component
    each tick; that motion is our "attack" override of the pack's static spells.
  - The bell wave is bigger and gold.
  - The village wave launches from up to 3 drumming villagers per beat (rotating), with a bigger "chorus" wave every
    4th beat sized by how many villagers are drumming.
  - On landing: a small impact burst at the head, the existing flinch, and `ABakunawaHUD::PulseMoon(Strength)` (the
    other session adds this call in its UI pass).
- **Effects:**
  - Candidates: Aura_Notes and Buff_Notes (music notes, an obvious drum fit), Explosion or Circle for impacts,
    Aura_Healing and Buff_Healing for heals, and Lightning or Mana tinted gold if the notes don't read as an
    attack.
  - The builder looks at each in the existing effect gallery (`bFxGallery`) and picks.
  - Colour and size come from the component (scale, and colour user parameters where the system exposes them).
  - The pack's assets stay untouched. If a system must be changed, a copy goes to `Content/Bakunawa/FX`.
- **Budget:**
  - at most 14 wave effects in flight (oldest dropped visually, never logically);
  - no wave crosses the moon disc on screen;
  - the web download may grow by at most 15 MB.

### Night guidance (pure logic `Guide`, fed to the existing HUD fields)

- **A pure function** picks the guidance from a small input:
  - houses awake / total, and a wake target;
  - the nearest injured person and their distance;
  - a torch that leaves a family frozen;
  - whether the player is at the bell;
  - the match state.

  It returns the objective text ("Tagalog · English", with counts like "(3/6)"), the marker position and label, and
  whether you're in reach.
- **Order of priority:**
  1. CALL: today's CALL prompt; no marker.
  2. An injured person within 14 m: "Tulungan ang sugatan · Help the injured". The marker is on them, labelled with
     their name or "Kapitbahay".
  3. A torch out that leaves a family frozen, within 18 m: "Sindihan ang sulo · Relight the torch".
  4. Awake houses below the wake target: "Gisingin ang mga bahay · Wake the houses (n/target)". The marker is on the
     nearest sleeping door no friend has claimed.
  5. Otherwise: "Pumunta sa kampana · Go to the bell: it hits the Bakunawa hardest", marker on the bell. The bell
     glows: a pulsing gold reach ring, an extra light, or both.
  6. At the bell: "Patunugin sa kumpas · Ring on the beat".
- **The wake target** is a number the grill sets: the house count where "wake, then bell" beats waking every house
  and beats waking none. If every house is awake, go to the bell.
- **No flapping:** a new objective must hold for at least 1.5 s before it can change, except that the CALL always
  wins at once.
- **Story night:** Lola says first-time lines for the new moments through `NightTip`: the first injury, the first
  time the bell is the goal, and the first heal. New `ETip` values with Lola lines in `Story` are tested like the
  existing tips.
- **HUD:** the HUD today draws the objective and marker only when `bStory`. The other session's UI pass owns the
  HUD, and it agreed (2026-12-15):
  - it keeps the fields (`Objective`, `bMarker`, `MarkerG`, `MarkerLabel`, `bMarkerReach`);
  - its quest tracker draws them whenever they're set, by day or night, in the match and the story;
  - it hides them during `EMatchState::Call`;
  - a trailing "(n/6)" in the English part becomes the gold count;
  - `PulseMoon(float Strength)` lands in its Task 7.

  This work only sets the fields and calls `PulseMoon`.

### Balance targets (the grill)

The auto-player (`-sim`) plays with the bots. The match length bands are kept from `docs/sim-reference.md` so the
night stays about 2 minutes.

**New sim skills for the grill:**
- `bellonly`: the player goes straight to the bell and never wakes.
- `wakeall`: the player wakes houses until all are awake, and only then goes to the bell.
- `good` / `ok`: follow the guidance, with the wake target.
- `none`: does nothing.
- `-waketarget=N` overrides the target, for the sweep.

**SIM RESULT gains:**
- push shares: player, friends, villagers, bell;
- injured, healed by player, healed by friends, got up alone;
- dodged, caught;
- the longest time anyone stayed injured.

**Targets (≥ 5 runs each):**

| check | target |
|---|---|
| `good` | 5/5 saved, 1:40–2:10, max_eaten ≤ 0.75, calls = 1 |
| `ok` | a mix: some saved, some lost |
| `none` | 5/5 lost |
| `bellonly` | loses most runs (≤ 1/5 saved) |
| `wakeall` | saves later and closer than `good` (time and max_eaten both worse on average) or loses some |
| villagers' share of the push in `good` | ≥ 35 % |
| the bell's share in `good` | ≥ 25 % |
| villagers inside a red circle who escape | 60–80 % |
| injuries per `good` night | 6–14; at least half healed by someone before 25 s |
| noise lost to drifting | ≤ 5 % of village noise |

- **What "the bell's share" counts** *(my call after the builder check)*:
  - Every bell hit counts, and the player's own are reported on their own line.
  - An extra target makes going to the bell a real choice: in `good`, the player's bell hits are ≥ 30 % of the
    player's hits.
- **When targets conflict** *(my call)*, they give way in this order (first wins):
  1. `good` saved in about 2 minutes;
  2. `none` loses (its time band may widen to 1:30–2:40, and lost `ok` runs to 2:10–2:50);
  3. `bellonly` and `wakeall` are both worse than `good`;
  4. the shares;
  5. the old hazard-count bands.
- **Knobs the builder may turn:** this work owns `Tune.h` (the other session handed it over), so every value in it
  may move when the targets need it, including `BITE_*`, `K_PUSH`/`K_CALL`, the hazard intervals and the friends'
  accuracy. Also `BELL_STRENGTH`, `VILLAGER_NOISE`, `WAKE_NEED`, `BELL_WAKE`, `INJURY_SECS`, the
  heal hits, the dodge reaction and speed, the drift timer, and the wake target.
  - Start: bell 2.2 → 3.0.
  - Keep `K_PUSH`/`K_CALL` unless the bands demand it.
  - The other session has handed `Tune.h` to this work.
- **Sweep:** the wake target over 0, 3, 6, 9 and 12 houses (5 runs each). The best value becomes the default.
- **Records:** every grill table and its raw `SIM RESULT` lines go in a new section of `docs/sim-reference.md`.
  The old spike bands stay as history.

## Constraints

- **Pure logic in tested modules** (new files, e.g. `Village`, `Waves`, `Guide`, plus `Rhythm` / `Story`
  additions): dodge targets and catch, heal progress and self-recovery, wave schedule and landing, guidance choice.
  Automation tests `Bakunawa.*` must stay green (60/60 today, plus the new ones).
- **Headless sims** (`Tools/run.ps1 -Sim ...`) must run the same logic with no effects.
  `Tools/run.ps1 -Sim story` must still finish (`CHAPTER DONE`).
- **Shared working tree:**
  - The other session owns `BakunawaHUD.*`, `Dialogue.*`, `BakunawaPlayerController.*`, `Menu.*`, the make_assets
    UI step, `Build/Wasm/Template` and `Content/Bakunawa/UI`.
  - Before editing `BakunawaGame*.cpp/.h`, message it with the functions touched. Keep edits short, commit them at
    once and stage named files only.
  - One Unreal process (editor, game, package) at a time, announced first.
  - Prompt texts (`PromptText`) are the other session's. A heal prompt goes through it, or after its glyph change
    lands.
- **No pushes or publishes** without the user's OK.
- **Web build:** keep `Tools/package_web.ps1` boot PASS and a steady frame rate; the download grows by ≤ 15 MB.

## Left to the builder

- The exact effects from the pack and their tints, chosen in the effect gallery.
- The injured pose, and the bob and step on the beat.
- The extra stand spots' exact places (lit, off footprints).
- How the bell glows.
- The final tuning values, inside the grill's targets.
- Whether the village wave's visual sources rotate or are picked by distance to the camera.
