# Shore and docks — design (short)

Approved by the user 2026-12-14 ("go ahead"), on branch `look-pass-2`.

## Intent
The land meets the sea in a straight 1.2 m vertical wall with the ground texture streaked down it ("a square hard
surface"). The user wants a natural shoreline with waves, may use the Rocks Stylized (PolyOne) and Handpainted Grass &
Ground (Chromisu) packs, and wants the docks built from the Fantastic Village bridge pieces and wooden posts.

## Goals
- The vertical wall is never seen: a sloping sand bank with an uneven outline runs along the whole coast.
- Waves: foam along the waterline and small waves rolling in; the existing swell moves the waterline on the bank.
- Docks look like the user's bridge pieces: plank deck with rope rails, wooden pilings, a plank platform at the end.
- Rocks Stylized in clusters on the bank; the Chromisu ground textures on the bank (and the village ground only if
  better than today's).

## Non-goals / anti-goals
- No change to where you can walk, the dock footprints (walkway 4.4 x 11.5 m, platform 10 x 8 m) or any Tune value.
- Visuals must not hide the hazard circles or swimmers (anti-goal from look pass 2).
- fps stays >= 90 average; the packaged ZIP stays well under ~700 MB.

## Approaches
1. **Visual sand bank + foam in the sea shader (chosen).** A procedural bank mesh from the land's top edge into the
   water; foam computed in M_Sea from the distance to the shoreline. The bank gets collision steeper than walkable,
   so a kid stepping off the edge slides into the water as they fall in today, and swimmers cannot swim into sand.
2. A gentle walkable beach that moves the waterline out — rejected: changes where kids enter the sea and the swim
   and climb distances, i.e. gameplay.
3. A rock wall hiding the face — rejected: still a hard edge, no beach for waves to lap.

Docks: bridge piece `SM_PROP_bridge_wood_01` stretched to the 4.4 m walkway width (user approved stretching over
narrowing). The narrower-dock alternative changes how easily kids are knocked into the sea.

## Decided by the user
- Use the bridge pieces + posts for the docks, stretched to keep the current width.
- Shoreline: sand bank + waves + stylized rocks; new ground texture on the bank first.

## Left to the builder
Bank profile and outline, foam look, piece layout, which posts, the platform piece, swimmer edge rule so that swim
and climb timing stay as today.
