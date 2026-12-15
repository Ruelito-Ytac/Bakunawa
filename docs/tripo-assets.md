# Tripo models for Bakunawa (Chapter 0)

The jam asks for Tripo-made 3D. Today the game is dressed with Fab packs (houses, fences, crates, boats), the UE5
mannequins (every person) and graybox shapes (the Bakunawa, the drum, the bell, the torches). This list is what to
generate so the things that matter most are Tripo's, and Filipino.

Rewritten 2026-12-14 for the current game (look pass 4 "realistic stylized", Chapter 0 story, ground blend pass).

## In the game (2026-12-15)

| Tripo file (`Tripo/tripo_convert_<id>.fbx`) | Asset | Replaced |
|---|---|---|
| `0d43c436`, `34c7a690`, `696a9bbb`, `a5cf5694` | `SM_BahayKubo_A/B/C/D` | the pack houses on the 12 house spots (`HouseKit.cpp`; kids bang at the ladder's foot) and the two mills |
| `18a36af2` | `SM_Drum` | Lolo's brown cylinder |
| `cdee4ab6`, `50fa0cf0` | `SM_Bell`, `SM_BellFrame` | the bell cylinder and its box posts |
| `3a2daf3f` | `SM_Bangka` | Chapter 0's rowboat and the boats on the beach (3 m hull, outriggers 3.06 m across) |
| `cd92c2a5`, `dc9dab62`, `415bcc0a` | `SM_CoconutPalm_A/B`, `SM_BananaPlant` | new: palms on the beach's ends and around the village, bananas by the houses (the StyleHex forest stays further back) |

Still to make: the Bakunawa (section 1), the people (section 2), the sulo torch pole, the palayok + sandok (section 3)
and the village flavour props (section 4).

## How to bring a model in

1. Generate in Tripo with the prompt below plus the style line. Export **FBX** (or GLB) with textures embedded.
2. People: use Tripo's **auto-rig** (humanoid) and export the rigged model. They become skeletal meshes, retargeted
   onto the UE mannequin skeleton (`SK_Mannequin`), so they keep every animation the game already plays (idle, walk,
   jog, jump, the pot bang, Lola's idle).
3. Put the FBX (with its `.fbm` texture folder) in `Tripo/`, add its id and the exact file name below to `TRIPO` in
   `Tools/make_assets.py`, then `Tools/run.ps1 -MakeAssets -Only tripo`: it imports every model into
   `/Game/Bakunawa/Models/` (an `M_Tripo` instance per model) and logs its bounds in `Saved/Logs/BakunawaAssets.log`.
   `M_Tripo` draws both sides: Tripo models are hollow shells, so one-sided a roof slope seen from below and the far
   wall seen through a window vanish. A plant that stands taller than the follow camera where it goes (the banana)
   goes in `TRIPO_FADE`: its instance sits on `M_TripoFoliage`, whose leaves dither out within ~2.5 m of the camera.
4. Tell Claude which files are in. Each one is a path swap in `Source/Bakunawa/Look.h`, plus
   `Tools/run.ps1 -FabAssets` so it ships in the package. The game does **not** pick models up by name by itself.
5. Exact size does not matter: the game scales every model to the target size below. Base at the origin, +Z up.

**Style line (add to every prompt):** *stylized realistic game asset, hand-painted PBR textures, soft bevels, chunky
readable shapes, warm natural colours, single object centred, plain background, no text.*
The scene's light does the mood (warm day, blue moonlight going red at the eclipse), so keep the textures mid-value.

## 1. The Bakunawa (graybox now: boxes and balls; the star of the game)

| File | Replaces | Target size (m) | Faces | Polys | Prompt |
|---|---|---|---|---|---|
| `SM_BakunawaHead` | skull box, brow box, ball eyes | 7 wide × 4 high × 11 long | the snout | 20–40k | head of the Bakunawa, the giant sea serpent dragon of Philippine myth that swallows the moon, long crocodile-like snout, fish gills and fins at the cheeks, curved horns, glowing pale eyes, mouth closed, NO lower jaw |
| `SM_BakunawaJaw` | jaw box + red mouth box | 5.6 wide × 1.2 high × 10 long, pivot at the hinge (back end) | the chin | 5–10k | lower jaw of a giant sea serpent dragon, rows of sharp teeth, red mouth inside, separate piece |
| `SM_BakunawaSegment` | 44 body balls (1.8–8.8 m) | 1 across (the game scales it) | along the body | 2–4k | one round body segment of a sea serpent, blue-grey fish scales, a fin ridge along the top, seamless front and back |
| `SM_BakunawaTail` | tail box | 3 wide × 3 high × 12 long | the tip | 3–6k | tail fin of a giant sea serpent, wide fan-shaped fish fin, blue-grey scales |
| `SM_BakunawaTongue` (optional) | tongue box | 1 wide × 0.6 high × 1 long piece, stretched by the game | the tip | 1–2k | forked red tongue tip of a sea serpent |

## 2. People (UE mannequins now; rig them all)

| File | Who | Height (m) | Polys | Prompt |
|---|---|---|---|---|
| `SKM_KidPlayer` | the player | 1.65 | 10–20k | Filipino village boy about 10 years old, barefoot, shorts and a loose faded t-shirt, short black hair, A-pose |
| `SKM_KidAna` | Ana | 1.65 | 10–20k | Filipino village girl about 10 years old, barefoot, simple duster dress, black hair in a ponytail, A-pose |
| `SKM_KidBen` | Ben | 1.65 | 10–20k | Filipino village boy about 11 years old, barefoot, sando tank top and shorts, messy hair, A-pose |
| `SKM_KidCaloy` | Caloy (falls in the sea) | 1.65 | 10–20k | small chubby Filipino village boy about 8 years old, barefoot, oversized shirt, buzz cut, A-pose |
| `SKM_Lola` | Lola, the grandmother | 1.55 | 10–20k | elderly Filipino grandmother, grey hair in a bun, embroidered kimona blouse and patadyong wrap skirt, kind face, A-pose |
| `SKM_Lolo` | Lolo, the drummer | 1.75 | 10–20k | elderly Filipino grandfather, thin, white hair, salakot hat on his back, barong-style shirt and rolled trousers, A-pose |
| `SKM_VillagerMan` | sleeping grown-ups | 1.8 | 8–15k | Filipino fisherman in sleepwear, loose sando and shorts, sleepy face, A-pose |
| `SKM_VillagerWoman` | sleeping grown-ups | 1.8 | 8–15k | Filipino village woman in a duster nightgown, hair down, sleepy face, A-pose |
| `SKM_VillagerChild` | sleeping children | 1.3 | 6–12k | small Filipino child in pajamas, sleepy, A-pose |

## 3. Story objects (graybox or pack props now)

| File | Replaces | Target size (m) | Faces | Polys | Prompt |
|---|---|---|---|---|---|
| `SM_Drum` | Lolo's drum (brown cylinder) | 2.2 across × 1.4 tall | any | 3–6k | big Filipino wooden log drum, carved hardwood body, animal-skin head lashed with rattan rope |
| `SM_Bell` | the bell (cylinder) | 1.7 across × 1.3 tall, pivot at the top hook | any | 2–5k | old bronze Philippine church bell (kampana), green patina, cracked rim |
| `SM_BellFrame` | two posts + a beam (boxes) | 3.6 tall × 3.2 wide | along the beam | 2–5k | bell frame made of thick bamboo poles, two posts and a crossbeam, rattan lashing |
| `SM_Sulo` | the torches (pole + flame ball) | 2.2 tall to the cup (the game adds the flame and light) | any | 1–2k | Filipino bamboo torch (sulo), a bamboo pole with a coconut-shell oil cup on top, no flame |
| `SM_Bangka` | the bangka (Fantastic rowboat) | 3.6 long | the bow | 5–10k | small Filipino outrigger fishing boat (bangka), painted wooden hull in blue and white, bamboo outriggers on both sides |
| `SM_Palayok` | the pot every kid carries (Fantastic pot) | 0.45 across × 0.3 tall | any | 1–2k | Filipino clay cooking pot (palayok), round, soot-black bottom, small rim handles |
| `SM_Sandok` | the spoon every kid carries | 0.45 long | the scoop | 0.5–1k | Filipino coconut-shell ladle (sandok), coconut-shell bowl on a wooden handle |

## 4. Village flavour (Filipino props; the game places them with the dressing)

| File | Target size (m) | Polys | Prompt |
|---|---|---|---|
| `SM_Banga` | 0.6 tall | 1–3k | Filipino clay water jar (banga), round body, narrow neck, earthen red-brown |
| `SM_Bilao` | 0.6 across | 1–2k | Filipino woven bamboo winnowing tray (bilao) with small dried fish laid on it |
| `SM_LambatRack` | 2.5 wide × 1.8 tall | 3–6k | fishing net (lambat) hung to dry on a bamboo pole rack, floats on the net |
| `SM_Bubo` | 0.9 long | 1–3k | Filipino bamboo fish trap (bubo), woven cone basket |
| `SM_TuyoRack` | 2 long × 1 tall | 2–4k | low bamboo rack with rows of dried fish (tuyo) drying in the sun |
| `SM_BambooBench` | 1.8 long | 1–3k | Filipino bamboo bench (papag), split-bamboo seat on four legs |
| `SM_BambooFence` | 2 long × 1.1 tall | 1–3k | Filipino bamboo fence segment (bakod), criss-cross split bamboo between posts |
| `SM_Parol` (optional, glows at night) | 0.6 across | 1–2k | Filipino parol star lantern, five-pointed star of bamboo and paper, two tails |
| `SM_CoconutPile` | 0.8 across | 1–3k | pile of green and brown coconuts, a few husked |

## 5. Optional: bigger swaps (each changes the look a lot)

| File | Target size (m) | Polys | Prompt | Note |
|---|---|---|---|---|
| `SM_BahayKubo_A/B/C` | 5–8 wide, roof peak 6–8 | 10–25k each | Filipino bahay kubo house on bamboo stilts, woven sawali bamboo walls, thick nipa thatch roof, bamboo ladder to the door, window with a wooden prop-up shutter | Would replace the pack houses you picked. Three variants, door on the long side. |
| `SM_CoconutPalm` | 8–10 tall | 5–10k | tall leaning coconut palm tree with coconuts, stylized | You asked for StyleHex-only foliage, so only if you want palms on the beach. |
| `SM_BananaPlant` | 3 tall | 3–6k | banana plant with wide torn leaves and a bunch of green bananas | Same foliage note. |

Not models (shaders, nothing to make): the moon and its bite, the sky, stars, sea, fog, the ground, the paths.

## Notes for the devlog

- Keep each Tripo prompt and a screenshot of the result: the devlog has to show where the 3D came from.
- Suggested order: the Bakunawa (it is pure graybox and it is the star), then the kids, Lola and Lolo, then the story
  objects. Village flavour and the optional swaps only if there is time.
