# Tripo models for Bakunawa

The jam requires Tripo-made 3D. Everything in the game is graybox until a model is dropped in.
The game looks for each model by name below. If the file is missing it keeps the graybox,
so models can arrive one at a time and the game always runs.

## How to bring a model in

1. Generate in Tripo with the prompt below and export **FBX** (or GLB), textures embedded.
2. In the Unreal editor (open `Bakunawa.uproject`), import into `/Game/Bakunawa/Models/` and name it exactly as in the table (`SM_Kid`, `SM_Hut`, ...).
3. Import settings: **Static Mesh**, combine meshes on, generate collision **off** (the game makes its own), import materials and textures on.
4. Check the pose in the mesh editor: **feet / base at the origin, +Z up, facing +X** (the red arrow).
   If Tripo's export faces another way, set the import rotation, or tell Claude the yaw and it goes in the table.
5. Size does not have to be exact: the table scales each model to the target height below.

Look to match (mockup A, painterly glow): hand-painted texture, chunky shapes, soft bevels, muted colours.
The scene light does the mood (silver-blue moonlight going red), so keep textures mid-value, not dark and not glowing.
Add this to every prompt: *stylized hand-painted game asset, chunky simple shapes, soft colours, no text, single object, plain background.*

## The models

| File name | Replaces (graybox) | Target size (m) | Faces +X = | Poly budget | Tripo prompt |
|---|---|---|---|---|---|
| `SM_Kid` | kid: UE mannequin (Manny; Quinn for Ana), tinted | 1.65 tall | the kid's face | 8–15k | Filipino village kid, about 10 years old, barefoot, shorts and loose shirt, holding a clay cooking pot under one arm and a wooden ladle in the other hand, A-pose |
| `SM_Villager` | grown-up villager: UE mannequin | 1.8 tall | face | 6–12k | Filipino fishing-village adult in sleepwear (loose shirt, sarong), sleepy, holding a small clay pot and ladle, A-pose |
| `SM_VillagerChild` | child villager: UE mannequin | 1.3 tall | face | 5–10k | small Filipino child in pajamas holding a tiny clay pot, sleepy, A-pose |
| `SM_Hut` | stilts, floor, walls, roof prism | 5 wide × 4 deep, roof peak 7 high | the door (sea side) | 10–20k | Filipino bahay kubo nipa hut on bamboo stilts, woven bamboo walls, thick thatched nipa roof, small ladder to the door, one window beside the door |
| `SM_SerpentHead` | skull box + brow + eyes | 12 wide × 6 high × 20 long | the snout | 15–30k | Bakunawa sea serpent dragon head, Philippine myth, long snout, fish-like gills, glowing pale eyes, mouth closed, separate lower jaw not attached |
| `SM_SerpentJaw` | jaw box + mouth | 10 wide × 2 high × 18 long, pivot at the hinge (back end) | the chin | 5–10k | lower jaw of a sea serpent dragon, rows of teeth, red mouth inside |
| `SM_SerpentSegment` | body spheres (44 of them, 1.8–8.8 m) | 1 across (game scales it) | along the body | 1–3k | one round body segment of a sea serpent, blue-grey fish scales, fin ridge on top |
| `SM_Drum` | drum cylinder + skin | 2.2 across × 1.4 tall | any | 3–6k | large Filipino wooden log drum with animal-skin head, rope lashing |
| `SM_Bell` | bell cylinder | 1.7 across × 1.3 tall, pivot at the top hook | any | 2–5k | old bronze church bell, worn green patina |
| `SM_BellFrame` | two posts + beam | 3.6 tall, 3.2 wide | across the beam | 2–5k | simple wooden bell frame, two posts and a crossbeam, rope lashing |
| `SM_Torch` | pole + flame ball | 2.2 tall to the cup (flame stays as the game's light) | any | 1–2k | bamboo torch pole (sulo) with a coconut-shell cup on top, no flame |
| `SM_Pot` | the pot in every hand | 0.45 across × 0.3 tall | any | 1–2k | Filipino clay cooking pot (palayok), round, black soot on the bottom |
| `SM_Bangka` (extra, set dressing) | — | 6 long | the bow | 5–10k | small Filipino outrigger fishing boat (bangka), painted wood, bamboo outriggers |

Not models (they are shaders, nothing to make): moon and its bite, sky, stars, sea, fog, the painterly filter.
Docks and the shore stay as wood-material boxes unless there is time; a `SM_DockPlank` (4 × 0.4 × 1 m plank) would tile them.

## Notes for the devlog

- Keep the Tripo prompt and a screenshot of each result: the devlog has to show where the 3D came from.
- Kids and villagers are the UE5 mannequins for now (2026-12-13), animated by the template's ABP_Unarmed
  (kids: idle / walk / jog / jump from their movement, a punch as the pot bang) and idle / jog clips (villagers).
  A Tripo character that is rigged (Tripo auto-rig) and retargeted to the mannequin skeleton (`SK_Mannequin`,
  IK Retargeter in the editor) keeps all of these animations: export it as a **Skeletal Mesh** (`SKM_Kid`, ...)
  instead of a static one. Unrigged models still work as static meshes, but lose the animation.
