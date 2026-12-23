// GreasyCratez Brazz — Hybrid Experimental Brass Synthesizer DSP Engine.
//
// SPDX-License-Identifier: MIT
//
// Signal flow per voice (up to 6 voices: Poly 6, Poly 4, Unison 3, Mono, Legato):
//   [Breath Pressure = AmpEnv * Breath * VelBloom * MPE/AT]
//   1. EXCITER (Analog Dual-Saw / Physical Lip-Reed Waveguide / Hybrid / Phase-D / Cyber-FM)
//      + Air Noise spit burst + Throat Growl & Flutter-Tongue + Note-On Pitch Scoop
//   2. DYNAMIC BLOOM: Chebyshev + 5-Stage Wavefolder (Fold, Symmetry)
//      -> Burgers Acoustic Shockwave Steepener (amplitude-driven wave-steepening delay!)
//   3. MUTANT BORE & BELL RESONATOR (Trumpet / Fr. Horn / 60ft Foghorn / Glass / Gong)
//      + Split-Tone Multiphonic Overblow + Brass Mutes (Open/Straight/Wah/Plunger/Bucket)
//   4. 3-INPUT DIODE FILTER (LP / LP+BP / BP / LP+HP / ALL 3 / HP + Diode Drive)
//      + VOX-BRASS TALKING FORMANT (parallel F1/F2/F3 A-E-I-O-U morph + Throat Shift)
//   5. Voice VCA + Stereo Section Spread
// Master Bus:
//   -> Metallic Gong Diffuser (4-line inharmonic bronze FDN halo)
//   -> 3-Phase Stereo Ensemble Chorus + M/S Width
//   -> Tempo-Synced Stereo Ping-Pong Delay
//   -> Concert Hall FDN Reverb
//   -> Low/High Shelves + Tape Console Warmth + Master Volume + Soft Limiter
//
// BENT (REV GC-101): 8 circuit-bend parameters strictly gated by b_bend.
//   Bend Off is 100% bit-identical to stock (separate BentRng, zero shared state touched).
//   All buffers are fixed-size (no heap allocation in prepare() or process()).
#pragma once

#include "br_params.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace br {

static constexpr int kMaxVoices = 6;
static constexpr int kBoreLen = 4096;      // supports down to ~11 Hz foghorn at 48 kHz
static constexpr int kBoreMask = kBoreLen - 1;
static constexpr int kShockLen = 256;
static constexpr int kShockMask = kShockLen - 1;
static constexpr float kPi = 3.14159265358979323846f;
static constexpr float kTwoPi = 6.28318530717958647692f;

inline float clampf(float x, float lo, float hi) { return x < lo ? lo : (x > hi ? hi : x); }

inline float fastTanh(float x) {
    if (x > 3.5f) return 1.0f;
    if (x < -3.5f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

// Fast smooth sine approximation for x in [-pi, pi] (wraps cleanly for any x).
inline float fastSin(float x) {
    x -= kTwoPi * std::floor((x + kPi) * (1.0f / kTwoPi));
    const float b = 4.0f / kPi;
    const float c = -4.0f / (kPi * kPi);
    float y = b * x + c * x * std::fabs(x);
    return 0.225f * (y * std::fabs(y) - y) + y;
}

inline float polyBlep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float envCoeff(float ms, float sr, float shape = 1.0f) {
    const float s = std::max(0.0004f, (ms * 0.001f) / shape);
    return 1.0f - std::exp(-1.0f / (s * sr));
}

struct Rng {
    uint32_t s = 0x51A7BEEFu;
    void seed(uint32_t v) { s = v ? v : 0x51A7BEEFu; }
    uint32_t nextU32() {
        uint32_t x = s;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        s = x;
        return x;
    }
    float nextBipolar() { return (float(nextU32() >> 8) * (1.0f / 8388608.0f)) - 1.0f; }
    float nextUnipolar() { return float(nextU32() >> 8) * (1.0f / 16777216.0f); }
};

struct DcBlocker {
    float x1 = 0.0f, y1 = 0.0f;
    void clear() { x1 = y1 = 0.0f; }
    float process(float x, float r = 0.996f) {
        float y = x - x1 + r * y1;
        x1 = x;
        y1 = y;
        return y;
    }
};

// Lightweight TPT SVF (used for diode filter, formants, mutes, bell flare).
struct Svf {
    float ic1 = 0.0f, ic2 = 0.0f;
    float g = 0.1f, k = 1.0f, a1 = 0.0f, a2 = 0.0f, a3 = 0.0f;
    void clear() { ic1 = ic2 = 0.0f; }
    void set(float freqHz, float q, float sr) {
        const float f = clampf(freqHz, 22.0f, sr * 0.44f);
        g = std::tan(kPi * f / sr);
        k = 1.0f / clampf(q, 0.5f, 18.0f);
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    void tick(float v0, float& lp, float& bp, float& hp) {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        lp = v2;
        bp = v1;
        hp = v0 - k * v1 - v2;
    }
};

// Simple ADSR with smooth exponential curves.
struct Adsr {
    enum Stage { Idle = 0, Attack, Decay, Sustain, Release };
    Stage stage = Idle;
    float val = 0.0f;
    void clear() { stage = Idle; val = 0.0f; }
    void noteOn(bool legato) {
        if (!legato || stage == Idle || stage == Release) stage = Attack;
    }
    void noteOff() {
        if (stage != Idle) stage = Release;
    }
    float step(float aC, float dC, float sus, float rC) {
        switch (stage) {
            case Attack:
                val += aC * (1.22f - val);
                if (val >= 1.0f) { val = 1.0f; stage = Decay; }
                break;
            case Decay:
                val += dC * (sus - val);
                if (std::fabs(val - sus) < 0.0005f) { val = sus; stage = Sustain; }
                break;
            case Sustain:
                val += 0.002f * (sus - val);
                break;
            case Release:
                val -= rC * (val + 0.0008f);
                if (val <= 0.0002f) { val = 0.0f; stage = Idle; }
                break;
            default:
                val = 0.0f;
                break;
        }
        return val;
    }
};

// Control parameters derived once per block from Patch + host transport.
struct Ctl {
    float sr = 44100.0f;
    float bpm = 120.0f;
    int engine = 2;
    float detune = 0.26f, lipTens = 0.48f, airNoise = 0.16f;
    float breath = 0.74f, shock = 0.32f, fold = 0.22f, symm = 0.14f;
    int bore = 1, mute = 0;
    float flare = 0.56f, split = 0.0f;
    float gongMix = 0.08f, gongDec = 0.55f, growl = 0.0f, flutter = 0.0f;

    int fmode = 1;
    float cutoff = 3800.0f, reso = 0.26f, drive = 0.28f;
    float formant = 0.14f, vowel = 0.25f, formQ = 0.52f, throat = 0.0f;
    float eAtk = 72.0f, eDec = 680.0f, eSus = 0.44f, eDepth = 0.46f;
    float scoop = -0.5f, scoopTime = 52.0f, keyTrk = 0.5f, velBloom = 0.68f;

    float aAtk = 42.0f, aDec = 520.0f, aSus = 0.84f, aRel = 340.0f;
    float vRate = 5.4f, vDepth = 0.14f, vDelay = 340.0f, vAir = 0.24f;
    float lfoRate = 1.2f, lfoDepth = 0.0f;
    int lfoShape = 0, lfoSync = 0, lfoDst = 0, envDst = 4;
    float wheelAmt = 0.58f, atAmt = 0.62f;

    int voiceMode = 0;     // 0 Poly6, 1 Poly4, 2 Unison3, 3 Mono, 4 Legato
    int voiceLimit = 6;
    float glideMs = 0.0f, spread = 0.46f, drift = 0.22f;
    float semiOffset = 0.0f, bendRange = 2.0f, velLevel = 0.56f;

    // BENT (REV GC-100) — strictly ignored when bBend == false
    bool bBend = false;
    float bValve = 0.0f, bShock = 0.0f, bStarve = 0.0f, bGong = 0.0f;
    float bDiode = 0.0f, bClock = 0.0f;
    int bBore = 0;         // 0 Stock, 1 Split Bore, 2 Feed Horn
};

// Per-voice MPE / MIDI expression snapshot passed into voice render.
struct VoiceExpr {
    float bendSemi = 0.0f;
    float press = 0.0f;    // 0..1 (MPE press or channel aftertouch)
    float slide = 0.0f;    // -1..1 (centered MPE slide)
    float wheel = 0.0f;    // 0..1 (mod wheel)
    bool mpeActive = false;
    bool pressOn = true;
    bool slideOn = true;
    int pressDest = 0;     // 0 Breath, 1 Shock, 2 Fold, 3 Cutoff, 4 Vowel, 5 Split, 6 Vibrato, 7 Pitch
    float pressDepth = 0.8f;
    int slideDest = 4;
    float slideDepth = 0.75f;
};

struct Voice {
    bool active = false;
    bool gate = false;
    bool sustained = false;
    int note = 60;
    int ch = 0;
    int voiceIdx = 0;
    uint32_t age = 0;
    float vel = 0.8f;
    float unisonDetune = 0.0f;
    float panL = 0.707f, panR = 0.707f;

    // Pitch & smoothing
    float curNote = 60.0f;
    float scoopEnv = 0.0f;
    float driftVal = 0.0f;
    float pressSm = 0.0f, slideSm = 0.0f, bendSm = 0.0f;
    float vibFade = 0.0f;
    float spitEnv = 0.0f;

    // Oscillators & LFOs
    float ph1 = 0.0f, ph2 = 0.0f, phSub = 0.0f, fmLast = 0.0f;
    float vibPh = 0.0f, lfoPh = 0.0f, growlPh = 0.0f, flutPh = 0.0f;
    float lfoSH = 0.0f, lfoDrift = 0.0f;

    // Physical Lip-Reed & Mutant Bore Waveguide
    float lipY = 0.0f, lipV = 0.0f;
    float boreBuf[kBoreLen]{};
    int boreWr = 0;
    float boreLp = 0.0f;
    float boreOutLast = 0.0f;

    // Burgers Shockwave Steepener buffer
    float shockBuf[kShockLen]{};
    int shockWr = 0;
    float shockLp = 0.0f;
    float shockPrev = 0.0f;

    // Filters & Modal Resonators
    Svf diode;
    Svf form1, form2, form3;
    Svf muteFilt;
    Svf modalA, modalB;
    DcBlocker dcExc, dcShock, dcBore;
    float bellHp = 0.0f;

    // Envelopes
    Adsr ampEnv;
    Adsr brassEnv;

    // Stock RNG & completely separate Bent RNG (guarantees Bend Off bit-identity!)
    Rng rng;
    Rng bentRng;

    // BENT-only voice states (only touched when bBend == true)
    float bValveErr = 0.0f;
    float bSagRail = 1.0f;
    float bClockPhase = 0.0f;
    float bClockHold = 0.0f;
    float bSubFlip = 1.0f;
    float bSubPrev = 0.0f;
    float bFeedLp = 0.0f;
    DcBlocker bFeedDc;

    // Live meters out
    float meterBreath = 0.0f;
    float meterBlat = 0.0f;
    float meterRing = 0.0f;

    void clear(int idx) {
        voiceIdx = idx;
        active = false;
        gate = false;
        sustained = false;
        note = 60;
        ch = 0;
        age = 0;
        vel = 0.8f;
        unisonDetune = 0.0f;
        curNote = 60.0f;
        scoopEnv = 0.0f;
        driftVal = 0.0f;
        pressSm = slideSm = bendSm = 0.0f;
        vibFade = 0.0f;
        spitEnv = 0.0f;
        ph1 = ph2 = phSub = fmLast = 0.0f;
        vibPh = lfoPh = growlPh = flutPh = 0.0f;
        lfoSH = lfoDrift = 0.0f;
        lipY = lipV = 0.0f;
        std::memset(boreBuf, 0, sizeof(boreBuf));
        boreWr = 0;
        boreLp = 0.0f;
        boreOutLast = 0.0f;
        std::memset(shockBuf, 0, sizeof(shockBuf));
        shockWr = 0;
        shockLp = shockPrev = 0.0f;
        diode.clear();
        form1.clear();
        form2.clear();
        form3.clear();
        muteFilt.clear();
        modalA.clear();
        modalB.clear();
        dcExc.clear();
        dcShock.clear();
        dcBore.clear();
        bellHp = 0.0f;
        ampEnv.clear();
        brassEnv.clear();
        rng.seed(0xB4A22001u + uint32_t(idx) * 2654435761u);
        bentRng.seed(0x9E3779B9u + uint32_t(idx) * 1597334677u);
        bValveErr = 0.0f;
        bSagRail = 1.0f;
        bClockPhase = 0.0f;
        bClockHold = 0.0f;
        bSubFlip = 1.0f;
        bSubPrev = 0.0f;
        bFeedLp = 0.0f;
        bFeedDc.clear();
        meterBreath = meterBlat = meterRing = 0.0f;
    }

    void trigger(int midiNote, float velocity, int channel, uint32_t seq,
                 bool legatoSlur, float uniDet, float panPos, const VoiceExpr& ex, const Ctl& c) {
        const bool retrigger = !legatoSlur || !active;
        active = true;
        gate = true;
        sustained = false;
        note = midiNote;
        ch = channel;
        age = seq;
        vel = clampf(velocity, 0.01f, 1.0f);
        unisonDetune = uniDet;
        const float pan = clampf(panPos, -1.0f, 1.0f);
        const float ang = (pan * 0.5f + 0.5f) * (kPi * 0.5f);
        panL = std::cos(ang);
        panR = std::sin(ang);

        if (retrigger) {
            curNote = float(midiNote);
            scoopEnv = 1.0f;
            spitEnv = 1.0f;
            vibFade = 0.0f;
            pressSm = ex.press;
            slideSm = ex.slide;
            bendSm = ex.bendSemi;
            lipY = 0.15f;
            lipV = 0.0f;
            driftVal = rng.nextBipolar() * 0.28f;
            // Subtle phase spread so unison/poly chords bloom instead of clicking
            ph1 = rng.nextUnipolar();
            ph2 = rng.nextUnipolar();
            phSub = ph1;
        }
        if (c.bBend && c.bValve > 0.001f) {
            // Sticky brass valve introduces pitch offset hysteresis on valve transitions
            bValveErr = bentRng.nextBipolar() * c.bValve * 1.35f;
        }
        ampEnv.noteOn(legatoSlur);
        brassEnv.noteOn(legatoSlur);
    }

    void release(bool holdSustain) {
        gate = false;
        if (holdSustain) {
            sustained = true;
            return;
        }
        sustained = false;
        ampEnv.noteOff();
        brassEnv.noteOff();
    }

    static float readDelay(const float* buf, int wr, float delaySamp, int mask) {
        float rd = float(wr) - delaySamp;
        int i0 = int(std::floor(rd));
        float frac = rd - float(i0);
        float s0 = buf[i0 & mask];
        float s1 = buf[(i0 + 1) & mask];
        return s0 + frac * (s1 - s0);
    }

    // Chebyshev + 5-Stage West-Coast brass harmonic wavefolder (smooth, warm->chrome).
    static float brassWavefold(float x, float foldAmt, float symmAmt) {
        if (foldAmt < 0.001f && std::fabs(symmAmt) < 0.001f) return x;
        const float bias = symmAmt * 0.42f;
        // Stage 1: Risset/Le Brun Chebyshev harmonic bloom (T2 even + T3 odd)
        const float u = clampf(x + bias * 0.5f, -1.8f, 1.8f);
        const float t2 = 2.0f * u * u - 1.0f;
        const float t3 = (4.0f * u * u - 3.0f) * u;
        const float cheby = fastTanh(u * (1.0f + 0.6f * foldAmt) + (0.28f * symmAmt) * t2 + (0.45f * foldAmt) * t3);
        if (foldAmt < 0.35f) {
            const float m = foldAmt / 0.35f;
            return x * (1.0f - m * 0.65f) + cheby * (m * 0.65f);
        }
        // Stage 2: Smooth West-Coast multi-stage sine wavefolder for liquid-chrome experimental brass
        const float f2 = (foldAmt - 0.35f) / 0.65f;
        const float drive = 1.0f + f2 * 3.4f;
        const float folded = fastSin(cheby * drive * 1.45f + bias * 1.15f);
        return cheby * (1.0f - f2 * 0.72f) + folded * (f2 * 0.78f);
    }

    void render(const Ctl& c, const VoiceExpr& ex, float* outL, float* outR, int n) {
        if (!active) return;
        const float sr = c.sr;
        const float invSr = 1.0f / sr;

        // Per-block smoothing & envelope coefficients (decay/release reach -40 dB in the labeled ms)
        const float aAtkC = envCoeff(c.aAtk, sr, 1.5f);
        const float aDecC = envCoeff(c.aDec, sr, 3.8f);
        const float aRelC = envCoeff(c.aRel, sr, 4.4f);
        const float eAtkC = envCoeff(c.eAtk, sr, 1.5f);
        const float eDecC = envCoeff(c.eDec, sr, 3.8f);
        const float scoopC = envCoeff(c.scoopTime, sr);
        const float spitC = envCoeff(16.0f, sr);
        const float glideC = (c.glideMs > 1.0f) ? envCoeff(c.glideMs, sr) : 1.0f;

        // Smooth MPE / expression per block
        const float exprC = std::min(1.0f, float(n) / (0.012f * sr));
        pressSm += (ex.press - pressSm) * exprC;
        slideSm += (ex.slide - slideSm) * exprC;
        bendSm += (ex.bendSemi - bendSm) * exprC;

        // Advance block-rate LFOs & Vibrato
        const float dtBlock = float(n) * invSr;
        if (gate) {
            const float vd = std::max(0.01f, c.vDelay * 0.001f);
            vibFade = std::min(1.0f, vibFade + dtBlock / vd);
        }
        vibPh += c.vRate * dtBlock;
        if (vibPh >= 1.0f) vibPh -= std::floor(vibPh);
        const float vibSin = fastSin(vibPh * kTwoPi);

        // Mod LFO rate (Free or Tempo Sync)
        float lfoHz = c.lfoRate;
        if (c.lfoSync > 0) {
            static const float kSyncBeats[8] = {0.0f, 16.0f, 8.0f, 4.0f, 2.0f, 1.0f, 0.5f, 0.25f};
            const float beats = kSyncBeats[clampf(float(c.lfoSync), 1.0f, 7.0f) < 8 ? c.lfoSync : 1];
            lfoHz = (c.bpm / 60.0f) / std::max(0.125f, beats);
        }
        float oldLfo = lfoPh;
        lfoPh += lfoHz * dtBlock;
        if (lfoPh >= 1.0f) {
            lfoPh -= std::floor(lfoPh);
            lfoSH = rng.nextBipolar();
        }
        lfoDrift += (rng.nextBipolar() - lfoDrift) * std::min(1.0f, lfoHz * dtBlock * 2.5f);
        float lfoVal = 0.0f;
        switch (c.lfoShape) {
            case 0: lfoVal = fastSin(lfoPh * kTwoPi); break;
            case 1: lfoVal = (lfoPh < 0.25f) ? (4.0f * lfoPh) : (lfoPh < 0.75f ? (2.0f - 4.0f * lfoPh) : (4.0f * lfoPh - 4.0f)); break;
            case 2: lfoVal = 2.0f * lfoPh - 1.0f; break;
            case 3: lfoVal = lfoPh < 0.5f ? 1.0f : -1.0f; break;
            case 4: lfoVal = clampf(lfoDrift * 2.2f, -1.0f, 1.0f); break;
            default: lfoVal = lfoSH; break;
        }
        (void)oldLfo;

        // Analog player pitch drift
        driftVal += (rng.nextBipolar() * 0.35f - driftVal) * std::min(1.0f, dtBlock * 0.7f);

        // Assemble MPE + Mod Wheel + Aftertouch + LFO destinations
        // Dest list: 0 Breath, 1 Shockwave, 2 Fold, 3 Cutoff, 4 Vowel, 5 Split, 6 Vibrato, 7 Pitch
        float modDest[8]{};
        auto addDest = [&](int d, float amt) {
            if (d >= 0 && d < 8) modDest[d] += amt;
        };
        if (ex.mpeActive) {
            if (ex.pressOn) addDest(ex.pressDest, pressSm * ex.pressDepth);
            if (ex.slideOn) addDest(ex.slideDest, slideSm * ex.slideDepth);
        } else {
            // Non-MPE: channel aftertouch boosts Breath + Shockwave naturally
            addDest(0, pressSm * c.atAmt * 0.65f);
            addDest(1, pressSm * c.atAmt * 0.45f);
        }
        // Mod wheel -> Vibrato + subtle Cutoff/Shockwave expressiveness
        addDest(6, ex.wheel * c.wheelAmt * 0.85f);
        addDest(3, ex.wheel * c.wheelAmt * 0.25f);
        addDest(1, ex.wheel * c.wheelAmt * 0.20f);

        // Mod LFO -> LFO Target (0 Cutoff, 1 Shock, 2 Fold, 3 Vowel, 4 LipTens, 5 Split, 6 Gong, 7 Pitch)
        float lfoMod = lfoVal * c.lfoDepth;
        float lipMod = 0.0f;
        switch (c.lfoDst) {
            case 0: addDest(3, lfoMod * 0.75f); break;
            case 1: addDest(1, lfoMod * 0.65f); break;
            case 2: addDest(2, lfoMod * 0.65f); break;
            case 3: addDest(4, lfoMod * 0.60f); break;
            case 4: lipMod += lfoMod * 0.55f; break;
            case 5: addDest(5, lfoMod * 0.65f); break;
            case 7: addDest(7, lfoMod * 0.25f); break;
            default: break;
        }

        // Compute voice pitch & envelopes at block start (smooth glide + scoop inside loop)
        const float velBloomGain = (1.0f - c.velBloom * 0.65f) + c.velBloom * 0.65f * vel;
        const float velAmp = (1.0f - c.velLevel * 0.75f) + c.velLevel * 0.75f * vel;

        // Effective dynamic parameters for this block
        const float effBreath = clampf((c.breath + modDest[0] * 0.55f) * velBloomGain, 0.05f, 1.35f);
        const float effVib = clampf(c.vDepth * vibFade + modDest[6] * 0.85f, 0.0f, 1.35f);
        const float vibPitchSemi = vibSin * effVib * 0.65f;
        const float vibBreathMod = 1.0f + vibSin * effVib * c.vAir * 0.28f;

        // BENT valve sticking relaxation
        float bentPitchSemi = 0.0f;
        if (c.bBend) {
            if (c.bValve > 0.001f) {
                bValveErr *= std::exp(-dtBlock * (3.5f - 2.8f * c.bValve));
                bentPitchSemi += bValveErr;
            }
            if (c.bStarve > 0.001f) {
                const float load = clampf(ampEnv.val * effBreath, 0.0f, 1.2f);
                const float targetRail = 1.0f - c.bStarve * 0.34f * load;
                bSagRail += (targetRail - bSagRail) * std::min(1.0f, dtBlock * 14.0f);
                bentPitchSemi -= (1.0f - bSagRail) * 2.4f;
            } else {
                bSagRail = 1.0f;
            }
        }

        // Compute block-rate filter, formant, mute, and modal coefficients
        const float bEnvNow = brassEnv.val;
        const float eMod = bEnvNow * c.eDepth;
        const float eCut = (c.envDst == 0 || c.envDst == 4) ? eMod : 0.0f;
        const float eShock = (c.envDst == 1 || c.envDst == 4) ? eMod * 0.55f : 0.0f;
        const float eFold = (c.envDst == 2 || c.envDst == 4) ? eMod * 0.55f : 0.0f;
        const float eVowel = (c.envDst == 3) ? eMod * 0.65f : 0.0f;

        const float effShock = clampf(c.shock + eShock + modDest[1] * 0.75f + (c.bBend ? c.bShock * 0.45f : 0.0f), 0.0f, 1.35f);
        const float effFold = clampf(c.fold + eFold + modDest[2] * 0.75f, 0.0f, 1.25f);
        const float effSplit = clampf(c.split + modDest[5] * 0.75f + (c.bBend && c.bBore == 1 ? 0.48f : 0.0f), 0.0f, 1.15f);
        const float effLipTens = clampf(c.lipTens + lipMod, 0.0f, 1.0f);
        const float effVowel = clampf(c.vowel + eVowel + modDest[4] * 0.65f, 0.0f, 1.0f);

        // Current fundamental frequency
        const float baseMidi = curNote + c.semiOffset + bendSm + vibPitchSemi + unisonDetune
                             + driftVal * c.drift * 0.45f + modDest[7] * 4.0f
                             + scoopEnv * c.scoop + bentPitchSemi;
        const float freq = clampf(440.0f * std::pow(2.0f, (baseMidi - 69.0f) * (1.0f / 12.0f)), 18.0f, sr * 0.40f);

        // diode filter cutoff with key tracking, velocity, breath & env
        const float keyOct = ((curNote - 60.0f) / 12.0f) * c.keyTrk;
        const float cutOct = keyOct + eCut * 3.8f + modDest[3] * 3.6f + (velBloomGain - 0.6f) * 1.4f;
        const float diodeHz = clampf(c.cutoff * std::pow(2.0f, cutOct), 30.0f, sr * 0.43f);
        const float diodeQ = 0.65f + c.reso * c.reso * 11.5f;
        diode.set(diodeHz, diodeQ, sr);

        // Vox-Brass Formant filter (5-vowel morph A -> E -> I -> O -> U)
        if (c.formant > 0.005f) {
            static const float kF1[5] = {730.0f, 530.0f, 270.0f, 570.0f, 300.0f};
            static const float kF2[5] = {1090.0f, 1840.0f, 2290.0f, 840.0f, 870.0f};
            static const float kF3[5] = {2440.0f, 2480.0f, 3010.0f, 2410.0f, 2240.0f};
            const float pos = effVowel * 4.0f;
            const int i0 = std::min(3, int(pos));
            const float fr = pos - float(i0);
            const float shift = std::pow(2.0f, c.throat * 0.85f);
            const float f1 = (kF1[i0] + fr * (kF1[i0 + 1] - kF1[i0])) * shift;
            const float f2 = (kF2[i0] + fr * (kF2[i0 + 1] - kF2[i0])) * shift;
            const float f3 = (kF3[i0] + fr * (kF3[i0 + 1] - kF3[i0])) * shift;
            const float fq = 2.5f + c.formQ * 9.5f;
            form1.set(f1, fq, sr);
            form2.set(f2, fq * 1.15f, sr);
            form3.set(f3, fq * 0.85f, sr);
        }

        // Mute filter setup
        if (c.mute > 0) {
            if (c.mute == 1) muteFilt.set(2350.0f, 2.4f, sr);          // Straight mute nasal brilliance
            else if (c.mute == 2) muteFilt.set(1680.0f, 4.6f, sr);     // wah-wah stem-out peak
            else if (c.mute == 3) muteFilt.set(680.0f + effVowel * 900.0f, 2.6f, sr); // Plunger cup
            else muteFilt.set(920.0f, 0.85f, sr);                      // Bucket warm jazz muffle
        }

        // Glass / Gong inharmonic modal resonators
        if (c.bore == 3) {        // Glass cylinder inharmonic modes
            modalA.set(clampf(freq * 1.52f, 60.0f, sr * 0.42f), 11.0f, sr);
            modalB.set(clampf(freq * 2.78f, 90.0f, sr * 0.42f), 13.0f, sr);
        } else if (c.bore == 4) { // Metallic Gong bell modes
            modalA.set(clampf(freq * 1.58f, 60.0f, sr * 0.42f), 12.0f, sr);
            modalB.set(clampf(freq * 2.41f, 90.0f, sr * 0.42f), 14.0f, sr);
        }

        // Waveguide bore period (Foghorn doubles period -> 1 octave lower subterranean bore!)
        const float boreScale = (c.bore == 2) ? 2.0f : 1.0f;
        const float borePeriod = clampf((sr / freq) * boreScale, 8.0f, float(kBoreLen - 16));
        const float splitRatio = 1.0f / (1.5f + effLipTens * 1.5f); // 5th -> Octave -> Oct+5th multiphonic tap
        const float splitPeriod = clampf(borePeriod * splitRatio, 6.0f, float(kBoreLen - 16));

        // Lip-reed resonant mass-spring frequency (true damped harmonic oscillator: d = 2*zeta*omega)
        const float lipFreq = clampf(freq * (0.85f + effLipTens * 1.45f), 30.0f, sr * 0.35f);
        const float lipOmega = kTwoPi * lipFreq * invSr;
        const float lipK = lipOmega * lipOmega;
        const float lipDamp = 2.0f * (0.14f + (1.0f - effLipTens) * 0.16f) * lipOmega;

        // Bore wall absorption & reflection gain per bore type
        float boreDamp = 0.36f;
        float boreRefl = 0.72f;
        switch (c.bore) {
            case 0: boreDamp = 0.56f; boreRefl = 0.74f; break; // Trumpet: bright crisp
            case 1: boreDamp = 0.28f; boreRefl = 0.78f; break; // Fr. Horn: warm conical mellow
            case 2: boreDamp = 0.22f; boreRefl = 0.84f; break; // Foghorn: deep long booming tube
            case 3: boreDamp = 0.62f; boreRefl = 0.76f; break; // Glass: bright crisp + glass modes
            case 4: boreDamp = 0.52f; boreRefl = 0.74f; break; // Gong: metallic modes
        }
        boreDamp = clampf(boreDamp + (c.flare - 0.5f) * 0.35f, 0.08f, 0.88f);

        // Detune / FM / PD pitch ratio
        const float detFactor = std::pow(2.0f, (c.detune * 0.36f) * (1.0f / 12.0f));
        const float dt1Base = freq * invSr;
        const float dt2Base = freq * detFactor * invSr;
        const float growlInc = (28.0f + c.growl * 16.0f) * invSr;
        const float flutInc = (13.5f + c.flutter * 7.0f) * invSr;

        // BENT clock jitter step size
        const float bentClkStep = c.bBend && c.bClock > 0.001f ? clampf(1.0f - c.bClock * 0.84f, 0.12f, 1.0f) : 1.0f;

        float peakBreath = 0.0f, peakBlat = 0.0f, peakRing = 0.0f;

        for (int i = 0; i < n; ++i) {
            const float aEnv = ampEnv.step(aAtkC, aDecC, c.aSus, aRelC);
            const float bEnv = brassEnv.step(eAtkC, eDecC, c.eSus, aRelC);
            curNote += (float(note) - curNote) * glideC;
            scoopEnv -= scoopEnv * scoopC;
            spitEnv -= spitEnv * spitC;

            // Growl & Flutter-tongue modulation
            float modAmp = 1.0f;
            float modPitch = 1.0f;
            if (c.growl > 0.002f) {
                growlPh += growlInc;
                if (growlPh >= 1.0f) growlPh -= 1.0f;
                const float gWave = fastSin(growlPh * kTwoPi);
                modAmp *= 1.0f - c.growl * 0.36f * (0.5f + 0.5f * gWave);
                modPitch *= 1.0f + c.growl * 0.022f * gWave;
            }
            if (c.flutter > 0.002f) {
                flutPh += flutInc;
                if (flutPh >= 1.0f) flutPh -= 1.0f;
                const float fWave = 0.5f + 0.5f * fastSin(flutPh * kTwoPi);
                modAmp *= 1.0f - c.flutter * 0.55f * fWave;
            }

            // Dynamic breath pressure (drives lip, fold, shockwave)
            const float dynBreath = clampf(effBreath * vibBreathMod * (0.28f + 0.72f * aEnv) * (0.80f + 0.25f * bEnv) * modAmp, 0.0f, 1.6f);
            peakBreath = std::max(peakBreath, dynBreath);

            // Advance main phase
            const float dt1 = clampf(dt1Base * modPitch, 0.0002f, 0.42f);
            const float dt2 = clampf(dt2Base * modPitch, 0.0002f, 0.42f);
            ph1 += dt1;
            if (ph1 >= 1.0f) ph1 -= 1.0f;
            ph2 += dt2;
            if (ph2 >= 1.0f) ph2 -= 1.0f;
            phSub += dt1 * 0.5f;
            if (phSub >= 1.0f) phSub -= 1.0f;

            // Breath air noise & note-on lip-spit burst
            const float noise = rng.nextBipolar();
            const float airBurst = noise * (c.airNoise * 0.16f * dynBreath + c.airNoise * 0.36f * spitEnv);

            // Read returning bore waveguide wave (for physical lip-reed & bore resonance)
            float boreRet = readDelay(boreBuf, boreWr, borePeriod, kBoreMask);
            if (effSplit > 0.005f) {
                const float splitTap = readDelay(boreBuf, boreWr, splitPeriod, kBoreMask);
                boreRet = boreRet * (1.0f - effSplit * 0.42f) + splitTap * (effSplit * 0.72f);
            }
            boreLp += boreDamp * (boreRet - boreLp);

            // 1. EXCITER ENGINE
            float exc = 0.0f;
            if (c.engine == 0 || c.engine == 2) {
                // Classic poly-synth dual detuned PolyBLEP brass saws + pulse bite
                float saw1 = (2.0f * ph1 - 1.0f) - polyBlep(ph1, dt1);
                float saw2 = (2.0f * ph2 - 1.0f) - polyBlep(ph2, dt2);
                const float pw = 0.5f - effLipTens * 0.34f;
                float sq = (ph1 < pw ? 1.0f : -1.0f) + polyBlep(ph1, dt1) - polyBlep(std::fmod(ph1 + 1.0f - pw, 1.0f), dt1);
                const float sawMix = 0.52f * saw1 + 0.48f * saw2;
                const float analogSig = sawMix * (1.0f - effLipTens * 0.32f) + sq * (effLipTens * 0.32f);
                exc = analogSig * (0.45f + 0.55f * dynBreath);
            }
            if (c.engine == 1 || c.engine == 2) {
                // Physical-Modeling Lip-Reed Valve coupled nonlinearly to the bore pressure!
                const float pMouth = dynBreath * 1.15f + airBurst * 0.55f;
                const float pBore = boreLp * 0.72f;
                const float dp = pMouth - pBore;
                // Self-excited lip buzz pulse coupled with 2nd-order mass-spring-damper lip valve
                const float lipDrive = (fastSin(ph1 * kTwoPi) + 0.45f * fastSin(ph1 * 2.0f * kTwoPi)) * (0.55f + 0.65f * dynBreath);
                const float lipForce = (dp * 0.32f + lipDrive * 0.65f) * lipOmega - lipK * lipY - lipDamp * lipV;
                lipV = clampf(lipV + lipForce, -1.8f, 1.8f);
                lipY = clampf(lipY + lipV, -1.3f, 1.3f);
                // Asymmetric brass lip opening (half-wave rectified pulse train = rich brass harmonics!)
                const float valveOpen = std::max(0.0f, lipY + 0.32f + effLipTens * 0.22f);
                const float flow = valveOpen * (0.55f + 0.95f * dp) / std::sqrt(std::fabs(dp) + 0.12f);
                // Nonlinear brass buzz & dual-player ensemble warmth when Detune > 0
                const float lipDual = fastSin(ph2 * kTwoPi + boreLp * 1.6f) * (c.detune * 0.38f * dynBreath);
                const float lipSig = fastTanh((flow * 1.85f + lipY * 0.65f + lipDual) * 1.25f);
                if (c.engine == 1) exc = lipSig;
                else exc = exc * 0.55f + lipSig * 0.55f; // Hybrid: fat analog + living lip valve!
            } else if (c.engine == 3) {
                // Resonant Phase Distortion Brass
                const float knee = clampf(0.5f - (effLipTens * 0.32f + dynBreath * 0.14f), 0.06f, 0.49f);
                const float warped = (ph1 < knee) ? (0.5f * ph1 / knee) : (0.5f + 0.5f * (ph1 - knee) / (1.0f - knee));
                const float pdBase = -fastSin((warped - 0.25f) * kTwoPi);
                // Windowed resonant formant carrier (classic CZ "Resonant" brass!)
                const float resMult = 1.0f + c.detune * 4.5f + effLipTens * 2.5f * dynBreath;
                const float win = 1.0f - ph1;
                const float pdRes = fastSin(ph1 * resMult * kTwoPi) * win * win;
                exc = (pdBase * 0.68f + pdRes * 0.55f) * (0.4f + 0.6f * dynBreath);
            } else if (c.engine == 4) {
                // Self-FM Cyber-Brass (DX7 / FS1R feedback brass -> spitting metallic chaos!)
                const float ratio = 1.0f + std::floor(c.detune * 3.99f) * 0.5f + (c.detune * 0.03f);
                const float modPh = std::fmod(ph1 * ratio, 1.0f);
                const float fb = (0.25f + effLipTens * 1.55f) * dynBreath;
                const float mod = fastSin(modPh * kTwoPi + fmLast * fb);
                fmLast = 0.5f * (fmLast + mod); // 2-sample average prevents 2-cycle Nyquist chaos oscillation
                const float idx = (0.4f + effLipTens * 2.4f) * dynBreath;
                const float car = fastSin(ph1 * kTwoPi + mod * idx);
                const float car2 = fastSin(ph2 * kTwoPi + mod * idx * 0.7f);
                exc = (car * 0.65f + car2 * 0.40f);
            }

            // BENT: Feed Horn patches bell output back into the exciter!
            if (c.bBend && c.bBore == 2) {
                float fbSig = bFeedDc.process(boreOutLast, 0.992f);
                bFeedLp += 0.22f * (fbSig - bFeedLp);
                exc = fastTanh(exc + bFeedLp * (0.38f + 0.24f * effBreath));
            }

            exc = dcExc.process(exc + airBurst, 0.995f);

            // 2. DYNAMIC HARMONIC BLOOM: Chebyshev + West-Coast Wavefolder
            float sig = brassWavefold(exc * (0.85f + 0.45f * dynBreath), effFold * clampf(0.45f + 0.65f * dynBreath, 0.2f, 1.3f), c.symm);

            // 2b. BURGERS ACOUSTIC SHOCKWAVE STEEPENER
            // Amplitude-dependent propagation delay scales to note period so every register steepens into a true N-wave!
            shockBuf[shockWr] = sig;
            if (effShock > 0.005f) {
                shockLp += 0.55f * (sig - shockLp);
                const float bentBias = (c.bBend && c.bShock > 0.001f) ? (c.bShock * 0.42f) : 0.0f;
                const float steepMod = clampf(shockLp * 1.45f + bentBias, -1.35f, 1.35f);
                const float periodShift = clampf(0.24f * (sr / freq), 10.0f, 82.0f);
                const float maxShift = periodShift * clampf(effShock * (0.45f + 0.70f * dynBreath), 0.0f, 1.35f);
                const float dSamp = clampf(92.0f - steepMod * maxShift, 2.0f, float(kShockLen - 4));
                const float steeped = readDelay(shockBuf, shockWr, dSamp, kShockMask);
                // Nonlinear shock-front gradient edge + asymmetric Burgers harmonic crispness (authentic cuivré blat!)
                const float grad = steeped - shockPrev;
                shockPrev = steeped;
                const float shockEdge = grad * (2.6f * effShock * (0.4f + 0.7f * dynBreath));
                const float shockDrive = 1.0f + effShock * (0.85f + 0.45f * dynBreath);
                sig = dcShock.process(fastTanh((steeped * shockDrive + shockEdge) + 0.22f * effShock * steeped * std::fabs(steeped)), 0.994f);
                peakBlat = std::max(peakBlat, clampf(std::fabs(shockEdge) * 1.4f + effShock * dynBreath * 0.55f, 0.0f, 1.0f));
            } else {
                shockPrev = sig;
                peakBlat = std::max(peakBlat, clampf(effFold * dynBreath * 0.4f, 0.0f, 1.0f));
            }
            shockWr = (shockWr + 1) & kShockMask;

            // 3. MUTANT BORE & BELL RESONATOR
            const float boreIn = fastTanh(sig + boreLp * boreRefl * (0.58f + 0.22f * c.flare));
            boreBuf[boreWr] = dcBore.process(boreIn, 0.994f);
            boreWr = (boreWr + 1) & kBoreMask;

            // Bell flare radiates highs while bore holds low standing wave
            bellHp += 0.16f * (boreIn - bellHp);
            const float bellRad = boreIn - bellHp;
            float horn = boreIn * (1.0f - c.flare * 0.45f) + bellRad * (c.flare * 0.85f);

            // Glass / Gong mutant modal color
            if (c.bore == 3 || c.bore == 4) {
                float lpA, bpA, hpA, lpB, bpB, hpB;
                modalA.tick(horn * 0.35f, lpA, bpA, hpA);
                modalB.tick(horn * 0.30f, lpB, bpB, hpB);
                const float modeGain = (c.bore == 4) ? 0.52f : 0.42f;
                horn = horn * 0.72f + fastTanh((bpA + bpB * 0.85f) * modeGain);
            }
            // Overblow / split-tone multiphonic harmonic injection
            if (effSplit > 0.005f) {
                const float sTap = readDelay(boreBuf, boreWr, splitPeriod, kBoreMask);
                horn = horn * (1.0f - effSplit * 0.25f) + fastTanh(sTap * horn * 1.4f + sTap * 0.6f) * (effSplit * 0.42f);
            }
            boreOutLast = horn;
            peakRing = std::max(peakRing, clampf(std::fabs(boreLp) * 1.25f, 0.0f, 1.0f));

            // Brass Mute shaping
            if (c.mute > 0) {
                float mLp, mBp, mHp;
                muteFilt.tick(horn, mLp, mBp, mHp);
                if (c.mute == 1) horn = horn * 0.32f + mHp * 0.45f + mBp * 0.65f;      // Straight
                else if (c.mute == 2) horn = mBp * 1.15f + mHp * 0.22f;                // Wah
                else if (c.mute == 3) horn = mLp * 0.68f + mBp * 0.58f;                // Plunger
                else horn = mLp * 0.92f + horn * 0.15f;                                // Bucket
            }

            // 4. 3-INPUT DIODE FILTER (with nonlinear diode snarl!)
            const float preDrive = 1.0f + c.drive * 2.8f + (c.bBend ? c.bDiode * 1.8f : 0.0f);
            float fIn = fastTanh(horn * preDrive);
            // BENT Diode Bleed: sub-octave flip-flop leak & untrimmed crossover grit
            if (c.bBend && c.bDiode > 0.001f) {
                if (fIn >= 0.0f && bSubPrev < 0.0f) bSubFlip = -bSubFlip;
                bSubPrev = fIn;
                fIn = fastTanh(fIn + bSubFlip * c.bDiode * 0.30f * aEnv);
            }
            float sLp, sBp, sHp;
            diode.tick(fIn, sLp, sBp, sHp);
            // Nonlinear diode clipping on feedback state for feral diode snarl
            diode.ic1 = fastTanh(diode.ic1 * 0.85f) * 1.176f;
            float filtOut = 0.0f;
            switch (c.fmode) {
                case 0: filtOut = sLp; break;                                   // LP
                case 1: filtOut = sLp * 0.74f + sBp * 0.52f; break;             // LP+BP
                case 2: filtOut = sBp * 1.05f; break;                           // BP
                case 3: filtOut = sLp * 0.65f + sHp * 0.58f; break;             // LP+HP
                case 4: filtOut = sLp * 0.62f - sBp * 0.45f + sHp * 0.52f; break; // ALL 3 snarl
                default: filtOut = sHp * 0.90f; break;                          // HP
            }

            // 4b. VOX-BRASS TALKING FORMANT SHAPER
            if (c.formant > 0.005f) {
                float l1, b1, h1, l2, b2, h2, l3, b3, h3;
                form1.tick(filtOut, l1, b1, h1);
                form2.tick(filtOut, l2, b2, h2);
                form3.tick(filtOut, l3, b3, h3);
                const float vox = fastTanh((b1 * 1.25f + b2 * 0.95f + b3 * 0.45f) * 0.85f);
                filtOut = filtOut * (1.0f - c.formant * 0.82f) + vox * (c.formant * 1.08f);
            }

            // BENT: Lip Starve rail clipping + Waveguide Clock Jitter sample-and-hold
            if (c.bBend) {
                if (c.bStarve > 0.001f) {
                    const float rail = std::max(0.22f, bSagRail);
                    filtOut = fastTanh(filtOut / rail) * rail;
                }
                if (c.bClock > 0.001f) {
                    bClockPhase += bentClkStep;
                    if (bClockPhase >= 1.0f) {
                        bClockPhase -= 1.0f;
                        bClockHold = filtOut;
                    }
                    filtOut = bClockHold;
                }
            }

            // 5. Voice VCA & stereo section spread
            const float outSample = filtOut * aEnv * velAmp * 0.58f;
            outL[i] += outSample * panL;
            outR[i] += outSample * panR;
        }

        meterBreath = clampf(peakBreath * 0.85f, 0.0f, 1.0f);
        meterBlat = clampf(peakBlat, 0.0f, 1.0f);
        meterRing = clampf(peakRing * (0.25f + 0.75f * ampEnv.val), 0.0f, 1.0f);

        if (ampEnv.stage == Adsr::Idle) {
            active = false;
            meterBreath = meterBlat = meterRing = 0.0f;
        }
    }
};

// Shared Master FX: Metallic Gong Diffuser + Ensemble Chorus + Tempo Delay + Concert Hall FDN + Master EQ
struct MasterFx {
    static constexpr int kGongMax = 2048;
    static constexpr int kGongMask = kGongMax - 1;
    static constexpr int kChMax = 4096;
    static constexpr int kChMask = kChMax - 1;
    static constexpr int kDelMax = 131072; // 2^17 (~2.7 s @ 48 kHz)
    static constexpr int kDelMask = kDelMax - 1;
    static constexpr int kRevMax = 8192;
    static constexpr int kRevMask = kRevMax - 1;
    static constexpr int kPreMax = 8192;
    static constexpr int kPreMask = kPreMax - 1;

    float sr = 44100.0f;

    // 4-line inharmonic Metallic Gong Diffuser
    float gongBuf[4][kGongMax]{};
    int gongWr = 0;
    float gongLp[4]{};
    DcBlocker gongDc[4];
    float gongLfoPh = 0.0f;

    // 3-phase Stereo Ensemble Chorus
    float chBufL[kChMax]{}, chBufR[kChMax]{};
    int chWr = 0;
    float chPh = 0.0f;

    // Stereo Ping-Pong Delay
    float delL[kDelMax]{}, delR[kDelMax]{};
    int delWr = 0;
    float delLpL = 0.0f, delLpR = 0.0f;
    DcBlocker delDcL, delDcR;

    // 4-line Hadamard FDN Concert Hall Reverb + Pre-Delay
    float preL[kPreMax]{}, preR[kPreMax]{};
    int preWr = 0;
    float revBuf[4][kRevMax]{};
    int revWr = 0;
    float revLp[4]{};
    DcBlocker revDc[4];

    // Master Low/High 1-pole tilt/shelf states
    float lowLpL = 0.0f, lowLpR = 0.0f;
    float hiLpL = 0.0f, hiLpR = 0.0f;

    struct Set {
        float gongMix = 0.0f, gongDec = 0.55f;
        float chorus = 0.25f, chRate = 0.55f, chDepth = 0.45f, width = 1.15f;
        float dMix = 0.0f, dSamples = 22050.0f, dFb = 0.38f, dTone = 0.55f;
        float rMix = 0.22f, rSize = 0.62f, rDamp = 0.38f, rPreSamp = 800.0f;
        float lowGain = 0.0f, highGain = 0.0f, warmth = 0.25f, volume = 0.5f;
        bool bBend = false;
        float bGong = 0.0f;
    };

    void clear() {
        std::memset(gongBuf, 0, sizeof(gongBuf));
        gongWr = 0;
        for (int k = 0; k < 4; ++k) { gongLp[k] = 0.0f; gongDc[k].clear(); }
        gongLfoPh = 0.0f;

        std::memset(chBufL, 0, sizeof(chBufL));
        std::memset(chBufR, 0, sizeof(chBufR));
        chWr = 0;
        chPh = 0.0f;

        std::memset(delL, 0, sizeof(delL));
        std::memset(delR, 0, sizeof(delR));
        delWr = 0;
        delLpL = delLpR = 0.0f;
        delDcL.clear();
        delDcR.clear();

        std::memset(preL, 0, sizeof(preL));
        std::memset(preR, 0, sizeof(preR));
        preWr = 0;
        std::memset(revBuf, 0, sizeof(revBuf));
        revWr = 0;
        for (int k = 0; k < 4; ++k) { revLp[k] = 0.0f; revDc[k].clear(); }

        lowLpL = lowLpR = hiLpL = hiLpR = 0.0f;
    }

    static float readLin(const float* buf, int wr, float delaySamp, int mask) {
        float rd = float(wr) - delaySamp;
        int i0 = int(std::floor(rd));
        float f = rd - float(i0);
        return buf[i0 & mask] + f * (buf[(i0 + 1) & mask] - buf[i0 & mask]);
    }

    void process(float* L, float* R, int n, const Set& s) {
        const float invSr = 1.0f / sr;
        const float srScale = sr / 44100.0f;

        // Metallic Gong inharmonic line lengths (prime bronze ratios)
        const float gBase[4] = {499.0f * srScale, 787.0f * srScale, 1171.0f * srScale, 1699.0f * srScale};
        const float gongMixEff = clampf(s.gongMix + (s.bBend ? s.bGong * 0.55f : 0.0f), 0.0f, 1.0f);
        const float gongFb = clampf(0.42f + s.gongDec * 0.44f + (s.bBend ? s.bGong * 0.11f : 0.0f), 0.1f, 0.94f);
        const float gongDamp = 0.42f + (1.0f - s.gongDec) * 0.30f;

        // Chorus increments
        const float chInc = s.chRate * invSr;
        const float chDepSamp = (2.2f + s.chDepth * 7.5f) * 0.001f * sr;

        // Delay tone & feedback
        const float dLpC = clampf(0.06f + s.dTone * 0.65f, 0.04f, 0.85f);
        const float dFb = clampf(s.dFb, 0.0f, 0.92f);
        const float dSamp = clampf(s.dSamples, 64.0f, float(kDelMax - 16));

        // Reverb FDN lengths & damping
        const float rScale = (0.55f + s.rSize * 0.90f) * srScale;
        const int rLen[4] = {
            std::min(kRevMax - 8, int(1481.0f * rScale)),
            std::min(kRevMax - 8, int(2143.0f * rScale)),
            std::min(kRevMax - 8, int(2969.0f * rScale)),
            std::min(kRevMax - 8, int(3917.0f * rScale)),
        };
        const float rFb = clampf(0.45f + s.rSize * 0.45f, 0.2f, 0.91f);
        const float rDampC = clampf(0.18f + (1.0f - s.rDamp) * 0.62f, 0.10f, 0.88f);
        const int preSamp = std::min(kPreMax - 8, std::max(1, int(s.rPreSamp)));

        // Shelf coefficients (220 Hz low, 3600 Hz high)
        const float lowC = clampf(kTwoPi * 220.0f * invSr, 0.005f, 0.35f);
        const float hiC = clampf(kTwoPi * 3600.0f * invSr, 0.05f, 0.70f);

        for (int i = 0; i < n; ++i) {
            float l = L[i];
            float r = R[i];

            // 1. Metallic Gong Diffuser
            if (gongMixEff > 0.002f) {
                gongLfoPh += 0.37f * invSr;
                if (gongLfoPh >= 1.0f) gongLfoPh -= 1.0f;
                const float gMod = fastSin(gongLfoPh * kTwoPi) * 3.8f;
                float g[4];
                for (int k = 0; k < 4; ++k) {
                    const float tap = readLin(gongBuf[k], gongWr, gBase[k] + (k & 1 ? -gMod : gMod), kGongMask);
                    gongLp[k] += gongDamp * (tap - gongLp[k]);
                    g[k] = gongDc[k].process(gongLp[k], 0.994f);
                }
                const float mono = (l + r) * 0.5f;
                // Orthogonal Hadamard metallic mixing matrix
                const float h0 = 0.5f * (g[0] + g[1] + g[2] + g[3]);
                const float h1 = 0.5f * (g[0] - g[1] + g[2] - g[3]);
                const float h2 = 0.5f * (g[0] + g[1] - g[2] - g[3]);
                const float h3 = 0.5f * (g[0] - g[1] - g[2] + g[3]);
                gongBuf[0][gongWr] = fastTanh(mono * 0.45f + h0 * gongFb);
                gongBuf[1][gongWr] = fastTanh(l * 0.45f + h1 * gongFb);
                gongBuf[2][gongWr] = fastTanh(r * 0.45f + h2 * gongFb);
                gongBuf[3][gongWr] = fastTanh((l - r) * 0.35f + h3 * gongFb);
                gongWr = (gongWr + 1) & kGongMask;

                const float gL = (g[0] + g[2]) * 0.52f;
                const float gR = (g[1] + g[3]) * 0.52f;
                l = l * (1.0f - gongMixEff * 0.38f) + gL * gongMixEff;
                r = r * (1.0f - gongMixEff * 0.38f) + gR * gongMixEff;
            }

            // 2. 3-Phase Brass Ensemble Chorus
            chBufL[chWr] = l;
            chBufR[chWr] = r;
            if (s.chorus > 0.002f) {
                chPh += chInc;
                if (chPh >= 1.0f) chPh -= 1.0f;
                const float p0 = 0.5f + 0.5f * fastSin(chPh * kTwoPi);
                const float p1 = 0.5f + 0.5f * fastSin((chPh + 0.3333f) * kTwoPi);
                const float p2 = 0.5f + 0.5f * fastSin((chPh + 0.6667f) * kTwoPi);
                const float baseD = 0.007f * sr;
                const float cL = 0.5f * (readLin(chBufL, chWr, baseD + p0 * chDepSamp, kChMask)
                                       + readLin(chBufR, chWr, baseD + p1 * chDepSamp, kChMask));
                const float cR = 0.5f * (readLin(chBufR, chWr, baseD + p2 * chDepSamp, kChMask)
                                       + readLin(chBufL, chWr, baseD + (1.0f - p0) * chDepSamp, kChMask));
                const float cm = s.chorus * 0.65f;
                l = l * (1.0f - cm * 0.35f) + cL * cm;
                r = r * (1.0f - cm * 0.35f) + cR * cm;
            }
            chWr = (chWr + 1) & kChMask;

            // M/S Stereo Width
            const float mid = 0.5f * (l + r);
            const float side = 0.5f * (l - r) * s.width;
            l = mid + side;
            r = mid - side;

            // 3. Stereo Ping-Pong Delay
            if (s.dMix > 0.002f) {
                const float tapL = readLin(delL, delWr, dSamp, kDelMask);
                const float tapR = readLin(delR, delWr, dSamp * 0.75f, kDelMask);
                delLpL += dLpC * (tapL - delLpL);
                delLpR += dLpC * (tapR - delLpR);
                const float fL = delDcL.process(delLpL, 0.996f);
                const float fR = delDcR.process(delLpR, 0.996f);
                delL[delWr] = fastTanh(l + fR * dFb);
                delR[delWr] = fastTanh(r + fL * dFb);
                l += fL * s.dMix * 0.72f;
                r += fR * s.dMix * 0.72f;
            } else {
                delL[delWr] = 0.0f;
                delR[delWr] = 0.0f;
            }
            delWr = (delWr + 1) & kDelMask;

            // 4. Concert Hall FDN Reverb
            preL[preWr] = l;
            preR[preWr] = r;
            if (s.rMix > 0.002f) {
                const float pInL = preL[(preWr - preSamp) & kPreMask];
                const float pInR = preR[(preWr - preSamp) & kPreMask];
                float rv[4];
                for (int k = 0; k < 4; ++k) {
                    const float tap = revBuf[k][(revWr - rLen[k]) & kRevMask];
                    revLp[k] += rDampC * (tap - revLp[k]);
                    rv[k] = revDc[k].process(revLp[k], 0.996f);
                }
                const float m0 = 0.5f * (rv[0] + rv[1] + rv[2] + rv[3]);
                const float m1 = 0.5f * (rv[0] - rv[1] + rv[2] - rv[3]);
                const float m2 = 0.5f * (rv[0] + rv[1] - rv[2] - rv[3]);
                const float m3 = 0.5f * (rv[0] - rv[1] - rv[2] + rv[3]);
                revBuf[0][revWr] = fastTanh(pInL * 0.45f + m0 * rFb);
                revBuf[1][revWr] = fastTanh(pInR * 0.45f + m1 * rFb);
                revBuf[2][revWr] = fastTanh((pInL + pInR) * 0.32f + m2 * rFb);
                revBuf[3][revWr] = fastTanh((pInL - pInR) * 0.32f + m3 * rFb);
                revWr = (revWr + 1) & kRevMask;

                const float wL = (rv[0] + rv[2]) * 0.55f;
                const float wR = (rv[1] + rv[3]) * 0.55f;
                l = l * (1.0f - s.rMix * 0.32f) + wL * s.rMix * 0.85f;
                r = r * (1.0f - s.rMix * 0.32f) + wR * s.rMix * 0.85f;
            }
            preWr = (preWr + 1) & kPreMask;

            // 5. Master Low/High Shelves + Brass Tape Console Warmth + Volume + Safety Soft-Clip
            lowLpL += lowC * (l - lowLpL);
            lowLpR += lowC * (r - lowLpR);
            hiLpL += hiC * (l - hiLpL);
            hiLpR += hiC * (r - hiLpR);
            l += lowLpL * s.lowGain + (l - hiLpL) * s.highGain;
            r += lowLpR * s.lowGain + (r - hiLpR) * s.highGain;

            if (s.warmth > 0.005f) {
                const float wg = 1.0f + s.warmth * 1.45f;
                l = fastTanh(l * wg) / (0.65f + 0.35f * wg);
                r = fastTanh(r * wg) / (0.65f + 0.35f * wg);
            }

            l = fastTanh(l * s.volume * 1.15f) * 0.94f;
            r = fastTanh(r * s.volume * 1.15f) * 0.94f;
            if (!std::isfinite(l)) l = 0.0f;
            if (!std::isfinite(r)) r = 0.0f;
            L[i] = l;
            R[i] = r;
        }
    }
};

} // namespace br
