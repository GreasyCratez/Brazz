// DSP verification probe for GreasyCratez Brazz.
// Tests:
//   1. All 5 Exciter engines, 5 Mutant Bores, 5 Mutes, 6 filter modes, Vox Formant
//   2. Shockwave & Wavefolder harmonic bloom measurement
//   3. BENT Off 100% bit-identity across all engines & bore mods (memcmp == 0)
//   4. BENT On + Feed Horn stability & clean release decay
//   5. All 24 factory programs rendered (finite, peak < 0.98, non-silent, stereo balance, RMS leveling)
//   6. 20-second random parameter + MIDI stress/fuzz test
//   7. PC CPU benchmark (x real-time & % of one core)
#include "../src/br_engine.h"
#include "../src/br_bank.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace br;

struct Rig {
    Voice voices[kMaxVoices];
    MasterFx fx;
    float sr = 44100.0f;

    Rig() { reset(); }
    void reset() {
        fx.sr = sr;
        fx.clear();
        for (int i = 0; i < kMaxVoices; ++i) voices[i].clear(i);
    }

    static Ctl makeCtl(const Patch& p, float sr = 44100.0f) {
        Ctl c;
        c.sr = sr;
        c.bpm = 120.0f;
        c.engine = int(std::floor(p[kengine] + 0.5f));
        c.detune = p[kdetune] * 0.01f;
        c.lipTens = p[kliptens] * 0.01f;
        c.airNoise = p[kairnoise] * 0.01f;
        c.breath = p[kbreath] * 0.01f;
        c.shock = p[kshock] * 0.01f;
        c.fold = p[kfold] * 0.01f;
        c.symm = p[ksymm] * 0.01f;
        c.bore = int(std::floor(p[kbore] + 0.5f));
        c.flare = p[kflare] * 0.01f;
        c.mute = int(std::floor(p[kmute] + 0.5f));
        c.split = p[ksplit] * 0.01f;
        c.gongMix = p[kgongmix] * 0.01f;
        c.gongDec = p[kgongdec] * 0.01f;
        c.growl = p[kgrowl] * 0.01f;
        c.flutter = p[kflutter] * 0.01f;
        c.fmode = int(std::floor(p[kfmode] + 0.5f));
        c.cutoff = p[kcutoff];
        c.reso = p[kreso] * 0.01f;
        c.drive = p[kdrive] * 0.01f;
        c.formant = p[kformant] * 0.01f;
        c.vowel = p[kvowel] * 0.01f;
        c.formQ = p[kformq] * 0.01f;
        c.throat = p[kthroat] * 0.01f;
        c.eAtk = p[keatk]; c.eDec = p[kedec]; c.eSus = p[kesus] * 0.01f; c.eDepth = p[kedepth] * 0.01f;
        c.scoop = p[kscoop]; c.scoopTime = p[kscooptime]; c.keyTrk = p[kkeytrk] * 0.01f; c.velBloom = p[kvelbloom] * 0.01f;
        c.aAtk = p[kaatk]; c.aDec = p[kadec]; c.aSus = p[kasus] * 0.01f; c.aRel = p[karel];
        c.vRate = p[kvrate]; c.vDepth = p[kvdepth] * 0.01f; c.vDelay = p[kvdelay]; c.vAir = p[kvair] * 0.01f;
        c.lfoRate = p[klforate]; c.lfoShape = int(std::floor(p[klfoshape] + 0.5f));
        c.lfoSync = int(std::floor(p[klfosync] + 0.5f)); c.lfoDepth = p[klfodepth] * 0.01f;
        c.lfoDst = int(std::floor(p[klfodst] + 0.5f)); c.envDst = int(std::floor(p[kenvdst] + 0.5f));
        c.wheelAmt = p[kwheelamt] * 0.01f; c.atAmt = p[katamt] * 0.01f;
        c.voiceMode = int(std::floor(p[kvoices] + 0.5f));
        c.glideMs = p[kglide]; c.spread = p[kspread] * 0.01f; c.drift = p[kdrift] * 0.01f;
        c.semiOffset = 12.0f * std::floor(p[koctave] + 0.5f) + p[ktune] * 0.01f;
        c.bendRange = p[kbend]; c.velLevel = p[kvellevel] * 0.01f;
        c.bBend = p[kb_bend] >= 0.5f;
        c.bValve = p[kb_valve] * 0.01f; c.bShock = p[kb_shock] * 0.01f; c.bStarve = p[kb_starve] * 0.01f;
        c.bGong = p[kb_gong] * 0.01f; c.bDiode = p[kb_diode] * 0.01f; c.bClock = p[kb_clock] * 0.01f;
        c.bBore = int(std::floor(p[kb_bore] + 0.5f));
        return c;
    }

    static MasterFx::Set makeFx(const Patch& p, const Ctl& c) {
        MasterFx::Set s;
        s.gongMix = p[kgongmix] * 0.01f; s.gongDec = p[kgongdec] * 0.01f;
        s.chorus = p[kchorus] * 0.01f; s.chRate = p[kchrate]; s.chDepth = p[kchdepth] * 0.01f; s.width = p[kwidth] * 0.01f;
        s.dMix = p[kdmix] * 0.01f; s.dSamples = 22050.0f; s.dFb = p[kdfb] * 0.01f; s.dTone = p[kdtone] * 0.01f;
        s.rMix = p[krmix] * 0.01f; s.rSize = p[krsize] * 0.01f; s.rDamp = p[krdamp] * 0.01f; s.rPreSamp = p[krpre] * 0.001f * c.sr;
        s.lowGain = std::pow(10.0f, p[klow] / 20.0f) - 1.0f;
        s.highGain = std::pow(10.0f, p[khigh] / 20.0f) - 1.0f;
        s.warmth = p[kwarmth] * 0.01f;
        s.volume = std::pow(10.0f, p[kvolume] / 20.0f);
        s.bBend = c.bBend; s.bGong = c.bGong;
        return s;
    }

    void renderChord(const Patch& p, const std::vector<int>& notes, float holdSec, float tailSec,
                     std::vector<float>& outL, std::vector<float>& outR) {
        reset();
        Ctl c = makeCtl(p, sr);
        MasterFx::Set s = makeFx(p, c);
        VoiceExpr ex{};
        const int holdN = int(holdSec * sr);
        const int totalN = int((holdSec + tailSec) * sr);
        outL.assign(totalN, 0.0f);
        outR.assign(totalN, 0.0f);
        for (size_t k = 0; k < notes.size() && k < kMaxVoices; ++k) {
            float pan = notes.size() > 1 ? (float(k) / float(notes.size() - 1) * 2.0f - 1.0f) * c.spread * 0.7f : 0.0f;
            voices[k].trigger(notes[k], 0.82f, 0, uint32_t(k + 1), false, 0.0f, pan, ex, c);
        }
        bool released = false;
        for (int pos = 0; pos < totalN; pos += 64) {
            if (!released && pos >= holdN) {
                for (auto& v : voices) v.release(false);
                released = true;
            }
            int n = std::min(64, totalN - pos);
            float l[64]{}, r[64]{};
            for (int v = 0; v < kMaxVoices; ++v) voices[v].render(c, ex, l, r, n);
            fx.process(l, r, n, s);
            for (int i = 0; i < n; ++i) { outL[pos + i] = l[i]; outR[pos + i] = r[i]; }
        }
    }
};

Patch defaultPatch() {
    Patch p{};
    for (int i = 0; i < Count; ++i) p[i] = descriptor(i).def;
    return p;
}

Patch programPatch(int idx) {
    Patch p = defaultPatch();
    const auto& pr = factoryBank[idx];
    for (int j = 0; j < pr.count; ++j) p[pr.values[j].id] = pr.values[j].value;
    return p;
}

struct Stats { float rmsL, rmsR, peak, hfRatio; bool finite; };

Stats analyze(const std::vector<float>& L, const std::vector<float>& R) {
    double sL = 0, sR = 0, dS = 0;
    float pk = 0.0f;
    bool fin = true;
    for (size_t i = 0; i < L.size(); ++i) {
        if (!std::isfinite(L[i]) || !std::isfinite(R[i])) fin = false;
        pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
        sL += double(L[i]) * L[i];
        sR += double(R[i]) * R[i];
        if (i > 0) {
            float d = (L[i] - L[i - 1]);
            dS += double(d) * d;
        }
    }
    float rmsL = float(std::sqrt(sL / std::max<size_t>(1, L.size())));
    float rmsR = float(std::sqrt(sR / std::max<size_t>(1, R.size())));
    float hf = rmsL > 1e-6f ? float(std::sqrt(dS / std::max<size_t>(1, L.size()))) / rmsL : 0.0f;
    return {rmsL, rmsR, pk, hf, fin};
}

void writeWav(const std::string& path, const std::vector<float>& L, const std::vector<float>& R, int sr = 44100) {
    std::ofstream f(path, std::ios::binary);
    int n = int(L.size());
    int dataSize = n * 4;
    auto w32 = [&](uint32_t v) { f.write((const char*)&v, 4); };
    auto w16 = [&](uint16_t v) { f.write((const char*)&v, 2); };
    f.write("RIFF", 4); w32(36 + dataSize); f.write("WAVEfmt ", 8);
    w32(16); w16(1); w16(2); w32(sr); w32(sr * 4); w16(4); w16(16);
    f.write("data", 4); w32(dataSize);
    for (int i = 0; i < n; ++i) {
        int16_t sl = int16_t(clampf(L[i], -1.0f, 1.0f) * 32767.0f);
        int16_t srS = int16_t(clampf(R[i], -1.0f, 1.0f) * 32767.0f);
        f.write((const char*)&sl, 2);
        f.write((const char*)&srS, 2);
    }
}

int main(int argc, char** argv) {
    bool dumpWav = false;
    bool writeLevels = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--wav") == 0) dumpWav = true;
        if (std::strcmp(argv[i], "--level") == 0) writeLevels = true;
    }

    int failures = 0;
    auto check = [&](bool cond, const char* msg) {
        if (!cond) { std::printf("FAIL: %s\n", msg); ++failures; }
        else { std::printf("PASS: %s\n", msg); }
    };

    // 1. Test all 5 engines + 5 bores + 5 mutes + 6 diode filter modes
    {
        bool ok = true;
        for (int eng = 0; eng < kEngines; ++eng) {
            auto rig = std::make_unique<Rig>();
            Patch p = defaultPatch();
            p[kengine] = float(eng);
            std::vector<float> L, R;
            rig->renderChord(p, {60, 64, 67}, 0.8f, 0.4f, L, R);
            Stats st = analyze(L, R);
            if (!st.finite || st.rmsL < 0.01f || st.peak > 0.99f) ok = false;
        }
        for (int b = 0; b < kBores; ++b) {
            auto rig = std::make_unique<Rig>();
            Patch p = defaultPatch();
            p[kbore] = float(b);
            std::vector<float> L, R;
            rig->renderChord(p, {57, 64}, 0.7f, 0.4f, L, R);
            Stats st = analyze(L, R);
            if (!st.finite || st.rmsL < 0.01f || st.peak > 0.99f) ok = false;
        }
        for (int m = 0; m < kMutes; ++m) {
            auto rig = std::make_unique<Rig>();
            Patch p = defaultPatch();
            p[kmute] = float(m);
            std::vector<float> L, R;
            rig->renderChord(p, {60}, 0.6f, 0.3f, L, R);
            Stats st = analyze(L, R);
            if (!st.finite || st.rmsL < 0.005f || st.peak > 0.99f) ok = false;
        }
        for (int fm = 0; fm < kFModes; ++fm) {
            auto rig = std::make_unique<Rig>();
            Patch p = defaultPatch();
            p[kfmode] = float(fm);
            std::vector<float> L, R;
            rig->renderChord(p, {60}, 0.6f, 0.3f, L, R);
            Stats st = analyze(L, R);
            if (!st.finite || st.rmsL < 0.005f || st.peak > 0.99f) ok = false;
        }
        check(ok, "All 5 engines, 5 bores, 5 mutes, 6 filter modes finite & audible");
    }

    // 2. Measure Burgers Shockwave steepening & Chebyshev/Wavefolder harmonic bloom
    {
        auto r0 = std::make_unique<Rig>();
        auto r1 = std::make_unique<Rig>();
        auto r2 = std::make_unique<Rig>();
        Patch p0 = defaultPatch();
        p0[kengine] = 3; p0[kshock] = 0; p0[kfold] = 0; p0[kcutoff] = 16000; p0[kchorus] = 0; p0[krmix] = 0; p0[kairnoise] = 0;
        Patch p1 = p0; p1[kshock] = 95;
        Patch p2 = p0; p2[kfold] = 90;
        std::vector<float> L0, R0, L1, R1, L2, R2;
        r0->renderChord(p0, {52}, 0.6f, 0.1f, L0, R0);
        r1->renderChord(p1, {52}, 0.6f, 0.1f, L1, R1);
        r2->renderChord(p2, {52}, 0.6f, 0.1f, L2, R2);
        Stats s0 = analyze(L0, R0), s1 = analyze(L1, R1), s2 = analyze(L2, R2);
        std::printf("  Harmonic tilt: dry=%.3f, shock95=%.3f, fold90=%.3f\n", s0.hfRatio, s1.hfRatio, s2.hfRatio);
        check(s1.hfRatio > s0.hfRatio * 1.12f, "Burgers Shockwave measurably steepens harmonics");
        check(s2.hfRatio > s0.hfRatio * 1.12f, "Chebyshev/West-Coast Wavefolder measurably adds harmonics");
    }

    // 3. BENT Off 100% bit-identity across all 5 engines & all 3 Bore Mods
    {
        bool identical = true;
        for (int eng = 0; eng < kEngines; ++eng) {
            for (int bm = 0; bm < kBoreMods; ++bm) {
                auto rStock = std::make_unique<Rig>();
                auto rBentOff = std::make_unique<Rig>();
                Patch pStock = defaultPatch();
                pStock[kengine] = float(eng);
                pStock[kb_bend] = 0.0f;
                Patch pOff = pStock;
                pOff[kb_valve] = 100; pOff[kb_shock] = 100; pOff[kb_starve] = 100;
                pOff[kb_gong] = 100; pOff[kb_diode] = 100; pOff[kb_clock] = 100;
                pOff[kb_bore] = float(bm);
                pOff[kb_bend] = 0.0f;
                std::vector<float> Ls, Rs, Lb, Rb;
                rStock->renderChord(pStock, {55, 62}, 0.5f, 0.3f, Ls, Rs);
                rBentOff->renderChord(pOff, {55, 62}, 0.5f, 0.3f, Lb, Rb);
                if (std::memcmp(Ls.data(), Lb.data(), Ls.size() * sizeof(float)) != 0 ||
                    std::memcmp(Rs.data(), Rb.data(), Rs.size() * sizeof(float)) != 0) {
                    identical = false;
                }
            }
        }
        check(identical, "BENT Off is 100% bit-identical to stock across all engines & bore mods");
    }

    // 4. BENT On + Feed Horn stability & clean tail decay
    {
        auto rig = std::make_unique<Rig>();
        Patch p = defaultPatch();
        p[kb_valve] = 100; p[kb_shock] = 100; p[kb_starve] = 100;
        p[kb_gong] = 100; p[kb_diode] = 100; p[kb_clock] = 100;
        p[kb_bore] = 2; // Feed Horn!
        p[kb_bend] = 1;
        p[karel] = 250;
        std::vector<float> L, R;
        rig->renderChord(p, {48, 55, 60}, 3.0f, 4.5f, L, R);
        Stats st = analyze(L, R);
        // Check final 0.5s tail decays quietly
        double tailSq = 0;
        size_t tailStart = L.size() - 22050;
        for (size_t i = tailStart; i < L.size(); ++i) tailSq += double(L[i]) * L[i] + double(R[i]) * R[i];
        float tailRms = float(std::sqrt(tailSq / (2.0 * 22050)));
        std::printf("  BENT Feed Horn max peak=%.3f, tail RMS=%.5f\n", st.peak, tailRms);
        check(st.finite && st.peak <= 0.99f && tailRms < 0.015f, "BENT On + Feed Horn bounded & decays cleanly");
    }

    // 5. All 24 factory programs rendered & checked
    {
        bool allOk = true;
        std::string levelJson = "{\n";
        for (int idx = 0; idx < 24; ++idx) {
            auto rig = std::make_unique<Rig>();
            Patch p = programPatch(idx);
            std::vector<float> L, R;
            std::vector<int> chord = (p[kvoices] >= 3.0f) ? std::vector<int>{57} : std::vector<int>{55, 59, 62, 67};
            rig->renderChord(p, chord, 1.0f, 0.8f, L, R);
            Stats st = analyze(L, R);
            float monoRms = 0.5f * (st.rmsL + st.rmsR);
            float db = 20.0f * std::log10(std::max(1e-6f, monoRms));
            float lrDiff = std::fabs(20.0f * std::log10(std::max(1e-6f, st.rmsL) / std::max(1e-6f, st.rmsR)));
            if (!st.finite || monoRms < 0.015f || st.peak > 0.985f || lrDiff > 6.5f) {
                std::printf("  BAD PROG [%02d] %-20s rms=%.4f (%.1f dB) pk=%.3f lr=%.1f dB\n",
                            idx, factoryBank[idx].name, monoRms, db, st.peak, lrDiff);
                allOk = false;
            }
            if (dumpWav && (idx < 6 || idx == 20)) {
                writeWav("build/demo/prog_" + std::to_string(idx) + ".wav", L, R);
            }
            // Compute suggested trim to hit target -15.5 dBFS RMS
            float targetVol = clampf(p[kvolume] + (-15.5f - db), -18.0f, 2.0f);
            levelJson += "  \"" + std::string(factoryBank[idx].name) + "\": " + std::to_string(targetVol);
            if (idx + 1 < 24) levelJson += ",";
            levelJson += "\n";
        }
        levelJson += "}\n";
        if (writeLevels) {
            std::ofstream lf("tools/bank_levels.json");
            lf << levelJson;
            std::printf("Wrote tools/bank_levels.json\n");
        }
        check(allOk, "All 24 factory programs finite, audible, stereo-balanced & peak-safe");
    }

    // 6. 20-second random parameter & MIDI fuzz stress test
    {
        auto rig = std::make_unique<Rig>();
        Rng rng;
        rng.seed(0xC0FFEE99u);
        Patch p = defaultPatch();
        bool ok = true;
        VoiceExpr ex{};
        int totalSamp = 44100 * 20;
        for (int pos = 0; pos < totalSamp; pos += 128) {
            // Mutate 3 random parameters every block
            for (int k = 0; k < 3; ++k) {
                int pi = 1 + int(rng.nextU32() % uint32_t(kExtraStart - 1));
                const auto d = descriptor(pi);
                p[pi] = d.min + rng.nextUnipolar() * (d.max - d.min);
            }
            Ctl c = Rig::makeCtl(p);
            MasterFx::Set s = Rig::makeFx(p, c);
            if ((rng.nextU32() & 7u) == 0) {
                int v = int(rng.nextU32() % uint32_t(kMaxVoices));
                rig->voices[v].trigger(36 + int(rng.nextU32() % 48u), 0.3f + 0.7f * rng.nextUnipolar(), 0, uint32_t(pos), false, 0.0f, 0.0f, ex, c);
            }
            float l[128]{}, r[128]{};
            for (int v = 0; v < kMaxVoices; ++v) rig->voices[v].render(c, ex, l, r, 128);
            rig->fx.process(l, r, 128, s);
            for (int i = 0; i < 128; ++i) {
                if (!std::isfinite(l[i]) || !std::isfinite(r[i]) || std::fabs(l[i]) > 1.05f || std::fabs(r[i]) > 1.05f) ok = false;
            }
        }
        check(ok, "20s random parameter + MIDI fuzz stress test clean");
    }

    // 7. PC CPU benchmark (6 simultaneous Hybrid voices + full FX + Formant + Shockwave)
    {
        auto rig = std::make_unique<Rig>();
        Patch p = programPatch(0);
        p[kformant] = 45.0f; p[kgongmix] = 35.0f; p[kdmix] = 25.0f; p[krmix] = 35.0f;
        Ctl c = Rig::makeCtl(p);
        MasterFx::Set s = Rig::makeFx(p, c);
        VoiceExpr ex{};
        for (int v = 0; v < 6; ++v) rig->voices[v].trigger(48 + v * 4, 0.85f, 0, v + 1, false, 0.0f, 0.0f, ex, c);
        const int blocks = 1500; // ~4.35 s of audio at 128 frames
        float l[128], r[128];
        auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < blocks; ++b) {
            std::memset(l, 0, sizeof(l));
            std::memset(r, 0, sizeof(r));
            for (int v = 0; v < 6; ++v) rig->voices[v].render(c, ex, l, r, 128);
            rig->fx.process(l, r, 128, s);
        }
        auto t1 = std::chrono::steady_clock::now();
        double elapsedMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
        double audioMs = (double(blocks) * 128.0 / 44100.0) * 1000.0;
        double pct = (elapsedMs / audioMs) * 100.0;
        std::printf("CPU (PC, 6 voices + full FX): %.2f%% of 1 core (%.1fx real time)\n", pct, audioMs / std::max(0.01, elapsedMs));
        check(pct < 25.0, "PC CPU well inside realtime budget");
    }

    std::printf("\nTotal failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}
