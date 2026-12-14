"""Makes every logo file from docs/brand/bakunawa-logo.png (the user's Bakunawa logo, replacing Unreal's):
  Build/Windows/Application.ico   the game's .exe / window / taskbar icon (UBT and UAT read it when packaging)
  Content/Splash/Splash.bmp       the splash while the packaged game starts (staged by UAT)
  Content/Splash/EdSplash.bmp     the splash while the editor opens the project
  Bakunawa.png, BakunawaAssets.png  the project thumbnails (Epic launcher / project browser)
Run: python Tools/make_logo.py"""
import os
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
LOGO = Image.open(os.path.join(ROOT, "docs", "brand", "bakunawa-logo.png")).convert("RGBA")
LOGO = LOGO.crop(LOGO.getbbox())
HEAD = (290, 0, 780, 380)   # the serpent's head (in the cropped logo): small icon sizes, where the title can't be read


def square(im):
    s = max(im.size)
    out = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    out.alpha_composite(im, ((s - im.width) // 2, (s - im.height) // 2))
    return out


def night(w, h):
    """Deep night sky over a dark teal sea, with a soft glow behind the logo."""
    bg = Image.new("RGB", (w, h))
    px = bg.load()
    top, bottom = (9, 12, 30), (5, 28, 40)
    for y in range(h):
        t = y / (h - 1)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3))
        for x in range(w):
            px[x, y] = c
    glow = Image.new("L", (w, h), 0)
    ImageDraw.Draw(glow).ellipse((w * 0.18, h * 0.1, w * 0.82, h * 0.9), fill=110)
    glow = glow.filter(ImageFilter.GaussianBlur(w * 0.08))
    return Image.composite(Image.new("RGB", (w, h), (52, 62, 110)), bg, glow).convert("RGBA")


def splash(w, h, logo_w, cy):
    bg = night(w, h)
    lw = int(logo_w)
    lh = int(LOGO.height * lw / LOGO.width)
    bg.alpha_composite(LOGO.resize((lw, lh), Image.LANCZOS), ((w - lw) // 2, int(cy - lh / 2)))
    return bg.convert("RGB")


def main():
    os.makedirs(os.path.join(ROOT, "Build", "Windows"), exist_ok=True)
    os.makedirs(os.path.join(ROOT, "Content", "Splash"), exist_ok=True)
    head = square(LOGO.crop(HEAD))
    full = square(LOGO)
    small = [head.resize((s, s), Image.LANCZOS) for s in (16, 24, 32, 48)]
    large = [full.resize((s, s), Image.LANCZOS) for s in (64, 128, 256)]
    ico = os.path.join(ROOT, "Build", "Windows", "Application.ico")
    large[-1].save(ico, format="ICO", sizes=[im.size for im in small + large], append_images=small + large[:-1])
    splash(800, 450, 700, 225).save(os.path.join(ROOT, "Content", "Splash", "Splash.bmp"))
    splash(720, 405, 600, 185).save(os.path.join(ROOT, "Content", "Splash", "EdSplash.bmp"))   # room below for "Loading..."
    for name in ("Bakunawa.png", "BakunawaAssets.png"):
        full.resize((192, 192), Image.LANCZOS).save(os.path.join(ROOT, name))
    print("logo files written")


if __name__ == "__main__":
    main()
