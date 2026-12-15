"""Cut a ChatGPT UI sprite sheet (pieces on flat chroma green) into kit pictures (UI pass, Task 2).

usage: uiart_cut.py <sheet.png> <cols> <rows> <out_dir> <Name:WxH[:fit]> ...   (cells row-major; '-' skips a cell)
  fit = pad (default: keep aspect, centre on a transparent W x H canvas with a small margin)
        fill (stretch the piece's bounding box to exactly W x H: bars, frames)
        cap  (capsule: full height, round ends kept, the middle stretched to the width)
        tile (crop the middle to W:H and wrap it so it tiles left-right: fill strips)

Green key: alpha from how much green beats red and blue (pieces are asked to hold no green), then the green spill is
removed and edge pixels are un-mixed from the background. Each opaque island goes to the grid cell of its centre, so
loose rays and sparks stay with their piece. Resizing is done premultiplied so edges do not pick up a dark fringe."""
import sys
import numpy as np
import cv2
from PIL import Image

MARGIN = 0.04  # of the target size, each side, for 'pad'


def key_green(rgb):
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    spill = g - np.maximum(r, b)                 # ~255 on the background, <= ~0 on the pieces
    border = np.concatenate([spill[0], spill[-1], spill[:, 0], spill[:, -1]])
    hi = float(np.median(border)) * 0.80
    lo = 28.0
    alpha = 1.0 - np.clip((spill - lo) / max(hi - lo, 1.0), 0.0, 1.0)
    out = rgb.copy()
    out[..., 1] = np.minimum(g, np.maximum(r, b) + 6.0)   # despill: no pixel greener than its red or blue
    return out, alpha


def premul_resize(rgba, size):
    a = rgba[..., 3:4] / 255.0
    pm = np.concatenate([rgba[..., :3] * a, a * 255.0], axis=2).astype(np.float32)
    small = cv2.resize(pm, size, interpolation=cv2.INTER_AREA)
    a2 = np.clip(small[..., 3:4] / 255.0, 0, 1)
    rgb2 = np.where(a2 > 1e-4, small[..., :3] / np.maximum(a2, 1e-4), 0)
    return np.concatenate([np.clip(rgb2, 0, 255), small[..., 3:4]], axis=2).round().astype(np.uint8)


def main():
    sheet, cols, rows, out_dir, specs = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], sys.argv[5:]
    if len(specs) != cols * rows:
        sys.exit(f"FAIL: {cols}x{rows} cells need {cols*rows} specs, got {len(specs)}")
    rgb = np.asarray(Image.open(sheet).convert("RGB")).astype(np.float32)
    h, w, _ = rgb.shape
    col, alpha = key_green(rgb)
    solid = (alpha > 0.5).astype(np.uint8)
    n, lab, stats, cent = cv2.connectedComponentsWithStats(solid, connectivity=8)
    cell_of = {}
    for i in range(1, n):
        if stats[i, cv2.CC_STAT_AREA] < 40:
            alpha[lab == i] = 0.0          # specks
            continue
        cx, cy = cent[i]
        cell_of[i] = int(min(rows - 1, cy * rows // h)) * cols + int(min(cols - 1, cx * cols // w))
    rgba = np.dstack([col, alpha * 255.0])
    for k, spec in enumerate(specs):
        if spec == "-":
            continue
        parts = spec.split(":")
        name, (tw, th) = parts[0], map(int, parts[1].split("x"))
        fit = parts[2] if len(parts) > 2 else "pad"
        mask = np.isin(lab, [i for i, c in cell_of.items() if c == k])
        if not mask.any():
            sys.exit(f"FAIL: cell {k} ({name}) is empty")
        grown = cv2.dilate(mask.astype(np.uint8), np.ones((5, 5), np.uint8), iterations=2).astype(bool)
        ys, xs = np.where(grown & (alpha > 0.02))
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        piece = rgba[y0:y1, x0:x1].copy()
        piece[..., 3] *= grown[y0:y1, x0:x1]
        ph, pw = piece.shape[:2]
        if fit == "fill":
            out = premul_resize(piece, (tw, th))
        elif fit == "tile":
            # seamless left-right strip: crop the middle to the target aspect (plus an overlap), resize, then
            # cross-fade the overlap into the start so the right edge runs on into the left edge
            f = 0.15
            ch = min(ph, int(pw / (tw * (1 + f) / th)))
            cw = int(ch * tw * (1 + f) / th)
            yy, xx = (ph - ch) // 2, (pw - cw) // 2
            big = premul_resize(np.ascontiguousarray(piece[yy:yy + ch, xx:xx + cw]), (round(tw * (1 + f)), th)).astype(np.float32)
            ov = big.shape[1] - tw
            t = np.linspace(0.0, 1.0, ov)[None, :, None]
            out = big[:, :tw].copy()
            out[:, :ov] = big[:, tw:tw + ov] * (1 - t) + big[:, :ov] * t
            out = out.round().astype(np.uint8)
        elif fit == "cap":
            # capsule: keep the aspect at the full height, then 3-slice it to the width (round end caps one height
            # wide each, the middle stretched), so the ends stay round
            nw = max(2 * th + 2, round(pw * th / ph))
            full = premul_resize(piece, (nw, th))
            mid = premul_resize(np.ascontiguousarray(full[:, th:nw - th]), (tw - 2 * th, th))
            out = np.concatenate([full[:, :th], mid, full[:, nw - th:]], axis=1)
        else:
            m = MARGIN
            s = min(tw * (1 - 2 * m) / pw, th * (1 - 2 * m) / ph)
            nw, nh = max(1, round(pw * s)), max(1, round(ph * s))
            small = premul_resize(piece, (nw, nh))
            out = np.zeros((th, tw, 4), np.uint8)
            ox, oy = (tw - nw) // 2, (th - nh) // 2
            out[oy:oy + nh, ox:ox + nw] = small
        Image.fromarray(out, "RGBA").save(f"{out_dir}/{name}.png", optimize=True)
        print(f"{name}: cell {k} bbox {x1-x0}x{y1-y0} at ({x0},{y0}) -> {tw}x{th} {fit}")


if __name__ == "__main__":
    main()
