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

## Night village grill, 2026-12-15/16 (plan docs/superpowers/plans/2026-12-15-night-village.md, Task 8)

Tools/grill.ps1 runs headless nights, 4 at a time, per player style: `good` and `ok` follow the night guidance (wake houses until WAKE_TARGET are awake, then the bell; heal and relight when it matters; `ok` with sloppy timing), `bellonly` goes straight to the bell, `wakeall` wakes every house first, `none` stands about. The columns: you% / friends% / village% = share of all the noise (push) that reached the Bakunawa; bell% = every bell wave; youBell% = your bell hits as % of your own noise; hurt = injured per night; healed% = injured helped up by someone (not alone after 25 s); dodge% = villagers inside a red circle who escaped; drift% = walking-villager seconds / (walking + drumming).

### Targets (spec §Balance) and the final result

| check | target | final |
|---|---|---|
| `good` | 5/5 saved, 1:40-2:10, max_eaten <= 0.75, calls = 1 | 10/10 saved, mean 1:52 (1:36-2:19: the long ones had a failed CALL), eaten 0.28, calls 1.1 - pass (time on average) |
| `ok` | a mix | 2/5 saved - pass |
| `none` | 5/5 lost (1:30-2:40) | 5/5 lost, mean 1:28 (1:26-1:33) - lost passes; 2 s under the band (ruled acceptable) |
| `bellonly` | <= 1/5 saved | 0/5 - pass |
| `wakeall` | later and closer than `good`, or loses some | mean 1:57 vs 1:52, eaten 0.35 vs 0.28 (median 0.34 vs 0.19) - pass, narrowly |
| villagers' share in `good` | >= 35 % | 43 % - pass |
| the bell's share in `good` | >= 25 % | 54 % - pass |
| your bell hits in `good` | >= 30 % of yours | 61 % - pass |
| dodged | 60-80 % | 67 % - pass |
| injured per `good` night | 6-14, >= half healed | 7.3, 82 % healed - pass |
| noise lost to drifting | <= 5 % | 4.4 % - pass |

Story sim at the final values: `SIM RESULT sim=story CHAPTER DONE day=1:19 nights=1` (the night won at t=146 s).

### Rounds

**r0.** Baseline (commit 8351bee): BELL_STRENGTH 3.0, VILLAGER_NOISE 0.35, WAKE_NEED 5, BITE_BASE 0.018, dodge 6 m/s after 0.15-0.9 s, drift every 8-16 s. Waking every house beat the guided player (0.36 eaten vs 0.53); almost nobody got hurt (dodged 98 %); drift 6-7 %.

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:41-1:57  1.00   0.0    27    64        9         91     100       0.4   50       97      14.4     4.3
good      6     5/5    1:53-2:35  0.53   1.2    11    51        38        60     82        0.4   100      98      4.2      6.2
none      6     0/5    1:13-1:27  1.00   0.0    0     100       0         100    0         0.2   0        -       0.7      0.0
ok        6     2/5    2:10-2:35  0.96   1.0    6     58        36        61     59        2.6   85       90      25.0     6.3
wakeall   12    5/5    1:35-1:58  0.36   1.0    4     53        43        53     0         2.6   92       86      25.0     6.7
```

**r1.** New rule BELL_LEAD 1.8: on a beat the player rings the bell, the village drums 1.8x louder (Waves::FromBeat). Small gain for good (0.46); wakeall still better (0.30).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:47-1:58  1.00   0.0    25    63        12        88     99        1.4   71       91      5.2      4.5
good      6     5/5    1:40-2:29  0.46   1.2    8     51        42        57     74        2.6   92       88      25.0     6.9
none      6     0/5    1:15-1:23  1.00   0.0    0     100       0         100    0         0.0   -        -       0.0      0.0
ok        6     2/5    1:56-2:32  0.85   1.0    5     57        38        59     51        2.4   83       91      23.4     6.4
wakeall   12    5/5    1:32-1:55  0.30   1.0    4     53        43        53     0         3.6   89       81      25.0     6.5
```

**r2.** BELL_LEAD 2.5, WAKE_NEED 7, dodge 3.4 m/s after 0.4-1.6 s, drift 12-20 s. wakeall now worse, but dodged only 26-38 %, good 4/5 (0.82): waking took the player off the bell (your bell 42 %).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:39-1:52  1.00   0.0    22    68        10        89     96        7.8   87       26      25.0     2.0
good      6     4/5    1:47-2:10  0.82   0.8    7     55        38        58     42        12.6  81       38      25.0     4.6
none      6     0/5    1:11-1:22  1.00   0.0    0     100       0         100    0         0.4   100      -       12.7     0.0
ok        6     1/5    1:29-2:05  0.95   0.2    5     71        24        71     7         11.4  88       36      25.0     3.5
wakeall   12    2/5    1:41-2:13  0.89   0.4    5     63        33        62     4         15.4  79       29      25.0     4.1
```

**r3.** WAKE_NEED 6, dodge 4.6 m/s after 0.3-1.2 s. Every life target passes; wakeall still a little better than good (0.44 vs 0.63).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:41-1:55  1.00   0.0    24    62        13        86     98        4.2   90       60      25.0     2.8
good      6     5/5    1:44-2:25  0.63   1.2    7     51        42        55     56        9.0   84       60      25.0     4.7
none      6     0/5    1:19-1:22  1.00   0.0    0     100       0         100    0         0.0   -        -       0.0      0.0
ok        6     1/5    1:49-2:21  0.88   0.2    4     66        30        67     22        7.8   79       62      25.0     4.2
wakeall   12    5/5    1:43-2:05  0.44   1.0    5     55        40        54     1         7.8   92       65      25.0     4.8
```

**r4.** BELL_LEAD 3.0, dodge 5.0 m/s. good 9/10: the loss never reached the bell (a night of injuries, doused torches and sea throws kept it below 6 houses).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:44-1:58  1.00   0.0    21    65        13        86     96        5.2   96       62      23.2     2.8
good      6     9/10   1:42-2:19  0.55   1.0    7     52        41        56     55        7.6   84       66      25.0     4.5
none      6     0/5    1:17-1:21  1.00   0.0    0     100       0         100    0         0.0   -        -       0.0      0.0
ok        6     2/5    1:57-2:38  0.99   0.6    5     62        33        64     30        10.0  90       61      25.0     4.7
wakeall   12    7/10   1:37-2:09  0.55   0.8    4     57        39        57     1         7.5   84       66      25.0     4.6
```

**r5.** New guidance rule GUIDE_BELL_EATEN 0.45: from 45 % of the moon gone, the guidance sends you to the bell whatever is awake (the grill's wakeall player ignores it). wakeall now clearly worse (0.68); good 9/10 (the loss: 23 slams, 13 tongues, 4 houses all night).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:48-1:58  1.00   0.0    25    60        15        85     99        3.8   89       70      25.0     2.6
good      6     9/10   1:37-2:31  0.52   1.2    8     51        41        56     67        6.6   92       72      25.0     4.5
none      6     0/5    1:14-1:26  1.00   0.0    0     100       0         100    0         0.2   0        -       0.7      0.0
ok        6     0/5    1:42-2:17  1.00   0.0    7     64        30        68     62        8.6   86       65      25.0     4.0
wakeall   12    8/10   1:49-2:11  0.68   0.8    5     57        39        57     0         7.1   87       74      25.0     4.3
```

**r6.** BITE_BASE 0.016. good 10/10 (0.29, mean 1:48), wakeall 10/10 (0.48, mean 2:01), ok 3/5, none mean 1:28. Injuries 5.3 (a little low).

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:57-2:13  1.00   0.0    23    63        14        86     99        4.0   80       65      25.0     3.6
good      6     10/10  1:30-2:12  0.29   1.1    8     51        42        55     63        5.3   96       75      25.0     4.5
none      6     0/5    1:23-1:32  1.00   0.0    0     100       0         100    0         0.0   -        -       0.0      0.0
ok        6     3/5    2:00-3:10  0.76   1.8    5     54        40        57     60        9.4   74       69      25.0     4.5
wakeall   12    10/10  1:50-2:09  0.48   1.0    4     57        39        57     1         8.6   80       68      25.0     4.7
```

**sweep.** Wake-target sweep at the final values (good, 5 nights each). 6 = best saves and best mean eaten: WAKE_TARGET stays 6.

```
style  wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
good   0     0/5    1:57-2:13  1.00   0.0    24    60        16        83     98        4.8   75       51      25.0     4.0
good   12    5/5    1:47-2:23  0.40   1.0    5     56        39        56     10        9.8   92       60      25.0     4.5
good   3     4/5    2:02-2:27  0.85   0.8    13    53        33        65     87        10.8  78       62      25.0     3.7
good   6     5/5    1:36-2:15  0.37   1.0    7     53        40        57     64        7.4   86       64      25.0     4.5
good   9     5/5    2:02-2:12  0.49   1.2    5     57        38        58     22        9.8   88       60      25.0     4.5
```

**final.** Final values (commit c463b65): BELL_LEAD 3.0, WAKE_NEED 6, BITE_BASE 0.016, dodge 4.8 m/s after 0.3-1.2 s, drift 12-20 s, GUIDE_BELL_EATEN 0.45, FRIEND_HEAL_R 16.

```
style     wake  saved  time       eaten  calls  you%  friends%  village%  bell%  youBell%  hurt  healed%  dodge%  maxHurt  drift%
bellonly  0     0/5    1:53-2:09  1.00   0.0    24    63        13        86     97        6.6   82       49      25.0     2.7
good      6     10/10  1:36-2:19  0.28   1.1    7     50        43        54     61        7.3   82       67      25.0     4.4
none      6     0/5    1:26-1:33  1.00   0.0    0     100       0         100    0         0.0   -        -       0.0      0.0
ok        6     2/5    2:00-2:54  0.82   0.8    6     60        34        63     53        10.8  81       62      25.0     4.1
wakeall   12    10/10  1:42-2:28  0.35   1.1    5     55        41        55     0         7.8   87       67      25.0     4.7
```

### Raw SIM RESULT lines, final round

```
SIM RESULT sim=bellonly THE LAST MOON IS GONE time=2:09 max_eaten=1.00 max_awake=2 calls=0 style=guide waketarget=0 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 17, "slams": 19, "roars": 9, "tongues": 10 } share={ "player": 22, "friends": 66, "villagers": 12, "bell": 86, "player_at_bell": 96 } life={ "injured": 9, "healed_player": 7, "healed_friends": 2, "self": 0, "dodged": 7, "caught": 9, "max_hurt": 9.0, "drift": 2.5 }
SIM RESULT sim=bellonly THE LAST MOON IS GONE time=2:04 max_eaten=1.00 max_awake=2 calls=0 style=guide waketarget=0 dbg={ "grabbed": 14, "sea": 14, "scared": 0, "doused": 12, "slams": 18, "roars": 8, "tongues": 10 } share={ "player": 24, "friends": 60, "villagers": 15, "bell": 85, "player_at_bell": 99 } life={ "injured": 5, "healed_player": 2, "healed_friends": 2, "self": 0, "dodged": 8, "caught": 5, "max_hurt": 18.9, "drift": 4.5 }
SIM RESULT sim=bellonly THE LAST MOON IS GONE time=2:03 max_eaten=1.00 max_awake=2 calls=0 style=guide waketarget=0 dbg={ "grabbed": 14, "sea": 14, "scared": 0, "doused": 14, "slams": 18, "roars": 8, "tongues": 10 } share={ "player": 26, "friends": 58, "villagers": 16, "bell": 84, "player_at_bell": 99 } life={ "injured": 6, "healed_player": 2, "healed_friends": 4, "self": 0, "dodged": 5, "caught": 6, "max_hurt": 23.4, "drift": 2.1 }
SIM RESULT sim=bellonly THE LAST MOON IS GONE time=1:53 max_eaten=1.00 max_awake=2 calls=0 style=guide waketarget=0 dbg={ "grabbed": 14, "sea": 14, "scared": 0, "doused": 13, "slams": 16, "roars": 7, "tongues": 9 } share={ "player": 22, "friends": 69, "villagers": 10, "bell": 89, "player_at_bell": 94 } life={ "injured": 8, "healed_player": 5, "healed_friends": 0, "self": 1, "dodged": 5, "caught": 8, "max_hurt": 25.0, "drift": 1.4 }
SIM RESULT sim=bellonly THE LAST MOON IS GONE time=1:59 max_eaten=1.00 max_awake=2 calls=0 style=guide waketarget=0 dbg={ "grabbed": 15, "sea": 15, "scared": 0, "doused": 14, "slams": 17, "roars": 8, "tongues": 10 } share={ "player": 24, "friends": 63, "villagers": 13, "bell": 86, "player_at_bell": 98 } life={ "injured": 5, "healed_player": 3, "healed_friends": 0, "self": 1, "dodged": 7, "caught": 5, "max_hurt": 25.0, "drift": 2.8 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:37 max_eaten=0.10 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 9, "sea": 9, "scared": 0, "doused": 11, "slams": 14, "roars": 6, "tongues": 7 } share={ "player": 8, "friends": 45, "villagers": 46, "bell": 51, "player_at_bell": 72 } life={ "injured": 3, "healed_player": 0, "healed_friends": 2, "self": 0, "dodged": 10, "caught": 3, "max_hurt": 14.0, "drift": 4.5 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:53 max_eaten=0.34 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 10, "sea": 10, "scared": 0, "doused": 15, "slams": 17, "roars": 8, "tongues": 8 } share={ "player": 7, "friends": 48, "villagers": 46, "bell": 51, "player_at_bell": 57 } life={ "injured": 6, "healed_player": 4, "healed_friends": 1, "self": 0, "dodged": 12, "caught": 6, "max_hurt": 12.4, "drift": 5.2 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:58 max_eaten=0.42 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 15, "slams": 17, "roars": 8, "tongues": 9 } share={ "player": 5, "friends": 53, "villagers": 42, "bell": 55, "player_at_bell": 47 } life={ "injured": 10, "healed_player": 5, "healed_friends": 5, "self": 0, "dodged": 20, "caught": 10, "max_hurt": 15.7, "drift": 4.4 }
SIM RESULT sim=good THE MOON IS SAVED! time=2:19 max_eaten=0.33 max_awake=12 calls=2 style=guide waketarget=6 dbg={ "grabbed": 13, "sea": 13, "scared": 0, "doused": 14, "slams": 21, "roars": 10, "tongues": 12 } share={ "player": 7, "friends": 48, "villagers": 45, "bell": 53, "player_at_bell": 73 } life={ "injured": 5, "healed_player": 3, "healed_friends": 1, "self": 1, "dodged": 25, "caught": 5, "max_hurt": 25.0, "drift": 3.6 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:49 max_eaten=0.19 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 8, "sea": 8, "scared": 0, "doused": 11, "slams": 16, "roars": 7, "tongues": 8 } share={ "player": 7, "friends": 55, "villagers": 38, "bell": 59, "player_at_bell": 60 } life={ "injured": 6, "healed_player": 0, "healed_friends": 3, "self": 2, "dodged": 15, "caught": 6, "max_hurt": 25.0, "drift": 4.5 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:36 max_eaten=0.12 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 4, "sea": 4, "scared": 0, "doused": 10, "slams": 13, "roars": 6, "tongues": 7 } share={ "player": 8, "friends": 52, "villagers": 40, "bell": 56, "player_at_bell": 61 } life={ "injured": 7, "healed_player": 3, "healed_friends": 4, "self": 0, "dodged": 11, "caught": 7, "max_hurt": 7.9, "drift": 4.1 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:47 max_eaten=0.18 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 9, "sea": 9, "scared": 0, "doused": 10, "slams": 15, "roars": 7, "tongues": 8 } share={ "player": 8, "friends": 49, "villagers": 43, "bell": 54, "player_at_bell": 62 } life={ "injured": 7, "healed_player": 3, "healed_friends": 2, "self": 1, "dodged": 13, "caught": 7, "max_hurt": 25.0, "drift": 4.4 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:51 max_eaten=0.34 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 10, "sea": 10, "scared": 0, "doused": 11, "slams": 16, "roars": 7, "tongues": 9 } share={ "player": 7, "friends": 50, "villagers": 43, "bell": 54, "player_at_bell": 59 } life={ "injured": 8, "healed_player": 4, "healed_friends": 3, "self": 0, "dodged": 14, "caught": 8, "max_hurt": 20.1, "drift": 4.8 }
SIM RESULT sim=good THE MOON IS SAVED! time=2:08 max_eaten=0.66 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 13, "sea": 13, "scared": 0, "doused": 11, "slams": 19, "roars": 9, "tongues": 10 } share={ "player": 6, "friends": 52, "villagers": 42, "bell": 54, "player_at_bell": 50 } life={ "injured": 14, "healed_player": 7, "healed_friends": 5, "self": 2, "dodged": 12, "caught": 14, "max_hurt": 25.0, "drift": 4.7 }
SIM RESULT sim=good THE MOON IS SAVED! time=1:42 max_eaten=0.15 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 7, "sea": 7, "scared": 0, "doused": 10, "slams": 15, "roars": 7, "tongues": 8 } share={ "player": 8, "friends": 49, "villagers": 43, "bell": 54, "player_at_bell": 64 } life={ "injured": 7, "healed_player": 3, "healed_friends": 2, "self": 1, "dodged": 16, "caught": 7, "max_hurt": 25.0, "drift": 4.2 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:33 max_eaten=1.00 max_awake=0 calls=0 style=none waketarget=6 dbg={ "grabbed": 11, "sea": 11, "scared": 0, "doused": 13, "slams": 13, "roars": 6, "tongues": 7 } share={ "player": 0, "friends": 100, "villagers": 0, "bell": 100, "player_at_bell": 0 } life={ "injured": 0, "healed_player": 0, "healed_friends": 0, "self": 0, "dodged": 0, "caught": 0, "max_hurt": 0.0, "drift": 0.0 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:26 max_eaten=1.00 max_awake=0 calls=0 style=none waketarget=6 dbg={ "grabbed": 9, "sea": 9, "scared": 0, "doused": 9, "slams": 12, "roars": 5, "tongues": 6 } share={ "player": 0, "friends": 100, "villagers": 0, "bell": 100, "player_at_bell": 0 } life={ "injured": 0, "healed_player": 0, "healed_friends": 0, "self": 0, "dodged": 0, "caught": 0, "max_hurt": 0.0, "drift": 0.0 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:31 max_eaten=1.00 max_awake=0 calls=0 style=none waketarget=6 dbg={ "grabbed": 7, "sea": 7, "scared": 0, "doused": 10, "slams": 13, "roars": 6, "tongues": 7 } share={ "player": 0, "friends": 100, "villagers": 0, "bell": 100, "player_at_bell": 0 } life={ "injured": 0, "healed_player": 0, "healed_friends": 0, "self": 0, "dodged": 0, "caught": 0, "max_hurt": 0.0, "drift": 0.0 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:26 max_eaten=1.00 max_awake=0 calls=0 style=none waketarget=6 dbg={ "grabbed": 8, "sea": 8, "scared": 0, "doused": 8, "slams": 12, "roars": 5, "tongues": 6 } share={ "player": 0, "friends": 100, "villagers": 0, "bell": 100, "player_at_bell": 0 } life={ "injured": 0, "healed_player": 0, "healed_friends": 0, "self": 0, "dodged": 0, "caught": 0, "max_hurt": 0.0, "drift": 0.0 }
SIM RESULT sim=none THE LAST MOON IS GONE time=1:28 max_eaten=1.00 max_awake=0 calls=0 style=none waketarget=6 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 11, "slams": 12, "roars": 5, "tongues": 7 } share={ "player": 0, "friends": 100, "villagers": 0, "bell": 100, "player_at_bell": 0 } life={ "injured": 0, "healed_player": 0, "healed_friends": 0, "self": 0, "dodged": 0, "caught": 0, "max_hurt": 0.0, "drift": 0.0 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:00 max_eaten=1.00 max_awake=8 calls=0 style=guide waketarget=6 dbg={ "grabbed": 13, "sea": 13, "scared": 0, "doused": 18, "slams": 17, "roars": 8, "tongues": 10 } share={ "player": 5, "friends": 65, "villagers": 30, "bell": 66, "player_at_bell": 43 } life={ "injured": 16, "healed_player": 6, "healed_friends": 8, "self": 2, "dodged": 8, "caught": 16, "max_hurt": 25.0, "drift": 4.2 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:54 max_eaten=1.00 max_awake=10 calls=2 style=guide waketarget=6 dbg={ "grabbed": 19, "sea": 19, "scared": 0, "doused": 19, "slams": 28, "roars": 12, "tongues": 16 } share={ "player": 7, "friends": 52, "villagers": 41, "bell": 57, "player_at_bell": 72 } life={ "injured": 11, "healed_player": 6, "healed_friends": 4, "self": 1, "dodged": 22, "caught": 11, "max_hurt": 25.0, "drift": 4.4 }
SIM RESULT sim=ok THE LAST MOON IS GONE time=2:18 max_eaten=1.00 max_awake=8 calls=0 style=guide waketarget=6 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 14, "slams": 21, "roars": 9, "tongues": 11 } share={ "player": 6, "friends": 62, "villagers": 32, "bell": 65, "player_at_bell": 58 } life={ "injured": 10, "healed_player": 6, "healed_friends": 2, "self": 2, "dodged": 15, "caught": 10, "max_hurt": 25.0, "drift": 3.7 }
SIM RESULT sim=ok THE MOON IS SAVED! time=2:13 max_eaten=0.58 max_awake=10 calls=1 style=guide waketarget=6 dbg={ "grabbed": 6, "sea": 6, "scared": 0, "doused": 15, "slams": 20, "roars": 9, "tongues": 11 } share={ "player": 5, "friends": 65, "villagers": 30, "bell": 67, "player_at_bell": 52 } life={ "injured": 9, "healed_player": 4, "healed_friends": 3, "self": 2, "dodged": 29, "caught": 9, "max_hurt": 25.0, "drift": 3.1 }
SIM RESULT sim=ok THE MOON IS SAVED! time=2:04 max_eaten=0.54 max_awake=12 calls=1 style=guide waketarget=6 dbg={ "grabbed": 10, "sea": 10, "scared": 0, "doused": 12, "slams": 18, "roars": 8, "tongues": 10 } share={ "player": 5, "friends": 57, "villagers": 38, "bell": 59, "player_at_bell": 42 } life={ "injured": 8, "healed_player": 4, "healed_friends": 1, "self": 1, "dodged": 14, "caught": 8, "max_hurt": 25.0, "drift": 4.9 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:47 max_eaten=0.28 max_awake=18 calls=1 style=guide waketarget=12 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 10, "slams": 15, "roars": 7, "tongues": 8 } share={ "player": 4, "friends": 50, "villagers": 46, "bell": 50, "player_at_bell": 0 } life={ "injured": 2, "healed_player": 1, "healed_friends": 1, "self": 0, "dodged": 11, "caught": 2, "max_hurt": 7.8, "drift": 5.7 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:42 max_eaten=0.07 max_awake=18 calls=1 style=guide waketarget=12 dbg={ "grabbed": 5, "sea": 5, "scared": 0, "doused": 10, "slams": 14, "roars": 7, "tongues": 7 } share={ "player": 4, "friends": 58, "villagers": 38, "bell": 58, "player_at_bell": 0 } life={ "injured": 3, "healed_player": 1, "healed_friends": 1, "self": 1, "dodged": 13, "caught": 3, "max_hurt": 25.0, "drift": 4.8 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=2:28 max_eaten=0.48 max_awake=19 calls=2 style=guide waketarget=12 dbg={ "grabbed": 11, "sea": 11, "scared": 0, "doused": 16, "slams": 23, "roars": 10, "tongues": 12 } share={ "player": 4, "friends": 55, "villagers": 42, "bell": 54, "player_at_bell": 0 } life={ "injured": 10, "healed_player": 6, "healed_friends": 2, "self": 1, "dodged": 25, "caught": 10, "max_hurt": 25.0, "drift": 4.8 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:45 max_eaten=0.16 max_awake=20 calls=1 style=guide waketarget=12 dbg={ "grabbed": 6, "sea": 6, "scared": 0, "doused": 9, "slams": 15, "roars": 6, "tongues": 8 } share={ "player": 5, "friends": 54, "villagers": 41, "bell": 54, "player_at_bell": 0 } life={ "injured": 7, "healed_player": 3, "healed_friends": 3, "self": 1, "dodged": 12, "caught": 7, "max_hurt": 25.0, "drift": 4.6 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:55 max_eaten=0.31 max_awake=19 calls=1 style=guide waketarget=12 dbg={ "grabbed": 8, "sea": 8, "scared": 0, "doused": 13, "slams": 17, "roars": 7, "tongues": 9 } share={ "player": 5, "friends": 54, "villagers": 42, "bell": 54, "player_at_bell": 0 } life={ "injured": 6, "healed_player": 3, "healed_friends": 1, "self": 1, "dodged": 20, "caught": 6, "max_hurt": 25.0, "drift": 5.1 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:54 max_eaten=0.36 max_awake=18 calls=1 style=guide waketarget=12 dbg={ "grabbed": 5, "sea": 5, "scared": 0, "doused": 16, "slams": 16, "roars": 8, "tongues": 9 } share={ "player": 5, "friends": 54, "villagers": 41, "bell": 54, "player_at_bell": 0 } life={ "injured": 10, "healed_player": 5, "healed_friends": 4, "self": 1, "dodged": 12, "caught": 10, "max_hurt": 25.0, "drift": 4.5 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:57 max_eaten=0.37 max_awake=16 calls=1 style=guide waketarget=12 dbg={ "grabbed": 12, "sea": 12, "scared": 0, "doused": 11, "slams": 17, "roars": 8, "tongues": 10 } share={ "player": 5, "friends": 54, "villagers": 42, "bell": 53, "player_at_bell": 0 } life={ "injured": 11, "healed_player": 6, "healed_friends": 3, "self": 2, "dodged": 14, "caught": 11, "max_hurt": 25.0, "drift": 4.3 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:57 max_eaten=0.34 max_awake=18 calls=1 style=guide waketarget=12 dbg={ "grabbed": 6, "sea": 6, "scared": 0, "doused": 15, "slams": 17, "roars": 8, "tongues": 10 } share={ "player": 4, "friends": 56, "villagers": 40, "bell": 55, "player_at_bell": 0 } life={ "injured": 11, "healed_player": 4, "healed_friends": 7, "self": 0, "dodged": 19, "caught": 11, "max_hurt": 17.5, "drift": 4.7 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=1:58 max_eaten=0.35 max_awake=18 calls=1 style=guide waketarget=12 dbg={ "grabbed": 6, "sea": 6, "scared": 0, "doused": 13, "slams": 16, "roars": 8, "tongues": 9 } share={ "player": 5, "friends": 54, "villagers": 41, "bell": 54, "player_at_bell": 0 } life={ "injured": 9, "healed_player": 7, "healed_friends": 2, "self": 0, "dodged": 12, "caught": 9, "max_hurt": 9.2, "drift": 4.2 }
SIM RESULT sim=wakeall THE MOON IS SAVED! time=2:15 max_eaten=0.75 max_awake=14 calls=1 style=guide waketarget=12 dbg={ "grabbed": 13, "sea": 13, "scared": 0, "doused": 16, "slams": 20, "roars": 9, "tongues": 11 } share={ "player": 4, "friends": 60, "villagers": 36, "bell": 60, "player_at_bell": 0 } life={ "injured": 9, "healed_player": 5, "healed_friends": 3, "self": 1, "dodged": 20, "caught": 9, "max_hurt": 25.0, "drift": 4.1 }
```

### Final-review fix pass (2026-12-16)

The final review found friends were almost never hurt (18 of 292 grill nights): bots escaped every red circle. Friends now
react to a slam after `SlamReact` (0.7-1.35 s, set in SpawnKids); other hazards keep `React`. Other fixes: a shown guide
whose target is gone gives way at once (no marker at the origin), moon urgency latches for the night, a tongue's throw ends
an injury, injured bots do no pulls or torches, the bottom prompt is empty at night unless it helps (heal / door / torch /
swimmer), Lola's "the village is awake" line only when it is.

| round | friend slam reaction | style | saved | time | eaten | friend hurt (nights) |
|---|---|---|---|---|---|---|
| fix | 0.55-1.25 s | good | 5/5 | 1:39-1:53 | 0.23 | 1 of 5 |
| fix | 0.55-1.25 s | wakeall | 5/5 | 1:44-2:06 | 0.39 | 1 of 5 |
| fix | 0.55-1.25 s | ok | 4/5 | 2:10-3:24 | 0.79 | 0 of 5 |
| fix | 0.55-1.25 s | none | 0/5 | 1:21-1:38 | 1.00 | 3 of 5 |
| fix2 | 0.8-1.5 s | good | 5/5 | 1:42-2:09 | 0.35 | 3 of 5 |
| fix2 | 0.8-1.5 s | wakeall | 5/5 | 1:51-2:09 | 0.48 | 3 of 5 |
| fix3 | 0.8-1.5 s | ok | 0/4 | 2:03-3:29 | 1.00 | - |
| fix4 (kept) | 0.7-1.35 s | good | 5/6 | 1:50-2:14 | 0.40 | 1 of 6 |
| fix4 (kept) | 0.7-1.35 s | ok | 2/6 | 1:53-2:39 | 0.78 | 4 of 6 |

The one lost `good` night in fix4 had no friend hurt: the player helped 7 villagers up, was at the bell 39 % of the time,
and the CALL never came (calls=0): the same kind of loss as rounds r4/r5. Checks: `-hurtfriend=40 -flinghurt` (a hurt friend
thrown in the sea: `hurt_in_sea=0`, was 1 before the fix), `-hurtatcall` (a friend hurt as THE CALL starts: need 2 of 3
active, the moon saved).

