"""Contact sheet of UI kit pictures, for the grill (UI pass, Task 2).

usage: uiart_sheet.py <out.png> <dir> <Name[:small_px]> ...
Each picture is shown on night blue and on sand, at its own size (scaled down to fit 256 px high) and at its
smallest on-screen size (default 32 px high), with a checker row to show the alpha edges."""
import sys
from PIL import Image, ImageDraw

NIGHT, SAND = (11, 15, 30), (216, 195, 154)


def checker(w, h, s=8):
    im = Image.new("RGB", (w, h), (90, 90, 90))
    d = ImageDraw.Draw(im)
    for y in range(0, h, s):
        for x in range((y // s) % 2 * s, w, 2 * s):
            d.rectangle([x, y, x + s - 1, y + s - 1], fill=(150, 150, 150))
    return im


def main():
    out, folder, specs = sys.argv[1], sys.argv[2], sys.argv[3:]
    rows = []
    for spec in specs:
        name, *small = spec.split(":")
        sp = int(small[0]) if small else 32
        im = Image.open(f"{folder}/{name}.png").convert("RGBA")
        k = min(1.0, 256 / im.height, 512 / im.width)
        big = im.resize((max(1, round(im.width * k)), max(1, round(im.height * k))), Image.LANCZOS)
        ks = sp / im.height
        tiny = im.resize((max(1, round(im.width * ks)), sp), Image.LANCZOS)
        cells = []
        for bg in (NIGHT, SAND):
            for pic in (big, tiny):
                c = Image.new("RGB", (pic.width + 16, big.height + 16), bg)
                c.paste(pic, (8, 8 + (big.height - pic.height) // 2), pic)
                cells.append(c)
        ch = checker(big.width + 16, big.height + 16)
        ch.paste(big, (8, 8), big)
        cells.append(ch)
        row = Image.new("RGB", (sum(c.width for c in cells) + 6 * len(cells) + 150, big.height + 16), (40, 40, 40))
        ImageDraw.Draw(row).text((6, 6), name, fill=(240, 240, 240))
        x = 150
        for c in cells:
            row.paste(c, (x, 0))
            x += c.width + 6
        rows.append(row)
    W = max(r.width for r in rows)
    sheet = Image.new("RGB", (W, sum(r.height + 6 for r in rows)), (40, 40, 40))
    y = 0
    for r in rows:
        sheet.paste(r, (0, y))
        y += r.height + 6
    sheet.save(out)
    print(f"saved {out} {sheet.size}")


if __name__ == "__main__":
    main()
