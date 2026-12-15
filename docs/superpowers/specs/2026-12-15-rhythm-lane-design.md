# Rhythm lane, no SABAY, a clearer Caloy quest — design

Date: 2026-12-15. Branch base: `look-pass-5` (381bf2a). Game: Bakunawa (UE 5.9 C++, Tripo "Chapter Zero" jam).

## Intent

The user plays the web build and finds the tapping samey: one click per beat, anywhere, about 60 times to wake the
village, with "SABAY ×3!" popping up all the time. In their words: *"if you are near to bell or the bahay kubo there's a
rhythm there where there's a circle sliding, when it's near to the point you hit it; the slide of the tap circle would
be horizontal"*, and *"I don't like the sabay sabay"*. Separately, Chapter 0's "pull Caloy out" step confused them: the
marker said "Caloy 3 m", they pressed Space (jump) next to him and nothing happened.

What success looks like: tapping happens at places that matter (the bell, a sleeping family's door, the CALL), shown
as a readable horizontal note lane; no SABAY anywhere; a new player at Caloy knows what to press.

## Goals

1. A horizontal **rhythm lane** on the HUD: circles slide toward a fixed hit point, one per drum beat; you click when a
   circle reaches the point.
2. The lane is the only rhythm UI: the shrinking beat ring goes.
3. **SABAY goes**: no multiplier, no popup, no door bonus, no Chapter 0 SABAY lesson.
4. Bantay Buwan (the match) still plays inside the documented balance bands (`docs/sim-reference.md`).
5. Chapter 0 still teaches everything it needs and finishes (`-sim=story` CHAPTER DONE).
6. The Caloy step says what to do when you are close enough, and Space works there too.

## Non-goals

- No per-house rhythm patterns, holds, two-button notes or new instruments: one circle per beat of Lolo's drum.
- No change to the drum's tempo (96 → 108 BPM), the judge windows (PERFECT ±70 ms, GOOD ±140 ms) or the half-beat
  lockout after a MISS.
- No auto timing calibration (the `[` / `]` offset keys stay as they are).
- No change to the web page or the packaging.

## Anti-goals

- The lane must never hide your kid, a hazard circle (slam, tongue) or the story's dialogue box.
- A click must never be swallowed silently: if it does nothing, the player must be able to see why (no lane shown).
- Nothing may make the match unwinnable for `ok` players or winnable by doing nothing.

## Constraints

- The whole HUD is drawn on the UE Canvas in `ABakunawaHUD` (`BakunawaHUD.cpp`); there is no UMG in the project.
- Beats come from `FBeatClock` (`BeatClock.h`); hits are judged by timestamp (`JudgeHit`), not by frame, and the
  player's `[ ]` timing offset applies to judging; the lane must draw from the same clock and offset so what you see is
  what is judged.
- Game logic is in Godot space (metres); tuning numbers live in `Tune.h` / `Story.h`.
- Tests: UE automation (`Tools/run.ps1 -Tests`, 45 today); headless sims `Tools/run.ps1 -Sim good|ok|none|story`.
- Ships to Windows (`Tools/package.ps1`) and the web (`Tools/package_web.ps1`); the web runs the mobile renderer, Canvas
  drawing is the same there.

## Approaches

| | How | Trade-off |
|---|---|---|
| **A. Canvas lane in the HUD** (chosen) | Draw the lane with the HUD's existing `Rect` / `Disc` / `Ring` / `Text` helpers, positions computed from beat times | Matches every other HUD element; nothing new to load on the web; easy to test the geometry as pure functions |
| B. UMG widget | A new widget blueprint or Slate widget | The project has no UMG; a new system for one bar |
| C. A lane in the world over the house or bell | 3D circles above the door | Moves and shrinks with the follow camera, hidden by roofs and leaves; unreadable at a glance |

A is the one sensible way here; B and C add a system or lose readability for no gain.

## The design

### 1. Where the lane is shown (and where a click bangs)

The lane shows, and a click is a pot (or bell) hit judged on the beat, only in these **rhythm spots**:

- at the bell (the existing `AtBell` rule);
- at the door of a house that can be woken now (`HouseNear` + `WakeAllowed`, inside `WAKE_R`);
- during THE CALL, wherever you are;
- in Chapter 0, during the drum lesson (`DrumAlong`), the bell lesson (below) and the bangka pull (`PullBangka`, which
  is already "on the beat: pull!").

**Away from a rhythm spot a click does only the contextual actions** it does today (pull a swimmer, relight a torch,
the story's pulls); otherwise nothing, and no lane is on screen. *(The user deferred this call: "will go to your
proposal". Their description puts the rhythm at the bell and the houses; this keeps tapping meaningful and the screen
calm while you run. Flagged for the user to check.)*

The same rule holds for the three bots: they bang only at a door they are waking, at the bell, or in THE CALL. A bot
with no house to wake goes to the bell and rings it (today an idle bot bangs wherever it stands).

**The bell has room for everyone.** Today `AtBell` counts only the one dry kid nearest the bell. From now on every dry
kid within the bell's reach (2.6 m, today's radius) is at the bell, sees the lane (the player) and rings it: each good
hit is a bell hit at `BELL_STRENGTH`. No single ringer, so a bot walking up can never take the lane away mid-bar or
swallow your clicks, and a silent kid parked there (the `none` sim) cannot block the bots' bell. *(My call, from the
builder check.)*

### 2. What the lane looks like

```
                 ┌────────────────────────────────────────────────┐
  PERFECT  +12ms │ (◎)  ←   ●   ←   ●   ←   ●                     │  Gising 2/5
                 └────────────────────────────────────────────────┘
                  hit point (left)   one circle per beat, sliding in from the right
```

- Bottom centre, where the beat ring was, above the prompt line (`H - 40`) and below the story's dialogue box.
- A dark translucent bar; the **hit point** is a ring at its left end; circles enter at the right end and slide left
  at constant speed so each reaches the hit point exactly when a PERFECT click would be made: a click's judged time is
  `Clock + Since - Latency - UserOffsetMs / 1000` (`BakunawaGame.cpp:141`), so a circle sits on the hit point at clock
  time `BeatTime(n) + Latency + UserOffsetMs / 1000`.
- The bar shows about **3 beats of lead** (builder picks 2–4 by what reads best at 96 and 108 BPM).
- Accent beats (Lolo's every-4th accent, `bAccent`) and THE CALL's 4 beats are drawn bigger and gold; the CALL's circles
  carry the syllables **I-BA- / LIK / ANG BU- / WAN!** (the existing CALL boxes at the top stay as they are).
- On a hit the circle bursts at the hit point: gold for PERFECT, white for GOOD. A missed circle greys out and slides on
  past the hit point, fading. The judge word (`PERFECT +12 ms`) stays left of the lane, as it is now left of the ring.
- The right end shows what you are playing for: at a house **"Gising 2/5"** (wake progress, which today floats over the
  house), at the bell **"KAMPANA"**, in THE CALL **"I-BA-LIK!"**.
- The lane fades in (about 0.2 s) when you enter a rhythm spot and out when you leave; circles already on the bar keep
  their beat times, so walking in mid-bar is fine.
- Friends' hits are not drawn on your lane (it is yours); their pots still sound.

### 3. SABAY removed

- `ResolveBeats`: a beat's kid noise is the plain **sum** of the hits (`MULT` / `SabayMult` go).
- The door bonus (`+0.5` when a second kid hits the same beat at a door) goes.
- The HUD's `Sabay(...)` popup (`SABAY ×N!`, "Ibalik ang buwan!") goes.
- The Chapter 0 step `Sabay` ("Hit with Ana and Ben: 2 SABAY") is **replaced by a bell lesson**: Lola sends you to the
  bell; goal "ring the bell on the beat: 4 good hits"; her lines are rewritten (the "Together, it's thunder!" line goes;
  the new lines say the bell is loud and wakes the houses near it). The step keeps its place between `DrumAlong` and
  `Wake`. Ana and Ben no longer drum along in that step.
- **THE CALL stays as it is**: you lead, and each of its 4 beats needs you plus at least 2 dry friends (`CALL_NEED_KIDS`).
  It never says "SABAY"; its banner keeps "with your friends". *(My call: it is the climax and the bots already gather
  for it; the user objected to the SABAY popups and multiplier, not to the finale.)*
- Anything that counted SABAY for stats or progress (`DayIn.SabayWithYou`, `Stats`) goes or is renamed with the step.

### 4. Balance

Taking away the multiplier and the bang-anywhere noise lowers how much noise kids make. Retune `Tune::K_PUSH`,
`Tune::K_CALL` and, if needed, `KID_CALL_SHARE` / `BELL_STRENGTH` so the match lands back in the bands of
`docs/sim-reference.md`, 5 runs each:

- `good`: every run saved, 1:40–2:10, max_eaten ≤ 0.75, calls = 1;
- `ok`: a mix of saved and lost, lost runs ending 2:10–2:35;
- `none`: every run lost, 1:30–1:55, calls = 0;
- hazard counts in the reference ranges ± 3.

The numbers are the builder's; the bands are the requirement. Record the new raw lines in `docs/sim-reference.md`
(a new section for the lane rules, the spike's lines kept).

*(My calls, from the builder check.)* The numbers the builder may change: `K_PUSH`, `K_CALL`, `KID_CALL_SHARE`,
`BELL_STRENGTH`, `VILLAGER_NOISE`, `BELL_WAKE`, `BELL_WAKE_R`, `WAKE_NEED`, `LIGHT_SLEEP_NEED`. Not changed: the serpent
(bite rates, hazard timers and sizes) and the skill of the bots and the sim auto-players (`PHit`, `TimingSd`, `React`).
If the bands cannot all be met, they give way in this order: first good's time window may stretch to 2:20; the hazard
counts move with the match length (more time, more attacks); never: `none` always loses with 0 calls, and `ok` stays
a mix of saved and lost.

### 5. The Caloy quest

- When a swimmer is in pulling reach (`SwimmerNear(Player)`, `PULL_R` 3.4 m), the floating marker over Caloy changes
  from "Caloy 3 m" to a pulsing **"CLICK!"** (and the bottom prompt stays: "CLICK: hilahin si Caloy · pull Caloy out").
  Out of reach the marker keeps its name and distance, now measured flat (as the pull is) so "3 m" never shows while
  you are out of reach.
- **Space pulls** a swimmer in reach instead of jumping (anywhere, not only in Chapter 0: in the match the same rescue
  applies to any kid in the sea). The prompt becomes "CLICK / SPACE: hilahin si …".
- While he waits, Caloy calls out **"Tulong! · Help!"** every ~3 s as floating text over him, with a splash sound.
- In the match (Bantay Buwan, and Chapter 0's night) the help is minimal *(my call, from the builder check)*: the
  pulsing "CLICK!" floats over any kid in the sea who is within your reach, and every kid in the sea calls "Tulong!"
  the same way; no new markers, distances or screen-edge arrows for swimmers.

## Order of work

*(My call, from the builder check: the user deferred "a click does nothing away from a rhythm spot" to me, and the
whole retune rests on it.)*

1. **Playable first:** the lane, the rhythm-spot rule, the bell for everyone, SABAY removed, the bell lesson, the Caloy
   help, plus a first rough retune so `-sim=good` saves the moon and `-sim=story` finishes; tests green; a web build
   the user plays.
2. **Then the full retune** (section 4, 5 runs each of good, ok and none) and the `docs/sim-reference.md` section, once
   the user has played step 1 and kept the rule. If they reverse it, only step 1's rule changes and no tuning is
   thrown away.

## Tests the builder adds or changes

- The lane's geometry as a pure function (circle x for a beat time, clock and offset): a circle is at the hit point at
  its beat time ± offset, enters at the right end `lead` beats early, and is past the hit point after it.
- The rhythm-spot rule: a click away from every rhythm spot is not a hit (no `Pending` entry, no noise, no MISS
  counted); at a door, at the bell and in THE CALL it is.
- No multiplier: N kids on one beat make exactly N× one kid's noise.
- Chapter 0: the bell step completes on 4 good bell hits; the step list no longer contains `Sabay`; `-sim=story` still
  ends CHAPTER DONE.
- Space next to a swimmer pulls them; Space with no swimmer in reach still jumps.
- Two kids at the bell both ring it (each good hit is a bell hit).
- The existing tests that name SABAY (`Bakunawa.Logic.Sabay`, story tests) change with the rule.
- Sims: the bands in section 4.

## Left to the builder

Lane size, colours, lead beats (2–4), burst and fade timings; the bell lesson's exact lines (Tagalog + English, in the
style of `Story.cpp`); how an idle bot picks its way to the bell; the retuned numbers; test names.
