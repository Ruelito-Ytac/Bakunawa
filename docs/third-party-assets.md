# Third-party assets (for the jam devlog disclosure)

Jam rule: Tripo use is mandatory; other assets are allowed with rights + disclosure. Everything below came from
Fab (fab.com) under the Fab Standard License, downloaded into the user's library on 2026-12-13 (Chromisu's ground textures on 2026-12-14). The packs sit in
`Content/` but are **kept out of git** (2.6 GB, see `.gitignore`); only the assets listed in
`Source/Bakunawa/Look.h` (and what they reference) are cooked into the game, through `/Game/Bakunawa/PAL_Fab`.

| Pack (Fab listing) | Author | Folder | Used for |
|---|---|---|---|
| Lowpoly Handpainted Environment | Yevheniia Yaremko | `Content/HandPaintedEnvironment` | fine detail (normal maps) on the ground dirt + grass, the 12 village houses (small house, baker's house, large house, tavern, witch house; one scale, doors to the sea), the door lanterns (lamppost), the windmill with its turning wings and the woodmill behind and beside the village, shore rocks, logs |
| FANTASTIC - Village Pack | Tidal Flask Studios | `Content/Fantastic_Village_Pack` | fine detail (normal map) on the beach sand, the docks (rope-railed wooden bridge pieces for the walkways, plank deck for the platforms, wooden posts as pilings, banded posts as mooring posts), rowboats + paddles, the pot + spoon every kid and villager bangs (re-coloured light aluminium so they read at night), baskets, fish, buckets, crates, barrels, sacks, coconuts, cooking pot, fire pit, woodpile |
| [18] Free Spells Niagara | UrtanoVFX | `Content/Free_Spells` | tail-slam shockwave, burst when a house wakes and on every kid when THE CALL works |
| Handpainted Grass & Ground Textures Free | Chromisu | `Content/Handpainted_Grass_and_Ground_Textures` | all the painted ground: beach sand on top of the shore, pebbly sand on the sloping bank into the sea, clay dirt in the village, grass at the edges and in patches |
| FREE Stylized Forest Sample | StyleHex Studio | `Content/StyleHex_Studio` | every plant: the dense grass and flower carpets on the green ground, low grass tufts in the village, bushes, broadleaf and birch trees (some groves recoloured red, pink and gold at runtime); the pebbles, stones and boulders along the shore; ground noise |
| Game Animation Sample (Epic) | Epic Games | not downloaded | not used |

Engine content (Epic, free to use in Unreal projects): UE5 mannequins and the template idle / walk / jog / fall clips
(`/Game/Characters/Mannequins`), driven by the game's own C++ animation (`Source/Bakunawa/KidAnim.cpp`: IK arms for
the pot banging, drumming, swimming, cheering and cowering).

To rebuild on another machine: add the five packs to the project from the Epic launcher / Fab (same folder names),
then `Tools/run.ps1 -FabAssets`.

## Our own art
- `docs/brand/bakunawa-logo.png`: the Bakunawa logo (the user's own). `Tools/make_logo.py` makes the game icon
  (`Build/Windows/Application.ico`), the splash screens (`Content/Splash/`) and the project thumbnails from it.
- The far hills, the seabed and the sea (Single Layer Water) are built in code / by `Tools/make_assets.py`.

