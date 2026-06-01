// =============================================================
//  tools/audio_preview.cpp — offline sound preview generator
//
//  Bounces every game sound to a .wav using the SAME synthesis as the live
//  game (src/audio.cpp). No window and no audio device are opened, so it runs
//  fine on a headless box. Build + run it with `make audio-preview`, which also
//  converts the .wav files to .mp3 when ffmpeg is available.
//
//  Each scenario uses a fresh MusicEngine so its synth state starts clean.
// =============================================================

#include "audio.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

constexpr int SR = AUDIO_SAMPLE_RATE;

int Sec(double s) { return static_cast<int>(s * SR); }

// Minimal 16-bit mono PCM WAV writer (little-endian host assumed: x86/ARM).
void WriteWav(const std::string& path, const std::vector<short>& s)
{
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) { std::fprintf(stderr, "  ! cannot write %s\n", path.c_str()); return; }

    const uint32_t dataBytes = static_cast<uint32_t>(s.size() * sizeof(short));
    const uint32_t byteRate  = SR * sizeof(short);
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
    auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };

    std::fwrite("RIFF", 1, 4, f); u32(36 + dataBytes); std::fwrite("WAVE", 1, 4, f);
    std::fwrite("fmt ", 1, 4, f); u32(16); u16(1); u16(1);     // PCM, mono
    u32(SR); u32(byteRate); u16(sizeof(short)); u16(16);       // rate, byte rate, align, bits
    std::fwrite("data", 1, 4, f); u32(dataBytes);
    std::fwrite(s.data(), sizeof(short), s.size(), f);
    std::fclose(f);

    std::printf("  %-26s %5.1f s\n", path.c_str(), static_cast<double>(s.size()) / SR);
}

// Render `seconds` of audio, calling `tick(i, m)` before each sample so a
// scenario can flip flags / fire triggers at the right times.
template <typename Fn>
std::vector<short> Render(MusicEngine& m, double seconds, Fn tick)
{
    const int n = Sec(seconds);
    std::vector<short> out;
    out.reserve(n);
    for (int i = 0; i < n; ++i)
    {
        tick(i, m);
        out.push_back(AudioRenderSample(m));
    }
    return out;
}

// Fire a one-shot once, the first frame at/after time `at` (in seconds).
struct Schedule
{
    std::vector<double> times;
    size_t next = 0;
    bool due(int i) {
        if (next < times.size() && i >= Sec(times[next])) { ++next; return true; }
        return false;
    }
};

} // namespace

int main(int argc, char** argv)
{
    const std::string dir = (argc > 1) ? argv[1] : "audio-preview";
    std::printf("Rendering sound previews into %s/\n", dir.c_str());

    // 01 — music bed only (two full 8 s loops); effects muted.
    {
        MusicEngine m; m.volume = 1.0f; m.sfxVolume = 0.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        WriteWav(dir + "/01_music.wav", Render(m, 16.0, [](int, MusicEngine&){}));
    }

    // 02 — spray hiss: held for 2 s, then released so you hear the tail.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        WriteWav(dir + "/02_spray.wav", Render(m, 2.6, [](int i, MusicEngine& e){ e.sprayOn = i < Sec(2.0); }));
    }

    // 03 — eraser scrub.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        WriteWav(dir + "/03_eraser.wav", Render(m, 2.6, [](int i, MusicEngine& e){ e.eraseOn = i < Sec(2.0); }));
    }

    // 04 — heavy footsteps at a slow, deliberate cadence.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        Schedule s{ { 0.2, 0.75, 1.3, 1.85, 2.4, 2.95 } };
        WriteWav(dir + "/04_footsteps.wav", Render(m, 3.6, [&](int i, MusicEngine& e){ if (s.due(i)) TriggerFootstep(e); }));
    }

    // 05 — wall bumps.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        Schedule s{ { 0.2, 1.0, 1.8 } };
        WriteWav(dir + "/05_wallbump.wav", Render(m, 2.4, [&](int i, MusicEngine& e){ if (s.due(i)) TriggerBump(e); }));
    }

    // 06 — exit heartbeat, proximity ramping far -> right on top of the exit.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        const double dur = 9.0;
        WriteWav(dir + "/06_heartbeat.wav", Render(m, dur, [&](int i, MusicEngine& e){
            e.exitProximity = 0.25f + 0.75f * (static_cast<float>(i) / Sec(dur));
        }));
    }

    // 07 — mouse-wheel ticks.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        Schedule s{ { 0.15, 0.45, 0.75, 1.05, 1.35 } };
        WriteWav(dir + "/07_wheel_tick.wav", Render(m, 1.8, [&](int i, MusicEngine& e){ if (s.due(i)) TriggerTick(e); }));
    }

    // 08 — UI click.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        Schedule s{ { 0.15, 0.6, 1.05 } };
        WriteWav(dir + "/08_ui_click.wav", Render(m, 1.5, [&](int i, MusicEngine& e){ if (s.due(i)) TriggerClick(e); }));
    }

    // 09 — environmental drips / creaks (let the natural scheduler fire them).
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1;
        WriteWav(dir + "/09_ambient.wav", Render(m, 26.0, [](int, MusicEngine&){}));
    }

    // 10 — level-clear jingle.
    {
        MusicEngine m; m.volume = 0.0f; m.sfxVolume = 1.0f; m.nextAmbient = (unsigned long long)SR * 1000;
        Schedule s{ { 0.1 } };
        WriteWav(dir + "/10_clear_jingle.wav", Render(m, 1.6, [&](int i, MusicEngine& e){ if (s.due(i)) TriggerClear(e); }));
    }

    // 11 — everything together: music + walking, a spray, an approaching exit, then escape.
    {
        MusicEngine m; m.volume = 0.5f; m.sfxVolume = 0.8f; m.nextAmbient = (unsigned long long)SR * 3;
        Schedule steps{ { 0.5, 1.1, 1.7, 2.3, 2.9, 7.5, 8.1, 8.7, 9.3 } };
        Schedule clear{ { 13.5 } };
        const double dur = 15.0;
        WriteWav(dir + "/11_demo_mix.wav", Render(m, dur, [&](int i, MusicEngine& e){
            double t = static_cast<double>(i) / SR;
            if (steps.due(i)) TriggerFootstep(e);
            if (clear.due(i)) TriggerClear(e);
            e.sprayOn = (t > 4.0 && t < 6.0);                 // a spray burst mid-way
            e.exitProximity = (t > 6.5) ? static_cast<float>((t - 6.5) / 6.0) : 0.0f;  // closing in
            if (e.exitProximity > 1.0f) e.exitProximity = 1.0f;
        }));
    }

    std::printf("Done.\n");
    return 0;
}
