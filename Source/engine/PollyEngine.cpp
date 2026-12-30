// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "PollyEngine.h"
#include <numeric>
#include <regex>

namespace polly
{
using selecta::PhraseLock;
static double mod (double a, double n) { return std::fmod (std::fmod (a, n) + n, n); }
static int64_t imod (int64_t a, int64_t n) { return ((a % n) + n) % n; }

std::vector<int> parseGroups (const std::string& s)
{
    std::vector<int> v; int n = 0; bool in = false;
    for (char ch : s + " ")
        if (ch >= '0' && ch <= '9') { n = std::min (9999, n * 10 + (ch - '0')); in = true; }
        else if (in) { if (n > 0) v.push_back (n); n = 0; in = false; }
    return v;
}

void Lane::prepare()
{
    len = std::clamp (len, 1, kMaxSteps); div = std::clamp (div, 1, 16);
    spanBeats = std::isfinite (spanBeats) && spanBeats > 0 ? std::min (spanBeats, 256.0) : 4;
    spanSec = std::isfinite (spanSec) ? std::clamp (spanSec, 0.0, 600.0) : 0;
    tempo = std::isfinite (tempo) && tempo > 0 ? std::clamp (tempo, 0.05, 8.0) : 1;
    frameBars = std::clamp (frameBars, 1, 64); rotateEvery = std::max (1, rotateEvery);
    std::stable_sort (tempoMap.begin(), tempoMap.end(), [] (auto& a, auto& b) { return a.bar < b.bar; });
    if (tempoMap.size() > (size_t) kMaxTempoMap) tempoMap.resize (kMaxTempoMap);
    for (auto& t : tempoMap) t.m = std::clamp (t.m, 0.05, 8.0);
    hasHits = false;
    for (auto& s : pattern) { s.sub = std::clamp<uint8_t> (s.sub, 1, kMaxSub); s.span = std::clamp<uint8_t> (s.span, 1, 8); for (auto& n : s.nest) n = std::min<uint8_t> (n, 9); }
    for (int i = 0; i < kMaxSteps; ++i)
    {
        covered[(size_t) i] = false;
        if (i >= len) continue;
        if (pattern[(size_t) i].v) hasHits = true;
        for (int k = 1; k < 8 && k < len; ++k)
            if (const auto& p = pattern[(size_t) imod (i - k, len)]; p.v && p.span > k) { covered[(size_t) i] = true; break; }
    }
    groupStart.fill (false);
    int at = 0;
    for (int n : parseGroups (groups.empty() ? chain : groups)) { if (at < kMaxSteps) groupStart[(size_t) at] = true; at += n; }
}

double stepDur (const Lane& l, double bpm)
{
    if (l.spanSec > 0) return l.spanSec * bpm / 60 / l.len;
    if (l.mode == Mode::Span) return l.spanBeats / l.len;
    return 1.0 / l.div;
}
double cycleLen (const Lane& l, double bpm) { return stepDur (l, bpm) * l.len; }

void stepOffsets (const Lane& l, double bpm, std::array<double, kMaxSteps>& out)
{
    static constexpr int map[] { 0, 2, 3 };   // 12/8 pulse within a beat to 16th within a beat (the son clave mapping)
    const double d = stepDur (l, bpm), C = d * l.len;
    const bool morph = l.morphOn && l.len == 12;
    for (int s = 0; s < l.len; ++s)
    {
        double o = s * d;
        if (morph) o = ((1 - l.morphAmt) * (s * 16.0 / 12) + l.morphAmt * (4 * (s / 3) + map[s % 3])) / 16 * C;
        else if (l.swing != 0 && l.mode == Mode::Grid && ! (l.spanSec > 0) && s % 2 == 1) o += l.swing * d;
        out[(size_t) s] = o;
    }
}
bool isFramed (const Lane& l) { return l.reset != Reset::Free && l.frameBars > 0 && l.tempoMap.empty(); }

Clock::Clock (const Lane& l)
{
    double m = l.tempo > 0 ? l.tempo : 1;
    const double l0 = l.offsetBeats;
    if (! l.tempoMap.empty() && l.tempoMap[0].bar <= 0) m = l.tempoMap[0].m;
    segs[(size_t) n++] = { -1e12, l0 - 1e12 * m, m };
    segs[(size_t) n++] = { 0, l0, m };
    for (const auto& t : l.tempoMap)
    {
        if (t.bar <= 0 || n >= (int) segs.size()) continue;
        const auto& p = segs[(size_t) n - 1]; const double bs = t.bar * 4;
        segs[(size_t) n] = { bs, p.l0 + (bs - p.b0) * p.m, t.m }; ++n;
    }
}
double Clock::fwd (double b) const { int k = n - 1; while (k > 0 && segs[(size_t) k].b0 > b) --k; if (k == 0) k = 1; const auto& s = segs[(size_t) k]; return s.l0 + (b - s.b0) * s.m; }
double Clock::inv (double x) const { int k = n - 1; while (k > 0 && segs[(size_t) k].l0 > x) --k; if (k == 0) k = 1; const auto& s = segs[(size_t) k]; return s.b0 + (x - s.l0) / s.m; }
double Clock::rate (double b) const { int k = n - 1; while (k > 0 && segs[(size_t) k].b0 > b) --k; return segs[(size_t) k].m; }

int patternIndex (const Lane& l, int s, int64_t c, int cadenceShift)
{
    const int64_t shift = l.rotateAmt ? l.rotateAmt * selecta::floorDiv (c, std::max (1, l.rotateEvery)) : 0;
    return (int) imod (s + shift + cadenceShift, l.len);
}

int stepHits (const Step& st, double d, std::array<StepHit, kMaxStepHits>& out)
{
    const int span = std::max<int> (1, st.span), n = std::clamp<int> (st.sub, 1, kMaxSub);
    const double part = span * d / n;
    int k = 0;
    for (int j = 0; j < n; ++j)
        for (int m = std::clamp<int> (st.nest[(size_t) j], 1, 9), i = 0; i < m; ++i)
        {
            out[(size_t) k] = { j * part + i * part / m, j, i, k, 0 }; ++k;
        }
    for (int i = 0; i < k; ++i) out[(size_t) i].n = k;
    return k;
}

void forEachEvent (const Lane& l, double b1, double b2, double bpm, bool withSubs, void* ctx, void (*fn) (void*, const Event&))
{
    if (! (b1 < b2)) return;
    const double msBeats = withSubs ? l.msOffset / 1000 * bpm / 60 : 0;   // the lane plays early or late by a fixed time
    b1 -= msBeats; b2 -= msBeats;
    const double d = stepDur (l, bpm), C = d * l.len;
    std::array<double, kMaxSteps> offs; stepOffsets (l, bpm, offs);
    std::array<StepHit, kMaxStepHits> hits;
    const bool swung = l.swing != 0 && l.mode == Mode::Grid && ! (l.spanSec > 0) && ! (l.morphOn && l.len == 12);

    const auto gen = [&] (double l1, double l2, auto&& inv, double rate, double FL /* <0 = no frame */)
    {
        const int64_t cA = (int64_t) std::floor ((l1 - 9 * d) / C), cB = (int64_t) std::floor ((l2 + d) / C);
        int64_t cadenceCycle = -1; int cadenceShift = 0;
        if (FL >= 0 && l.reset == Reset::Cadence)
        {
            const double full = std::floor (FL / C + kEps), rem = FL - full * C;
            if (rem > kEps)
            {
                cadenceCycle = (int64_t) full;
                int R = 0; for (int s = 0; s < l.len; ++s) if (offs[(size_t) s] < rem - kEps) ++R;
                cadenceShift = l.len - R;   // play the ending, so it lands on the frame line
            }
        }
        const auto inWin = [&] (double x) { return x >= l1 - 1e-9 && x < l2 - 1e-9 && (FL < 0 || x < FL - kEps); };
        for (int64_t c = cA; c <= cB; ++c)
            for (int s = 0; s < l.len; ++s)
            {
                const double lt = (double) c * C + offs[(size_t) s];
                if (FL >= 0 && (lt < -kEps || lt >= FL - kEps)) continue;
                if (lt > l2 + d || lt < l1 - 9 * d) continue;
                const int idx = patternIndex (l, s, c, c == cadenceCycle ? cadenceShift : 0);
                const auto& st = l.pattern[(size_t) idx];
                const bool cov = l.covered[(size_t) idx];
                const double swing = swung ? offs[(size_t) s] - s * d : 0;
                if (! withSubs) { if (inWin (lt)) { const Event e { inv (lt), lt, swing / rate, s, idx, c, 0, 1, 0, 0, s == 0, cov }; fn (ctx, e); } continue; }
                const bool on = st.v && ! cov;
                int n = 1; hits[0] = {};
                if (on) n = stepHits (st, d, hits);
                const double nud = on ? (double) st.nudge * d : 0;
                for (int i = 0; i < n; ++i)
                {
                    const auto& h = hits[(size_t) i]; const double ls = lt + nud + h.o;
                    if (! inWin (ls)) continue;
                    const Event e { inv (ls) + msBeats, ls, (nud + swing) / rate + msBeats, s, idx, c, h.j, h.n, h.part, h.sub, s == 0 && h.j == 0, cov };
                    fn (ctx, e);
                }
            }
    };
    if (isFramed (l))
    {
        const double FB = l.frameBars * 4, m = l.tempo;
        for (double k = std::floor (b1 / FB); k * FB < b2; ++k)
        {
            const double fs = k * FB, lb1 = std::max (b1, fs) - fs, lb2 = std::min (b2, fs + FB) - fs;
            if (lb2 > lb1) gen (lb1 * m, lb2 * m, [&] (double x) { return fs + x / m; }, m, FB * m);
        }
    }
    else
    {
        const Clock ck (l);
        gen (ck.fwd (b1), ck.fwd (b2), [&] (double x) { return ck.inv (x); }, ck.rate (b1), -1);
    }
}
std::vector<Event> laneEvents (const Lane& l, double b1, double b2, double bpm, bool withSubs)
{
    std::vector<Event> v; forEachEvent (l, b1, b2, bpm, withSubs, [&] (const Event& e) { v.push_back (e); });
    std::stable_sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.b < b.b; });
    return v;
}

double hash01 (int32_t a, int32_t b, int32_t c)
{
    // JavaScript's `x * big` goes through a double and wraps to 32 bits, which is what these products do too
    const auto wrap = [] (int64_t v) { return (uint32_t) (uint64_t) v; };
    uint32_t h = 2166136261u ^ wrap ((int64_t) a * 374761393) ^ wrap ((int64_t) b * 668265263) ^ wrap ((int64_t) c * 2246822519ll);
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return h / 4294967296.0;
}
float hitVelocity (const Lane& l, const Event& e)
{
    const auto& st = l.pattern[(size_t) e.idx];
    double v = st.vel >= 0 ? st.vel : (st.v == 2 ? 1.0 : 0.72);
    if (st.v == 2 && st.vel >= 0) v = std::max (v, 0.9);
    if (l.groupStart[(size_t) e.idx]) v = std::min (1.0, v + 0.25);
    if (e.n > 1) v *= 1 - 0.25 * ((double) e.j / e.n);
    if (e.sub) v *= 0.85;
    return (float) v;
}

// ---- Phrase Lock ------------------------------------------------------------------------------------------------
double lockCycleTicks (const Lane& l, double bpm)
{
    return isFramed (l) || ! l.tempoMap.empty() ? 0.0 : cycleLen (l, bpm) / l.tempo * selecta::kPPQ;
}
const PhraseLock& noLock() { static const PhraseLock p = [] { PhraseLock q; q.bars = 0; return q; }(); return p; }

static double freePosition (const Lane& l, double b)
{
    if (isFramed (l)) { const double FB = l.frameBars * 4; return (b - std::floor ((b + kEps) / FB) * FB) * l.tempo; }
    return Clock (l).fwd (b);
}
double lanePosition (const Lane& l, const PhraseLock& lock, double b, double bpm)
{
    if (! lock.on() || l.drift) return freePosition (l, b);
    const double local = lock.localPosition<double> (b * selecta::kPPQ + 1e-6, lockCycleTicks (l, bpm)) / selecta::kPPQ;
    const bool plain = l.tempoMap.empty() && ! isFramed (l);
    return freePosition (l, local) - (plain ? l.offsetBeats : 0);
}

// ---- Forecast ---------------------------------------------------------------------------------------------------
int64_t superMult (const Lane& l)
{
    if (! l.rotateAmt || isFramed (l)) return 1;
    const int64_t a = imod (l.rotateAmt, l.len);
    return a == 0 ? 1 : (int64_t) std::max (1, l.rotateEvery) * l.len / std::gcd (a, (int64_t) l.len);
}
bool isCycleStart (const Lane& l, double b, double bpm, const PhraseLock& lock)
{
    const double C = cycleLen (l, bpm) * (double) superMult (l);
    double x;
    if (lock.on() && ! l.drift)
    {
        const double P = lock.bars * 4.0, o = (double) lock.origin / selecta::kPPQ, local = b - o - std::floor ((b - o + kEps) / P) * P;
        if (std::abs (local) < kEps) return true;                                // the phrase line
        if (local * selecta::kPPQ >= lock.seam<double> (lockCycleTicks (l, bpm)) - 1e-6) return false; // inside a cadence's ending
        x = freePosition (l, local) - (l.tempoMap.empty() && ! isFramed (l) ? l.offsetBeats : 0);
    }
    else x = freePosition (l, b);
    const double f = x / C;
    return std::abs (f - std::round (f)) * C < 1e-6;
}
static void freeStarts (const Lane& l, double b1, double b2, double bpm, bool dropOffset, double shift, std::vector<double>& out)
{
    const double C = cycleLen (l, bpm) * (double) superMult (l);
    if (isFramed (l))
    {
        const double FB = l.frameBars * 4, m = l.tempo;
        for (double k = std::floor (b1 / FB); k * FB < b2; ++k)
            for (double c = 0; c * C < FB * m - kEps; ++c)
                if (const double b = k * FB + c * C / m; b >= b1 - 1e-9 && b < b2) out.push_back (b + shift);
        return;
    }
    const double undo = dropOffset && l.tempoMap.empty() ? l.offsetBeats / l.tempo : 0;
    const Clock ck (l);
    const double l1 = ck.fwd (b1 - undo), l2 = ck.fwd (b2 - undo);
    for (double c = std::ceil (l1 / C - 1e-9); c * C < l2; ++c) out.push_back (ck.inv (c * C) + undo + shift);
}
std::vector<double> cycleStarts (const Lane& l, double b1, double b2, double bpm, const PhraseLock& lock)
{
    std::vector<double> v;
    if (! lock.on() || l.drift) { freeStarts (l, b1, b2, bpm, false, 0, v); return v; }
    const double P = lock.bars * 4.0, o = (double) lock.origin / selecta::kPPQ, seam = lock.seam<double> (lockCycleTicks (l, bpm)) / selecta::kPPQ;
    for (double k = std::floor ((b1 - o) / P); o + k * P < b2; ++k)
    {
        const double fs = o + k * P;
        freeStarts (l, std::max (b1 - fs, 0.0), std::min (b2 - fs, seam), bpm, true, fs, v);
    }
    return v;
}
double songPeriod (const Lane& l, double bpm, const PhraseLock& lock)
{
    const double own = isFramed (l) ? l.frameBars * 4.0 : cycleLen (l, bpm) * (double) superMult (l) / l.tempo;
    if (! lock.on() || l.drift) return own;
    const double P = lock.bars * 4.0, f = P / own;
    return f >= 1 - kEps && std::abs (f - std::round (f)) * own < kEps ? own : P;
}

uint32_t soundingLanes (const Lanes& ls, uint32_t muted, uint32_t solo)
{
    uint32_t m = 0;
    for (int i = 0; i < kLanes; ++i)
        if (const auto& l = ls[(size_t) i]; ! l.coincidence && l.hasHits && ! l.mute && ! ((muted >> i) & 1u) && (solo == 0 || ((solo >> i) & 1u))) m |= 1u << i;
    return m;
}

Forecast forecast (const Lanes& ls, uint32_t audible, double now, double bpm, double horizonBars, const PhraseLock& lock)
{
    Forecast r;
    for (int i = 0; i < kLanes; ++i) if ((audible >> i) & 1u) r.lanes.push_back (i);
    if (r.lanes.size() < 2) return r;
    const auto L = [&] (int i) -> const Lane& { return ls[(size_t) i]; };
    std::array<double, kLanes> per {};
    int ref = r.lanes[0];
    for (int i : r.lanes) { per[(size_t) i] = songPeriod (L (i), bpm, lock); if (per[(size_t) i] > per[(size_t) ref]) ref = i; }
    const double H = horizonBars * 4, chunk = std::max (64.0, per[(size_t) ref] * 64);
    for (double b1 = now + 1e-9; b1 < now + H && ! r.full; b1 += chunk)
        for (double b : cycleStarts (L (ref), b1, std::min (b1 + chunk, now + H), bpm, lock))
            if (b > now + 1e-9 && std::all_of (r.lanes.begin(), r.lanes.end(), [&] (int i) { return i == ref || isCycleStart (L (i), b, bpm, lock); })) { r.full = b; break; }

    // The next time two lanes that aren't permanently locked together meet, within 64 bars
    const double W = std::min (H, 256.0);
    bool lk[kLanes][kLanes] {};
    for (int a : r.lanes) for (int b : r.lanes)
        if (a != b && std::abs (per[(size_t) a] - per[(size_t) b]) < 1e-9)
            for (double t : cycleStarts (L (a), now, now + per[(size_t) a] + 1e-6, bpm, lock)) if (isCycleStart (L (b), t, bpm, lock)) { lk[a][b] = true; break; }
    std::vector<std::pair<double, int>> all;
    for (int a : r.lanes) for (double b : cycleStarts (L (a), now + 1e-9, now + W, bpm, lock)) if (b > now + 1e-9) all.push_back ({ b, a });
    std::stable_sort (all.begin(), all.end(), [] (auto& x, auto& y) { return x.first < y.first; });
    for (size_t k = 0; k < all.size(); ++k)
    {
        std::vector<int> ids { all[k].second }; const double at = all[k].first;
        while (k + 1 < all.size() && std::abs (all[k + 1].first - all[k].first) < 1e-6) { ++k; if (std::find (ids.begin(), ids.end(), all[k].second) == ids.end()) ids.push_back (all[k].second); }
        bool fresh = false; for (int x : ids) for (int y : ids) if (x != y && ! lk[x][y]) fresh = true;
        if (ids.size() >= 2 && fresh && (! r.full || at < *r.full - 1e-6)) { r.partial = Forecast::Partial { at, ids }; break; }
    }
    return r;
}
Forecast forecastFull (const Lanes& ls, uint32_t audible, double now, double bpm, const PhraseLock& lock)
{
    auto f = forecast (ls, audible, now, bpm, 10000, lock);
    if (! f.full) return f;
    const auto f2 = forecast (ls, audible, *f.full + 1e-6, bpm, 10000, lock);
    if (! f2.full) return f;
    f.after = f2.full;
    const auto f3 = forecast (ls, audible, *f2.full + 1e-6, bpm, 10000, lock);
    if (f3.full && std::abs ((*f3.full - *f2.full) - (*f2.full - *f.full)) < 1e-6) f.period = *f2.full - *f.full;
    return f;
}
void converge (Lanes& ls, int bar, double bpm)
{
    for (auto& l : ls)
    {
        if (isFramed (l)) continue;
        const double C = cycleLen (l, bpm);
        l.offsetBeats = mod (l.offsetBeats - mod (Clock (l).fwd ((bar - 1) * 4.0), C), C);
    }
}

// ---- Words ------------------------------------------------------------------------------------------------------
Concept conceptOf (const Lane& l, double bpm)
{
    if (l.labelled != Concept::Auto) return l.labelled;
    if (l.tempo != 1 || ! l.tempoMap.empty() || l.spanSec > 0) return Concept::Tempo;
    bool bent = false;
    for (int i = 0; i < l.len; ++i) if (const auto& s = l.pattern[(size_t) i]; s.v && (s.sub > 1 || s.span > 1 || s.nudge != 0)) bent = true;
    if (l.mode == Mode::Span || l.morphOn || l.msOffset != 0 || bent) return Concept::Rhythm;
    const double C = cycleLen (l, bpm);
    if (l.rotateAmt || ! l.chain.empty() || l.reset != Reset::Free || std::abs (C / 4 - std::round (C / 4)) > 1e-9 || C < 4 - 1e-9) return Concept::Meter;
    return Concept::Base;
}
const char* conceptName (Concept c) { switch (c) { case Concept::Rhythm: return "Polyrhythm"; case Concept::Meter: return "Polymeter"; case Concept::Tempo: return "Polytempo"; default: return "Plain bar"; } }

std::string number (double v, int dec)
{
    char buf[64]; std::snprintf (buf, sizeof buf, "%.*f", dec, v); std::string s (buf);
    if (s.find ('.') != std::string::npos) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); }
    return s == "-0" ? "0" : s;
}
std::string ratioLabel (double x)
{
    static const double pi = std::acos (-1.0), e = std::exp (1.0), r2 = std::sqrt (2.0);
    for (auto [v, s] : { std::pair { r2 / 2, "\u221A2:2" }, { e / pi, "e:\u03C0" }, { pi / e, "\u03C0:e" }, { r2, "\u221A2:1" } }) if (std::abs (x - v) < 1e-9) return s;
    double h1 = 1, h0 = 0, k1 = 0, k0 = 1, b = x;
    for (int i = 0; i < 12; ++i)
    {
        const double a = std::floor (b);
        std::tie (h1, h0) = std::pair { a * h1 + h0, h1 }; std::tie (k1, k0) = std::pair { a * k1 + k0, k1 };
        if (std::abs (x - h1 / k1) < 1e-9 || k1 > 200) break;
        b = 1 / (b - a);
    }
    if (std::abs (x - h1 / k1) < 1e-9 && k1 <= 200) return number (h1, 0) + ":" + number (k1, 0);
    char buf[32]; std::snprintf (buf, sizeof buf, "\u00D7%.4f", x); return buf;
}
std::string clockLabel (const Lane& l)
{
    static const char* names[] { "", "1/4", "1/8", "1/8t", "1/16", "1/16q", "1/16t", "1/16s", "1/32" };
    std::string t = std::to_string (l.len);
    if (l.spanSec > 0) t += " in " + number (l.spanSec, 1) + "s";
    else if (l.mode == Mode::Span) t += " in " + number (l.spanBeats, 2) + "bt";
    else t += "\u00D7" + (l.div <= 8 ? std::string (names[l.div]) : "1/" + std::to_string (l.div));
    if (! l.tempoMap.empty()) t += " stair"; else if (l.tempo != 1) t += " \u00D7" + ratioLabel (l.tempo);
    return t;
}
std::string rhythmLabel (const Lane& l)
{
    if (l.spanSec > 0) return std::to_string (l.len) + " steps over " + number (l.spanSec, 3) + " s";
    if (l.mode == Mode::Span) return std::to_string (l.len) + " in the space of " + number (l.spanBeats, 3) + (l.spanBeats == 1 ? " beat" : " beats");
    return std::to_string (l.len) + " steps of 1/" + std::to_string (l.div) + " beat (" + number ((double) l.len / l.div, 3) + " beats)";
}

// ---- Groups builder ---------------------------------------------------------------------------------------------
static std::vector<std::string> words (const std::string& s, const char* sep)
{
    std::vector<std::string> v; std::string w;
    for (char c : s + " ") if (std::string (sep).find (c) != std::string::npos || c == ' ' || c == '\t' || c == '\n') { if (! w.empty()) v.push_back (w); w.clear(); } else w += c;
    return v;
}
static bool parseMotif (const std::string& s, int unit, std::vector<Group>& out, std::string& err)
{
    static const std::regex re (R"(^(>*)(\()?(\d{1,4})(\))?([xXtT]?)$)");
    for (const auto& raw : words (s, "+,|"))
    {
        std::smatch m;
        if (! std::regex_match (raw, m, re) || m[2].matched != m[4].matched || std::stoi (m[3]) < 1) { err = "\"" + raw + "\" is not a group (try 3, 3x, 3t, (3) or >3)"; return false; }
        const int n = std::stoi (m[3]); const std::string f = m[5];
        out.push_back ({ n, n * unit, (int) m[1].length(), m[2].matched, f == "x" || f == "X", f == "t" || f == "T" });
    }
    return true;
}
Built buildGroups (const GroupSpec& b)
{
    Built r; r.unit = b.unit == 1 ? 1 : 2;
    std::vector<Group> motif[3]; const std::string* src[] { &b.a, &b.b, &b.c };
    for (int k = 0; k < 3; ++k) if (std::string e; ! parseMotif (*src[k], r.unit, motif[k], e)) { r.err = std::string ("Motif ") + (char) ('A' + k) + ": " + e; return r; }
    auto seq = words (b.seq, ""); if (seq.empty()) seq = { "A" };
    static const std::regex re (R"(^([ABCabc])(?:\*(\d{1,3}))?$)");
    for (const auto& t : seq)
    {
        std::smatch m;
        if (! std::regex_match (t, m, re)) { r.err = "Sequence: \"" + t + "\" should be A, B or C (A*2 repeats)"; return r; }
        const int k = (m[1].str()[0] & ~0x20) - 'A';
        if (motif[k].empty()) { r.err = std::string ("Sequence uses motif ") + (char) ('A' + k) + ", which is empty"; return r; }
        const int reps = m[2].matched ? std::stoi (m[2]) : 1;
        for (int i = 0; i < std::min (16, reps == 0 ? 1 : reps); ++i) r.groups.insert (r.groups.end(), motif[k].begin(), motif[k].end());
    }
    int len = 0; for (auto& g : r.groups) len += g.steps;
    if (len == 0) { r.err = "Write some groups in motif A, such as 3 2 2 2"; return r; }
    if (len > kMaxSteps) { r.err = "That is " + std::to_string (len) + " sixteenths; a lane holds at most " + std::to_string (kMaxSteps) + " (8 bars)"; return r; }
    std::vector<Step> steps ((size_t) len);
    const auto put = [&] (int pos, int v, float pitch, int sub)
    {
        auto& s = steps[(size_t) imod (pos, len)];
        s.v = (uint8_t) std::max<int> (s.v, v); if (pitch != 0) s.pitch = pitch; if (sub > 0) s.sub = (uint8_t) sub;
    };
    int at = 0;
    for (const auto& g : r.groups)
    {
        r.starts.push_back (at);
        if (! g.rest)
        {
            put (at + g.delay, 2, b.octave ? 12.f : 0.f, 0);
            if (g.fill) for (int u = 1; u < g.n; ++u) put (at + u * r.unit + g.delay, 1, 0, 0);
            if (g.trip) put (at + (g.n - 1) * r.unit + g.delay, 1, 0, 3);
        }
        at += g.steps;
    }
    r.len = len; r.steps.resize ((size_t) len);
    for (int i = 0; i < len; ++i) r.steps[(size_t) i] = steps[(size_t) imod (i - b.offset, len)];
    for (auto& s : r.starts) s = (int) imod (s + b.offset, len);
    std::sort (r.starts.begin(), r.starts.end());
    return r;
}
Reading renotate (const Built& r, int bars)
{
    Reading q; if (! r.ok()) return q;
    const int n = std::max (1, bars), len = r.len;
    const double each = (double) len / n;
    q.den = std::fmod (each, 2) == 0 && std::all_of (r.starts.begin(), r.starts.end(), [] (int s) { return s % 2 == 0; }) ? 8 : 16;
    const int per = q.den == 8 ? 2 : 1; const std::string den = "/" + std::to_string (q.den);
    q.nominal = std::fmod (each, 1) == 0 ? std::to_string (n) + " \u00D7 " + number (each / per, 3) + den : std::to_string (n) + " bars of " + number (each / per, 2) + den;
    const auto pick = [&] (bool other)
    {
        std::vector<int> lines { 0 };
        for (int k = 1; k < n; ++k)
        {
            const double target = k * each; int before = -1, after = -1;
            for (int s : r.starts) if (s > lines.back() && s < len) { if (s <= target) before = s; else if (after < 0) after = s; }
            int best = before < 0 ? after : after < 0 ? before : target - before <= after - target ? before : after;
            if (other) best = best == before ? (after >= 0 ? after : before) : (before >= 0 ? before : after);
            if (best < 0) break;
            lines.push_back (best);
        }
        lines.push_back (len);
        std::vector<std::string> out; for (size_t i = 1; i < lines.size(); ++i) out.push_back (number ((lines[i] - lines[i - 1]) / (double) per, 1) + den);
        return out;
    };
    q.reads = pick (false);
    if (n > 1) if (auto alt = pick (true); alt != q.reads) q.alt = alt;
    return q;
}
bool writeBuild (Lane& l, const GroupSpec& b, std::string& err)
{
    const auto r = buildGroups (b);
    if (! r.ok()) { err = r.err; return false; }
    l.build = b; l.mode = Mode::Grid; l.div = 4; l.spanSec = 0; l.len = r.len; l.groups.clear(); l.chain.clear();
    l.pattern.fill ({}); std::copy (r.steps.begin(), r.steps.end(), l.pattern.begin());
    l.prepare(); return true;
}
GroupSpec layerOf (const GroupSpec& b)
{
    GroupSpec o; const auto r = buildGroups (b); if (! r.ok()) return o;
    const int units = r.len / r.unit;
    const auto join = [] (const std::vector<int>& v) { std::string s; for (int n : v) s += (s.empty() ? "" : " ") + std::to_string (n); return s; };
    std::vector<int> src; for (auto& g : r.groups) src.push_back (g.n);
    std::vector<int> rev (src.rbegin(), src.rend());
    o.unit = r.unit; o.bars = b.bars;
    for (const auto& t : { units % 3 == 0 ? join (std::vector<int> ((size_t) units / 3, 3)) : "", units % 2 == 0 ? join (std::vector<int> ((size_t) units / 2, 2)) : "", join (rev) })
        if (! t.empty() && t != join (src)) { o.a = t; break; }
    return o;
}

// ---- Row menus --------------------------------------------------------------------------------------------------
std::string euclid (int k, int n) { std::string s; for (int i = 0; i < n; ++i) s += (i * k) % n < k ? (i ? 'x' : 'X') : '.'; return s; }
const std::vector<NamedPattern>& namedPatterns()
{
    static const std::vector<NamedPattern> v { { "Tresillo", "X..x..x." }, { "Cinquillo", "X.xx.xx." }, { "Son clave 3-2", "X..x..x...x.x..." }, { "Rumba clave 3-2", "X..x...x..x.x..." },
        { "Backbeat", "....X.......X..." }, { "Four on the floor", "X...x...x...x..." }, { "Off-beat 8ths", "..x...x...x...x." }, { "Bell (12)", "X.x.xx.x.x.x" },
        { "Rachenitsa 2+2+3", "X.x.x.." }, { "Kopanitsa 2+2+3+2+2", "X.x.x..x.x." }, { "Bleed cell (3)", "Xx." }, { "Tihai (16)", ".xxxX..xxxX..xxx" } };
    return v;
}
void writePattern (Lane& l, const std::string& p)
{
    if (p.empty()) return;
    for (int i = 0; i < l.len; ++i) { const char c = p[(size_t) i % p.size()]; Step s; s.v = c == 'X' ? 2 : c == 'x' ? 1 : 0; l.pattern[(size_t) i] = s; }
    l.prepare();
}
void rotatePattern (Lane& l, int by)
{
    const auto old = l.pattern;
    for (int i = 0; i < l.len; ++i) l.pattern[(size_t) i] = old[(size_t) imod (i - by, l.len)];
    l.prepare();
}
} // namespace polly
