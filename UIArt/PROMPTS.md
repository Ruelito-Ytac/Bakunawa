# UI art kit: ChatGPT prompts and processing

Made 2026-12-15 in ChatGPT (image generation) for the UI pass (docs/superpowers/specs/2026-12-15-ui-pass-design.md,
"The art kit"). The logo (docs/brand/bakunawa-logo.png, shrunk to 1024 px) was attached to the first prompt as a colour
and material reference only. Every sheet is on flat chroma green so it can be keyed; the pieces hold no green.

Processing (all scripted, originals kept in `raw/`):
1. The sheet is captured from the chat at full resolution in magenta-framed tiles and stitched
   (`D:/BakunawaCheck/storyart_tools/stitch2.py`; the capture tiles are kept outside the repo in
   `D:/BakunawaCheck/uiart_tiles/`, the stitched sheets in `raw/` hold the same pixels).
2. `Tools/uiart_cut.py <sheet> <cols> <rows> UIArt Name:WxH[:fill] ...` keys the green, removes green spill, splits
   the pieces by grid cell and resizes them (premultiplied) to the kit size (`pad` keeps the aspect, `fill` stretches).
3. `Tools/uiart_sheet.py` makes the grill contact sheet (night blue, sand, smallest size, checker);
   `UIArt/kit_sheet.png` is the final one.

## Sheet 1: notes, hit ring, quest marker (`raw/sheet1_notes.png`, 1536x1024, 3x2)

> Use the attached logo ONLY as a colour and material reference (warm antique brass and gold, deep night blue, the
> sun-ray motif); do not copy the logo or its lettering. Create ONE image: a sprite sheet of 6 separate game UI pieces
> for a Filipino-folklore rhythm game, laid out in a grid of 3 columns x 2 rows with wide empty gaps between pieces, on
> a perfectly flat solid pure green background (#00FF00, chroma-key green, no gradient, no texture, no shadows or glow
> on the background). No text, no letters, no numbers, no watermark anywhere. Each piece centred in its cell, front
> view, perfectly symmetric, crisp clean edges, polished console-quality game UI, painterly with subtle highlights, all
> lit from the top, all the same antique brass tone. Row 1: (1) a round note disc made of pearly capiz shell
> (translucent milky white with a faint iridescent pink-blue sheen and fine shell grain) with a thin brass rim; (2) the
> same capiz disc note with a small eight-pointed brass sun star in its centre; (3) a special note: a round polished
> gold disc with a raised eight-ray sun emblem and a warm golden glow inside the rim. Row 2: (4) a hit ring: a thin
> hollow brass gong ring with small hammered ridges, the centre fully empty (background green shows through); (5) a
> quest marker: a brass-framed diamond (rhombus standing on its point) with a deep night-blue enamel centre and a halo
> of short sun rays around it; (6) an off-screen edge badge: a round brass medallion with a deep night-blue enamel
> centre and a bold brass chevron arrow pointing right. Do not use green in any piece.

Cut: `NoteCapiz NoteAccent NoteCall Gong QuestDiamond EdgeBadge`, all 256x256 pad. Grill: first try passed (all read
at 26-40 px on night and sand, clean edges, one brass).

## Sheet 2: lane bases and the end plaque (`raw/sheet2_lanes.png`)

> Great, same style, same brass, same flat pure green #00FF00 background, no text anywhere, no green in any piece. New
> sheet: 4 pieces stacked vertically in one column, each centred, with wide empty gaps. (1) A long horizontal capsule
> (pill shape, fully rounded ends, exactly 8 times as long as it is tall) made of a woven banig mat: Filipino
> pandan-leaf weave in a fine diagonal checker pattern, natural straw tan with evenly repeating stripes of muted red
> and deep purple, framed by a thin antique brass rim. (2) The same capsule shape and size made of polished dark narra
> wood with straight grain running lengthwise, warm reddish brown, thin brass rim, small brass caps on both rounded
> ends. (3) The same capsule shape and size made of deep night-blue glass, dark, with a soft pale highlight along the
> inside of the top edge, thin brass rim. (4) A small horizontal plaque, twice as wide as tall: a rounded rectangle
> with a brass frame, small sun-ray ornaments on its left and right ends, and an empty deep night-blue enamel centre.
> Each capsule's middle must look the same all along its length (the pattern repeats evenly, no central emblem) so the
> game can stretch it, and its two ends must be mirror images. Front view, flat, no perspective.

Cut: `LaneBanig LaneNarra LaneGlass` 1024x128 `cap` (full height, round ends kept, middle stretched), `LanePlaque`
256x128 pad. Grill: first try passed; note: the banig weave is busy, so the game darkens lane A under the notes
(checked in the screen grill).

## Sheet 3: boss bar, serpent scales, warning end, bell (`raw/sheet3_bars.png`)

> Excellent. Same style, same brass, same flat pure green #00FF00 background, no text, no letters, no green in any
> piece, front view, flat, symmetric. New portrait sheet with 4 rows, wide empty gaps between rows. Row 1: a long thin
> horizontal boss health-bar FRAME, about 11 times as wide as tall: a slim antique brass frame with slightly rounded
> ends and a small sun-ray ornament on each end; its inside is a fully EMPTY window (the green background shows through
> the whole inside). Row 2: a long horizontal strip, 8 times as wide as tall, filled edge to edge with overlapping
> serpent scales in deep crimson and dark indigo with a faint gold sheen on each scale's edge, evenly repeating so it
> can tile left-right, no border, rectangular, sharp edges. Row 3: a horizontal ornamental band end piece, 8 times as
> wide as tall: a brass filigree flourish that tapers to a point on the left, with a small red enamel gem near its
> right end, no border box. Row 4, two pieces side by side: (a) a round brass medallion with a deep night-blue enamel
> centre and a raised brass church bell (kampana) emblem in the middle; (b) a hollow round brass ring frame, wider than
> a thin ring, with a recessed dark groove running all the way around its face (for a progress meter) and small tick
> notches, the centre fully empty (green shows through).

Cut: `BossFrame` 1024x96 `cap`; `BossEaten` 512x64 `tile` (middle cropped to 8:1, the last 15% cross-faded into the
start so it tiles; checked side by side); `WarnEnd` 256x64 pad (the ornament is ~3.4:1, so not the spec's 512x64);
then a 2x4 grid for `BellEmblem BellRing` 256x256 pad. Grill: first try passed.

## Sheet 4: panels (`raw/sheet4_panels.png`)

> Perfect. Same style, same brass, same flat pure green #00FF00 background, no text, no letters, no green in any
> piece, front view, flat. New sheet, 3 columns x 2 rows, wide empty gaps. Row 1: (1) a square UI panel of deep
> night-blue glass with a faint inner sheen, a thin antique brass edge line all around, and a small brass sun-ray
> corner ornament in each of the four corners; the four edges between the corners are plain and uniform and the inside
> is plain and uniform (it will be 9-sliced); (2) a square storybook page panel: warm aged parchment, plain and uniform
> inside, a thin brass edge line and the same four brass corner ornaments, edges plain between the corners; (3) a round
> brass portrait frame ring with eight small sun rays around its outer edge, the centre fully empty (green shows
> through). Row 2: (4) a horizontal cloth name ribbon banner, 4 times as wide as tall, deep red woven cloth with a
> thin brass trim along top and bottom and swallow-tail folded ends, both ends mirror images, the middle plain and
> uniform; (5) a small brass continue arrow: a downward-pointing arrowhead with a tiny sun disc above it; (6) a small
> round night-blue badge with a brass rim and a brass crescent moon on its left side, the right half of the badge
> empty and plain.

Cut: `PanelGlass Parchment` 512x512 `fill` (edge to edge for 9-slicing), `PortraitRing` 256x256 pad, `Ribbon` 512x128
`fill`, `SunArrow ZzBadge` 128x128 pad. Grill: first try passed; the glass panel's blue is brighter than night glass,
so the game draws it tinted darker.

## Sheet 5: input glyph blanks and small icons (`raw/sheet5_glyphs.png`)

> Wonderful. Same style, same brass, same flat pure green #00FF00 background, no text, no letters, no numbers, no
> symbols on any key or button, no green in any piece, front view, flat. New sheet, 4 columns x 2 rows, wide empty
> gaps. Row 1, input prompt blanks: (1) a square keyboard keycap seen from the front and slightly above, dark
> night-blue top face, thin brass rim, slightly thicker bottom edge, completely blank top; (2) a computer mouse seen
> from above, dark night-blue body with a thin brass outline, the left button glowing warm gold, the right button dark;
> (3) a round controller face button, dark night-blue with a thin brass rim and a soft top highlight, completely blank;
> (4) a controller shoulder trigger button seen from the front: a wide rounded tab shape, dark night-blue with a thin
> brass rim, completely blank. Row 2, small brass icons with no background plate, simple bold silhouettes that read at
> 24 pixels: (5) a Filipino nipa hut (bahay kubo) on stilts; (6) a church bell; (7) a gear cog; (8) a crescent moon.

ChatGPT returned this sheet at 1774x887 (not a 2x2-divisible size), so it was captured as four explicit tiles
(887x444 top, 887x443 bottom) and stitched by offset. Cut: all eight 128x128 pad. Grill: first try passed (the icons
are low-contrast on bare sand, so the game shows them on panels).

All 29 pieces passed the rubric on the first generation; none needed a regeneration or a hand touch-up.
ChatGPT conversation: "Create Folklore UI Sprite Sheet" in the user's ChatGPT history.

## Sheet 6: the main quest (`raw/sheet6_mainquest.png`, 2172x724, 3x1), 2026-12-16

The user found the quest marker no more important than the sleeping-house badges (all brass and blue). The main quest
gets its own warm amber; everything else stays brass and blue. Attached: the logo (colour reference) and a picture of
the current QuestDiamond / EdgeBadge / ZzBadge on night blue.

> Image 1 (the logo) is ONLY a colour and material reference (warm antique brass and gold, the sun-ray motif); do not
> copy the logo or its lettering. Image 2 shows my game's CURRENT map markers (brass with deep blue enamel): the new
> pieces must match their brass craftsmanship and painterly game-UI style, but be clearly MORE important. Create ONE
> image: a sprite sheet of 3 separate game UI icons for a Filipino-folklore rhythm game, in ONE row of 3 cells with wide
> empty gaps between the pieces, on a perfectly flat solid pure green background (#00FF00, chroma-key green, no
> gradient, no texture, no shadow or glow on the background). No text, no letters, no numbers, no watermark anywhere.
> Each piece centred in its cell, front view, perfectly symmetric, crisp clean edges, polished console-quality game UI,
> all lit from the top, bright polished gold (brighter and warmer than the brass in image 2). These are for the MAIN
> QUEST, so they use a glowing warm amber-orange ember enamel (like a lit oil lamp or the setting sun) instead of blue.
> (1) The main quest marker: a bold diamond (rhombus standing on its point) with a thick polished gold frame and a
> glowing amber-orange ember gem centre with a bright warm-white highlight, surrounded by a crown of long and short gold
> sun rays (eight long rays, eight short), and a small sharp gold point at the very bottom that points down at the
> target; it must look grand and clearly more important than the marker in image 2. (2) The main quest off-screen
> badge: a round polished gold medallion with a glowing amber-orange ember enamel centre and a bold thick gold chevron
> arrow pointing right, with a ring of small short gold sun rays around the medallion. (3) A small simple main quest icon
> for a quest list: the same gold-framed diamond with the amber ember gem, but only four short rays, very bold simple
> shapes that still read clearly at 24 pixels. Do not use green anywhere in the pieces.

Cut: `MainQuest MainEdge` 256x256 pad, `MainTrack` 128x128 pad. Grill: first try passed (night, sand, 22-40 px; the
amber reads as the most important marker beside the blue QuestDiamond / EdgeBadge).
