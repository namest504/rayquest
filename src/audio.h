#ifndef AUDIO_H
#define AUDIO_H

// =============================================================
//  audio.h — background music + sound effects (procedural, no asset files)
//
//  Everything is synthesised on the fly into a single raylib AudioStream:
//   - an uneasy, slightly scary ambient bed (deep detuned pedal + dissonant
//     Phrygian pad + sparse dissonant bell pings) with occasional drips/creaks,
//   - a spray-can hiss and a duller eraser scrub that fade in/out while held,
//   - a heartbeat that quickens and swells as the exit gets near (exitProximity),
//   - one-shot effects: heavy footsteps, wall bumps, wheel ticks, UI clicks,
//     and the level-clear jingle.
//
//  Music loudness follows Settings::musicVolume; every effect follows
//  Settings::sfxVolume, so the two can be balanced independently.
// =============================================================

#include "raylib.h"

// Synthesis sample rate (Hz). Exposed so the offline preview tool matches the game.
constexpr int AUDIO_SAMPLE_RATE = 44100;

// One-shot effect voices.
enum SfxKind { SFX_STEP = 0, SFX_BUMP, SFX_TICK, SFX_CLICK, SFX_DRIP, SFX_CREAK };

struct SfxVoice
{
    bool               active = false;
    int                kind   = SFX_STEP;
    unsigned long long start  = 0;     // sampleIndex when it began
    float              param  = 0.0f;  // kind-specific (e.g. drip pitch)
};

struct MusicEngine
{
    AudioStream stream;
    bool   ready         = false;
    float  volume        = 0.20f;   // 0.0 .. 1.0 — Settings::musicVolume (music only)
    float  sfxVolume     = 0.20f;   // 0.0 .. 1.0 — Settings::sfxVolume (all effects)
    bool   sprayOn       = false;   // set true by the game while the spray button is held
    bool   eraseOn       = false;   // set true while the erase button is held
    float  exitProximity = 0.0f;    // 0 (far / no line of sight) .. 1 (right on top of the exit)

    // --- Synth state (kept across buffers so oscillators stay phase-continuous) ---
    unsigned long long sampleIndex = 0;
    double dronePhase[2] = { 0.0, 0.0 };   // deep detuned pedal tone
    double padPhase[3]   = { 0.0, 0.0, 0.0 };
    double bellPhase     = 0.0;
    double heartPhase    = 0.0;            // 0..1 heartbeat cycle position

    // Bell retrigger bookkeeping
    unsigned long long bellStart = 0;
    long long          lastBellStep = -1;
    int                bellMidi = 0;

    // Spray hiss / eraser scrub (band-limited noise; filter states kept between samples)
    float        sprayLevel = 0.0f;   // smoothed 0..1 envelope toward sprayOn
    float        eraseLevel = 0.0f;   // smoothed 0..1 envelope toward eraseOn
    float        hpState    = 0.0f;   // highpass state (removes sub rumble)
    float        lpHiss     = 0.0f;   // lowpass state (tames harsh top -> soft "shh")
    float        lpErase    = 0.0f;   // lowpass state for the duller eraser scrub
    unsigned int rng        = 2463534242u;  // xorshift noise generator

    // Sparse environmental drips / creaks
    unsigned long long nextAmbient = 0;

    // One-shot voices
    static const int   MAX_VOICES = 12;
    SfxVoice           voices[MAX_VOICES];

    // Level-clear jingle
    bool               jingleOn    = false;
    unsigned long long jingleStart = 0;
    int                jingleIdx   = -1;
    double             jinglePhase = 0.0;
};

// Open the audio device and start the stream. Safe to call once at startup.
void InitMusic(MusicEngine& m);

// Feed any drained stream buffers with freshly generated audio. Call every frame.
// Reads m.volume / m.sfxVolume / m.sprayOn / m.exitProximity live.
void UpdateMusic(MusicEngine& m);

// Stop the stream and close the audio device.
void ShutdownMusic(MusicEngine& m);

// One-shot triggers (call from game logic; cheap, just claim a voice / set a flag).
void TriggerFootstep(MusicEngine& m);
void TriggerBump(MusicEngine& m);
void TriggerTick(MusicEngine& m);    // mouse-wheel spread notch
void TriggerClick(MusicEngine& m);   // settings UI click
void TriggerClear(MusicEngine& m);

// Offline rendering: produce one mono 16-bit sample and advance state.
// Lets tools/audio_preview.cpp bounce the sounds to files without an audio device.
short AudioRenderSample(MusicEngine& m);

#endif // AUDIO_H
