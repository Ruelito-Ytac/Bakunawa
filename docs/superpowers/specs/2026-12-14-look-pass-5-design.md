# Look pass 5: one green, a rounded beach, real paths (2026-12-14)

## What the user asked

From four screenshots of the Chapter 0 day, against a StyleHex promo shot and two stylized-village pictures:

1. **Grass**: the grass blades are dark and do not belong to the green ground under them; the other green leaves
   (bushes, trees) are other greens again. Wanted: the reference's cohesion, one family of greens.
2. **Beach**: where the sand meets the sea it should be an arc, smooth; it was a sharp break (flat sand, then a steep
   orange strip into the water).
3. **Paths**: the scattered grey stones on brown dirt (with a dark blotchy band where the dirt meets the sand) are
   ugly; build paths the way the references do.

The user picked **A: a paved main street with dirt side lanes** (the other choices were dirt trails only, or paved
everywhere) and said to go ahead with the rest.

## Causes found

- The StyleHex grass instance (`MI_Fol_Grass_Atlas`) has *Use RVT as Base Color?* on: it reads the ground colour
  from a runtime virtual texture that the pack's demo terrain writes. The game's ground is a custom material, so the
  RVT reads black: dark blade roots, and far grass (where the top colour fades out by distance) nearly black. The
  reference picture is that pack's own promo shot, where the RVT works.
- The bank dropped ~55 degrees straight after a 0.4 m lip, painted with a different (orange, rocky) texture.
- The flagstones were squashed rock meshes placed one by one, with gaps on purpose.

## Approaches

**Grass colour**
- *Chosen:* `MI_Grass`, a copy of the pack's grass instance with the RVT switch off; the game sets its Base Color to
  the painted ground's green (`T_Grass x GrassTint x Bright`) and Top Color to a lighter yellow-green. Works the same
  on Windows and the web build.
- *Not chosen:* make the RVT work (an RVT volume + the ground writing to it). Exact per-pixel match, but runtime
  virtual textures on the web (mobile renderer) are uncertain, and the web build would go back to dark grass.

**Paths (user: A)**: painted in the ground material, not meshes. The street, the front walk and the drum's plaza
show `Ground_2_texture` (the HandPainted pack's fitted flagstones, the houses' own pack); the lanes and door steps
show warm trodden dirt (`T_dirt`). The flagstone meshes are gone.

**Beach**: the bank's cross-section is `y = -0.3 s^2` past the lip: flat at the top, steeper at every point, ~45-50
degrees where it meets the water 2 m out (was ~1.2 m). Same sand texture all the way down, damp toward the water.

## Calls I made (the user can overrule)

- **The village is green**: grass everywhere inland except the paths and the beach (the references are green villages
  with paths; look pass 3's "plants densely on green ground"). The old bare brown dirt between the houses is gone, and
  with it the dark rim and the dirt-to-sand band.
- The sand's edge is an analytic wobble now (`Ground::SandEdge`, HLSL twin), so the plant layout can follow it: the
  grass fringe of clumps lines the beach too.
- Bushes and green trees: recoloured (MIDs of their own materials) to the grass's hues; look pass 4's red, pink and
  gold groves stay.
- Kids can walk on the arc's gentle top; below 0.6 m (`Shore::SLIDE_BELOW`) it is too steep and they slide in, as
  before. Shore rocks only at the waterline, pebbles only in the shallows (the dry curve stays clean sand).
- Chapter 0's Caloy waits 0.6 m further out (`Story::CALOY_SEA` z -3.3), clear of the moved waterline.
- A few small stones along the dirt lanes only; the odd rock sits just inside the grass at a path edge.

## Left to tune by eye

Palette values (`BakunawaGame_World.cpp` GRASS / BUSH / LEAVES), the paving's tile size and edge (`PaveTile`,
`PaveMid`, `PaveEdge`), the dirt's tone (`DirtTint`, `DirtBright`, `DirtGrey`), the bank's damp band (`WetDark`).

## Ground grill (2026-12-14, second request)

**Ask.** The user circled the path edges in two of the look-pass-5 shots (the lane meeting the street by a post, the
drum's plaza meeting the walk and a door step): "improve the blending of texture ... make the blending look
professional ... grill the ground texture since that will be the biggest impact of the game ... not a half bake work".
The follow camera sits ~3 m up and looks almost level, so the ground fills most of every frame.

**Grill (what was wrong, worst first).**
1. Every shadow on the ground was pure black (RGB 0,0,0): the sky light lit nothing. `AddComp` registered it before
   `bRealTimeCapture` was set, and the renderer reads that only when it makes the light's proxy; the one-off capture it
   did instead leaves out everything nearer than `SkyDistanceThreshold` (1.5 km), the 900 m sky dome too. (The web
   pass had seen "the sky light adds nothing on Windows" and put it down to Lumen.) Black shade turned every edge into
   a paper cut-out.
2. Paths joined in square corners (the union was a plain max of capsules): a lane met the street, a step met the
   walk, the plaza met the walk, all at right angles.
3. Every edge was one line: grass, then path, with nothing between - no thinning, no worn grass, no soil.
4. The lanes' dirt (`T_dirt`, flat peach) read as beach sand and was painted in another style than the paving.
5. The grass was one flat green from above (its macro patches were ~70 m across: the village sat in one).
6. The 3D edge clumps were mostly refused (nothing may stand where `Field >= 0.35`, and the edge line is 0.5).

**What changed.**
- Sky light: `MarkRenderStateDirty()` after its settings (real-time capture works); strength per time of day
  retuned (`DayLook.cpp`), since the old values were tuned against a light that did nothing.
- Paths: signed distances (`Paths::Dist`, `PavedDist`); each path (a chain) a plain union, different paths a smooth
  union (`Paths::Join`, `JOIN` 1.6 m), so junction corners are worn round; the paving's edge wanders a little
  (`PaveWob`) and the plaza is not a drawn circle (`PLAZA_WOBBLE`). The mask stores the distances (0.5 + d / 4), so
  the material lays its bands at real widths.
- Material (`M_VillageGround`): grass thins out over a band either side of `GRASS_EDGE` (0.2 m) - bare earth shows
  between the painted blades first (a height blend on brightness z-scores), the holes shaded as dips; grass worn paler
  within a metre of a path and drier toward the sand; lanes in `Ground_1_texture` (the paving's own pack, pebbled),
  paler down the trodden middle; paving stones go one by one at the edge, their grout filling with what lies beside
  (grass, dirt, sand); dry/lush patches ~17 m across. 11 textures (was 12): the web's mobile renderer has few samplers
  to spare, so soil, dry grass and the sand's normal reuse other textures.
- Dressing: edge clumps may stand on the grass's line (`Try` MaxField 0.75), leaning over the thinning band.

**First try, dropped.** A margin of dark soil plus a lip shadow along every edge: it drew a brown outline round
every path - another line.

**Review rounds.** An independent art review of the shots (twice) found, and this pass then fixed:
- the grass-to-sand edge had become a dirty dissolve, and a dark line ran along it: the sand was laid over grass that
  already included `(1 - sandK)` (a double blend). Now `grassIn` (grass against the paths) is composited and the sand
  covers it with a narrow height blend; a 1.4 m strip of duller "dirty" sand by the grass;
- the sand was a blank cream plane, the brightest ground at night: grain drawn out (`SandGrain`), drifts, faint wind
  ripples (`SandRipple`), a little darker, and dimmed by moonlight (`SandNight`, set by `UpdateLook` from `NightK`);
- ruled layout: each lane bends (a middle point ±0.5 m), dirt paths vary in width (`WideWob`), junctions round wider
  (`JOIN` 2.6 m); the strip of bare earth beside the paving comes and goes, a few outer stones are missing;
- paving bleached in daylight and lanes red: paving warmer and per-patch toned, dirt greyer, then warmed back a little
  so it does not read mauve beside the golden paving;
- near-black shade by day: a grade on the darkest tones only (`ShadowLift`, `ShadowSat` in `DayLook`: x1.9-2.1 by day,
  x1.5 at dusk, none at night) plus day sky light about 0.9 of look pass 4's (twice that bleached the sand);
- dark discs under the lamp posts at night: the post shadowed its own torch (posts cast no shadow now);
- the 3D carpet: a 1.2 m grid (was 1.5), flowers in patches instead of rows; clump colours lightened to match the
  lighter ground.

**Left.**
- At dusk the 3D grass clumps along the paths still read darker than the painted grass around them (about 0.6 of its
  brightness). Ruled out by test shots: the clumps' normals (bent straight up - no change), the material's pixel depth
  offset, the clumps' presence in the distance-field/Lumen scene, Lumen's two-sided-foliage back-face setting, screen
  traces, short-range AO, the ground box's distance field, and the clumps' colour. It goes away only with Lumen GI off,
  so it is how Lumen lights the pack's two-sided grass material when bounced sky light is most of the light. A fix would
  be our own grass material (or a different shading model), not a setting.
- The web build's sky light multiplier (0.2, `Platforms/Wasm/Config/WasmEngine.ini`) was matched to Windows frames
  whose sky light did nothing; it needs a look after the next web build.
