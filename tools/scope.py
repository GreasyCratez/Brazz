"""scope.py - Live Horn Cross-Section & Burgers Shockwave Scope for Brazz Page 1 (390 x 314 glass).

Layers composited back-to-front inside G.SCOPE_GLASS:
  1. Static dark optical studio glass: horn chamber frame, shockwave oscilloscope graticule,
     and dual BREATH / BLAT LED bar wells.
  2. 13-frame standing-wave golden acoustic glow inside the horn chamber (bound to live_ring).
  3. 5-frame Mutant Bore cross-section cutaway (bound to kbore: Trumpet, Fr. Horn, 60ft Foghorn, Glass, Gong).
  4. 5-frame Mute status pill at the bell mouth (bound to kmute: OPEN, STRAIGHT, WAH, PLUNGER, BUCKET).
  5. 25-frame Burgers Shockwave & Chebyshev/Wavefolder trace (bound to live_wave).
  6. 24-frame subtle animated acoustic sweep pulse (animated=True).
  7. Dual 17-frame LED bar meters: BREATH (amber-gold) and BLAT (hot crimson-orange).
  8. Subtle studio glass reflection sheen.
"""
import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = Path(__file__).resolve().parent
W, H = 390, 314

GOLD    = (252, 196, 78)
AMBER   = (248, 146, 52)
CRIMSON = (242, 82, 68)
PATINA  = (78, 214, 196)
IVORY   = (252, 244, 224)
SOFT    = (146, 140, 128)

HORN_BOX = (14, 28, W - 14, 146)      # 362 x 118 mutant horn chamber
WAVE_BOX = (14, 166, W - 14, 248)     # 362 x 82 shockwave/wavefold oscilloscope
METER_X  = 78
METER_W  = 292
METER_H  = 14
BREATH_Y = 266
BLAT_Y   = 290

RING_FRAMES  = 13
BORE_FRAMES  = 5
MUTE_FRAMES  = 5
WAVE_FRAMES  = 25
SCAN_FRAMES  = 24
METER_FRAMES = 17


def _font(size, bold=True):
    name = "BarlowSemiCondensed-SemiBold.ttf" if bold else "BarlowSemiCondensed-Medium.ttf"
    return ImageFont.truetype(str(HERE / "fonts" / name), size)


def field():
    """Static dark optical glass background, chamber grid, shockwave graticule, and meter sockets."""
    im = Image.new("RGBA", (W, H), (11, 10, 9, 250))
    d = ImageDraw.Draw(im)

    # Top header captions
    fs = _font(12, True)
    d.text((16, 10), "MUTANT BORE & BELL", font=fs, fill=GOLD + (230,), anchor="lt")
    d.text((W - 16, 10), "ACOUSTIC CHAMBER", font=fs, fill=SOFT + (205,), anchor="rt")

    # Horn chamber grid
    hx0, hy0, hx1, hy1 = HORN_BOX
    hmid = (hy0 + hy1) // 2
    for x in range(hx0 + 30, hx1, 36):
        d.line([(x, hy0), (x, hy1)], fill=(86, 74, 54, 42), width=1)
    d.line([(hx0, hmid), (hx1, hmid)], fill=(122, 104, 72, 68), width=1)
    d.rounded_rectangle([hx0, hy0, hx1, hy1], radius=4, outline=(112, 92, 62, 130), width=1)

    # Shockwave oscilloscope header & graticule
    d.text((16, 151), "SHOCKWAVE / FOLD", font=_font(11, True), fill=AMBER + (225,), anchor="lt")
    d.text((W - 16, 151), "BURGERS N-WAVE", font=_font(11, True), fill=SOFT + (200,), anchor="rt")
    wx0, wy0, wx1, wy1 = WAVE_BOX
    for x in range(wx0 + 26, wx1, 32):
        d.line([(x, wy0), (x, wy1)], fill=(86, 74, 54, 45), width=1)
    for y in range(wy0 + 20, wy1, 20):
        d.line([(wx0, y), (wx1, y)], fill=(86, 74, 54, 45), width=1)
    wmid = (wy0 + wy1) // 2
    d.line([(wx0, wmid), (wx1, wmid)], fill=(138, 114, 76, 86), width=1)
    d.rounded_rectangle([wx0, wy0, wx1, wy1], radius=4, outline=(112, 92, 62, 135), width=1)

    # Bottom dual LED meter sockets (BREATH & BLAT)
    for lbl, my, col in (("BREATH", BREATH_Y, GOLD), ("BLAT", BLAT_Y, CRIMSON)):
        d.text((16, my), lbl, font=_font(12, True), fill=col + (225,), anchor="lm")
        segs = 16
        gap = 3
        sw = (METER_W - (segs - 1) * gap) // segs
        for s in range(segs):
            sx = METER_X + s * (sw + gap)
            d.rounded_rectangle([sx, my - METER_H // 2, sx + sw, my + METER_H // 2],
                                radius=2, fill=(24, 21, 18, 240), outline=(66, 56, 44, 150), width=1)
    return im


def ring_strip():
    """13-frame golden standing-wave glow inside the horn chamber (bound to live_ring)."""
    hx0, hy0, hx1, hy1 = HORN_BOX
    bw, bh = hx1 - hx0, hy1 - hy0
    strip = Image.new("RGBA", (bw, bh * RING_FRAMES), (0, 0, 0, 0))
    cy = bh // 2
    for fi in range(RING_FRAMES):
        t = fi / float(RING_FRAMES - 1)
        if t < 0.04:
            continue
        glow = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        dg = ImageDraw.Draw(glow)
        # Three standing-wave pressure nodes glowing along the bore axis
        for node_i, nx in enumerate((76, 154, 242)):
            rx = int((26 + node_i * 8) * (0.45 + 0.65 * t))
            ry = int((14 + node_i * 9) * (0.40 + 0.70 * t))
            col = GOLD if node_i < 2 else AMBER
            dg.ellipse([nx - rx, cy - ry, nx + rx, cy + ry], fill=col + (int(48 + 130 * t),))
        glow = glow.filter(ImageFilter.GaussianBlur(7.0))
        d = ImageDraw.Draw(glow)
        # Bright internal standing-wave sine ribbon
        pts_hi, pts_lo = [], []
        for ix in range(32, bw - 52, 4):
            u = (ix - 32) / float(bw - 84)
            env = math.sin(u * 2.5 * math.pi) * (10.0 + 26.0 * u * u) * t
            pts_hi.append((ix, cy - env))
            pts_lo.append((ix, cy + env))
        d.line(pts_hi, fill=IVORY + (int(60 + 160 * t),), width=2)
        d.line(pts_lo, fill=GOLD + (int(50 + 140 * t),), width=2)
        strip.paste(glow, (0, fi * bh))
    return strip, hx0, hy0, RING_FRAMES


def bore_strip():
    """5-frame illuminated brass bore cutaway silhouettes (Trumpet, Fr. Horn, Foghorn, Glass, Gong)."""
    hx0, hy0, hx1, hy1 = HORN_BOX
    bw, bh = hx1 - hx0, hy1 - hy0
    strip = Image.new("RGBA", (bw, bh * BORE_FRAMES), (0, 0, 0, 0))
    cy = bh // 2

    names = ["TRUMPET PIPE", "FRENCH HORN", "60FT FOGHORN", "GLASS CYLINDER", "METALLIC GONG"]
    cols  = [GOLD, AMBER, CRIMSON, PATINA, (236, 198, 128)]

    for fi in range(BORE_FRAMES):
        col = cols[fi]
        glow = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        core = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        dg, dc = ImageDraw.Draw(glow), ImageDraw.Draw(core)

        def stroke(pts, w_g=5, w_c=2):
            dg.line(pts, fill=col + (180,), width=w_g, joint="curve")
            dc.line(pts, fill=IVORY + (240,), width=w_c, joint="curve")

        # Cup mouthpiece on left for all 5 bores
        mp_top = [(18, cy - 11), (34, cy - 11), (42, cy - 5), (56, cy - 5)]
        mp_bot = [(18, cy + 11), (34, cy + 11), (42, cy + 5), (56, cy + 5)]
        stroke(mp_top); stroke(mp_bot)
        stroke([(18, cy - 11), (18, cy + 11)])

        if fi == 0:  # Trumpet: sleek cylindrical pipe + crisp exponential flare + 3 valve pistons
            top, bot = [], []
            for ix in range(56, 286, 4):
                u = (ix - 56) / 230.0
                r = 6.0 + 36.0 * (u ** 4.2)
                top.append((ix, cy - r))
                bot.append((ix, cy + r))
            stroke(top); stroke(bot)
            dg.ellipse([274, cy - 42, 298, cy + 42], outline=col + (180,), width=5)
            dc.ellipse([274, cy - 42, 298, cy + 42], outline=IVORY + (240,), width=2)
            # Three piston valves
            for vx in (118, 138, 158):
                stroke([(vx, cy - 22), (vx, cy + 18)], 3, 2)
                stroke([(vx - 5, cy - 22), (vx + 5, cy - 22)], 3, 2)
        elif fi == 1:  # French Horn: coiled double loop + wide noble conical bell
            dg.ellipse([96, cy - 36, 194, cy + 36], outline=col + (175,), width=5)
            dc.ellipse([96, cy - 36, 194, cy + 36], outline=IVORY + (235,), width=2)
            dg.ellipse([112, cy - 24, 178, cy + 24], outline=col + (155,), width=4)
            dc.ellipse([112, cy - 24, 178, cy + 24], outline=IVORY + (200,), width=1)
            stroke([(56, cy - 5), (104, cy - 5)])
            stroke([(56, cy + 5), (104, cy + 5)])
            top, bot = [], []
            for ix in range(182, 290, 4):
                u = (ix - 182) / 108.0
                r = 10.0 + 38.0 * (u ** 2.4)
                top.append((ix, cy - r))
                bot.append((ix, cy + r))
            stroke(top); stroke(bot)
            dg.ellipse([276, cy - 48, 304, cy + 48], outline=col + (180,), width=5)
            dc.ellipse([276, cy - 48, 304, cy + 48], outline=IVORY + (240,), width=2)
        elif fi == 2:  # 60ft Foghorn: colossal deep conical flare + pressure shock rings
            top, bot = [], []
            for ix in range(56, 288, 4):
                u = (ix - 56) / 232.0
                r = 8.0 + 44.0 * (u ** 1.75)
                top.append((ix, cy - r))
                bot.append((ix, cy + r))
            stroke(top); stroke(bot)
            dg.ellipse([270, cy - 52, 306, cy + 52], outline=col + (190,), width=6)
            dc.ellipse([270, cy - 52, 306, cy + 52], outline=IVORY + (245,), width=2)
            for rx in (110, 168, 224):
                u = (rx - 56) / 232.0
                rr = 8.0 + 44.0 * (u ** 1.75)
                stroke([(rx, cy - rr), (rx, cy + rr)], 3, 1)
        elif fi == 3:  # Glass Cylinder: wide straight crystalline resonator + harmonic rings
            stroke([(56, cy - 6), (86, cy - 28), (284, cy - 28)])
            stroke([(56, cy + 6), (86, cy + 28), (284, cy + 28)])
            dg.ellipse([272, cy - 28, 296, cy + 28], outline=col + (180,), width=5)
            dc.ellipse([272, cy - 28, 296, cy + 28], outline=IVORY + (240,), width=2)
            for gx in (124, 178, 232):
                dg.ellipse([gx - 6, cy - 28, gx + 6, cy + 28], outline=col + (125,), width=3)
                dc.ellipse([gx - 6, cy - 28, gx + 6, cy + 28], outline=PATINA + (210,), width=1)
        else:          # Metallic Gong: mouthpiece driving suspended circular bronze gong plate
            stroke([(56, cy - 5), (146, cy - 10)])
            stroke([(56, cy + 5), (146, cy + 10)])
            for gr in (46, 32, 16):
                dg.ellipse([226 - gr, cy - gr, 226 + gr, cy + gr], outline=col + (180,), width=4)
                dc.ellipse([226 - gr, cy - gr, 226 + gr, cy + gr], outline=IVORY + (235,), width=2)
            # Suspension cords
            stroke([(184, 8), (202, cy - 40)], 3, 1)
            stroke([(268, 8), (250, cy - 40)], 3, 1)

        glow = glow.filter(ImageFilter.GaussianBlur(2.8))
        glow.alpha_composite(core)
        df = ImageDraw.Draw(glow)
        df.text((12, 10), names[fi], font=_font(12, True), fill=col + (240,), anchor="lt")
        strip.paste(glow, (0, fi * bh))
    return strip, hx0, hy0, BORE_FRAMES


def mute_strip():
    """5-frame Mute indicator badge at bottom-left of horn chamber, clear of every bell flare (bound to kmute)."""
    bw, bh = 84, 21
    x0, y0 = HORN_BOX[0] + 10, HORN_BOX[3] - bh - 7
    strip = Image.new("RGBA", (bw, bh * MUTE_FRAMES), (0, 0, 0, 0))
    labels = ["OPEN", "STRAIGHT", "WAH", "PLUNGER", "BUCKET"]
    cols   = [SOFT, GOLD, AMBER, CRIMSON, PATINA]
    for fi, (lbl, col) in enumerate(zip(labels, cols)):
        fr = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        d = ImageDraw.Draw(fr)
        bg = (22, 20, 18, 220) if fi == 0 else (col[0] // 4, col[1] // 4, col[2] // 4, 230)
        d.rounded_rectangle([1, 1, bw - 2, bh - 2], radius=4, fill=bg, outline=col + (200,), width=1)
        d.text((bw // 2, bh // 2), lbl, font=_font(11, True), fill=IVORY if fi > 0 else SOFT, anchor="mm")
        strip.paste(fr, (0, fi * bh))
    return strip, x0, y0, MUTE_FRAMES


def wave_strip():
    """25-frame live Burgers Shockwave & Chebyshev/West-Coast Wavefolder oscilloscope strip."""
    wx0, wy0, wx1, wy1 = WAVE_BOX
    bw, bh = wx1 - wx0, wy1 - wy0
    strip = Image.new("RGBA", (bw, bh * WAVE_FRAMES), (0, 0, 0, 0))
    for fi in range(WAVE_FRAMES):
        t = fi / float(WAVE_FRAMES - 1)
        glow = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        core = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        dg, dc = ImageDraw.Draw(glow), ImageDraw.Draw(core)
        pts = []
        for ix in range(8, bw - 8, 2):
            ph = (ix - 8) / float(bw - 16) * 2.0 * 2.0 * math.pi
            # Physically steepened Burgers wave + progressive wavefold kink
            base = math.sin(ph + (0.92 * t) * math.sin(ph))
            if t > 0.35:
                f = (t - 0.35) / 0.65
                folded = math.sin(base * (1.35 + 2.4 * f) + 0.25 * f)
                val = base * (1.0 - 0.55 * f) + folded * (0.55 * f)
            else:
                val = base
            y = bh * 0.5 - val * (bh * 0.38)
            pts.append((ix, y))
        # Colour transitions from warm brass gold -> blazing amber -> hot shockwave crimson
        r = int(248)
        g = int(198 - 118 * t)
        b = int(78 - 22 * t)
        dg.line(pts, fill=(r, g, b, 200), width=5)
        dc.line(pts, fill=(255, 246, 228, 245), width=2)
        glow = glow.filter(ImageFilter.GaussianBlur(2.4))
        glow.alpha_composite(core)
        strip.paste(glow, (0, fi * bh))
    return strip, wx0, wy0, WAVE_FRAMES


def scan_loop():
    """24-frame subtle animated oscilloscope sweep cursor (animated=True)."""
    wx0, wy0, wx1, wy1 = WAVE_BOX
    bw, bh = wx1 - wx0, wy1 - wy0
    strip = Image.new("RGBA", (bw, bh * SCAN_FRAMES), (0, 0, 0, 0))
    for fi in range(SCAN_FRAMES):
        fr = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        d = ImageDraw.Draw(fr)
        cx = int(10 + (bw - 20) * (fi / float(SCAN_FRAMES)))
        for dx, al in ((-10, 8), (-6, 16), (-3, 28), (0, 48), (2, 18)):
            xx = cx + dx
            if 4 <= xx < bw - 4:
                d.line([(xx, 4), (xx, bh - 4)], fill=GOLD + (al,), width=2)
        strip.paste(fr, (0, fi * bh))
    return strip, wx0, wy0, SCAN_FRAMES


def meter_strip(my, low_col, hi_col):
    """17-frame horizontal 16-segment LED bar meter."""
    bw, bh = METER_W + 8, METER_H + 8
    x0, y0 = METER_X - 4, my - bh // 2
    strip = Image.new("RGBA", (bw, bh * METER_FRAMES), (0, 0, 0, 0))
    segs = 16
    gap = 3
    sw = (METER_W - (segs - 1) * gap) // segs
    for fi in range(METER_FRAMES):
        if fi == 0:
            continue
        glow = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        core = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
        dg, dc = ImageDraw.Draw(glow), ImageDraw.Draw(core)
        for s in range(fi):
            f = s / float(segs - 1)
            col = tuple(int(low_col[k] * (1.0 - f) + hi_col[k] * f) for k in range(3))
            sx = 4 + s * (sw + gap)
            dg.rounded_rectangle([sx - 1, 3, sx + sw + 1, bh - 4], radius=3, fill=col + (190,))
            dc.rounded_rectangle([sx, 4, sx + sw, bh - 5], radius=2, fill=col + (248,))
        glow = glow.filter(ImageFilter.GaussianBlur(2.2))
        glow.alpha_composite(core)
        strip.paste(glow, (0, fi * bh))
    return strip, x0, y0, METER_FRAMES


def glass_sheen():
    """Subtle angled studio glass highlight along top edge of scope."""
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for y in range(0, 56):
        al = int(18 * (1.0 - y / 56.0) ** 1.6)
        d.line([(6, y + 2), (W - 6, y + 2)], fill=(255, 248, 232, al))
    return im
