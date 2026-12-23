"""art.py - Crisp choice icons (engines, 3-input filter modes, LFO shapes) and Sounds mode tile artwork for Brazz."""
import math
from functools import lru_cache
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent


@lru_cache(None)
def font(size, kind="semi"):
    name = {
        "semi": "BarlowSemiCondensed-SemiBold.ttf",
        "medium": "BarlowSemiCondensed-Medium.ttf",
        "black": "TitilliumWeb-Black.ttf",
        "bold": "TitilliumWeb-Bold.ttf",
    }[kind]
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def strip(frames):
    w, h = frames[0].size
    im = Image.new("RGBA", (w, h * len(frames)))
    for i, f in enumerate(frames):
        im.paste(f, (0, i * h))
    return im


def _tile(size):
    s = 4
    im = Image.new("RGBA", (size * s, size * s), (0, 0, 0, 0))
    return im, ImageDraw.Draw(im), s


def curve_icon(ys, size, colour, steps=False):
    im, d, s = _tile(size)
    n = len(ys)
    lo, hi = min(min(ys), -1.0 if min(ys) < 0 else 0.0), max(max(ys), 1e-6)
    pad = 7 * s
    pts = [
        (pad + i * (size * s - 2 * pad) / max(1, n - 1),
         size * s - pad - (y - lo) / (hi - lo) * (size * s - 2 * pad))
        for i, y in enumerate(ys)
    ]
    if steps:
        pts = [q for a, b in zip(pts, pts[1:]) for q in (a, (b[0], a[1]))] + [pts[-1]]
    d.line(pts, fill=colour + (255,), width=int(2.2 * s), joint="curve")
    return im.resize((size, size), Image.Resampling.LANCZOS)


def icons(kind, size, colour):
    m = 48
    tri = lambda p: 4 * p if p < 0.25 else (2 - 4 * p if p < 0.75 else 4 * p - 4)
    if kind == "engine":
        # Analog (saw), Lip-Reed (flared bell wave), Hybrid (double saw+wave), Phase-D (pinched cosine), Cyber-FM
        saw = [2 * (i / m) - 1 for i in range(m + 1)]
        lip = [math.sin(2 * math.pi * i / m) * (0.45 + 0.55 * (i / m)) for i in range(m + 1)]
        hyb = [0.6 * (2 * (i / m) - 1) + 0.45 * math.sin(4 * math.pi * i / m) for i in range(m + 1)]
        pd = [-math.cos(2 * math.pi * (0.5 * (i / m) / 0.22 if (i / m) < 0.22 else 0.5 + 0.5 * ((i / m) - 0.22) / 0.78)) for i in range(m + 1)]
        fm = [math.sin(2 * math.pi * i / m + 1.8 * math.sin(4 * math.pi * i / m)) for i in range(m + 1)]
        return strip([curve_icon(ys, size, colour) for ys in (saw, lip, hyb, pd, fm)])

    if kind == "fmode":
        # LP, LP+BP, BP, LP+HP, ALL 3, HP
        lp = lambda u: 1.0 / math.sqrt(1.0 + (u / 0.48) ** 4)
        bp = lambda u: math.exp(-((u - 0.52) / 0.16) ** 2)
        hp = lambda u: 1.0 / math.sqrt(1.0 + ((1.0 - u) / 0.48) ** 4)
        return strip([
            curve_icon([lp(i / m) for i in range(m + 1)], size, colour),
            curve_icon([0.65 * lp(i / m) + 0.55 * bp(i / m) for i in range(m + 1)], size, colour),
            curve_icon([bp(i / m) for i in range(m + 1)], size, colour),
            curve_icon([0.75 * lp(i / m) + 0.75 * hp(i / m) for i in range(m + 1)], size, colour),
            curve_icon([0.55 * lp(i / m) + 0.70 * bp(i / m) + 0.55 * hp(i / m) for i in range(m + 1)], size, colour),
            curve_icon([hp(i / m) for i in range(m + 1)], size, colour),
        ])

    if kind == "lshape":
        # Sine, Tri, Saw, Square, Drift, S&H
        return strip([
            curve_icon([math.sin(2 * math.pi * i / m) for i in range(m + 1)], size, colour),
            curve_icon([tri(i / m) for i in range(m + 1)], size, colour),
            curve_icon([2 * (i / m) - 1 for i in range(m + 1)], size, colour),
            curve_icon([1.0 if (i / m) < 0.5 else -1.0 for i in range(m + 1)], size, colour, steps=True),
            curve_icon([0.55 * math.sin(2 * math.pi * i / m) + 0.35 * math.sin(5 * math.pi * i / m + 0.9) for i in range(m + 1)], size, colour),
            curve_icon([0.2, 0.85, -0.45, 0.6, -0.8, 0.35, -0.1], size, colour, steps=True),
        ])

    return strip([curve_icon([0.0, 0.0], size, colour)])


def tile_art(w=810, h=330):
    """Rich burnished-brass, crimson horn-flare & shockwave artwork for MPC Sounds mode tile."""
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    u, v = xx / float(w), yy / float(h)

    # Deep warm espresso-bronze background with blazing burnished brass & crimson glow
    c_bg0 = np.array((24, 16, 12), np.float32)
    c_bg1 = np.array((56, 30, 18), np.float32)
    c_gold = np.array((238, 174, 54), np.float32)
    c_crim = np.array((212, 54, 42), np.float32)
    c_teal = np.array((44, 168, 152), np.float32)

    base = c_bg0 * (1.0 - 0.7 * u[..., None]) + c_bg1 * (0.7 * u[..., None])
    # Flaring brass bell radial highlight on the left-center (keeps top-right clear for MPE pill!)
    r_bell = np.sqrt(((u - 0.36) * 1.35) ** 2 + ((v - 0.56) * 1.15) ** 2)
    bell_glow = np.exp(-(r_bell / 0.42) ** 2)
    crim_glow = np.exp(-(((u - 0.72) * 1.4) ** 2 + ((v - 0.68) * 1.5) ** 2) / 0.22)
    teal_rim = np.exp(-(((u - 0.14) * 2.0) ** 2 + ((v - 0.24) * 1.8) ** 2) / 0.20)

    img = base + bell_glow[..., None] * c_gold * 0.68 + crim_glow[..., None] * c_crim * 0.50 + teal_rim[..., None] * c_teal * 0.30
    im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8), "RGB").convert("RGBA")

    # Overlay stylized flaring horn rings & glowing Burgers acoustic shockwave curves
    layer = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    # Flaring concentric brass bell ellipses radiating left-to-right
    for k in range(5):
        cx = 160 + k * 78
        cy = int(h * 0.54)
        rx = 34 + k * 28
        ry = 48 + k * 42
        al = max(30, 120 - k * 18)
        d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], outline=(252, 206, 108, al), width=5)

    # Steepened Burgers shockwave trace sweeping across the lower band
    pts = []
    for ix in range(0, w, 4):
        ph = (ix / float(w)) * 3.0 * 2.0 * math.pi
        # Steepened N-wave brass blast curve
        y_val = math.sin(ph + 0.78 * math.sin(ph))
        pts.append((ix, h * 0.64 - y_val * 68.0))
    d.line(pts, fill=(255, 198, 76, 170), width=10, joint="curve")
    layer = layer.filter(ImageFilter.GaussianBlur(2.0))
    im.alpha_composite(layer)

    d2 = ImageDraw.Draw(im)
    d2.line(pts, fill=(255, 240, 200, 185), width=3, joint="curve")
    return im.convert("RGB")
