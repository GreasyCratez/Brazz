"""One ordered contract for GreasyCratez Brazz: parameter list (order and ids permanent once released),
which page and vertical Q-Link column each parameter sits on, and generated src/br_params.h.

    python tools/panel.py        writes src/br_params.h and refreshes plugin.json
"""
import json
import pathlib

VERSION = "0.1.0"
UID = "Brzz"
DESCRIPTION = (
    "Hybrid experimental brass synthesizer combining classic detuned analog poly-brass, physical lip-reed "
    "waveguide overblowing, resonant phase distortion, self-FM cyber-brass, Chebyshev / West-Coast wavefolding, "
    "Burgers acoustic shockwave steepening, morphable mutant bores (Trumpet, French Horn, 60ft Foghorn, Glass, "
    "Metallic Gong), a 3-input diode filter, Vox-Brass talking formants, metallic gong "
    "diffuser, one-tap Forge patch inventor, full MPE with selectable Press/Slide destinations, and an exposed "
    "circuit-bent BENT board (REV GC-101)."
)
root = pathlib.Path(__file__).resolve().parents[1]

ENGINES = ["Analog", "Lip-Reed", "Hybrid", "Phase-D", "Cyber-FM"]
BORES = ["Trumpet", "Fr. Horn", "Foghorn", "Glass", "Gong"]
MUTES = ["Open", "Straight", "Wah", "Plunger", "Bucket"]
FMODES = ["LP", "LP+BP", "BP", "LP+HP", "ALL 3", "HP"]
LSHAPES = ["Sine", "Tri", "Saw", "Square", "Drift", "S&H"]
LSYNC = ["Free", "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/16"]
LFODSTS = ["Cutoff", "Shock", "Fold", "Vowel", "Lip Tens", "Split", "Gong", "Pitch"]
ENVDSTS = ["Cutoff", "Shock", "Fold", "Vowel", "All Brass"]
VOICES = ["Poly 6", "Poly 4", "Unison 3", "Mono", "Legato"]
DTIMES = ["1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2"]
BORE_MODS = ["Stock", "Split Bore", "Feed Horn"]

pages = {}      # page -> [(caption, [param indices])]
params = []     # (id, name, default, lo, hi, unit, kind, choices, dec)
refs = []       # (slots_list, pos, id)


def page(label):
    global cols
    cols = pages.setdefault(label, [])


def col(caption):
    global slots
    slots = []
    cols.append((caption, slots))


def ref(pid):
    refs.append((slots, len(slots), pid))
    slots.append(None)


def add(pid, name, val, lo=0.0, hi=100.0, unit="%", kind="float", choices=None, dec=1):
    slots.append(len(params))
    params.append((pid, name, val, lo, hi, unit, kind, choices, dec))


def choice(pid, name, opts, index=0):
    add(pid, name, index, 0, len(opts) - 1, "", "choice", opts, 0)


def toggle(pid, name, val=0):
    add(pid, name, val, 0, 1, "", "bool", None, 0)


# ---- F1: BRAZZ (main performance page + live Horn & Shockwave Scope + Forge + MPE) --------------------
page("BRAZZ")
col("EXCITER")
ref("engine"); ref("breath"); ref("shock"); ref("fold")
col("HORN")
ref("bore"); ref("cutoff"); ref("formant"); ref("split")
col("OUT")
ref("aatk"); ref("arel"); ref("rmix")
add("volume", "Volume", -6.0, -40.0, 6.0, "dB", "float", None, 1)  # Parameter 0: nudged on every load

# ---- F2: HORN (exciter core, dynamic harmonic bloom, mutant bore & bell, metallic gong / grit) --------
page("HORN")
col("DRIVER")
choice("engine", "Engine", ENGINES, 2)             # Hybrid default (Analog + Lip-Reed richness!)
add("detune", "Detune", 26.0, 0.0, 100.0, "%")
add("liptens", "Lip Tension", 48.0, 0.0, 100.0, "%")
add("airnoise", "Air Noise", 16.0, 0.0, 100.0, "%")

col("BLOOM")
add("breath", "Breath", 74.0, 0.0, 100.0, "%")
add("shock", "Shockwave", 32.0, 0.0, 100.0, "%")
add("fold", "Fold", 22.0, 0.0, 100.0, "%")
add("symm", "Symmetry", 14.0, -100.0, 100.0, "%")

col("MUTANT BORE")
choice("bore", "Bore", BORES, 1)                   # Fr. Horn warm default
add("flare", "Bell Flare", 56.0, 0.0, 100.0, "%")
choice("mute", "Mute", MUTES, 0)
add("split", "Split", 0.0, 0.0, 100.0, "%")

col("GONG & GRIT")
add("gongmix", "Gong Mix", 8.0, 0.0, 100.0, "%")
add("gongdec", "Gong Decay", 55.0, 0.0, 100.0, "%")
add("growl", "Growl", 0.0, 0.0, 100.0, "%")
add("flutter", "Flutter", 0.0, 0.0, 100.0, "%")

# ---- F3: FILTER (3-input diode filter, Vox-Brass formant, brass env, tongue/scoop) -----
page("FILTER")
col("DIODE")
choice("fmode", "Filter Mix", FMODES, 1)           # LP+BP classic brass punch
add("cutoff", "Cutoff", 3800.0, 35.0, 18000.0, "Hz", "log", None, 0)
add("reso", "Snarl Reso", 26.0, 0.0, 100.0, "%")
add("drive", "Diode Drive", 28.0, 0.0, 100.0, "%")

col("VOX FORMANT")
add("formant", "Formant", 14.0, 0.0, 100.0, "%")
add("vowel", "Vowel", 25.0, 0.0, 100.0, "")        # custom formatValue prints vowel A..U
add("formq", "Formant Q", 52.0, 0.0, 100.0, "%")
add("throat", "Throat Shift", 0.0, -100.0, 100.0, "%")

col("BRASS ENV")
add("eatk", "Env Attack", 72.0, 1.0, 6000.0, "ms", "log", None, 0)
add("edec", "Env Decay", 680.0, 10.0, 8000.0, "ms", "log", None, 0)
add("esus", "Env Sustain", 44.0, 0.0, 100.0, "%")
add("edepth", "Env Depth", 46.0, -100.0, 100.0, "%")

col("TONGUE")
add("scoop", "Scoop Pitch", -0.5, -12.0, 12.0, "st", "float", None, 1)
add("scooptime", "Scoop Time", 52.0, 5.0, 400.0, "ms", "log", None, 0)
add("keytrk", "Key Track", 50.0, 0.0, 100.0, "%")
add("velbloom", "Vel Bloom", 68.0, 0.0, 100.0, "%")

# ---- F4: MOD (amp env, vibrato, mod LFO, routing) + sub-tab PLAY (voices & tuning) --------------------
page("MOD")
col("AMP ENV")
add("aatk", "Attack", 42.0, 1.0, 6000.0, "ms", "log", None, 0)
add("adec", "Decay", 520.0, 10.0, 8000.0, "ms", "log", None, 0)
add("asus", "Sustain", 84.0, 0.0, 100.0, "%")
add("arel", "Release", 340.0, 10.0, 8000.0, "ms", "log", None, 0)

col("VIBRATO")
add("vrate", "Vib Rate", 5.4, 0.5, 14.0, "Hz", "log", None, 2)
add("vdepth", "Vib Depth", 14.0, 0.0, 100.0, "%")
add("vdelay", "Vib Delay", 340.0, 0.0, 2500.0, "ms", "float", None, 0)
add("vair", "Vib Air", 24.0, 0.0, 100.0, "%")

col("MOD LFO")
add("lforate", "LFO Rate", 1.2, 0.05, 20.0, "Hz", "log", None, 2)
choice("lfoshape", "LFO Shape", LSHAPES, 0)
choice("lfosync", "LFO Sync", LSYNC, 0)
add("lfodepth", "LFO Depth", 0.0, -100.0, 100.0, "%")

col("ROUTE")
choice("lfodst", "LFO Target", LFODSTS, 0)
choice("envdst", "Env Target", ENVDSTS, 4)         # All Brass default (Cutoff + Shock + Fold bloom!)
add("wheelamt", "Wheel Amt", 58.0, 0.0, 100.0, "%")
add("atamt", "Aftertouch", 62.0, 0.0, 100.0, "%")

page("PLAY")
col("VOICES")
choice("voices", "Voice Mode", VOICES, 0)
add("glide", "Glide", 0.0, 0.0, 2000.0, "ms", "float", None, 0)
add("spread", "Spread", 46.0, 0.0, 100.0, "%")
add("drift", "Drift", 22.0, 0.0, 100.0, "%")

col("TUNING")
add("octave", "Octave", 0, -2, 2, "", "int", None, 0)
add("tune", "Fine Tune", 0.0, -100.0, 100.0, "ct", "float", None, 1)
add("bend", "Bend Range", 2, 1, 24, "st", "int", None, 0)
add("vellevel", "Vel Level", 56.0, 0.0, 100.0, "%")

# ---- F5: FX (ensemble chorus, tempo delay, hall reverb, master tone) ----------------------------------
page("FX")
col("ENSEMBLE")
add("chorus", "Chorus", 26.0, 0.0, 100.0, "%")
add("chrate", "Ch Rate", 0.55, 0.08, 6.0, "Hz", "log", None, 2)
add("chdepth", "Ch Depth", 46.0, 0.0, 100.0, "%")
add("width", "Width", 118.0, 0.0, 200.0, "%")

col("DELAY")
add("dmix", "Delay Mix", 0.0, 0.0, 100.0, "%")
choice("dtime", "Delay Time", DTIMES, 4)
add("dfb", "Delay Fb", 38.0, 0.0, 92.0, "%")
add("dtone", "Delay Tone", 55.0, 0.0, 100.0, "%")

col("HALL")
add("rmix", "Reverb", 24.0, 0.0, 100.0, "%")
add("rsize", "Rev Size", 64.0, 0.0, 100.0, "%")
add("rdamp", "Rev Damp", 38.0, 0.0, 100.0, "%")
add("rpre", "Rev Pre", 18.0, 0.0, 120.0, "ms", "float", None, 0)

col("MASTER")
add("low", "Low Shelf", 0.5, -12.0, 12.0, "dB", "float", None, 1)
add("high", "High Shelf", 0.0, -12.0, 12.0, "dB", "float", None, 1)
add("warmth", "Warmth", 28.0, 0.0, 100.0, "%")
ref("volume")

# ---- F6: BENT (REV GC-101 exposed gunmetal-bronze PCB, Bend Off = 100% bit-identical) ----------------
page("BENT")
col("MOD A")
add("b_valve", "Valve Stick", 0.0, 0.0, 100.0, "%")
add("b_shock", "Shock Leak", 0.0, 0.0, 100.0, "%")
add("b_starve", "Lip Starve", 0.0, 0.0, 100.0, "%")
add("b_gong", "Gong Ring", 0.0, 0.0, 100.0, "%")

col("MOD B")
add("b_diode", "Diode Bleed", 0.0, 0.0, 100.0, "%")
add("b_clock", "Clock Jitter", 0.0, 0.0, 100.0, "%")
choice("b_bore", "Bore Mod", BORE_MODS, 0)
toggle("b_bend", "Bend", 0)

# ---- Non-Q-Link keys and live scope displays (before enableMpe()) -------------------------------------
page("EXTRA")
col("FORGE")
toggle("forge", "Forge", 0)
add("forgeamt", "Forge Amt", 65.0, 0.0, 100.0, "%", "float", None, 0)

page("LIVE")
col("LIVE")
add("live_wave", "Live Wave", 0.35, 0.0, 1.0, "", "float", None, 2)
add("live_breath", "Live Breath", 0.0, 0.0, 1.0, "", "float", None, 2)
add("live_blat", "Live Blat", 0.0, 0.0, 1.0, "", "float", None, 2)
add("live_ring", "Live Ring", 0.0, 0.0, 1.0, "", "float", None, 2)

ID = {p[0]: i for i, p in enumerate(params)}
assert len(ID) == len(params), "duplicate parameter id"
assert len({p[1] for p in params}) == len(params), "duplicate parameter name"
assert params[0][0] == "volume", "parameter 0 must be Volume"

for lst, pos, pid in refs:
    lst[pos] = ID[pid]

BENT_START = ID["b_valve"]
EXTRA_START = ID["forge"]
LIVE_START = ID["live_wave"]
LIVE_COUNT = len(params) - LIVE_START

# 6 function keys: F1 BRAZZ (+ SDK MPE sub-tab), F2 HORN, F3 FILTER, F4 MOD (+ PLAY), F5 FX, F6 BENT
TABS = [
    ("BRAZZ",  0, 0),
    ("HORN",   1, 0),
    ("FILTER", 2, 0),
    ("MOD",    3, 0),
    ("PLAY",   3, 1),
    ("FX",     4, 0),
    ("BENT",   5, 0),
]


def generate():
    pjson = root / "plugin.json"
    p = json.loads(pjson.read_text(encoding="utf-8"))
    p.update(
        name="Brazz",
        manufacturer="GreasyCratez", author="GreasyCratez",
        version=VERSION,
        kind="instrument",
        uid=UID,
        numInputs=0,
        numOutputs=2,
        category="Synth",
        supportsMPE=True,
        file32="VST/brazz-arm32.so",
        file64="VST/brazz-arm64.so",
        description=DESCRIPTION,
        url="https://greasy.wtf/cratez",
        license="MIT",
    )
    pjson.write_text(json.dumps(p, indent=2) + "\n", encoding="utf-8")

    consts = dict(
        kBentStart=BENT_START,
        kExtraStart=EXTRA_START,
        kLiveStart=LIVE_START,
        kLiveCount=LIVE_COUNT,
        kEngines=len(ENGINES),
        kBores=len(BORES),
        kMutes=len(MUTES),
        kFModes=len(FMODES),
        kLShapes=len(LSHAPES),
        kLSyncs=len(LSYNC),
        kLfoDsts=len(LFODSTS),
        kEnvDsts=len(ENVDSTS),
        kVoices=len(VOICES),
        kDTimes=len(DTIMES),
        kBoreMods=len(BORE_MODS),
    )

    src = [
        "// Generated by tools/panel.py — do not hand-edit. Order and ids are permanent once released.",
        "#pragma once",
        '#include "mpc_plugin.h"',
        "#include <array>",
        "",
        "namespace br {",
        "enum Param { " + ", ".join("k" + a[0] for a in params) + ", Count };",
        "using Patch = std::array<float, Count>;",
        "constexpr int " + ", ".join("%s = %d" % kv for kv in consts.items()) + ";",
        "",
        "inline mpc::Param descriptor(int i) {",
        "    switch (i) {",
    ]
    for i, (pid, name, v, lo, hi, u, k, c, dec) in enumerate(params):
        if k == "choice":
            src.append('    case %d: return mpc::choiceParam("%s", "%s", {%s}, %d);' % (
                i, pid, name, ", ".join(json.dumps(t) for t in c), int(v)))
        elif k == "bool":
            src.append('    case %d: return mpc::boolParam("%s", "%s", %s);' % (
                i, pid, name, "true" if v else "false"))
        elif k == "int":
            src.append('    case %d: return mpc::intParam("%s", "%s", %d, %d, %d, "%s");' % (
                i, pid, name, int(lo), int(hi), int(v), u))
        else:
            src.append('    case %d: return mpc::%sParam("%s", "%s", %.6ff, %.6ff, %.6ff, "%s", %d);' % (
                i, k, pid, name, float(lo), float(hi), float(v), u, int(dec)))
    src += [
        "    default: return {};",
        "    }",
        "}",
        "} // namespace br",
    ]
    (root / "src/br_params.h").write_text("\n".join(src) + "\n", encoding="utf-8")
    print("panel: %d parameters (%d sound+bent, %d forge, %d live) + MPE, %d tabs on 6 keys" % (
        len(params), EXTRA_START, LIVE_START - EXTRA_START, LIVE_COUNT, len(TABS)))


if __name__ == "__main__":
    generate()
