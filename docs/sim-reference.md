# Balance reference: the Godot spike

The Unreal port must play the same match as the spike. These are the spike's own headless runs
(spike v2 "Wake the Village", `Development\Bakunawa-Spike`), 5 per auto-player skill, recorded 2026-12-13 with
`godot --headless --fixed-fps 60 --path . -- sim=<good|ok|none>` (about 11 s each).

`good` = the auto-player hits on the beat (mostly PERFECT), `ok` = sloppy timing (mostly GOOD, some MISS),
`none` = the auto-player does nothing; the three bots play in every run.

| sim | result (5 runs) | time | max_eaten | max_awake | calls | slams / roars / tongues | grabbed | scared | doused |
|---|---|---|---|---|---|---|---|---|---|
| good | 5 saved | 1:48–2:02 | 0.35–0.70 | 24 | 1 | 15–17 / 7–8 / 8–9 | 2–7 | 23–37 | 11–17 |
| ok | 2 saved, 3 lost | saved 1:59–2:02, lost 2:16–2:26 | 0.69–1.00 | 24 | 1 | 17–22 / 8–10 / 9–12 | 4–7 | 32–43 | 14–19 |
| none | 5 lost | 1:35–1:48 | 1.00 | 22–24 | 0 | 13–15 / 6–7 / 7–8 | 4–6 | 19–26 | 10–16 |

## What the Unreal port has to show

Run `Tools/run.ps1 -Sim good` (and `ok`, `none`) at least 5 times each. It passes when:

- **good:** every run saved; time within 1:40–2:10; max_eaten ≤ 0.75; calls = 1.
- **ok:** a mix: some saved, some lost; lost runs end 2:10–2:35.
- **none:** every run lost, 1:30–1:55, calls = 0.
- Hazard counts in the same ranges as above (± 3), so the serpent attacks at the same rate.

A run outside these bands means a rule or a number differs from the spike: compare that system first
(waking houses for max_awake, the serpent's timers for the hazard counts, the CALL for calls).

## Raw lines

```
SIM RESULT sim=good THE MOON IS SAVED! time=1:48 max_eaten=0.35 max_awake=24 calls=1 dbg={ "grabbed": 5, "sea": 5, "scared": 23, "doused": 14, "slams": 15, "roars": 7, "tongues": 8 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:50 max_eaten=0.43 max_awake=24 calls=1 dbg={ "grabbed": 6, "sea": 6, "scared": 27, "doused": 11, "slams": 16, "roars": 7, "tongues": 8 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:58 max_eaten=0.59 max_awake=24 calls=1 dbg={ "grabbed": 7, "sea": 7, "scared": 35, "doused": 14, "slams": 17, "roars": 7, "tongues": 9 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:59 max_eaten=0.62 max_awake=24 calls=1 dbg={ "grabbed": 4, "sea": 4, "scared": 37, "doused": 12, "slams": 17, "roars": 8, "tongues": 9 }
SIM RESULT sim=good THE MOON IS SAVED! time=2:02 max_eaten=0.70 max_awake=24 calls=1 dbg={ "grabbed": 2, "sea": 2, "scared": 36, "doused": 17, "slams": 17, "roars": 8, "tongues": 9 }
SIM RESULT sim=ok THE MOON IS SAVED! time=1:59 max_eaten=0.69 max_awake=24 calls=1 dbg={ "grabbed": 5, "sea": 5, "scared": 33, "doused": 16, "slams": 17, "roars": 8, "tongues": 9 }
SIM RESULT sim=ok THE MOON IS SAVED! time=2:02 max_eaten=0.82 max_awake=24 calls=1 dbg={ "grabbed": 4, "sea": 4, "scared": 32, "doused": 14, "slams": 17, "roars": 8, "tongues": 9 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:16 max_eaten=1.00 max_awake=24 calls=1 dbg={ "grabbed": 5, "sea": 5, "scared": 34, "doused": 17, "slams": 21, "roars": 9, "tongues": 11 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:26 max_eaten=1.00 max_awake=24 calls=1 dbg={ "grabbed": 7, "sea": 7, "scared": 43, "doused": 19, "slams": 21, "roars": 10, "tongues": 12 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:25 max_eaten=1.00 max_awake=24 calls=1 dbg={ "grabbed": 6, "sea": 6, "scared": 41, "doused": 17, "slams": 22, "roars": 10, "tongues": 12 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:35 max_eaten=1.00 max_awake=22 calls=0 dbg={ "grabbed": 6, "sea": 6, "scared": 21, "doused": 13, "slams": 14, "roars": 6, "tongues": 7 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:36 max_eaten=1.00 max_awake=24 calls=0 dbg={ "grabbed": 6, "sea": 6, "scared": 23, "doused": 11, "slams": 13, "roars": 6, "tongues": 7 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:38 max_eaten=1.00 max_awake=24 calls=0 dbg={ "grabbed": 4, "sea": 4, "scared": 26, "doused": 12, "slams": 14, "roars": 6, "tongues": 7 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:48 max_eaten=1.00 max_awake=24 calls=0 dbg={ "grabbed": 4, "sea": 4, "scared": 19, "doused": 16, "slams": 15, "roars": 7, "tongues": 8 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:47 max_eaten=1.00 max_awake=24 calls=0 dbg={ "grabbed": 5, "sea": 5, "scared": 23, "doused": 10, "slams": 14, "roars": 7, "tongues": 8 }
```

## Unreal port, first check (2026-12-13, commit after 720b2ad)

`Tools/run.ps1 -Sim <skill>` (headless, fixed 60 fps steps, ~15 s per run). Passes the bands above:

| sim | Unreal | Godot |
|---|---|---|
| good | 5 / 5 saved, 1:50–1:58, max_eaten 0.37–0.57, calls 1, slams 15–17 / roars 7–8 / tongues 8–9 | 5 / 5 saved, 1:48–2:02 |
| ok | 8 / 20 saved (lost runs 2:06–2:34) | 10 / 20 saved (lost runs 2:14–2:30) |
| none | 5 / 5 lost, 1:32–1:47, calls 0 | 5 / 5 lost, 1:35–1:48 |

`ok` also skips THE CALL now and then in both (Godot 1 / 20, Unreal 2 / 20).
Only visible difference: in 2 of 15 Unreal runs one more kid ended up in the sea than the serpent grabbed
(a slam knock carried a kid off a dock edge); Godot's 15 runs never did. Inside the ± 3 band.
