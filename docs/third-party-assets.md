# Third-party assets (for the jam devlog disclosure)

Jam rule: Tripo use is mandatory; other assets are allowed with rights + disclosure. Everything below came from
Fab (fab.com) under the Fab Standard License, downloaded into the user's library on 2026-12-13 (Chromisu's ground textures on 2026-12-14). The packs sit in
`Content/` but are **kept out of git** (2.6 GB, see `.gitignore`); only the assets listed in
`Source/Bakunawa/Look.h` (and what they reference) are cooked into the game, through `/Game/Bakunawa/PAL_Fab`.

| Pack (Fab listing) | Author | Folder | Used for |
|---|---|---|---|
| Lowpoly Handpainted Environment | Yevheniia Yaremko | `Content/HandPaintedEnvironment` | fine detail (normal maps) on the ground dirt + grass, the door lanterns (lamppost), fences, shore rocks, logs (its houses and mills were used until 2026-12-15, when the Tripo bahay kubo replaced them) |
| FANTASTIC - Village Pack | Tidal Flask Studios | `Content/Fantastic_Village_Pack` | fine detail (normal map) on the beach sand, the docks (rope-railed wooden bridge pieces for the walkways, plank deck for the platforms, wooden posts as pilings, banded posts as mooring posts), paddles, the pot + spoon every kid and villager bangs (re-coloured light aluminium so they read at night), baskets, fish, buckets, crates, barrels, sacks, coconuts, cooking pot, fire pit, woodpile |
| [18] Free Spells Niagara | UrtanoVFX | `Content/Free_Spells` | tail-slam shockwave, burst when a house wakes and on every kid when THE CALL works; the night village (2026-12-16): Aura_Notes trails the drum waves (villagers' recoloured amber, gold when the bell leads), Aura_Lightning recoloured gold trails the bell's wave, Explosion bursts on the Bakunawa's head when waves land, Aura_Healing / Buff_Healing on the injured and when they get up (recolouring through the systems' own Color_* user parameters) |
| Handpainted Grass & Ground Textures Free | Chromisu | `Content/Handpainted_Grass_and_Ground_Textures` | all the painted ground: beach sand on top of the shore, pebbly sand on the sloping bank into the sea, clay dirt in the village, grass at the edges and in patches |
| FREE Stylized Forest Sample | StyleHex Studio | `Content/StyleHex_Studio` | every plant: the dense grass and flower carpets on the green ground, low grass tufts in the village, bushes, broadleaf and birch trees (some groves recoloured red, pink and gold at runtime); the pebbles, stones and boulders along the shore; ground noise |
| Free Fire VFX | Vefects | `Content/Vefects` | the torches' flames (`NS_Fire_Small`), added 2026-12-15 |
| Game Animation Sample (Epic) | Epic Games | not downloaded | not used |

Engine content (Epic, free to use in Unreal projects): UE5 mannequins and the template idle / walk / jog / fall clips
(`/Game/Characters/Mannequins`), driven by the game's own C++ animation (`Source/Bakunawa/KidAnim.cpp`: IK arms for
the pot banging, drumming, swimming, cheering and cowering).

To rebuild on another machine: add the six packs to the project from the Epic launcher / Fab (same folder names),
then `Tools/run.ps1 -FabAssets`.

## Our own art
- Tripo models (made by the user in Tripo for the jam, sources in `Tripo/`, imported by `Tools/run.ps1 -MakeAssets
  -Only tripo` into `/Game/Bakunawa/Models`): the four bahay kubo, Lolo's drum, the bell and its bamboo frame, the
  bangka (Chapter 0's boat and the boats on the beach), two coconut palms and a banana plant. See `docs/tripo-assets.md`.
- `docs/brand/bakunawa-logo.png`: the Bakunawa logo (the user's own). `Tools/make_logo.py` makes the game icon
  (`Build/Windows/Application.ico`), the splash screens (`Content/Splash/`) and the project thumbnails from it.
- The far hills, the seabed and the sea (Single Layer Water) are built in code / by `Tools/make_assets.py`.

