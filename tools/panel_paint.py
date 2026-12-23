"""panel_paint.py - 3x high-resolution panel print plates for GreasyCratez Brazz.

    python tools/panel_paint.py

Draws espresso ink on a warm satin champagne-ivory brass-stone panel (Strataz synth lineage),
functional colour-coded Q-Link column tabs, the Greasy.wtf mark (always via gc_mark.stamp),
PLAY reference notes, the 3D FORGE hardware key cap, and the exposed gunmetal-bronze circuit-bent
PCB bay (REV GC-101) with coiled French horn copper mascot.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gc_mark  # noqa: E402
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

S = 3
CHASSIS_BG = (232, 224, 204)   # Warm satin champagne-ivory brass-stone
INK        = (34, 30, 26)      # Deep warm espresso ink
SOFT       = (88, 80, 70)      # Muted warm bronze-slate ink
RULE       = (154, 142, 122)   # Fine brass-tinted panel rule
TAB_TXT    = (248, 243, 232)   # Warm bone white tab captions
OUT = os.path.join(HERE, "chassis")
os.makedirs(OUT, exist_ok=True)


def font(size, kind="semi"):
    name = {
        "semi":   "BarlowSemiCondensed-SemiBold.ttf",
        "medium": "BarlowSemiCondensed-Medium.ttf",
        "black":  "TitilliumWeb-Black.ttf",
        "bold":   "TitilliumWeb-Bold.ttf",
    }[kind]
    return ImageFont.truetype(os.path.join(HERE, "fonts", name), int(round(size * S)))


def text(d, x, y, s, size, fill=INK, anchor="lm", track=0.0, kind="semi"):
    f = font(size, kind)
    if not track:
        d.text((x * S, y * S), s, font=f, fill=fill, anchor=anchor)
        return f.getlength(s) / S
    w = sum(f.getlength(c) for c in s) / S + track * (len(s) - 1)
    cx = x - w / 2.0 if anchor[0] == "m" else x - w if anchor[0] == "r" else x
    for c in s:
        d.text((cx * S, y * S), c, font=f, fill=fill, anchor="l" + anchor[1])
        cx += f.getlength(c) / S + track
    return w


def satin_champagne():
    """Subtle satin brushed champagne-ivory panel with delicate horizontal metallic micro-grain."""
    rng = np.random.default_rng(100)
    h, w = G.H * S, G.W * S
    row_noise = rng.normal(0.0, 1.8, (h, 1)).astype(np.float32)
    fine = rng.normal(0.0, 1.2, (h // 2, w // 4)).astype(np.float32)
    fine_im = Image.fromarray(np.clip(128 + fine * 14, 0, 255).astype(np.uint8)).resize((w, h), Image.BILINEAR)
    fine_arr = (np.asarray(fine_im, np.float32) - 128.0) / 14.0
    yy = np.linspace(-1.0, 1.0, h, dtype=np.float32)[:, None]
    grad = -2.8 * yy
    base = np.array(CHASSIS_BG, np.float32)[None, None, :] + (row_noise + fine_arr + grad)[..., None] * np.array([1.0, 0.98, 0.93], np.float32)
    return Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), "RGB")


def frame(d, box, title, tab_col=INK):
    x0, y0, x1, y1 = box
    d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], radius=9 * S, outline=SOFT, width=int(1.4 * S))
    f = font(19)
    w = sum(f.getlength(c) for c in title) / S + 1.8 * (len(title) - 1)
    d.rounded_rectangle([x0 * S, y0 * S, (x0 + w + 30) * S, (y0 + G.TAB_H) * S], radius=9 * S, fill=tab_col)
    d.rectangle([x0 * S, (y0 + 12) * S, (x0 + 12) * S, (y0 + G.TAB_H) * S], fill=tab_col)
    d.rectangle([(x0 + w + 18) * S, y0 * S, (x0 + w + 30) * S, (y0 + 12) * S], fill=tab_col)
    text(d, x0 + 15, y0 + G.TAB_H / 2.0 - 0.5, title, 19, TAB_TXT, "lm", 1.8)


def scale(d, x, y, bipolar, steps=0):
    r = G.KNOB[0] * G.PPU
    n = steps if 2 <= steps <= 12 else 11
    for i in range(n):
        a = math.radians(-G.SWEEP / 2.0 + G.SWEEP * i / (n - 1))
        major = i in (0, n - 1) or (n % 2 == 1 and i == n // 2) or 2 <= steps <= 12
        centre = bipolar and n % 2 == 1 and i == n // 2
        p = [(x + q * math.sin(a), y - q * math.cos(a)) for q in (r + 5, r + (13 if centre else 12 if major else 9.5))]
        d.line([(p[0][0] * S, p[0][1] * S), (p[1][0] * S, p[1][1] * S)],
               fill=G.COL_CRIMSON if centre else (INK if major else SOFT),
               width=int((3.2 if centre else 2.2 if major else 1.5) * S))


def header(im, d, page):
    # Greasy.wtf mark (always via gc_mark.stamp, never text)
    gc_mark.stamp(im, 64 * S, int((G.HEADER_Y - 100 / gc_mark.ASPECT / 2) * S), 100 * S, INK)
    x = 182 + text(d, 182, G.HEADER_Y - 1, "BRAZZ", 31, INK, "lm", 5.5, "black") + 18
    d.line([x * S, (G.HEADER_Y - 14) * S, x * S, (G.HEADER_Y + 14) * S], fill=SOFT, width=int(1.4 * S))
    text(d, x + 18, G.HEADER_Y, G.SUBTITLE[page], 21, SOFT, "lm", 0.3, "medium")

    w = text(d, G.W - 74, G.HEADER_Y, page, 22, INK, "rm", 3.2)
    # 5 miniature flared brass-spectrum emblem bars beside page name
    bars = [G.COL_CRIMSON, G.COL_AMBER, G.COL_BRASS, G.COL_PATINA, G.COL_COBALT]
    bx1 = G.W - 74 - w - 16
    for k, col in enumerate(reversed(bars)):
        bx = bx1 - k * 11 - 7
        bh = 6 + (4 - k) * 3
        d.rounded_rectangle([bx * S, (G.HEADER_Y - bh / 2.0) * S, (bx + 7) * S, (G.HEADER_Y + bh / 2.0) * S],
                            radius=2 * S, fill=col)
    d.line([44 * S, 57 * S, (G.W - 44) * S, 57 * S], fill=RULE, width=int(1.3 * S))


def paint_bent_pcb(im, d):
    """Exposed 3D Gunmetal-Bronze Circuit Board (REV GC-101) with Coiled French Horn copper mascot."""
    x0, y0, x1, y1 = G.PCB_BOX
    PCB_BG   = (46, 40, 34)       # Unique gunmetal-bronze solder mask
    PCB_EDGE = (28, 24, 20)
    COPPER   = (86, 70, 46)       # Tone-on-tone hidden copper pour
    COPPER_HI = (128, 102, 58)
    GOLD     = (226, 184, 88)     # ENIG burnished brass-gold traces
    SILK     = (244, 238, 224)    # Crisp white silkscreen
    WIRE_RED = (218, 66, 56)
    WIRE_TEL = (66, 198, 184)
    WIRE_AMB = (238, 152, 52)

    d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], radius=10 * S, fill=PCB_BG, outline=GOLD, width=int(2.2 * S))
    # Subtle matte fiberglass cross-weave
    for gx in range(x0 + 18, x1 - 14, 24):
        d.line([gx * S, (y0 + 10) * S, gx * S, (y1 - 10) * S], fill=(54, 47, 40), width=S)
    for gy in range(y0 + 18, y1 - 14, 24):
        d.line([(x0 + 10) * S, gy * S, (x1 - 10) * S, gy * S], fill=(54, 47, 40), width=S)

    # ENIG Gold perimeter via stitching
    for vx in range(x0 + 16, x1 - 12, 22):
        for vy in (y0 + 12, y1 - 12):
            d.ellipse([(vx - 3.5) * S, (vy - 3.5) * S, (vx + 3.5) * S, (vy + 3.5) * S], fill=GOLD)
            d.ellipse([(vx - 1.5) * S, (vy - 1.5) * S, (vx + 1.5) * S, (vy + 1.5) * S], fill=PCB_EDGE)

    # Tone-on-tone hidden copper mascot: Coiled French Horn in center
    cx, cy = (x0 + x1) / 2.0, 312.0
    # Outer horn coil ring
    d.ellipse([(cx - 66) * S, (cy - 66) * S, (cx + 66) * S, (cy + 66) * S],
              fill=(58, 49, 38), outline=COPPER_HI, width=int(2.4 * S))
    d.ellipse([(cx - 48) * S, (cy - 48) * S, (cx + 48) * S, (cy + 48) * S],
              fill=PCB_BG, outline=COPPER, width=int(2.0 * S))
    d.ellipse([(cx - 32) * S, (cy - 32) * S, (cx + 32) * S, (cy + 32) * S],
              fill=(58, 49, 38), outline=COPPER_HI, width=int(1.8 * S))
    d.ellipse([(cx - 16) * S, (cy - 16) * S, (cx + 16) * S, (cy + 16) * S],
              fill=PCB_BG, outline=COPPER, width=int(1.4 * S))
    # 3 tiny rotary valves across center + flaring horn bell swooping lower right
    for k in (-1, 0, 1):
        vx = cx + k * 13
        d.ellipse([(vx - 4) * S, (cy - 4) * S, (vx + 4) * S, (cy + 4) * S], fill=COPPER_HI)
    bell_poly = [
        (cx + 28, cy + 44), (cx + 64, cy + 28), (cx + 88, cy + 56),
        (cx + 62, cy + 82), (cx + 34, cy + 62),
    ]
    d.polygon([(px * S, py * S) for px, py in bell_poly], fill=COPPER, outline=COPPER_HI, width=int(1.6 * S))
    # Mouthpiece lead pipe upper-left
    d.line([((cx - 56) * S, (cy - 36) * S), ((cx - 78) * S, (cy - 52) * S)], fill=COPPER_HI, width=int(3.2 * S))

    # Authentic DIP IC chips
    def chip(bx0, by0, bx1, by1, top_lbl, bot_lbl):
        d.rounded_rectangle([bx0 * S, by0 * S, bx1 * S, by1 * S], radius=4 * S,
                            fill=(24, 22, 22), outline=(146, 134, 114), width=int(1.5 * S))
        for px in range(bx0 + 12, bx1 - 10, 14):
            d.rectangle([(px - 3) * S, (by0 - 7) * S, (px + 3) * S, by0 * S], fill=GOLD)
            d.rectangle([(px - 3) * S, by1 * S, (px + 3) * S, (by1 + 7) * S], fill=GOLD)
        text(d, (bx0 + bx1) / 2.0, (by0 + by1) / 2.0 - 9, top_lbl, 15, SILK, "mm", 1.1, "bold")
        text(d, (bx0 + bx1) / 2.0, (by0 + by1) / 2.0 + 10, bot_lbl, 12.5, GOLD, "mm", 0.7, "semi")

    chip(390, 108, 594, 166, "U1  BURGERS DSP", "SHOCKWAVE STEEPENER")
    chip(686, 108, 890, 166, "U2  TRIPLE DIODE", "3-IN RESONANT LADDER")

    # Timing crystal can
    d.rounded_rectangle([546 * S, 434 * S, 734 * S, 474 * S], radius=12 * S,
                        fill=(190, 178, 152), outline=(92, 82, 66), width=int(1.6 * S))
    text(d, 640, 454, "Y1  BORE CLOCK", 14, INK, "mm", 0.9, "bold")

    # Hand-routed bodge wires & ENIG gold traces cleanly routed around all silkscreen text
    d.line([(356 * S, 162 * S), (376 * S, 162 * S), (390 * S, 137 * S)], fill=WIRE_RED, width=int(2.8 * S))
    d.line([(356 * S, 244 * S), (536 * S, 244 * S), (552 * S, 174 * S)], fill=GOLD, width=int(2.2 * S))
    d.line([(356 * S, 428 * S), (534 * S, 428 * S), (546 * S, 452 * S)], fill=WIRE_TEL, width=int(2.4 * S))
    d.line([(356 * S, 514 * S), (536 * S, 514 * S), (562 * S, 474 * S)], fill=GOLD, width=int(2.2 * S))

    d.line([(924 * S, 162 * S), (904 * S, 162 * S), (890 * S, 137 * S)], fill=WIRE_RED, width=int(2.8 * S))
    d.line([(924 * S, 244 * S), (744 * S, 244 * S), (728 * S, 174 * S)], fill=WIRE_AMB, width=int(2.4 * S))
    d.line([(924 * S, 428 * S), (746 * S, 428 * S), (734 * S, 452 * S)], fill=GOLD, width=int(2.2 * S))
    d.line([(924 * S, 514 * S), (744 * S, 514 * S), (718 * S, 474 * S)], fill=WIRE_RED, width=int(2.4 * S))

    # Plain-English silkscreen bend callout notes (clear of traces)
    notes_l = [
        (372, 200, "VALVE STICK:", "pitch valve hysteresis"),
        (372, 266, "SHOCK LEAK:", "asymmetric N-wave bias"),
        (372, 326, "LIP STARVE:", "+/-15V sag on loud hits"),
        (372, 384, "GONG RING:", "piezo bronze feedback"),
    ]
    for nx, ny, head, desc in notes_l:
        text(d, nx, ny, head, 14, GOLD, "lm", 0.6, "bold")
        text(d, nx, ny + 18, desc, 13, SILK, "lm", 0.2, "medium")

    notes_r = [
        (750, 200, "DIODE BLEED:", "sub-oct ladder grit"),
        (750, 266, "CLOCK JITTER:", "bore DAC clock sag"),
        (750, 326, "BORE MOD:", "Stock / Split / Feed Horn"),
        (750, 384, "BEND OFF:", "100% bit-identical"),
    ]
    for nx, ny, head, desc in notes_r:
        text(d, nx, ny, head, 14, GOLD, "lm", 0.6, "bold")
        text(d, nx, ny + 18, desc, 13, SILK, "lm", 0.2, "medium")

    # Crimson WARRANTY VOID IF BENT sticker
    d.rounded_rectangle([372 * S, 454 * S, 536 * S, 492 * S], radius=5 * S, fill=G.COL_CRIMSON, outline=SILK, width=int(1.2 * S))
    text(d, 454, 473, "WARRANTY VOID IF BENT", 13.0, SILK, "mm", 0.5, "bold")

    # Legend with Greasy.wtf mark (always via gc_mark.stamp)
    gc_mark.stamp(im, 482 * S, 532 * S, 96 * S, SILK)
    text(d, 592, 550, "BRAZZ   REV GC-101  + mods", 16, SILK, "lm", 1.2, "bold")
    text(d, 640, 592, "(c) GreasyCratez  *  HAND-WIRED IN THE CRATES", 13, GOLD, "mm", 0.8, "semi")


def paint_forge_key():
    """Paint 3x resolution FORGE burnished-amber hardware key cap texture."""
    x0, y0, x1, y1 = G.FORGE_KEY
    w, h = x1 - x0, y1 - y0
    im = Image.new("RGB", (w * S, h * S), (222, 146, 44))
    d = ImageDraw.Draw(im)
    fg = (34, 22, 10)
    cx = w * 0.5
    # Stylized flaring brass-horn shockwave emblem above FORGE text
    pts = [(cx - 34, 26), (cx - 14, 15), (cx - 2, 31), (cx + 12, 12), (cx + 26, 30), (cx + 36, 20)]
    d.line([(px * S, py * S) for px, py in pts], fill=fg, width=int(3.8 * S), joint="curve")
    text(d, cx, h * 0.70, "FORGE", 22, fg, "mm", 2.0, "black")
    im.save(os.path.join(OUT, "print_forge.png"))


def paint(page, ground):
    im = ground.copy()
    d = ImageDraw.Draw(im)
    header(im, d, page)

    for caption, box, _ in G.columns(page):
        tab_col = G.COL_ACCENT.get((page, caption), G.COL_SLATE)
        frame(d, box, caption, tab_col)

    if page == "BRAZZ":
        frame(d, G.SCOPE_FRAME, "HORN & SHOCKWAVE", G.COL_CRIMSON)
        frame(d, G.FORGE_FRAME, "NEW BRASS", G.COL_AMBER)
    elif page == "BENT":
        paint_bent_pcb(im, d)

    for idx, cell in G.cells(page):
        p = G.parts(cell)
        kx, ky = p["knob"]
        nx, ny = p["name"]
        scale(d, kx, ky, G.is_bipolar(idx), G.steps_of(idx))
        pid = panel.params[idx][0]
        lbl_col = G.COL_CRIMSON if pid == "b_bend" else INK
        text(d, nx, ny, G.short(idx), 20, lbl_col, "lm", 1.2, "semi")

    for box, title, x, y, lines in G.notes(page):
        if box:
            frame(d, box, title, G.COL_PATINA if title.startswith("MPE") else G.COL_SLATE)
        for line in lines:
            text(d, x, y, line, 21.5, SOFT, "lm", 0.2, "medium")
            y += 30 if line else 14

    slug = page.lower().replace(" ", "_")
    im.save(os.path.join(OUT, "print_%s.png" % slug))
    print("painted print_%s.png" % slug)


def main():
    ground = satin_champagne()
    for page in G.PAGES:
        paint(page, ground)
    paint_forge_key()
    print("All Brazz print layers written to tools/chassis/")


if __name__ == "__main__":
    main()
