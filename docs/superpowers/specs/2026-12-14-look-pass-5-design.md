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
