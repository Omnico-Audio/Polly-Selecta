// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// Polly Selecta's timing engine: the C++ port of prototype/src/engine.js, which stays the reference
// (tests/EngineGolden.cpp compares the two on every factory preset). Plain C++20, no JUCE.
//
// Every lane position is worked out from the song position in beats, never accumulated, so loops, scrubbing and
// bounces always agree. Functions marked "audio" neither allocate nor lock.
#include "selecta/PhraseLock.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace polly
{
constexpr double kEps = 1e-6;
constexpr int kMaxSteps = 128;   // 8 bars of 16ths
constexpr int kLanes = 8;
constexpr int kMaxSub = 13;
constexpr int kMaxTempoMap = 16;

struct Step
{
    uint8_t v = 0;                           // 0 off, 1 hit, 2 accent
    uint8_t sub = 1, span = 1;               // a tuplet of `sub` hits across `span` steps
    std::array<uint8_t, kMaxSub> nest {};    // each part split again; all 0 = not nested
    float prob = 1;
    float vel = -1;                          // 0..1, below 0 = follow v
    float nudge = 0;                         // -0.5..0.5 of a step
    float pitch = 0;                         // semitones
    bool nested() const { for (auto n : nest) if (n > 0) return true; return false; }
    float velocity() const { return vel >= 0 ? vel : (v == 2 ? 1.f : 0.72f); }
    bool operator== (const Step&) const = default;
};

enum class Mode : uint8_t { Grid, Span };
enum class Reset : uint8_t { Free, Truncate, Cadence };
enum class Concept : uint8_t { Auto, Rhythm, Meter, Tempo, Base };
struct TempoSeg { double bar = 0, m = 1; bool operator== (const TempoSeg&) const = default; };

/** What was typed into the Groups builder, kept with the lane so it can be edited again. */
struct GroupSpec
{
    std::string a, b, c, seq = "A";
    int unit = 2, offset = 0, bars = 1;
    bool octave = false;
    bool operator== (const GroupSpec&) const = default;
};

struct Lane
{
    std::string name;
    int sound = 0, len = 16;
    std::array<Step, kMaxSteps> pattern {};
    Mode mode = Mode::Grid;
    int div = 4;
    double spanBeats = 4, spanSec = 0, tempo = 1;
    std::vector<TempoSeg> tempoMap;          // a staircase of tempo ratios; sorted by prepare()
    double offsetBeats = 0, msOffset = 0, swing = 0;
    std::string groups, chain;
    bool morphOn = false; double morphAmt = 0;
    int rotateAmt = 0, rotateEvery = 1;
    Reset reset = Reset::Free; int frameBars = 4;
    bool coincidence = false;
    float level = 0.8f, pan = 0, tune = 0, decay = 1, cutoff = 1;
    bool mute = false;
    Concept labelled = Concept::Auto;
    GroupSpec build;
    /** Phrase Lock's opt-in: this lane keeps drifting while the others come back on the phrase. */
    bool drift = false;

    // Worked out by prepare()
    std::array<bool, kMaxSteps> covered {}, groupStart {};
    bool hasHits = false;
    /** Message thread, after every change: works out what the audio thread needs, and puts values in range. */
    void prepare();
    bool operator== (const Lane&) const = default;
};
using Lanes = std::array<Lane, kLanes>;

/** One slot or hit. `b` is its true time in song beats; `bend` is the part of that which comes from swing, nudge or
    the lane's millisecond offset, so b - bend is where it sits on its grid. */
struct Event { double b = 0, lb = 0, bend = 0; int s = 0, idx = 0; int64_t c = 0; int j = 0, n = 1, part = 0, sub = 0; bool cycleStart = false, covered = false; };

double stepDur (const Lane&, double bpm);                              // audio
double cycleLen (const Lane&, double bpm);                             // audio
void stepOffsets (const Lane&, double bpm, std::array<double, kMaxSteps>& out); // audio
bool isFramed (const Lane&);                                           // audio

/** Piecewise-linear map between song beats and lane beats (tempo ratio, staircase, offset). Audio. */
struct Clock
{
    explicit Clock (const Lane&);
    double fwd (double b) const, inv (double l) const, rate (double b) const;
private:
    struct Seg { double b0, l0, m; };
    std::array<Seg, kMaxTempoMap + 2> segs {};
    int n = 0;
};

int patternIndex (const Lane&, int s, int64_t c, int cadenceShift = 0); // audio
struct StepHit { double o = 0; int part = 0, sub = 0, j = 0, n = 1; };
constexpr int kMaxStepHits = kMaxSub * 9;
int stepHits (const Step&, double d, std::array<StepHit, kMaxStepHits>& out); // audio

/** Events between song beats [b1, b2), in any order; sort by time if it matters. withSubs = false gives one slot per
    step at its grid position, for drawing. Audio. */
void forEachEvent (const Lane&, double b1, double b2, double bpm, bool withSubs, void* ctx, void (*fn) (void*, const Event&));
template <typename Fn> void forEachEvent (const Lane& l, double b1, double b2, double bpm, bool withSubs, Fn&& fn)
{
    forEachEvent (l, b1, b2, bpm, withSubs, (void*) &fn, [] (void* f, const Event& e) { (*static_cast<std::remove_reference_t<Fn>*> (f)) (e); });
}
std::vector<Event> laneEvents (const Lane&, double b1, double b2, double bpm, bool withSubs = true); // sorted

double hash01 (int32_t a, int32_t b, int32_t c);                       // audio; the prototype's chance rolls
float hitVelocity (const Lane&, const Event&);                         // audio

// ---- Phrase Lock ------------------------------------------------------------------------------------------------
/** The lane's loop length in song ticks as Phrase Lock needs it; 0 for lanes that restart themselves or change speed,
    which it simply cuts at the phrase line. Audio. */
double lockCycleTicks (const Lane&, double bpm);
/** Lanes timed in seconds have to slip against the beats when the tempo changes while the song plays, or they would jump.
    `slip` is how far, in beats at the current tempo. */
inline bool slips (const Lane& l) { return l.spanSec > 0 && l.tempoMap.empty() && ! isFramed (l); }
/** forEachEvent through the lock: each phrase starts every locked lane on its step 1. With the lock off, or for a lane
    set to drift, this is exactly forEachEvent. `phrase` is added to chance rolls so phrases differ. Audio. */
template <typename Fn> void forEachLocked (const Lane& l, const selecta::PhraseLock& lock, double b1, double b2, double bpm, bool withSubs, Fn&& fn, double slip = 0)
{
    if (! lock.on() || l.drift)
    {
        const double by = slips (l) ? slip : 0;
        forEachEvent (l, b1 + by, b2 + by, bpm, withSubs, [&] (Event e) { e.b -= by; fn (e, (int64_t) 0); }); return;
    }
    // The convergence flag's offset is left out: under the lock, the phrase line is where everybody meets.
    const bool plain = l.tempoMap.empty() && ! isFramed (l);
    const double undo = plain ? l.offsetBeats / l.tempo : 0;
    const auto part = [&] (double la, double lb, double shift, int64_t phrase, double line)
    {
        forEachEvent (l, la - undo, lb - undo, bpm, withSubs, [&] (const Event& e)
        {
            Event m = e; m.b += undo;
            if (m.b - m.bend < -1e-9) return;      // a late hit left over from before the phrase began
            m.b += shift;
            if (withSubs && plain && m.b - m.bend > line - 1e-9) return;   // belongs to the next phrase, which plays it below
            fn (m, phrase);
        });
    };
    lock.segments<double> (b1 * selecta::kPPQ, b2 * selecta::kPPQ, lockCycleTicks (l, bpm), false, [&] (const selecta::PhraseLock::Segment<double>& s)
    {
        const double la = s.localStart / selecta::kPPQ;
        part (la, s.localEnd / selecta::kPPQ, s.songStart / selecta::kPPQ - la, s.phrase, (double) lock.origin / selecta::kPPQ + (double) (s.phrase + 1) * lock.bars * 4.0);
    });
    // Hits of the next phrase that are nudged early sound just before its line
    if (withSubs && plain)
    {
        const double P = lock.bars * 4.0, o = (double) lock.origin / selecta::kPPQ, k = std::floor ((b1 - o) / P) + 1, line = o + k * P;
        if (line - b2 < 2) part (std::max (b1 - line, -2.0), std::min (b2 - line, 0.0), line, (int64_t) k, line + 1);
    }
}
/** Where a lane is, in lane beats, at song beat b (lock included). */
double lanePosition (const Lane&, const selecta::PhraseLock&, double b, double bpm);

// ---- Forecast ---------------------------------------------------------------------------------------------------
int64_t superMult (const Lane&);
bool isCycleStart (const Lane&, double b, double bpm, const selecta::PhraseLock& lock);
std::vector<double> cycleStarts (const Lane&, double b1, double b2, double bpm, const selecta::PhraseLock& lock);
double songPeriod (const Lane&, double bpm, const selecta::PhraseLock& lock);
struct Forecast
{
    std::vector<int> lanes;
    std::optional<double> full;                       // next beat where every audible lane starts together
    struct Partial { double b; std::vector<int> lanes; };
    std::optional<Partial> partial;                   // next beat where two or more do
    std::optional<double> after, period;              // filled by forecastFull()
};
const selecta::PhraseLock& noLock();
Forecast forecast (const Lanes&, uint32_t audible, double now, double bpm, double horizonBars = 10000, const selecta::PhraseLock& lock = noLock());
Forecast forecastFull (const Lanes&, uint32_t audible, double now, double bpm, const selecta::PhraseLock& lock = noLock());
/** Lanes that have hits and are neither muted nor coincidence lanes. */
uint32_t soundingLanes (const Lanes&, uint32_t mutedMask = 0, uint32_t soloMask = 0);
/** The convergence flag: offsets every lane so all of them start a cycle exactly at bar `bar` (1-based). */
void converge (Lanes&, int bar, double bpm);

// ---- Words ------------------------------------------------------------------------------------------------------
Concept conceptOf (const Lane&, double bpm);
const char* conceptName (Concept);
std::string ratioLabel (double x);
std::string clockLabel (const Lane&);
std::string rhythmLabel (const Lane&);
std::vector<int> parseGroups (const std::string&);
std::string number (double v, int maxDecimals);       // no trailing zeros

// ---- Groups builder (twos and threes, motifs, delays) -------------------------------------------------------------
struct Group { int n = 0, steps = 0, delay = 0; bool rest = false, fill = false, trip = false; };
struct Built { std::string err; int len = 0, unit = 2; std::vector<Step> steps; std::vector<int> starts; std::vector<Group> groups; bool ok() const { return err.empty(); } };
Built buildGroups (const GroupSpec&);
struct Reading { std::string nominal; std::vector<std::string> reads, alt; int den = 8; };
Reading renotate (const Built&, int bars);
bool writeBuild (Lane&, const GroupSpec&, std::string& err);
/** A different grouping of the same length, for layering on the next lane. Empty motif A if there is none. */
GroupSpec layerOf (const GroupSpec&);

// ---- Row menus --------------------------------------------------------------------------------------------------
std::string euclid (int hits, int steps);
struct NamedPattern { const char* name; const char* p; };
const std::vector<NamedPattern>& namedPatterns();
/** Writes X/x/. text over the lane's length, repeating it. */
void writePattern (Lane&, const std::string& p);
void rotatePattern (Lane&, int by);
} // namespace polly
