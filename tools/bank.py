"""Factory preset bank for GreasyCratez Brazz -> writes src/br_bank.h.

    python tools/bank.py           writes bank with hand-voiced volumes
    python tools/bank.py --level   applies measured leveling trims from tools/bank_levels.json

24 programs showcasing every facet of Brazz: classic 80s poly-brass, cinematic swells, physical lip-reed
horns, Chebyshev/West-Coast wavefolded brass, Burgers shockwave foghorns, talking Vox-Brass formants,
metallic gong horns, phase-distortion sci-fi horns, cyber-FM brass, and 4 circuit-bent BENT patches.
No brand or artist names anywhere.
"""
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
import panel  # noqa: E402

ID = panel.ID

# Each program is (Name, {param_id: value, ...}) — omitted parameters stay at panel.py defaults.
PROGRAMS = [
    ("Golden Poly", {
        "engine": 2, "detune": 28, "liptens": 48, "airnoise": 14,
        "breath": 76, "shock": 32, "fold": 20, "symm": 12,
        "bore": 1, "flare": 58, "mute": 0, "split": 0,
        "gongmix": 6, "fmode": 1, "cutoff": 3800, "reso": 24, "drive": 26,
        "formant": 12, "vowel": 25, "eatk": 68, "edec": 650, "esus": 44, "edepth": 48,
        "scoop": -0.5, "aatk": 38, "arel": 360, "chorus": 30, "rmix": 26, "volume": -6.0,
    }),
    ("Arena Stab", {
        "engine": 0, "detune": 42, "liptens": 55, "airnoise": 10,
        "breath": 88, "shock": 44, "fold": 18, "symm": 8,
        "bore": 0, "flare": 76, "mute": 0, "fmode": 0, "cutoff": 2200, "reso": 30, "drive": 42,
        "formant": 0, "eatk": 14, "edec": 420, "esus": 32, "edepth": 72,
        "scoop": -0.3, "aatk": 8, "adec": 380, "asus": 72, "arel": 220,
        "spread": 68, "chorus": 36, "rmix": 24, "warmth": 42, "volume": -6.5,
    }),
    ("Neon Rain Swell", {
        "engine": 2, "detune": 38, "liptens": 40, "airnoise": 22,
        "breath": 78, "shock": 38, "fold": 24, "symm": 18,
        "bore": 1, "flare": 62, "mute": 0, "gongmix": 18, "gongdec": 72,
        "fmode": 1, "cutoff": 1450, "reso": 36, "drive": 24,
        "formant": 18, "vowel": 72, "eatk": 680, "edec": 1900, "esus": 62, "edepth": 64,
        "scoop": -0.8, "scooptime": 140, "aatk": 420, "arel": 1450,
        "vrate": 4.8, "vdepth": 22, "vdelay": 620, "chorus": 44, "rmix": 56, "rsize": 84, "volume": -6.5,
    }),
    ("Desert Foghorn", {
        "engine": 2, "detune": 30, "liptens": 62, "airnoise": 26,
        "breath": 94, "shock": 92, "fold": 58, "symm": 28,
        "bore": 2, "flare": 66, "mute": 0, "split": 26, "gongmix": 22, "gongdec": 76,
        "growl": 34, "fmode": 1, "cutoff": 1600, "reso": 38, "drive": 62,
        "formant": 16, "vowel": 82, "throat": -55, "eatk": 240, "edec": 1600, "esus": 78, "edepth": 52,
        "octave": -1, "voices": 2, "spread": 75, "aatk": 180, "arel": 1100,
        "rmix": 48, "rsize": 90, "low": 3.5, "warmth": 60, "volume": -8.5,
    }),
    ("Solo Lip Trumpet", {
        "engine": 1, "detune": 6, "liptens": 62, "airnoise": 28,
        "breath": 82, "shock": 46, "fold": 14, "symm": 10,
        "bore": 0, "flare": 78, "mute": 0, "split": 10,
        "fmode": 1, "cutoff": 4800, "reso": 22, "drive": 28,
        "formant": 12, "vowel": 18, "eatk": 45, "edec": 420, "esus": 64, "edepth": 38,
        "scoop": -1.1, "scooptime": 65, "voices": 4, "glide": 65,
        "aatk": 28, "arel": 190, "vrate": 5.8, "vdepth": 26, "vdelay": 380, "vair": 42,
        "chorus": 8, "rmix": 28, "volume": -5.0,
    }),
    ("Chrome Wavefold", {
        "engine": 0, "detune": 18, "liptens": 34, "airnoise": 8,
        "breath": 84, "shock": 26, "fold": 86, "symm": -34,
        "bore": 3, "flare": 68, "mute": 0, "gongmix": 16,
        "fmode": 3, "cutoff": 4600, "reso": 34, "drive": 32,
        "formant": 10, "eatk": 95, "edec": 820, "esus": 42, "edepth": 58, "envdst": 2,
        "aatk": 32, "arel": 480, "chorus": 34, "dmix": 22, "dtime": 3, "rmix": 32, "volume": -7.5,
    }),
    ("Talking Plunger", {
        "engine": 2, "detune": 16, "liptens": 54, "airnoise": 22,
        "breath": 80, "shock": 38, "fold": 22, "symm": 16,
        "bore": 0, "flare": 52, "mute": 3, "growl": 24,
        "fmode": 1, "cutoff": 3400, "reso": 32, "drive": 36,
        "formant": 78, "vowel": 15, "formq": 74, "throat": -12,
        "eatk": 110, "edec": 540, "esus": 35, "edepth": 76, "envdst": 3,
        "scoop": -1.4, "scooptime": 85, "voices": 4, "glide": 55,
        "aatk": 26, "arel": 260, "rmix": 24, "volume": -5.5,
    }),
    ("Smoky Wah", {
        "engine": 1, "detune": 8, "liptens": 56, "airnoise": 34,
        "breath": 72, "shock": 24, "fold": 12, "symm": 22,
        "bore": 0, "flare": 74, "mute": 2,
        "fmode": 2, "cutoff": 2600, "reso": 34, "drive": 24,
        "formant": 36, "vowel": 40, "formq": 62, "eatk": 55, "edec": 520, "esus": 58, "edepth": 32,
        "scoop": -1.6, "scooptime": 95, "voices": 4, "glide": 80,
        "aatk": 34, "arel": 320, "vrate": 5.2, "vdepth": 20, "vdelay": 420,
        "dmix": 28, "dtime": 4, "dfb": 46, "rmix": 42, "rsize": 74, "volume": -4.0,
    }),
    ("Diode Snarl Lead", {
        "engine": 0, "detune": 24, "liptens": 74, "airnoise": 16,
        "breath": 90, "shock": 56, "fold": 36, "symm": 24,
        "bore": 0, "flare": 82, "mute": 1, "growl": 18,
        "fmode": 4, "cutoff": 2100, "reso": 64, "drive": 72,
        "formant": 22, "vowel": 30, "eatk": 32, "edec": 480, "esus": 52, "edepth": 68,
        "voices": 4, "glide": 48, "aatk": 14, "arel": 180,
        "dmix": 18, "dtime": 2, "rmix": 20, "warmth": 48, "volume": -7.5,
    }),
    ("Bronze Gong Halo", {
        "engine": 2, "detune": 22, "liptens": 44, "airnoise": 20,
        "breath": 72, "shock": 20, "fold": 34, "symm": 6,
        "bore": 4, "flare": 64, "mute": 0, "gongmix": 62, "gongdec": 84,
        "fmode": 1, "cutoff": 4200, "reso": 26, "drive": 18,
        "formant": 28, "vowel": 65, "eatk": 320, "edec": 1400, "esus": 56, "edepth": 44,
        "aatk": 240, "arel": 1650, "vrate": 4.4, "vdepth": 24, "vdelay": 450,
        "chorus": 38, "rmix": 52, "rsize": 86, "volume": -7.5,
    }),
    ("Alien Phase Horn", {
        "engine": 3, "detune": 64, "liptens": 68, "airnoise": 10,
        "breath": 82, "shock": 30, "fold": 42, "symm": -22,
        "bore": 3, "flare": 70, "mute": 0, "gongmix": 14,
        "fmode": 1, "cutoff": 5400, "reso": 32, "drive": 24,
        "formant": 24, "vowel": 48, "eatk": 65, "edec": 620, "esus": 48, "edepth": 56,
        "lforate": 2.4, "lfoshape": 0, "lfodepth": 28, "lfodst": 3,
        "aatk": 26, "arel": 420, "chorus": 42, "dmix": 24, "dtime": 3, "rmix": 34, "volume": -6.5,
    }),
    ("Cyber FM Brass", {
        "engine": 4, "detune": 52, "liptens": 72, "airnoise": 14,
        "breath": 86, "shock": 42, "fold": 24, "symm": 12,
        "bore": 0, "flare": 84, "mute": 0, "split": 14,
        "fmode": 0, "cutoff": 6200, "reso": 24, "drive": 38,
        "formant": 10, "eatk": 18, "edec": 440, "esus": 38, "edepth": 64,
        "aatk": 10, "adec": 480, "asus": 68, "arel": 260,
        "chorus": 28, "rmix": 28, "high": 2.0, "volume": -7.0,
    }),
    ("Glass Trombone", {
        "engine": 1, "detune": 14, "liptens": 46, "airnoise": 24,
        "breath": 76, "shock": 34, "fold": 32, "symm": -14,
        "bore": 3, "flare": 62, "mute": 0, "gongmix": 24, "gongdec": 68,
        "fmode": 1, "cutoff": 3900, "reso": 30, "drive": 22,
        "formant": 22, "vowel": 60, "throat": -24, "eatk": 90, "edec": 720, "esus": 56, "edepth": 42,
        "scoop": -1.5, "scooptime": 110, "octave": -1, "aatk": 55, "arel": 580,
        "chorus": 22, "rmix": 46, "rsize": 78, "volume": -6.0,
    }),
    ("Velvet Bucket", {
        "engine": 2, "detune": 30, "liptens": 34, "airnoise": 18,
        "breath": 68, "shock": 14, "fold": 16, "symm": 20,
        "bore": 1, "flare": 34, "mute": 4,
        "fmode": 0, "cutoff": 2200, "reso": 16, "drive": 20,
        "formant": 24, "vowel": 76, "throat": -18, "eatk": 160, "edec": 950, "esus": 62, "edepth": 36,
        "aatk": 110, "arel": 640, "vrate": 4.9, "vdepth": 16, "vdelay": 420,
        "chorus": 36, "rmix": 38, "warmth": 46, "low": 2.0, "volume": -5.0,
    }),
    ("Overblow Split", {
        "engine": 1, "detune": 18, "liptens": 78, "airnoise": 30,
        "breath": 92, "shock": 68, "fold": 30, "symm": 16,
        "bore": 0, "flare": 76, "mute": 0, "split": 76, "growl": 28, "flutter": 16,
        "fmode": 1, "cutoff": 5200, "reso": 38, "drive": 46,
        "formant": 16, "eatk": 42, "edec": 560, "esus": 66, "edepth": 48,
        "aatk": 24, "arel": 320, "rmix": 30, "volume": -7.5,
    }),
    ("Throat Choir Horn", {
        "engine": 2, "detune": 34, "liptens": 52, "airnoise": 22,
        "breath": 80, "shock": 28, "fold": 36, "symm": 22,
        "bore": 1, "flare": 48, "mute": 0, "growl": 46, "gongmix": 16,
        "fmode": 1, "cutoff": 3400, "reso": 28, "drive": 32,
        "formant": 86, "vowel": 70, "formq": 78, "throat": -38,
        "lforate": 0.45, "lfoshape": 0, "lfodepth": 48, "lfodst": 3,
        "aatk": 180, "arel": 820, "chorus": 44, "rmix": 48, "rsize": 82, "volume": -6.5,
    }),
    ("Flutter Fanfare", {
        "engine": 2, "detune": 26, "liptens": 60, "airnoise": 24,
        "breath": 86, "shock": 52, "fold": 24, "symm": 10,
        "bore": 0, "flare": 80, "mute": 0, "flutter": 62,
        "fmode": 1, "cutoff": 4600, "reso": 26, "drive": 36,
        "eatk": 28, "edec": 460, "esus": 56, "edepth": 52,
        "scoop": -0.7, "aatk": 22, "arel": 300, "chorus": 24, "rmix": 36, "volume": -6.5,
    }),
    ("Sub Tuba Bass", {
        "engine": 2, "detune": 22, "liptens": 42, "airnoise": 14,
        "breath": 88, "shock": 58, "fold": 32, "symm": 26,
        "bore": 2, "flare": 44, "mute": 0,
        "fmode": 0, "cutoff": 1150, "reso": 34, "drive": 52,
        "formant": 12, "vowel": 88, "throat": -62,
        "eatk": 18, "edec": 360, "esus": 34, "edepth": 64,
        "octave": -1, "voices": 3, "glide": 38, "aatk": 12, "adec": 380, "asus": 74, "arel": 160,
        "chorus": 10, "rmix": 12, "low": 4.5, "warmth": 55, "volume": -7.5,
    }),
    ("West Coast Horn", {
        "engine": 3, "detune": 24, "liptens": 44, "airnoise": 10,
        "breath": 80, "shock": 24, "fold": 74, "symm": 32,
        "bore": 1, "flare": 60, "mute": 0, "gongmix": 12,
        "fmode": 1, "cutoff": 3600, "reso": 28, "drive": 24,
        "eatk": 14, "edec": 540, "esus": 28, "edepth": 68, "envdst": 2,
        "lforate": 3.2, "lfoshape": 4, "lfodepth": 32, "lfodst": 2,
        "aatk": 10, "adec": 620, "asus": 52, "arel": 380,
        "dmix": 26, "dtime": 3, "rmix": 32, "volume": -6.5,
    }),
    ("Brass Cathedral", {
        "engine": 2, "detune": 40, "liptens": 46, "airnoise": 18,
        "breath": 76, "shock": 28, "fold": 26, "symm": 14,
        "bore": 1, "flare": 58, "mute": 0, "gongmix": 32, "gongdec": 82,
        "fmode": 1, "cutoff": 2800, "reso": 22, "drive": 22,
        "formant": 26, "vowel": 62, "eatk": 480, "edec": 1800, "esus": 66, "edepth": 48,
        "aatk": 380, "arel": 1900, "spread": 84, "drift": 38,
        "chorus": 54, "width": 150, "rmix": 64, "rsize": 92, "rpre": 42, "volume": -7.5,
    }),
    # ---- 4 Circuit-Bent BENT Programs (REV GC-101) ----
    ("Bent: Feedback Horn", {
        "engine": 1, "detune": 18, "liptens": 64, "airnoise": 24,
        "breath": 86, "shock": 64, "fold": 36, "symm": 18,
        "bore": 0, "flare": 74, "split": 34, "gongmix": 22,
        "fmode": 4, "cutoff": 3200, "reso": 44, "drive": 46,
        "aatk": 32, "arel": 480, "rmix": 38,
        "b_valve": 28, "b_shock": 48, "b_starve": 22, "b_gong": 36,
        "b_diode": 30, "b_clock": 12, "b_bore": 2, "b_bend": 1, "volume": -9.0,
    }),
    ("Bent: Starved Valves", {
        "engine": 2, "detune": 36, "liptens": 52, "airnoise": 22,
        "breath": 84, "shock": 48, "fold": 44, "symm": -24,
        "bore": 1, "flare": 54, "fmode": 1, "cutoff": 2600, "reso": 38, "drive": 48,
        "eatk": 85, "edec": 680, "esus": 44, "edepth": 56,
        "aatk": 48, "arel": 420, "chorus": 32, "rmix": 32,
        "b_valve": 72, "b_shock": 36, "b_starve": 74, "b_gong": 18,
        "b_diode": 42, "b_clock": 24, "b_bore": 0, "b_bend": 1, "volume": -8.0,
    }),
    ("Bent: Plasma Rupture", {
        "engine": 4, "detune": 58, "liptens": 78, "airnoise": 18,
        "breath": 94, "shock": 88, "fold": 68, "symm": 38,
        "bore": 2, "flare": 76, "split": 48, "gongmix": 28,
        "fmode": 4, "cutoff": 2400, "reso": 52, "drive": 64,
        "octave": -1, "aatk": 90, "arel": 760, "rmix": 42, "rsize": 84,
        "b_valve": 32, "b_shock": 84, "b_starve": 46, "b_gong": 48,
        "b_diode": 56, "b_clock": 38, "b_bore": 1, "b_bend": 1, "volume": -9.5,
    }),
    ("Bent: Broken Clockwork", {
        "engine": 3, "detune": 46, "liptens": 62, "airnoise": 26,
        "breath": 80, "shock": 40, "fold": 54, "symm": -30,
        "bore": 4, "flare": 68, "gongmix": 42, "gongdec": 78,
        "fmode": 3, "cutoff": 4200, "reso": 46, "drive": 38,
        "formant": 42, "vowel": 45, "aatk": 24, "arel": 540,
        "dmix": 28, "dtime": 2, "rmix": 36,
        "b_valve": 44, "b_shock": 28, "b_starve": 32, "b_gong": 68,
        "b_diode": 38, "b_clock": 72, "b_bore": 1, "b_bend": 1, "volume": -8.5,
    }),
]

assert len(PROGRAMS) == 24


def generate(use_levels=False):
    levels = {}
    lvl_path = HERE / "bank_levels.json"
    if use_levels and lvl_path.exists():
        levels = json.loads(lvl_path.read_text(encoding="utf-8"))

    lines = [
        "// Generated by tools/bank.py — do not hand-edit.",
        "#pragma once",
        '#include "br_params.h"',
        "",
        "namespace br {",
        "struct ParamVal { int id; float value; };",
        "struct FactoryProgram { const char* name; const ParamVal* values; int count; };",
        "",
    ]
    for idx, (name, kv) in enumerate(PROGRAMS):
        items = dict(kv)
        if name in levels:
            items["volume"] = round(float(levels[name]), 2)
        pairs = []
        for k, v in items.items():
            assert k in ID, f"unknown param '{k}' in program '{name}'"
            pairs.append("{ k%s, %.4ff }" % (k, float(v)))
        lines.append("static const ParamVal kProg%02d[] = { %s };" % (idx, ", ".join(pairs)))

    lines.append("")
    lines.append("static const FactoryProgram factoryBank[%d] = {" % len(PROGRAMS))
    for idx, (name, kv) in enumerate(PROGRAMS):
        items = dict(kv)
        if name in levels:
            items["volume"] = levels[name]
        lines.append('    { %s, kProg%02d, %d },' % (json.dumps(name), idx, len(items)))
    lines += ["};", "} // namespace br", ""]

    (ROOT / "src/br_bank.h").write_text("\n".join(lines), encoding="utf-8")
    print("bank: %d programs written to src/br_bank.h%s" % (len(PROGRAMS), " (leveled)" if levels else ""))


if __name__ == "__main__":
    generate("--level" in sys.argv)
