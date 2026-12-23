// GreasyCratez Brazz — Hybrid Experimental Brass Synthesizer for Akai MPC standalone.
//
// SPDX-License-Identifier: MIT
//
// Signal flow:
//   MIDI (MPE or standard) -> up to 6 voices (Poly 6 / Poly 4 / Unison 3 / Mono / Legato):
//     Exciter (Analog Dual-Saw / Lip-Reed Waveguide / Hybrid / Phase-D / Cyber-FM)
//     -> Chebyshev + 5-Stage Wavefolder (Fold, Symmetry)
//     -> Burgers Acoustic Shockwave Steepener (amplitude-driven wave steepening)
//     -> Mutant Bore & Bell Resonator (Trumpet / Fr. Horn / 60ft Foghorn / Glass / Gong + Split + Mutes)
//     -> 3-Input Diode Filter (LP / LP+BP / BP / LP+HP / ALL 3 / HP + Drive)
//     -> Vox-Brass Talking Formant (A-E-I-O-U + Throat Shift)
//     -> Amp Env + Stereo Section Spread
//   Master Bus:
//     -> Metallic Gong Diffuser (4-line inharmonic bronze FDN halo)
//     -> 3-Phase Ensemble Chorus + M/S Width
//     -> Tempo-Synced Stereo Ping-Pong Delay
//     -> Concert Hall FDN Reverb
//     -> Low/High Shelves + Tape Console Warmth + Master Volume + Soft Limiter
//
// Parameter order is fixed in tools/panel.py (src/br_params.h). Parameter 0 is Volume.
// BENT (REV GC-101): 8 parameters gated on b_bend (Bend Off = 100% bit-identical to stock).
// MPE: enableMpe() appended LAST with 8 selectable Press/Slide destinations.
#include "br_engine.h"
#include "br_bank.h"
#include "dsp/mpe.h"
#include "mpc_cc_map.h"
#include "gc_preset_report.h"

#include <atomic>
#include <cstdio>

using namespace br;

class Brazz : public mpc::Plugin {
    Ctl ctl_;
    Voice voices_[kMaxVoices];
    MasterFx fx_;
    mpc::dsp::MpeInput mpeIn_;
    mpc::CcMap ccMap_;

    std::atomic<bool> clearReq_{true};
    float sr_ = 44100.0f;
    float volSm_ = 0.5f;
    uint32_t seq_ = 0;

    // Standard MIDI state (used when MPE is off, or master channel in MPE)
    float stdBend_ = 0.0f;
    float stdWheel_ = 0.0f;
    float stdAt_ = 0.0f;
    bool sustainOn_ = false;

    // Mono / Legato held-note stack
    int stackNote_[16]{};
    int stackCh_[16]{};
    float stackVel_[16]{};
    int stackN_ = 0;

    // Forge one-tap patch inventor (re-synced on load/program pick; never fires on preset pick)
    bool lastForge_ = false;
    uint32_t forgeSeed_ = 0xB8A22100u;
    int forgeReportIdx_ = -1;

    // Live scope display throttling (~10 Hz, quiet for 2 s after open/reset)
    int liveClock_ = 0;
    int liveQuiet_ = 0;
    int liveShown_[kLiveCount]{};
    float liveSmooth_[kLiveCount]{};

    static mpc::PluginInfo makeInfo() {
        mpc::PluginInfo info;
        info.name = "Brazz";
        info.vendor = "GreasyCratez";
        info.isInstrument = true;
        info.uniqueId = MPC_FOURCC('B', 'r', 'z', 'z');
        info.version = 1000; // 0.1.0
        info.numInputs = 0;
        info.numOutputs = 2;
        info.tailSamples = 441000;
        return info;
    }

    static int pick(float v, int n) {
        return std::min(n - 1, std::max(0, int(std::floor(v + 0.5f))));
    }

    void setupBank() {
        Patch base{};
        for (int i = 0; i < Count; ++i) {
            auto d = descriptor(i);
            if (i >= kLiveStart) d.automatable = false;
            addParam(d);
            base[i] = d.def;
        }
        for (const auto& prog : factoryBank) {
            Patch p = base;
            for (int j = 0; j < prog.count; ++j) p[prog.values[j].id] = prog.values[j].value;
            // Stops before enableMpe() parameters so factory presets respect MPE settings & Param Lock
            addProgram(prog.name, std::vector<float>(p.begin(), p.end()));
        }
    }

    void deriveCtl(const Patch& p, const mpc::ProcessContext& ctx) {
        Ctl& c = ctl_;
        c.sr = sr_;
        float bpm = float(ctx.transport.bpm);
        c.bpm = (ctx.transport.tempoValid && bpm >= 20.0f && bpm <= 400.0f) ? bpm : 120.0f;

        c.engine = pick(p[kengine], kEngines);
        c.detune = p[kdetune] * 0.01f;
        c.lipTens = p[kliptens] * 0.01f;
        c.airNoise = p[kairnoise] * 0.01f;

        c.breath = p[kbreath] * 0.01f;
        c.shock = p[kshock] * 0.01f;
        c.fold = p[kfold] * 0.01f;
        c.symm = p[ksymm] * 0.01f;

        c.bore = pick(p[kbore], kBores);
        c.flare = p[kflare] * 0.01f;
        c.mute = pick(p[kmute], kMutes);
        c.split = p[ksplit] * 0.01f;

        c.gongMix = p[kgongmix] * 0.01f;
        c.gongDec = p[kgongdec] * 0.01f;
        c.growl = p[kgrowl] * 0.01f;
        c.flutter = p[kflutter] * 0.01f;

        c.fmode = pick(p[kfmode], kFModes);
        c.cutoff = p[kcutoff];
        c.reso = p[kreso] * 0.01f;
        c.drive = p[kdrive] * 0.01f;

        c.formant = p[kformant] * 0.01f;
        c.vowel = p[kvowel] * 0.01f;
        c.formQ = p[kformq] * 0.01f;
        c.throat = p[kthroat] * 0.01f;

        c.eAtk = p[keatk];
        c.eDec = p[kedec];
        c.eSus = p[kesus] * 0.01f;
        c.eDepth = p[kedepth] * 0.01f;

        c.scoop = p[kscoop];
        c.scoopTime = p[kscooptime];
        c.keyTrk = p[kkeytrk] * 0.01f;
        c.velBloom = p[kvelbloom] * 0.01f;

        c.aAtk = p[kaatk];
        c.aDec = p[kadec];
        c.aSus = p[kasus] * 0.01f;
        c.aRel = p[karel];

        c.vRate = p[kvrate];
        c.vDepth = p[kvdepth] * 0.01f;
        c.vDelay = p[kvdelay];
        c.vAir = p[kvair] * 0.01f;

        c.lfoRate = p[klforate];
        c.lfoShape = pick(p[klfoshape], kLShapes);
        c.lfoSync = pick(p[klfosync], kLSyncs);
        c.lfoDepth = p[klfodepth] * 0.01f;

        c.lfoDst = pick(p[klfodst], kLfoDsts);
        c.envDst = pick(p[kenvdst], kEnvDsts);
        c.wheelAmt = p[kwheelamt] * 0.01f;
        c.atAmt = p[katamt] * 0.01f;

        c.voiceMode = pick(p[kvoices], kVoices);
        static const int kLimits[5] = {6, 4, 6, 1, 1};
        c.voiceLimit = kLimits[c.voiceMode];
        c.glideMs = p[kglide];
        c.spread = p[kspread] * 0.01f;
        c.drift = p[kdrift] * 0.01f;
        c.semiOffset = 12.0f * std::floor(p[koctave] + 0.5f) + p[ktune] * 0.01f;
        c.bendRange = p[kbend];
        c.velLevel = p[kvellevel] * 0.01f;

        c.bBend = p[kb_bend] >= 0.5f;
        c.bValve = p[kb_valve] * 0.01f;
        c.bShock = p[kb_shock] * 0.01f;
        c.bStarve = p[kb_starve] * 0.01f;
        c.bGong = p[kb_gong] * 0.01f;
        c.bDiode = p[kb_diode] * 0.01f;
        c.bClock = p[kb_clock] * 0.01f;
        c.bBore = pick(p[kb_bore], kBoreMods);
    }

    MasterFx::Set deriveFx(const Patch& p) const {
        MasterFx::Set s;
        static const float kBeats[7] = {0.25f, 1.0f / 3.0f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f};
        s.gongMix = p[kgongmix] * 0.01f;
        s.gongDec = p[kgongdec] * 0.01f;
        s.chorus = p[kchorus] * 0.01f;
        s.chRate = p[kchrate];
        s.chDepth = p[kchdepth] * 0.01f;
        s.width = p[kwidth] * 0.01f;

        s.dMix = p[kdmix] * 0.01f;
        const float dBeats = kBeats[pick(p[kdtime], kDTimes)];
        s.dSamples = clampf(dBeats * 60.0f / ctl_.bpm * sr_, 64.0f, float(MasterFx::kDelMax - 16));
        s.dFb = p[kdfb] * 0.01f;
        s.dTone = p[kdtone] * 0.01f;

        s.rMix = p[krmix] * 0.01f;
        s.rSize = p[krsize] * 0.01f;
        s.rDamp = p[krdamp] * 0.01f;
        s.rPreSamp = p[krpre] * 0.001f * sr_;

        s.lowGain = std::pow(10.0f, p[klow] / 20.0f) - 1.0f;
        s.highGain = std::pow(10.0f, p[khigh] / 20.0f) - 1.0f;
        s.warmth = p[kwarmth] * 0.01f;
        s.volume = std::pow(10.0f, p[kvolume] / 20.0f);
        s.bBend = ctl_.bBend;
        s.bGong = ctl_.bGong;
        return s;
    }

    VoiceExpr exprForChannel(int ch, const mpc::MpeSettings& ms, const mpc::MpePerformance& perf) const {
        VoiceExpr ex;
        ex.mpeActive = ms.enabled;
        ex.wheel = stdWheel_;
        ex.pressOn = perf.pressOn;
        ex.slideOn = perf.slideOn;
        ex.pressDest = perf.pressDest >= 0 ? perf.pressDest : 0;
        ex.pressDepth = perf.pressDepth;
        ex.slideDest = perf.slideDest >= 0 ? perf.slideDest : 4;
        ex.slideDepth = perf.slideDepth;
        if (ms.enabled) {
            ex.bendSemi = mpeIn_.bendSemitones(ch) + mpeIn_.masterBend() * ctl_.bendRange;
            ex.press = std::max(mpeIn_.pressure(ch), mpeIn_.masterPressure());
            ex.slide = (mpeIn_.slide(ch) - mpc::dsp::MpeInput::kSlideNeutral) * 2.0f;
        } else {
            ex.bendSemi = stdBend_ * ctl_.bendRange;
            ex.press = stdAt_;
            ex.slide = 0.0f;
        }
        return ex;
    }

    int allocVoice(int limit, int note, int ch, bool mpeOn) {
        // Reuse same note+channel if already active
        for (int i = 0; i < limit; ++i) {
            if (voices_[i].active && voices_[i].note == note && (!mpeOn || voices_[i].ch == ch)) return i;
        }
        // First free voice
        for (int i = 0; i < limit; ++i) {
            if (!voices_[i].active) return i;
        }
        // Prefer stealing a releasing voice with lowest amp
        int best = -1;
        float bestAmp = 1e9f;
        for (int i = 0; i < limit; ++i) {
            if (!voices_[i].gate && voices_[i].ampEnv.val < bestAmp) {
                bestAmp = voices_[i].ampEnv.val;
                best = i;
            }
        }
        if (best >= 0) return best;
        // Otherwise steal oldest voice
        uint32_t oldest = UINT32_MAX;
        best = 0;
        for (int i = 0; i < limit; ++i) {
            if (voices_[i].age < oldest) { oldest = voices_[i].age; best = i; }
        }
        return best;
    }

    void handleNoteOn(int note, float vel, int ch, const mpc::MpeSettings& ms, const mpc::MpePerformance& perf) {
        const VoiceExpr ex = exprForChannel(ch, ms, perf);
        if (ctl_.voiceMode == 3 || ctl_.voiceMode == 4) { // Mono / Legato
            const bool hadHeld = stackN_ > 0;
            if (stackN_ < 16) {
                stackNote_[stackN_] = note;
                stackCh_[stackN_] = ch;
                stackVel_[stackN_] = vel;
                ++stackN_;
            } else {
                stackNote_[15] = note; stackCh_[15] = ch; stackVel_[15] = vel;
            }
            const bool slur = (ctl_.voiceMode == 4) && hadHeld && voices_[0].active;
            voices_[0].trigger(note, vel, ch, ++seq_, slur, 0.0f, 0.0f, ex, ctl_);
            return;
        }
        if (ctl_.voiceMode == 2) { // Unison 3 (2-note poly x 3 stacked unison brass players = 6 voices!)
            // Pick slot pair 0..2 or 3..5
            int bank = 0;
            if (voices_[0].active && voices_[0].gate && !(voices_[3].active && voices_[3].gate)) bank = 1;
            else if (voices_[0].active && voices_[3].active && voices_[3].age < voices_[0].age) bank = 1;
            const float detSpread = 0.14f + ctl_.detune * 0.24f;
            static const float kUniDet[3] = {0.0f, -1.0f, 1.0f};
            static const float kUniPan[3] = {0.0f, -0.85f, 0.85f};
            const uint32_t s = ++seq_;
            for (int u = 0; u < 3; ++u) {
                voices_[bank * 3 + u].trigger(note, vel, ch, s, false,
                                              kUniDet[u] * detSpread, kUniPan[u] * ctl_.spread, ex, ctl_);
            }
            return;
        }
        // Poly 6 or Poly 4
        const int v = allocVoice(ctl_.voiceLimit, note, ch, ms.enabled);
        const float panBase = (ctl_.voiceLimit > 1)
            ? (float(v) / float(ctl_.voiceLimit - 1) * 2.0f - 1.0f) * ctl_.spread * 0.72f
            : 0.0f;
        voices_[v].trigger(note, vel, ch, ++seq_, false, 0.0f, panBase, ex, ctl_);
    }

    void handleNoteOff(int note, int ch, const mpc::MpeSettings& ms, const mpc::MpePerformance& perf) {
        if (ctl_.voiceMode == 3 || ctl_.voiceMode == 4) {
            for (int i = 0; i < stackN_; ++i) {
                if (stackNote_[i] == note && (!ms.enabled || stackCh_[i] == ch)) {
                    for (int j = i; j + 1 < stackN_; ++j) {
                        stackNote_[j] = stackNote_[j + 1];
                        stackCh_[j] = stackCh_[j + 1];
                        stackVel_[j] = stackVel_[j + 1];
                    }
                    --stackN_;
                    break;
                }
            }
            if (stackN_ > 0) {
                const int top = stackN_ - 1;
                const VoiceExpr ex = exprForChannel(stackCh_[top], ms, perf);
                voices_[0].trigger(stackNote_[top], stackVel_[top], stackCh_[top], ++seq_,
                                   ctl_.voiceMode == 4, 0.0f, 0.0f, ex, ctl_);
            } else {
                voices_[0].release(sustainOn_);
            }
            return;
        }
        for (int i = 0; i < kMaxVoices; ++i) {
            if (voices_[i].active && voices_[i].gate && voices_[i].note == note && (!ms.enabled || voices_[i].ch == ch)) {
                voices_[i].release(sustainOn_);
            }
        }
    }

    void handleMidi(const mpc::MidiEvent& e, const mpc::MpeSettings& ms, const mpc::MpePerformance& perf) {
        if (mpeIn_.handle(e)) return;
        if (ccMap_.handle(*this, e)) return;
        if (e.isNoteOn()) {
            handleNoteOn(e.note(), float(e.velocity()) / 127.0f, e.channel(), ms, perf);
        } else if (e.isNoteOff()) {
            handleNoteOff(e.note(), e.channel(), ms, perf);
        } else if (e.isAllNotesOff()) {
            stackN_ = 0;
            sustainOn_ = false;
            for (auto& v : voices_) v.release(false);
        } else if (e.isPitchBend()) {
            stdBend_ = clampf(float(e.pitchBend()) / 8192.0f, -1.0f, 1.0f);
        } else if (e.status() == 0xD0) { // Channel Aftertouch (non-MPE)
            stdAt_ = float(e.data[1]) / 127.0f;
        } else if (e.isController()) {
            const int cc = e.controller();
            const float val = float(e.controllerValue()) / 127.0f;
            if (cc == 1) stdWheel_ = val;
            else if (cc == 64) {
                sustainOn_ = val >= 0.5f;
                if (!sustainOn_) {
                    for (auto& v : voices_) {
                        if (v.active && v.sustained) {
                            v.sustained = false;
                            v.ampEnv.noteOff();
                            v.brassEnv.noteOff();
                        }
                    }
                }
            }
        }
    }

    // One-tap FORGE patch inventor: creates a fresh musical brass voice interpolated by Forge Amt.
    void triggerForge(Patch& cur) {
        Rng fr;
        forgeSeed_ ^= (seq_ * 2654435761u) ^ 0xA3C59AC3u;
        fr.seed(forgeSeed_);
        forgeSeed_ = fr.nextU32();

        const float amt = clampf(cur[kforgeamt] * 0.01f, 0.1f, 1.0f);
        // Pick one of 6 bold brass archetypes so every tap lands somewhere genuinely musical & distinct
        const int arch = int(fr.nextU32() % 6u);
        Patch target = cur;

        auto rf = [&](float lo, float hi) { return lo + fr.nextUnipolar() * (hi - lo); };
        auto blend = [&](int idx, float v) {
            const auto& d = param(idx);
            if (d.kind == mpc::Param::Kind::Choice || d.kind == mpc::Param::Kind::Int || d.kind == mpc::Param::Kind::Bool) {
                if (amt >= 0.35f) target[idx] = clampf(v, d.min, d.max);
            } else {
                target[idx] = clampf(cur[idx] + (v - cur[idx]) * amt, d.min, d.max);
            }
        };

        switch (arch) {
            case 0: // Vintage Poly-Brass
                blend(kengine, fr.nextUnipolar() < 0.5f ? 0.0f : 2.0f);
                blend(kbore, fr.nextUnipolar() < 0.5f ? 0.0f : 1.0f);
                blend(kmute, 0.0f);
                blend(kdetune, rf(20, 48)); blend(kbreath, rf(72, 88));
                blend(kshock, rf(18, 46)); blend(kfold, rf(10, 32));
                blend(kcutoff, rf(1800, 5200)); blend(kreso, rf(16, 36));
                blend(kformant, rf(0, 22)); blend(ksplit, 0.0f);
                blend(kaatk, rf(12, 180)); blend(karel, rf(220, 900));
                blend(kchorus, rf(22, 48)); blend(krmix, rf(18, 42));
                break;
            case 1: // Shockwave Foghorn
                blend(kengine, 2.0f); blend(kbore, 2.0f); blend(kmute, 0.0f);
                blend(kshock, rf(68, 96)); blend(kfold, rf(36, 72));
                blend(kbreath, rf(82, 96)); blend(ksplit, rf(10, 42));
                blend(kgrowl, rf(15, 45)); blend(kcutoff, rf(1100, 2800));
                blend(kdrive, rf(42, 72)); blend(kformant, rf(10, 32));
                blend(kaatk, rf(80, 340)); blend(karel, rf(500, 1400));
                blend(kgongmix, rf(10, 35)); blend(krmix, rf(32, 58));
                break;
            case 2: // Talking Plunger Vox-Brass
                blend(kengine, fr.nextUnipolar() < 0.5f ? 1.0f : 2.0f);
                blend(kbore, 0.0f); blend(kmute, fr.nextUnipolar() < 0.5f ? 2.0f : 3.0f);
                blend(kformant, rf(55, 88)); blend(kvowel, rf(10, 90));
                blend(kformq, rf(55, 82)); blend(kthroat, rf(-35, 35));
                blend(kshock, rf(22, 54)); blend(kcutoff, rf(2200, 4800));
                blend(kscoop, rf(-1.8f, -0.3f)); blend(kaatk, rf(18, 90));
                blend(karel, rf(200, 520)); blend(krmix, rf(18, 38));
                break;
            case 3: // West-Coast Wavefolder & Glass Gong
                blend(kengine, fr.nextUnipolar() < 0.5f ? 3.0f : 0.0f);
                blend(kbore, fr.nextUnipolar() < 0.5f ? 3.0f : 4.0f);
                blend(kmute, 0.0f);
                blend(kfold, rf(58, 92)); blend(ksymm, rf(-60, 60));
                blend(kshock, rf(15, 48)); blend(kgongmix, rf(22, 58));
                blend(kgongdec, rf(55, 85)); blend(kfmode, float(int(fr.nextU32() % 5u)));
                blend(kcutoff, rf(2400, 6800)); blend(kreso, rf(24, 52));
                blend(kaatk, rf(10, 220)); blend(karel, rf(360, 1200));
                blend(kdmix, rf(12, 34)); blend(krmix, rf(28, 52));
                break;
            case 4: // Cyber-FM & Overblown Split-Tone
                blend(kengine, fr.nextUnipolar() < 0.5f ? 4.0f : 1.0f);
                blend(kbore, float(int(fr.nextU32() % 4u))); blend(kmute, 0.0f);
                blend(kdetune, rf(25, 78)); blend(kliptens, rf(52, 86));
                blend(ksplit, rf(28, 76)); blend(kshock, rf(34, 72));
                blend(kflutter, rf(0, 48)); blend(kfmode, 4.0f);
                blend(kcutoff, rf(2600, 7400)); blend(kreso, rf(28, 58));
                blend(kaatk, rf(8, 75)); blend(karel, rf(180, 620));
                blend(krmix, rf(20, 42));
                break;
            default: // Lush Cinema Brass Swell
                blend(kengine, 2.0f); blend(kbore, 1.0f); blend(kmute, 0.0f);
                blend(kdetune, rf(28, 52)); blend(kbreath, rf(70, 86));
                blend(kshock, rf(24, 52)); blend(kfold, rf(16, 42));
                blend(kgongmix, rf(12, 36)); blend(kcutoff, rf(1400, 3400));
                blend(keatk, rf(240, 820)); blend(kedepth, rf(42, 74));
                blend(kaatk, rf(180, 560)); blend(karel, rf(720, 1800));
                blend(kchorus, rf(34, 58)); blend(krmix, rf(38, 62));
                break;
        }
        // Keep Forge switch at 0 and Volume untouched; keep BENT untouched unless already on
        target[kvolume] = cur[kvolume];
        target[kforge] = 0.0f;
        for (int i = 1; i < kBentStart; ++i) {
            set(i, target[i]);
            cur[i] = target[i];
        }
        set(kforge, 0.0f);
        lastForge_ = false;
        forgeReportIdx_ = 1;
    }

    void updateLiveScope(int frames, float rawWave, float rawBreath, float rawBlat, float rawRing) {
        if (liveQuiet_ > 0) {
            liveQuiet_ = std::max(0, liveQuiet_ - frames);
            return;
        }
        const float raw[kLiveCount] = {rawWave, rawBreath, rawBlat, rawRing};
        static const int kFrames[kLiveCount] = {25, 17, 17, 13};
        const float sm = std::min(1.0f, float(frames) / (0.045f * sr_));
        for (int k = 0; k < kLiveCount; ++k) {
            liveSmooth_[k] += (clampf(raw[k], 0.0f, 1.0f) - liveSmooth_[k]) * sm;
        }
        liveClock_ += frames;
        const int interval = std::max(512, int(sr_ * 0.095f)); // ~10.5 Hz max
        if (liveClock_ < interval) return;
        liveClock_ = 0;

        for (int k = 0; k < kLiveCount; ++k) {
            const int fr = std::min(kFrames[k] - 1, std::max(0, int(std::floor(liveSmooth_[k] * (kFrames[k] - 1) + 0.5f))));
            if (fr != liveShown_[k]) {
                liveShown_[k] = fr;
                const float normVal = float(fr) / float(kFrames[k] - 1);
                set(kLiveStart + k, normVal);
                notifyHostParameterChanged(kLiveStart + k);
            }
        }
    }

public:
    Brazz() : mpc::Plugin(makeInfo()) {
        setupBank();
        for (int i = 0; i < kMaxVoices; ++i) voices_[i].clear(i);
        fx_.clear();
        for (int k = 0; k < kLiveCount; ++k) { liveShown_[k] = -1; liveSmooth_[k] = 0.0f; }

        // Append standard MPE parameters LAST with 8 brass-focused selectable Press/Slide destinations
        mpc::MpeOptions mpeOpt;
        mpeOpt.destinations = {"Breath", "Shockwave", "Fold", "Cutoff", "Vowel", "Split", "Vibrato", "Pitch"};
        mpeOpt.pressOn = true;
        mpeOpt.pressDest = 0;    // Breath
        mpeOpt.pressDepth = 80.0f;
        mpeOpt.slideOn = true;
        mpeOpt.slideDest = 4;    // Vowel
        mpeOpt.slideDepth = 75.0f;
        enableMpe(mpeOpt);
    }

    bool formatValue(int index, float value, std::string& out) override {
        if (index >= kLiveStart && index < Count) {
            out.clear();
            return true;
        }
        if (index == kvowel) {
            static const char* const kVowels[9] = {"A", "A-E", "E", "E-I", "I", "I-O", "O", "O-U", "U"};
            const int idx = std::min(8, std::max(0, int(std::floor(value * 0.01f * 8.0f + 0.5f))));
            out = kVowels[idx];
            return true;
        }
        if (index == koctave) {
            const int oct = int(std::floor(value + 0.5f));
            char buf[16];
            std::snprintf(buf, sizeof(buf), "%+d oct", oct);
            out = buf;
            return true;
        }
        return false;
    }

    void prepare(double, int) override { reset(); }

    void reset() override { clearReq_.store(true, std::memory_order_release); }

    void process(mpc::ProcessContext& ctx) override {
        if (ctx.numOutputs < 1 || ctx.numFrames <= 0) return;

        Patch p;
        for (int i = 0; i < Count; ++i) {
            float x = get(i);
            p[i] = std::isfinite(x) ? x : param(i).def;
        }

        const float rate = (ctx.sampleRate >= 16000.0 && ctx.sampleRate <= 192000.0) ? float(ctx.sampleRate) : 44100.0f;
        if (clearReq_.exchange(false, std::memory_order_acq_rel) || sr_ != rate) {
            sr_ = rate;
            fx_.sr = sr_;
            fx_.clear();
            for (int i = 0; i < kMaxVoices; ++i) voices_[i].clear(i);
            mpeIn_.reset();
            ccMap_.reset();
            stdBend_ = stdWheel_ = stdAt_ = 0.0f;
            sustainOn_ = false;
            stackN_ = 0;
            seq_ = 0;
            volSm_ = std::pow(10.0f, p[kvolume] / 20.0f);
            lastForge_ = p[kforge] >= 0.5f;
            forgeReportIdx_ = -1;
            liveClock_ = 0;
            liveQuiet_ = int(2.0f * sr_);
            for (int k = 0; k < kLiveCount; ++k) { liveShown_[k] = -1; liveSmooth_[k] = 0.0f; }
        }

        // Handle FORGE rising edge (only after quiet window so state load/preset pick never misfires)
        const bool forgeNow = p[kforge] >= 0.5f;
        if (forgeNow != lastForge_) {
            lastForge_ = forgeNow;
            if (forgeNow && liveQuiet_ <= 0) triggerForge(p);
        }
        if (forgeReportIdx_ >= 0 && liveQuiet_ <= 0) {
            int sent = 0;
            while (forgeReportIdx_ < kBentStart && sent < 24) {
                notifyHostParameterChanged(forgeReportIdx_++);
                ++sent;
            }
            if (forgeReportIdx_ >= kBentStart) {
                notifyHostParameterChanged(kforge);
                requestDisplayUpdate();
                forgeReportIdx_ = -1;
            }
        }

        const mpc::MpeSettings ms = mpe();
        const mpc::MpePerformance perf = mpePerformance();
        mpeIn_.setSettings(ms);
        deriveCtl(p, ctx);
        MasterFx::Set fxSet = deriveFx(p);
        const float volTarget = fxSet.volume;

        int ev = 0;
        int done = 0;
        while (done < ctx.numFrames) {
            while (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset <= done) {
                handleMidi(ctx.midi[ev++], ms, perf);
            }
            int chunk = std::min(64, ctx.numFrames - done);
            if (ev < ctx.numMidiEvents) {
                chunk = std::min(chunk, std::max(1, ctx.midi[ev].sampleOffset - done));
            }
            float lBuf[64]{};
            float rBuf[64]{};
            for (int v = 0; v < kMaxVoices; ++v) {
                if (!voices_[v].active) continue;
                const VoiceExpr ex = exprForChannel(voices_[v].ch, ms, perf);
                voices_[v].render(ctl_, ex, lBuf, rBuf, chunk);
            }
            volSm_ += (volTarget - volSm_) * std::min(1.0f, float(chunk) / (0.012f * sr_));
            fxSet.volume = volSm_;
            fx_.process(lBuf, rBuf, chunk, fxSet);
            for (int i = 0; i < chunk; ++i) {
                ctx.outputs[0][done + i] = lBuf[i];
                if (ctx.numOutputs > 1) ctx.outputs[1][done + i] = rBuf[i];
            }
            done += chunk;
        }
        while (ev < ctx.numMidiEvents) handleMidi(ctx.midi[ev++], ms, perf);
        ccMap_.flush(*this);

        // Compute live scope meters from active voices & current Shock/Fold shape
        float maxBreath = 0.0f, maxBlat = 0.0f, maxRing = 0.0f;
        for (int v = 0; v < kMaxVoices; ++v) {
            if (!voices_[v].active) continue;
            maxBreath = std::max(maxBreath, voices_[v].meterBreath);
            maxBlat = std::max(maxBlat, voices_[v].meterBlat);
            maxRing = std::max(maxRing, voices_[v].meterRing);
        }
        const float waveIntensity = clampf(
            (ctl_.shock * 0.62f + ctl_.fold * 0.48f) * (0.45f + 0.55f * std::max(maxBreath, 0.35f)),
            0.0f, 1.0f);
        updateLiveScope(ctx.numFrames, waveIntensity, maxBreath, maxBlat, maxRing);
    }
};

GC_PLUGIN_ENTRY(Brazz)
