"""panel_geom.py - exact geometry for GreasyCratez Brazz's seven pages in screen pixels (1280 x 628).

Shared by panel_paint.py (3x print textures), render_plates.py (Blender 5.1 Cycles 3D chassis),
and make_skin.py (TUI.json, Q-Links.json, live film strips, and offline previews) so art,
3D geometry, and touch targets never drift apart.
"""
import math

import panel

W, H = 1280, 628
PPU = 100.0
TILT = 15.0
CT = math.cos(math.radians(TILT))
PANEL_Z = 0.42
CHEEK = 36
KNOB = (0.33, 0.37)
CAP = 0.56
SWEEP = 270.0

HEADER_Y = 32
COL_TOP, COL_BOT = 64, 620
TAB_H = 26
ROW0, PITCH, CELL_H = 98, 129, 124
WIN_H = 42

# Functional accent palette (every colour carries meaning across tabs, readouts, and scope)
COL_BRASS   = (172, 118, 30)    # Burnished antique brass gold
COL_CRIMSON = (182, 46, 42)     # Valve / Diode / Exciter crimson
COL_AMBER   = (204, 106, 30)    # Shockwave / Bloom / Forge burnt amber
COL_PATINA  = (34, 126, 118)    # Oxidized brass patina teal
COL_COBALT  = (46, 98, 168)     # Acoustic formant / hall cobalt
COL_SLATE   = (46, 42, 38)      # Espresso slate neutral

COL_ACCENT = {
    ("BRAZZ",  "EXCITER"):     COL_CRIMSON,
    ("BRAZZ",  "HORN"):        COL_BRASS,
    ("BRAZZ",  "OUT"):         COL_SLATE,
    ("HORN",   "DRIVER"):      COL_CRIMSON,
    ("HORN",   "BLOOM"):       COL_AMBER,
    ("HORN",   "MUTANT BORE"): COL_BRASS,
    ("HORN",   "GONG & GRIT"): COL_PATINA,
    ("FILTER", "DIODE"):     COL_CRIMSON,
    ("FILTER", "VOX FORMANT"): COL_COBALT,
    ("FILTER", "BRASS ENV"):   COL_BRASS,
    ("FILTER", "TONGUE"):      COL_SLATE,
    ("MOD",    "AMP ENV"):     COL_SLATE,
    ("MOD",    "VIBRATO"):     COL_PATINA,
    ("MOD",    "MOD LFO"):     COL_AMBER,
    ("MOD",    "ROUTE"):       COL_COBALT,
    ("PLAY",   "VOICES"):      COL_CRIMSON,
    ("PLAY",   "TUNING"):      COL_BRASS,
    ("FX",     "ENSEMBLE"):    COL_PATINA,
    ("FX",     "DELAY"):       COL_AMBER,
    ("FX",     "HALL"):        COL_COBALT,
    ("FX",     "MASTER"):      COL_SLATE,
    ("BENT",   "MOD A"):       COL_BRASS,
    ("BENT",   "MOD B"):       COL_CRIMSON,
}


def columns_x(page):
    """Return list of (x0, width) for every column on the page."""
    if page == "BRAZZ":
        return [(470 + 258 * c, 250) for c in range(3)]
    if page == "BENT":
        return [(44, 292), (944, 292)]
    return [(44 + 300 * c, 292) for c in range(4)]


def cell_rect(page, c, r):
    x, w = columns_x(page)[c]
    return (x + 5, ROW0 + PITCH * r, x + w - 5, ROW0 + PITCH * r + CELL_H)


def parts(cell):
    x0, y0, x1, y1 = cell
    return dict(
        knob=(x0 + 50, y0 + 66),
        name=(x0 + 104, y0 + 36),
        window=(x0 + 100, y0 + 56, x1 - 9, y0 + 56 + WIN_H),
    )


# ---- Page 1 (BRAZZ): Live Horn & Shockwave Scope + Patch Forge + MPE button slot ---------------------
SCOPE_FRAME = (44, COL_TOP, 462, 426)
SCOPE_GLASS = (58, 98, 448, 412)          # 390 x 314 recessed optical glass
FORGE_FRAME = (44, 434, 462, COL_BOT)
FORGE_KEY   = (58, 472, 204, 548)         # 146 x 76 hardware brass key
MPE_BUTTON  = (71, 566)                   # 120 x 32 SDK MPE button (18 px below FORGE, 21 px left of FORGE_CELL)
FORGE_CELL  = (212, 476, 456, 476 + CELL_H)

# ---- Page 7 (BENT): Exposed 3D Gunmetal-Bronze Circuit Board (REV GC-101) ----------------------------
PCB_BOX = (356, COL_TOP, 924, COL_BOT)    # 568 x 556 PCB bay between MOD A and MOD B

PAGES = [t[0] for t in panel.TABS]

SUBTITLE = {
    "BRAZZ":  "hybrid experimental brass synthesizer  •  MPE ready",
    "HORN":   "exciter core, shockwave bloom, mutant bore & metallic gong",
    "FILTER": "3-input diode snarl, Vox-Brass formants & tongue",
    "MOD":    "envelopes, vibrato, synced LFO & modulation routes",
    "PLAY":   "voices, stereo section spread, tuning & MPE guide",
    "FX":     "ensemble chorus, tempo ping-pong delay, hall & warmth",
    "BENT":   "exposed gunmetal-bronze mod board (REV GC-101)  •  Bend Off = stock",
}

NOTES = {
    "PLAY": [
        (2, [
            "HYBRID BRASS",
            "Pick an Exciter on HORN:",
            "Analog saws, Lip-Reed",
            "valve, Hybrid, Phase-D",
            "or Cyber-FM.",
            "",
            "Push Shockwave to steepen",
            "notes into real acoustic",
            "N-wave brass blasts, and",
            "Fold for West-Coast",
            "chrome harmonics.",
            "",
            "Tap FORGE on BRAZZ for",
            "instant new horn patches.",
        ]),
        (3, [
            "MPE & EXPRESSION",
            "Each note gets its own",
            "pitch bend, Press and",
            "Slide from MPC pads or",
            "an MPE controller.",
            "",
            "Tap MPE on BRAZZ to pick",
            "Press & Slide targets:",
            "Breath, Shockwave, Fold,",
            "Cutoff, Vowel, Split,",
            "Vibrato or Pitch.",
            "",
            "BENT Feed Horn routes",
            "the bell back to the lip.",
        ]),
    ],
}

PREFIX = (
    "Env ", "Vib ", "LFO ", "Ch ", "Delay ", "Rev ", "Formant ",
)
NAMES = {
    "forgeamt": "FORGE AMT",
    "airnoise": "AIR NOISE",
    "liptens":  "LIP TENSION",
    "flare":    "BELL FLARE",
    "gongmix":  "GONG MIX",
    "gongdec":  "GONG DECAY",
    "fmode":    "FILTER MIX",
    "reso":     "SNARL RESO",
    "drive":    "DIODE DRIVE",
    "formant":  "FORMANT",
    "formq":    "FORMANT Q",
    "throat":   "THROAT SHIFT",
    "eatk":     "ATTACK",
    "edec":     "DECAY",
    "esus":     "SUSTAIN",
    "edepth":   "ENV DEPTH",
    "scoop":    "SCOOP PITCH",
    "scooptime":"SCOOP TIME",
    "keytrk":   "KEY TRACK",
    "velbloom": "VEL BLOOM",
    "vrate":    "RATE",
    "vdepth":   "DEPTH",
    "vdelay":   "DELAY",
    "vair":     "BREATH AIR",
    "lforate":  "RATE",
    "lfoshape": "SHAPE",
    "lfosync":  "SYNC",
    "lfodepth": "DEPTH",
    "lfodst":   "LFO TARGET",
    "envdst":   "ENV TARGET",
    "wheelamt": "MOD WHEEL",
    "atamt":    "AFTERTOUCH",
    "voices":   "VOICE MODE",
    "tune":     "FINE TUNE",
    "bend":     "BEND RANGE",
    "vellevel": "VEL LEVEL",
    "chorus":   "CHORUS",
    "chrate":   "RATE",
    "chdepth":  "DEPTH",
    "dmix":     "MIX",
    "dtime":    "TIME",
    "dfb":      "REPEATS",
    "dtone":    "TONE",
    "rmix":     "REVERB",
    "rsize":    "SIZE",
    "rdamp":    "DAMP",
    "rpre":     "PRE-DELAY",
    "low":      "LOW SHELF",
    "high":     "HIGH SHELF",
    "b_valve":  "VALVE STICK",
    "b_shock":  "SHOCK LEAK",
    "b_starve": "LIP STARVE",
    "b_gong":   "GONG RING",
    "b_diode":  "DIODE BLEED",
    "b_clock":  "CLOCK JITTER",
    "b_bore":   "BORE MOD",
    "b_bend":   "BEND MASTER",
}

ICONS = {
    "engine":   "engine",
    "fmode":    "fmode",
    "lfoshape": "lshape",
}


def short(i):
    pid, name = panel.params[i][:2]
    if pid in NAMES:
        return NAMES[pid]
    for pre in PREFIX:
        if name.startswith(pre) and len(name) > len(pre):
            name = name[len(pre):]
            break
    return name.upper()


def is_bipolar(i):
    return panel.params[i][3] < 0


def steps_of(i):
    p = panel.params[i]
    if p[6] == "choice":
        return len(p[7])
    if p[6] == "bool":
        return 2
    if p[6] == "int" and (p[4] - p[3] + 1) <= 12:
        return int(p[4] - p[3] + 1)
    return 0


def columns(page):
    """Return [(caption, frame_rect, [(param_idx, cell_rect)])]."""
    cols_geom = columns_x(page)
    out = []
    for c, (caption, ids) in enumerate(panel.pages[page]):
        x, w = cols_geom[c]
        out.append((
            caption,
            (x, COL_TOP, x + w, COL_BOT),
            [(i, cell_rect(page, c, r)) for r, i in enumerate(ids)],
        ))
    return out


def cells(page):
    out = [q for _, _, col in columns(page) for q in col]
    if page == "BRAZZ":
        out.append((panel.ID["forgeamt"], FORGE_CELL))
    return out


def notes(page):
    cols_geom = columns_x(page)
    n = len(panel.pages[page])
    out = []
    for c, lines in NOTES.get(page, []):
        x, w = cols_geom[c]
        if c >= n:
            out.append(((x, COL_TOP, x + w, COL_BOT), lines[0], x + 18, COL_TOP + 58, lines[1:]))
        else:
            rows = len(panel.pages[page][c][1])
            out.append((None, None, x + 18, ROW0 + PITCH * rows + 24, lines))
    return out
