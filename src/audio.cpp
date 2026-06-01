// =============================================================
//  audio.cpp — procedural background music + spray SFX
//
//  Everything is generated sample-by-sample; there are no audio assets to ship.
//
//  Music — an uneasy ambient bed in A "Phrygian-ish" minor:
//    * a deep, slightly detuned pedal drone on A (slow beating = unease),
//    * a soft pad that drifts through dissonant chords over that pedal
//      (Am, the b2 Bb, Am, E) so a minor-2nd clash keeps rubbing,
//    * sparse, inharmonic bell pings up high, some off-key, like a far music box.
//
//  SFX — a spray-can hiss: high-passed white noise with a little sputter, faded
//    in/out by m.sprayOn. It has its own gain so it survives a quiet music slider.
// =============================================================

#include "audio.h"
#include <algorithm>
#include <cmath>

namespace {

constexpr int SAMPLE_RATE   = AUDIO_SAMPLE_RATE;
constexpr int BUFFER_FRAMES = 1024;   // frames generated per stream sub-buffer

constexpr int STEP_SAMPLES = SAMPLE_RATE / 2;   // 0.5 s per step
constexpr int NUM_STEPS    = 16;                // 4 chords x 4 steps -> 8 s loop

// Upper pad chord tones (MIDI). Over a constant low A pedal these give:
//   Am (rest) -> Bb = b2 clash (creepy) -> Am -> E with G# = leading-tone tension.
const int CHORD_TONES[4][3] = {
    { 57, 60, 64 },   // Am : A3 C4 E4
    { 58, 62, 65 },   // Bb : Bb3 D4 F4   (b2 against the A pedal)
    { 57, 60, 64 },   // Am : A3 C4 E4
    { 56, 59, 64 },   // E  : G#3 B3 E4   (G# rubs the A pedal)
};

// Sparse high bell notes (one per second). Bb5 and G#5 are the off-key, eerie ones.
const int BELL_NOTES[8] = { 81, 84, 76, 82, 81, 80, 76, 77 };  // A5 C6 E5 Bb5 A5 G#5 E5 F5

// Level-clear jingle: a bright rising major arpeggio (relief after the tense music).
const int    JINGLE_NOTES[5] = { 72, 76, 79, 84, 88 };  // C5 E5 G5 C6 E6
constexpr double JINGLE_NOTE_LEN = 0.16;                // seconds per note

inline double MidiToFreq(int midi)
{
    return 440.0 * std::pow(2.0, (midi - 69) / 12.0);
}

// Claim the first free one-shot voice (silently drops the effect if all busy).
void TriggerVoice(MusicEngine& m, int kind, float param = 0.0f)
{
    for (int v = 0; v < MusicEngine::MAX_VOICES; ++v)
    {
        if (!m.voices[v].active)
        {
            m.voices[v] = { true, kind, m.sampleIndex, param };
            return;
        }
    }
}

// Generate one mono sample and advance all synth state.
short NextSample(MusicEngine& m)
{
    const unsigned long long n = m.sampleIndex++;
    const double tSec  = static_cast<double>(n) / SAMPLE_RATE;

    const int step  = static_cast<int>((n / STEP_SAMPLES) % NUM_STEPS);
    const int chord = step / 4;                                        // 0..3

    // Slow pitch wander shared by drone + pad — nothing sits quite still.
    const double wander = 1.0 + 0.0016 * std::sin(2.0 * PI * 0.05 * tSec);

    // --- Deep pedal drone on A1, two copies detuned for a slow throb ----
    double drone = std::sin(m.dronePhase[0]) + std::sin(m.dronePhase[1]);
    drone *= 0.5;
    m.dronePhase[0] += 2.0 * PI * MidiToFreq(33) * wander          / SAMPLE_RATE;  // A1 ~55 Hz
    m.dronePhase[1] += 2.0 * PI * MidiToFreq(33) * wander * 1.006  / SAMPLE_RATE;  // detuned -> beating

    // --- Pad: three chord tones as soft sines, slowly breathing ---------
    double pad = 0.0;
    for (int k = 0; k < 3; ++k)
    {
        pad += std::sin(m.padPhase[k]);
        m.padPhase[k] += 2.0 * PI * MidiToFreq(CHORD_TONES[chord][k]) * wander / SAMPLE_RATE;
    }
    pad /= 3.0;
    const double breath = 0.70 + 0.30 * std::sin(2.0 * PI * 0.06 * tSec);

    // --- Bells: retrigger once per second, inharmonic partials ----------
    const long long bellStep = static_cast<long long>(n / (STEP_SAMPLES * 2));
    if (bellStep != m.lastBellStep)
    {
        m.lastBellStep = bellStep;
        m.bellStart    = n;
        m.bellMidi     = BELL_NOTES[bellStep % 8];
        m.bellPhase    = 0.0;                  // clean restart (amp is 0 here anyway)
    }
    const double bt     = static_cast<double>(n - m.bellStart) / SAMPLE_RATE;
    const double bellEnv = std::exp(-2.3 * bt) * (bt < 0.004 ? bt / 0.004 : 1.0);
    double bell = std::sin(m.bellPhase)
                + 0.50 * std::sin(m.bellPhase * 2.01)
                + 0.25 * std::sin(m.bellPhase * 3.76);   // metallic, slightly inharmonic
    m.bellPhase += 2.0 * PI * MidiToFreq(m.bellMidi) / SAMPLE_RATE;
    bell *= bellEnv * 0.16;

    // --- One white-noise sample, shared by every noisy effect -----------
    m.rng ^= m.rng << 13; m.rng ^= m.rng >> 17; m.rng ^= m.rng << 5;   // xorshift
    const float noise = (static_cast<int>(m.rng & 0xFFFF) - 32768) / 32768.0f;

    // Band-limited noise: drop the sub rumble, then tame the harsh top so it
    // reads as a soft, natural "shhh" instead of a bright "tss".
    m.hpState += 0.04f * (noise - m.hpState);
    float bandNoise = noise - m.hpState;            // highpass: kill rumble
    m.lpHiss  += 0.40f * (bandNoise - m.lpHiss);    // lowpass: smooth the fizz
    float soft = m.lpHiss;

    // --- Spray hiss (soft, breathy) -------------------------------------
    const float fadeRate = 1.0f / (SAMPLE_RATE * 0.030f);   // ~30 ms fade in/out
    if (m.sprayLevel < (m.sprayOn ? 1.0f : 0.0f)) m.sprayLevel = std::min(1.0f, m.sprayLevel + fadeRate);
    else                                          m.sprayLevel = std::max(0.0f, m.sprayLevel - fadeRate);

    double hiss = 0.0;
    if (m.sprayLevel > 0.0001f)
    {
        double sputter = 0.90 + 0.10 * std::sin(2.0 * PI * 18.0 * tSec);   // gentle flutter
        hiss = soft * m.sprayLevel * sputter;
    }

    // --- Eraser scrub (duller / lower than the spray) -------------------
    if (m.eraseLevel < (m.eraseOn ? 1.0f : 0.0f)) m.eraseLevel = std::min(1.0f, m.eraseLevel + fadeRate);
    else                                          m.eraseLevel = std::max(0.0f, m.eraseLevel - fadeRate);

    double scrub = 0.0;
    if (m.eraseLevel > 0.0001f)
    {
        m.lpErase += 0.12f * (bandNoise - m.lpErase);   // heavier lowpass -> muffled
        double rub = 0.6 + 0.4 * std::sin(2.0 * PI * 6.0 * tSec);   // back-and-forth scrubbing
        scrub = m.lpErase * m.eraseLevel * rub;
    }

    // --- Exit beacon heartbeat (rate + level rise with proximity) -------
    double heart = 0.0;
    if (m.exitProximity > 0.01f)
    {
        const double beatRate = 0.9 + 1.5 * m.exitProximity;   // 0.9 .. 2.4 Hz
        m.heartPhase += beatRate / SAMPLE_RATE;
        if (m.heartPhase >= 1.0) m.heartPhase -= 1.0;
        const double t1 = m.heartPhase;          // "lub" at the cycle start
        const double t2 = m.heartPhase - 0.17;   // "dub" shortly after
        if (t1 >= 0.0 && t1 < 0.18) heart += std::sin(2.0 * PI * 48.0 * t1) * std::exp(-28.0 * t1);
        if (t2 >= 0.0 && t2 < 0.18) heart += std::sin(2.0 * PI * 48.0 * t2) * std::exp(-28.0 * t2) * 0.7;
        heart *= m.exitProximity * 0.6;
    }

    // --- Sparse environmental drips / creaks (scheduled here) -----------
    if (n >= m.nextAmbient)
    {
        bool drip = (m.rng & 1u);
        float pitch = drip ? (560.0f + (m.rng % 360)) : (110.0f + (m.rng % 60));
        TriggerVoice(m, drip ? SFX_DRIP : SFX_CREAK, pitch);
        m.nextAmbient = n + SAMPLE_RATE * 4 + (m.rng % (SAMPLE_RATE * 6));   // ~4..10 s apart
    }

    // --- One-shot voices ------------------------------------------------
    double oneShots = 0.0;
    for (int v = 0; v < MusicEngine::MAX_VOICES; ++v)
    {
        SfxVoice& vc = m.voices[v];
        if (!vc.active) continue;
        if (vc.start > n) continue;   // scheduled this very sample (start = n+1); audible next sample
        const double vt = static_cast<double>(n - vc.start) / SAMPLE_RATE;

        switch (vc.kind)
        {
            case SFX_STEP:   // dull dress-shoe step: a mid "thunk" + low body + leather tap
            {
                if (vt > 0.20) { vc.active = false; break; }
                double knock = std::sin(2.0 * PI * 150.0 * vt) * std::exp(-26.0 * vt);  // hard sole
                double body  = std::sin(2.0 * PI * 72.0  * vt) * std::exp(-18.0 * vt);  // weight
                double tap   = noise * std::exp(-180.0 * vt) * 0.15;                    // contact
                oneShots += (knock * 0.55 + body * 0.45 + tap) * 0.8;
                break;
            }
            case SFX_BUMP:   // wood meeting stone: a woody knock + a gritty stone crack
            {
                if (vt > 0.26) { vc.active = false; break; }
                double wood  = (std::sin(2.0 * PI * 210.0 * vt)
                              + 0.50 * std::sin(2.0 * PI * 315.0 * vt)
                              + 0.25 * std::sin(2.0 * PI * 470.0 * vt)) * std::exp(-24.0 * vt);
                double stone = noise * std::exp(-70.0 * vt);   // sharp gritty crack
                oneShots += (wood * 0.40 + stone * 0.60) * 0.85;
                break;
            }
            case SFX_TICK:   // tiny wheel notch
            {
                if (vt > 0.03) { vc.active = false; break; }
                oneShots += std::sin(2.0 * PI * 1800.0 * vt) * std::exp(-120.0 * vt) * 0.18;
                break;
            }
            case SFX_CLICK:  // UI button blip
            {
                if (vt > 0.05) { vc.active = false; break; }
                oneShots += (std::sin(2.0 * PI * 1000.0 * vt) + 0.5 * std::sin(2.0 * PI * 2000.0 * vt))
                          * std::exp(-60.0 * vt) * 0.16;
                break;
            }
            case SFX_DRIP:   // watery plip with a quick downward chirp
            {
                if (vt > 0.35) { vc.active = false; break; }
                // pitch sweeps from param down toward 0.6*param; integrate for the phase
                double ph = 2.0 * PI * (vc.param * 0.6 * vt + vc.param * 0.4 / 25.0 * (1.0 - std::exp(-25.0 * vt)));
                oneShots += std::sin(ph) * std::exp(-9.0 * vt) * 0.22;
                break;
            }
            case SFX_CREAK:  // low wooden groan that swells in and out
            {
                if (vt > 0.60) { vc.active = false; break; }
                double vib = std::sin(2.0 * PI * 3.0 * vt);
                double tone = std::sin(2.0 * PI * vc.param * vt + 0.6 * vib);
                double env  = std::sin(PI * (vt / 0.60));   // 0 -> 1 -> 0
                oneShots += (tone * 0.5 + noise * 0.5) * env * 0.12;
                break;
            }
        }
    }

    // --- Level-clear jingle ---------------------------------------------
    double jingle = 0.0;
    if (m.jingleOn)
    {
        const double jt  = static_cast<double>(n - m.jingleStart) / SAMPLE_RATE;
        const int    idx = static_cast<int>(jt / JINGLE_NOTE_LEN);
        if (idx >= 5) { m.jingleOn = false; }
        else
        {
            if (idx != m.jingleIdx) { m.jingleIdx = idx; m.jinglePhase = 0.0; }   // clean note restart
            const double nt  = jt - idx * JINGLE_NOTE_LEN;
            const double env = std::exp(-5.0 * nt) * (nt < 0.005 ? nt / 0.005 : 1.0);
            jingle = (std::sin(m.jinglePhase) + 0.4 * std::sin(m.jinglePhase * 2.0)) * env * 0.22;
            m.jinglePhase += 2.0 * PI * MidiToFreq(JINGLE_NOTES[idx]) / SAMPLE_RATE;
        }
    }

    // --- Mix ------------------------------------------------------------
    const double fadeIn = n < static_cast<unsigned long long>(SAMPLE_RATE * 2)
                        ? static_cast<double>(n) / (SAMPLE_RATE * 2) : 1.0;

    double music = (drone * 0.26 + pad * 0.10 * breath + bell) * fadeIn;
    double sfx   = hiss * 0.32 + scrub * 0.32 + heart + oneShots + jingle;
    double out   = music * m.volume + sfx * m.sfxVolume;

    if (out >  1.0) out =  1.0;
    if (out < -1.0) out = -1.0;
    return static_cast<short>(out * 30000.0);
}

} // namespace

void InitMusic(MusicEngine& m)
{
    InitAudioDevice();
    if (!IsAudioDeviceReady())   // headless / no sound card: run silently
    {
        m.ready = false;
        return;
    }

    m.nextAmbient = SAMPLE_RATE * 5;   // first drip/creak after ~5 s

    SetAudioStreamBufferSizeDefault(BUFFER_FRAMES);
    m.stream = LoadAudioStream(SAMPLE_RATE, 16, 1);   // 44.1 kHz, 16-bit, mono
    SetAudioStreamVolume(m.stream, 1.0f);             // per-voice gains are baked in the synth
    PlayAudioStream(m.stream);
    m.ready = true;
}

void UpdateMusic(MusicEngine& m)
{
    if (!m.ready) return;

    static short buffer[BUFFER_FRAMES];
    while (IsAudioStreamProcessed(m.stream))
    {
        for (int i = 0; i < BUFFER_FRAMES; ++i)
            buffer[i] = NextSample(m);
        UpdateAudioStream(m.stream, buffer, BUFFER_FRAMES);
    }
}

void ShutdownMusic(MusicEngine& m)
{
    if (m.ready)
    {
        StopAudioStream(m.stream);
        UnloadAudioStream(m.stream);
    }
    CloseAudioDevice();
}

void TriggerFootstep(MusicEngine& m) { TriggerVoice(m, SFX_STEP); }
void TriggerBump(MusicEngine& m)     { TriggerVoice(m, SFX_BUMP); }
void TriggerTick(MusicEngine& m)     { TriggerVoice(m, SFX_TICK); }
void TriggerClick(MusicEngine& m)    { TriggerVoice(m, SFX_CLICK); }

void TriggerClear(MusicEngine& m)
{
    m.jingleOn    = true;
    m.jingleStart = m.sampleIndex;
    m.jingleIdx   = -1;
}

short AudioRenderSample(MusicEngine& m)
{
    return NextSample(m);   // same synth as the live game, no audio device needed
}
