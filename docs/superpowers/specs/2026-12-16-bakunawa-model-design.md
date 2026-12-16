# The Bakunawa model: one rigged Tripo serpent, posed by physics-minded code

2026-12-16. The user's request: "generate a bakunawa first ... dont separate the body of bakunawa its a 1 model with
rig, also i want you to grill if the bakunawa texture, rig and the movements in game is good do an indepth check and
grilling to bakunawa physics and anatomy". Standing preference from this project: go with Claude's recommendations,
don't stop to ask. So the calls below are Claude's, marked as such.

## Update, same day: the user's model and a snake's swim

The user picked another Tripo model: task `6b7d3af7` (Smart Mesh: quads, 17,320 faces; Smart UV; 4K texture + PBR),
"wait i think this is better ... update the rig and this is your going to use to the game", and: "double check the
bakunawa on how the snake move currently the bakunawa movement is not like a snake and its to weird". It replaces
`48fa29ad` everywhere below (`Tripo/bakunawa_6b7d3af7/`, same script, same 46 bones). Its head weights differ:
`Tail_3` = skull with the upper fangs, `Tail_4` = lower jaw with its teeth, `Tail_5..6` = the tongue (fork on
`Tail_6`); the jaw takes the whole chain below the skull, the tongue is split off it by colour (red) and distance.

Why the old motion was not snake-like (Claude's grill): the neck was a straight vertical post; the head sat at 7 m,
so its 25 m head lay on the water and no neck showed; the head never moved sideways; the waves were tiny (humps 2 m,
side-to-side 2.6 m), so the coils read as a train on rails; and from the player's low camera a sideways wave is
edge-on. The new swim (prototyped in `D:\BakunawaCheck\serpent\proto3\snake.py`, rendered in Blender, then ported
test-first):

- **Reared head**: the skull base rises to 18 m and sways like a cobra's (3.5 m side to side, 1.5 m in and out,
  a 12.6 s sway; it holds steadier while lunging). It nods down to 15 degrees.
- **S-neck**: from under and behind the head the neck drops leaning sideways and curves into the sea 16 m to the
  side (seen from the village: an S, not a post).
- **Coils**: 8 m along the coast, a U-turn toward the shore, back past the head between it and the village. On them
  humps 7.5 m high, 34 m apart, running toward the tail at 6 m/s (2-3 always break the surface), and a side-to-side
  S growing from 1.5 to 7 m toward the tail (46 m, 7.5 m/s).
- **Tail**: its last 24 m lift out of the water and flick.
- **Frames**: the back is righted toward up where the body is level; where it is steep (the reared neck) toward the
  side that faces up once it levels out, so the neck reaches the water back up (5.5 degrees per metre).
- **Slams pull the body taut**: the humps and the S sink over 0.4 s as the tail dives (the flick over 0.15 s), and
  come back over the last 1.0 s as it slides home. The swim's waves make the guide about half as long again as the
  body, and a slam slides the tail along it: without this the body unwound at up to 300 m/s. PlanSlam plans on the
  taut body.
- **Size 165 m** (was 150): the reared neck takes ~25 m of body; at 150 m the far back corners fell 13 m short.

## What we had (the first model, 48fa29ad)

- **Model**: Tripo task `48fa29ad` (H3.5, image-to-3D from a Nano Banana side view made from `StoryArt/Bakunawa_Sheet.png`).
  One mesh, 78,678 tris, 39,347 verts, 0.98 x 0.134 x 0.117 m (X long, head at +X, belly at z = 0). 4K PBR maps:
  basecolor, normal, roughness (mean 0.42: wet scales), metallic (~0). Files: `Tripo/bakunawa_48fa29ad/`.
- **Tripo's auto rig ("Other")**: 56 bones. Grill verdict: **not usable** for a serpent.
  - only ~11 spine bones over the whole body; a body that makes 2-3 waves needs >= 8 bones per wavelength;
  - a 12 cm hole mid-body (x -0.128..-0.010) with no spine bone: that stretch is weighted to side-fin bones, so it
    tears when the body bends;
  - the whole skull (6,851 verts) hangs on a 1 cm bone; the head chain is named `Tail_*`, a crest spike `Head_0`;
  - useful part: its weights do mark the parts of the head: `Tail_3` = lower jaw, `Tail_5..7` = tongue,
    `bone_29/30` = eyes, `Tail_2` = skull.
- **Texture grill**: matches the design sheet (teal scales, cream belly plates, gold crest and swirl, gill ribs, white
  fangs, red forked tongue, glowing gold eyes, gold fan tail). Two problems: `M_Tripo` ignores the normal and
  roughness maps (the scale relief and the wet sheen are lost), and the eyes are painted yellow, not emissive, so at
  night they go dark (the graybox and the sheet both have glowing eyes).

## Decisions (Claude's calls)

### Rig: our own skeleton, built by a script (Tools/serpent_rig.py, Blender)

- `root`; `spine_00..spine_39` along the body's centre line from the skull base (x 0.33) to the tail tip (x -0.49),
  2 cm apart; `head` (skull base to snout); `jaw` (hinge at the back of the gape); `tongue_0..2` (root, middle,
  fork). 46 bones: under the 75-bone GPU-skin limit of the web (ES3.1) renderer.
- Weights: the body by a cubic B-spline along x (4 influences, smooth bends, no candy-wrapper); the skull to `head`
  with a short blend into the neck; jaw, tongue from Tripo's own head weights (above). Every vertex weighted.
- Eye glow: vertex colour R = 1 on the eyes (Tripo's eye bones, bright yellow texels only); the material makes them
  emissive.
- Exported as `Tripo/SKM_Bakunawa.fbx` (mesh + skeleton, no animation): the game poses every bone itself.

### Material: M_Serpent (make_assets step "serpent")

Base colour + normal map + roughness map (wet scales), the eye glow from vertex colour, used with skeletal meshes,
two-sided (Tripo shells). Textures capped at 2048 for the web through their LOD group if the 4K ones cost too much.
The game sets MI_Bakunawa on the mesh itself (`Look::SerpentMat`): the FBX import can finish after make_assets sets the
mesh's slot, which left the engine's grey grid material on it (found in the grill: a dark grey Bakunawa). make_assets
also sets the slot again in its own step, "serpentslot".

### Motion: the game poses the bones (UPoseableMeshComponent) from a pure-logic module `SerpentPose`

Prototyped and grilled in Python first (`D:\BakunawaCheck\serpent\proto\pose2.py`), then ported.

The body is **inextensible and swims**: from the skull base a "swimmer" steps 0.25 m at a time toward a guide line
and never turns tighter than 1.45 x its own radius there. So every bone keeps its distance from the skull, no bend is
tighter than the body is thick, and when the head moves the coils slide after it by themselves.

1. **Head**: where the game puts it (rise, bite, roar, flinch as today), turning toward its target at 2.2 rad/s.
   It rests looking at the moon, behind it over the sea, so a roar or a tongue turns it ~170 degrees to the village:
   it turns in yaw and pitch, swinging round by its side (the shortest arc flipped it up over its back or down
   through the sea; found in the grill). It nods no lower than 10 degrees: the head is 24 m long, so a steeper look
   at a kid by the shore put its snout and lower jaw in the sea. A roar lunges the head 12 m toward the shore and
   6 m up; aiming the tongue, 0.65 of that.
2. **The guide ("the coils")**, world-fixed: a column straight down under the head (the cobra rear), a quarter turn
   into the coast, a 20 m run, a U-turn toward the shore and a long run back. On it the body swims like a sea snake:
   a side-to-side travelling wave growing toward the tail (its tail fin is vertical) and slow humps that break the
   surface. Presence 0 sinks the coils 7 m.
3. **Frames**: rotation-minimising down the body from the skull, slowly righted so the back stays up (the belly
   faces down while swimming; no twist over 20 degrees between neighbouring bones).
4. **Tail slam with the real tail** (the graybox dropped a box from the sky). The guide branches: from a point on
   the coils it dives under water to the shore on the line from under the head to the target, stands up out of the
   sea as a 9 m column, rises to hover over the shore, winds up leaning back over the water, swings down onto the
   target over the roofs (a low whip for front targets, steeply from above behind the front row), lies there, is
   lifted back over the roofs into the column and slides home under water. Timing (s): dive 0-1.0, rise to 1.15,
   wind-up to 1.4, strike lands at 1.8 (= the red circle's 1.8 s), lies to 2.3, back over the roofs to 2.8, home
   under water by 4.4.
   - The branch point is **planned once per slam** (`PlanSlam`): the latest one (least body moved) from which the
     tail reaches every phase with 3 m to spare. Every frame only the depth of the hidden dive is solved, so the tip
     lands exactly (within 0.2 m) and nothing jumps: the fastest bone moves under 250 m/s, the tip under 220.
   - The tail goes over every house it is not aimed at (a house in the red circle may be hit).
   - A spot past its reach (only the two far back corners) moves the circle toward the sea, by less than 4 m: the
     circle still covers anyone standing there.
5. **Tongue**: the model's own tongue (`ShootTongue`). It comes out only once the head faces the kid (within 45
   degrees), points at the kid and flicks while tracking, then shoots: it turns to the target at its rest length
   first, then only its middle stretches (and thins, to half) along that one line, so the fork tip lands on the
   target (within 0.2 m in the game, from the near shore to the far corners) and comes back the same way. The first
   version aimed the root-to-fork line while only the middle stretched, so the tip flew 8 m high, and swung back
   through the sea while still 20x long (found in the grill). The jaw opens 0.55 of a roar's for it.
6. **Roar**: rear back, then lunge toward the village with the jaw wide. **Flinch**: head snaps back, jaw shuts, and a
   ripple runs down the body. **Bite**: chewing at the moon with a small head shake.

Size: **150 m** long, snout to tail tip (the head ~24.5 m, the body ~10 m thick at the neck). 130 m fell short of
the far houses; 140 m left the back corners of the village out of the tail's reach. (Now 165 m: see the update at the
top. Points 1-3 above are the first motion; the update replaces them.)

### Checks (the grill)

Automated (`Bakunawa.Serpent.*`): bones keep their spacing; no bend tighter than the body; no twist between bones,
back up while swimming (head turned 45-170 degrees both ways included); the head joins the neck without a kink; the
body stays in the sea and hides fully at rise 0; every door, house and the bell can be slammed, and every walkable
spot ends up under the circle; each slam lands on the ground within 0.8 m, never stretches, never bends tighter than
1.1 x the body, moves no bone faster than 250 m/s (home slide included) and clips no house; a flinch ripple runs
down the body; the tongue's fork tip reaches targets ahead, up, down and aside, flying straight with no whip below the
mouth; the head turns from the moon to kids anywhere in the village without rising over its back or dipping into the
sea; roar and tongue-aiming poses are in the anatomy sweep. Added with the snake swim: `Rears` (sunk under the sea,
risen above 15 m, sways 5 m or more and slower than 3 m/s, lunges in and up, an 18 m neck out of the water entering
it 5 m or more to the side); `SwimsLikeASnake` (always 2+ humps breaking the surface past 40 m, travelling toward the
tail 1.5-6 m per 0.5 s, every bone past 30 m moving 2 m or more, the last third swinging 7 m or more side to side,
the tail tip out of the water); the back-up check is now a roll (under 45 degrees from up on every stretch that is
not steep, past 35 m). Visual (`-serpentgallery`, every move at fixed times): sim shots of every move from the player camera and
close up, on the desktop renderer and the web (ES3.1) preview.

## Not now

The slam/roar/splash VFX from the Fab packs (waiting for the user to add them); water splashes where the body breaks
the surface.
