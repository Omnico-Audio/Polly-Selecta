// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// Sample playback: pitch, level, pan, decay and a low-pass filter per hit, as in the prototype.
#include <array>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace polly
{
struct SoundData
{
    std::string name;
    std::vector<float> l, r;     // r is empty for mono
    double rate = 44100;
    int frames() const { return (int) l.size(); }
};
using SoundPtr = std::shared_ptr<const SoundData>;

struct Hit3 { float gain = 1, pan = 0, semitones = 0, decay = 1, cutoff = 1; };

/** A fixed pool. The owner keeps another reference to every sound for as long as anyone else does, so a voice letting go
    of one never frees memory on the audio thread. */
class Voices
{
public:
    static constexpr int kMax = 64;
    void prepare (double sampleRate) { sr = sampleRate; for (auto& v : pool) v.on = false; }
    void start (int lane, const SoundPtr& s, int delay, const Hit3& h)
    {
        if (s == nullptr || s->frames() < 2) return;
        Voice* v = &pool[0];
        for (auto& x : pool) { if (! x.on) { v = &x; break; } if (x.age > v->age) v = &x; }   // all busy: take the oldest
        *v = {}; v->on = true; v->lane = lane; v->sound = s; v->delay = delay;
        v->inc = s->rate / sr * std::pow (2.0, h.semitones / 12.0);
        const float a = (h.pan + 1) * 0.25f * 3.14159265f;
        if (s->r.empty()) { v->gl = h.gain * std::cos (a); v->gr = h.gain * std::sin (a); }            // equal power, like Web Audio's panner
        else { v->gl = h.gain * std::min (1.f, 1 - h.pan); v->gr = h.gain * std::min (1.f, 1 + h.pan); }
        if (h.decay < 0.999f)
        {
            const double secs = std::max (0.02, s->frames() / (v->inc * sr) * h.decay);
            v->holdFor = (int64_t) (0.003 * sr); v->envMul = std::pow (0.0008 / std::max (0.001f, 1.f), 1.0 / std::max (1.0, (secs - 0.003) * sr)); v->stopAt = (int64_t) ((secs + 0.02) * sr);
        }
        if (h.cutoff < 0.995f)
        {
            const double f = std::min (sr * 0.45, 120 * std::pow (166.0, (double) h.cutoff)), w = 2 * 3.14159265358979 * f / sr, cs = std::cos (w), al = std::sin (w) / 1.4, a0 = 1 + al;
            v->filtered = true; v->b0 = (float) ((1 - cs) / 2 / a0); v->a1 = (float) (-2 * cs / a0); v->a2 = (float) ((1 - al) / a0);
        }
    }
    /** Adds the voices of each lane through its own gain, which glides from `from` to `to` over the block. */
    template <typename OutFor> void render (int n, const float* from, const float* to, OutFor&& outFor)
    {
        for (auto& v : pool)
        {
            if (! v.on) continue;
            float* L; float* R; outFor (v.lane, L, R);
            const auto& d = *v.sound; const int last = d.frames() - 1;
            const float g0 = from[v.lane], dg = (to[v.lane] - g0) / (float) std::max (1, n);
            for (int i = v.delay; i < n; ++i, ++v.age)
            {
                const int k = (int) v.pos;
                if (k >= last || (v.stopAt > 0 && v.age >= v.stopAt)) { v.on = false; break; }
                const float t = (float) (v.pos - k), g = (g0 + dg * (float) i) * (float) v.env;
                float a = read (d.l, k, t, last), b = d.r.empty() ? a : read (d.r, k, t, last);
                if (v.filtered) { a = v.lp (a, 0); b = d.r.empty() ? a : v.lp (b, 1); }
                L[i] += a * g * v.gl; R[i] += b * g * v.gr;
                v.pos += v.inc;
                if (v.stopAt > 0 && v.age > v.holdFor) v.env *= v.envMul;
            }
            v.delay = 0;
            if (! v.on) v.sound.reset();
        }
    }
    int active() const { int n = 0; for (auto& v : pool) n += v.on; return n; }
    void stopAll() { for (auto& v : pool) { v.on = false; v.sound.reset(); } }
private:
    static float read (const std::vector<float>& x, int k, float t, int last)
    {
        const float a = x[(size_t) std::max (0, k - 1)], b = x[(size_t) k], c = x[(size_t) k + 1], d = x[(size_t) std::min (last, k + 2)];
        return b + 0.5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));   // Catmull-Rom
    }
    struct Voice
    {
        bool on = false, filtered = false; int lane = 0, delay = 0; int64_t age = 0, holdFor = 0, stopAt = 0;
        SoundPtr sound; double pos = 0, inc = 1, env = 1, envMul = 1; float gl = 0, gr = 0, b0 = 1, a1 = 0, a2 = 0;
        float z1[2] {}, z2[2] {};
        float lp (float x, int c) { const float y = b0 * x + z1[c]; z1[c] = 2 * b0 * x - a1 * y + z2[c]; z2[c] = b0 * x - a2 * y; return y; }
    };
    std::array<Voice, kMax> pool {};
    double sr = 44100;
};
} // namespace polly
