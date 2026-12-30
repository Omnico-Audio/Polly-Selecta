// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "Kit.h"
#include <cmath>
#include <initializer_list>

namespace polly
{
using V = std::vector<float>;
static constexpr double kPi = 3.14159265358979323846;
static constexpr double SR = kKitRate;
static V buf (double sec) { return V ((size_t) std::llround (sec * SR)); }
static double env (double t, double a, double d) { return t < a ? t / a : std::exp (-(t - a) / d); }
static V norm (V x, double peak) { double m = 0; for (float v : x) m = std::max (m, (double) std::abs (v)); if (m > 0) for (auto& v : x) v = (float) (v * (peak / m)); return x; }
enum class F { LP, HP, BP };
static V biquad (V x, F type, double f, double q)
{
    const double w = 2 * kPi * f / SR, cs = std::cos (w), al = std::sin (w) / (2 * q);
    double b0, b1, b2;
    if (type == F::LP) { b0 = (1 - cs) / 2; b1 = 1 - cs; b2 = b0; } else if (type == F::HP) { b0 = (1 + cs) / 2; b1 = -(1 + cs); b2 = b0; } else { b0 = al; b1 = 0; b2 = -al; }
    const double a0 = 1 + al, a1 = -2 * cs, a2 = 1 - al;
    double x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    for (auto& s : x) { const double y = (b0 * s + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0; x2 = x1; x1 = s; y2 = y1; y1 = y; s = (float) y; }
    return x;
}
static V sweep (double sec, double f0, double f1, double tau, double dec, bool tri = false)
{
    V x = buf (sec); double ph = 0;
    for (size_t i = 0; i < x.size(); ++i)
    {
        const double t = (double) i / SR; ph += 2 * kPi * (f1 + (f0 - f1) * std::exp (-t / tau)) / SR;
        x[i] = (float) ((tri ? 2 / kPi * std::asin (std::sin (ph)) : std::sin (ph)) * env (t, 0.001, dec));
    }
    return x;
}
static V noise (double sec, uint32_t seed, double a, double d)
{
    V x = buf (sec); uint32_t s = seed;
    for (size_t i = 0; i < x.size(); ++i) { s = s * 1664525u + 1013904223u; x[i] = (float) ((s / 4294967296.0 * 2 - 1) * env ((double) i / SR, a, d)); }
    return x;
}
static V mix (std::initializer_list<std::pair<V, double>> parts)
{
    size_t n = 0; for (auto& p : parts) n = std::max (n, p.first.size());
    V x (n); for (auto& [p, g] : parts) for (size_t i = 0; i < p.size(); ++i) x[i] = (float) (x[i] + p[i] * g);
    return x;
}
static V partials (double sec, double f, std::vector<double> r, std::vector<double> d, std::vector<double> a)
{
    V x = buf (sec);
    for (size_t i = 0; i < x.size(); ++i) { const double t = (double) i / SR; double v = 0; for (size_t k = 0; k < r.size(); ++k) v += std::sin (2 * kPi * f * r[k] * t) * a[k] * env (t, 0.0015, d[k]); x[i] = (float) v; }
    return x;
}
const KitSound& kitSound (int i)
{
    using R = selecta::Role;
    static const KitSound s[kNumKitSounds] { { "kick", "Kick", R::Kick }, { "snare", "Snare", R::Snare }, { "clap", "Clap", R::Clap }, { "chat", "Closed hat", R::ClosedHat }, { "ohat", "Open hat", R::OpenHat },
        { "clave", "Clave", R::Rim }, { "shaker", "Shaker", R::Shaker }, { "congahi", "Conga high", R::Perc }, { "congalo", "Conga low", R::Perc }, { "bell", "Bell (gankogui)", R::Perc }, { "agogo", "Low bell", R::Perc },
        { "tom", "Tom", R::Tom }, { "belltone", "Bell tone (C5)", R::Texture }, { "kalimba", "Kalimba (A4)", R::Texture }, { "click", "Click", R::Perc }, { "sub", "Sub tone (C2)", R::Texture }, { "ride", "Ride", R::Cymbal }, { "crash", "Crash", R::Cymbal } };
    return s[(size_t) std::clamp (i, 0, kNumKitSounds - 1)];
}
static V make (int i)
{
    switch (i)
    {
        case 0:  return norm (mix ({ { sweep (0.7, 160, 46, 0.035, 0.28), 1 }, { biquad (noise (0.02, 1, 0.0005, 0.003), F::LP, 3000, 0.7), 0.3 } }), 0.95);
        case 1:  return norm (mix ({ { sweep (0.3, 240, 180, 0.02, 0.06, true), 0.6 }, { biquad (noise (0.35, 2, 0.001, 0.09), F::BP, 2400, 0.6), 1 } }), 0.85);
        case 2:  { V x = noise (0.4, 3, 0.001, 0.12); for (size_t k = 0; k < x.size(); ++k) { const double t = (double) k / SR; if (t < 0.03) x[k] = (float) (x[k] * std::exp (-std::fmod (t, 0.01) / 0.0025)); } return norm (biquad (x, F::BP, 1300, 0.9), 0.85); }
        case 3:  return norm (biquad (biquad (noise (0.12, 4, 0.0005, 0.025), F::HP, 7000, 0.7), F::HP, 7000, 0.7), 0.6);
        case 4:  return norm (biquad (biquad (noise (0.6, 5, 0.001, 0.22), F::HP, 6500, 0.7), F::HP, 6500, 0.7), 0.55);
        case 5:  return norm (partials (0.15, 2500, { 1, 1.47 }, { 0.03, 0.02 }, { 1, 0.4 }), 0.75);
        case 6:  return norm (biquad (noise (0.16, 6, 0.018, 0.045), F::BP, 5200, 1.2), 0.5);
        case 7:  return norm (mix ({ { sweep (0.4, 380, 330, 0.01, 0.13), 1 }, { biquad (noise (0.02, 7, 0.0005, 0.004), F::BP, 2000, 1), 0.3 } }), 0.8);
        case 8:  return norm (mix ({ { sweep (0.5, 250, 205, 0.012, 0.18), 1 }, { biquad (noise (0.02, 8, 0.0005, 0.004), F::BP, 1500, 1), 0.3 } }), 0.85);
        case 9:  return norm (partials (0.9, 760, { 1, 2.4, 3.93, 5.2 }, { 0.35, 0.22, 0.12, 0.08 }, { 1, 0.5, 0.35, 0.15 }), 0.7);
        case 10: return norm (partials (0.7, 540, { 1, 1.48, 2.7 }, { 0.25, 0.18, 0.1 }, { 1, 0.55, 0.3 }), 0.7);
        case 11: return norm (sweep (0.7, 150, 95, 0.05, 0.22), 0.85);
        case 12: return norm (partials (2.5, 523.25, { 1, 2.76, 5.4, 8.93 }, { 0.9, 0.45, 0.22, 0.1 }, { 1, 0.4, 0.2, 0.08 }), 0.6);
        case 13: return norm (partials (1.4, 440, { 1, 5.9, 3.0 }, { 0.55, 0.03, 0.12 }, { 1, 0.35, 0.12 }), 0.65);
        case 14: return norm (partials (0.05, 1500, { 1, 2.2 }, { 0.008, 0.004 }, { 1, 0.5 }), 0.6);
        case 15: return norm (partials (1.2, 65.41, { 1, 2 }, { 0.4, 0.15 }, { 1, 0.25 }), 0.9);
        case 16: return norm (mix ({ { biquad (noise (1.2, 9, 0.001, 0.45), F::BP, 5200, 1.4), 1 }, { partials (1.2, 3150, { 1, 1.34 }, { 0.5, 0.3 }, { 0.25, 0.15 }), 0.6 } }), 0.45);
        default: return norm (biquad (noise (1.8, 10, 0.002, 0.7), F::HP, 3200, 0.7), 0.5);
    }
}
V renderKitSound (int i)
{
    V x = make (i);
    const size_t n = std::min<size_t> (x.size(), (size_t) std::llround (8 * SR / 1000));
    for (size_t k = 0; k < n; ++k) x[x.size() - 1 - k] = (float) (x[x.size() - 1 - k] * ((double) k / (double) n));
    return x;
}
} // namespace polly
