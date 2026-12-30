// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// Works out one bar of the groove ahead of time: Polly's lanes through Phrase Lock, chance rolls, coincidence lanes,
// the optional floor guard, and the A/B morph. The audio thread builds a bar when it reaches it and again after an
// edit; MIDI export uses the same class, so a clip is what you hear.
//
// It follows selecta::MorphPlan's rules and types, but not MorphPlan::build(), which allocates. Nothing here allocates
// after the constructor.
#include "PollyEngine.h"
#include "selecta/FloorMeter.h"
#include "selecta/Perform.h"
#include <string>

namespace polly
{
/** One of the eight patterns: everything a preset sets. */
struct Groove
{
    std::string name = "Init";
    double bpm = 120;
    int preset = -1;                 // index in the factory library, -1 = your own
    bool dirty = false;
    Lanes lanes;
    std::array<selecta::Role, kLanes> roles {};
    bool empty() const { for (auto& l : lanes) if (l.hasHits || l.coincidence) return false; return true; }
};

struct PlanHit
{
    selecta::MorphHit m;             // m.hit.time() is in song ticks
    float pitchA = 0, pitchB = 0;
    /** Which groove's sound to use at this morph position. */
    bool usesB (float x, bool kickFromB) const { return m.from == selecta::MorphHit::From::B || (m.from == selecta::MorphHit::From::Both && (m.anchored ? kickFromB : x >= 0.5f)); }
};

class BarPlanner
{
public:
    struct Settings
    {
        selecta::PhraseLock lock = noLock();
        double bpm = 120;
        bool guard = false;
        double slip = 0;                // for lanes in seconds, see forEachLocked
        uint32_t muted = 0, solo = 0;   // coincidence lanes listen only to lanes you can hear
        bool operator== (const Settings& o) const
        {
            return lock.bars == o.lock.bars && lock.landing == o.lock.landing && lock.origin == o.lock.origin && bpm == o.bpm && slip == o.slip && guard == o.guard && muted == o.muted && solo == o.solo;
        }
    };
    BarPlanner();
    /** Plans one 4/4 bar. `b` is the morph target; an empty one means "just the kick". Audio. */
    void build (const Groove& a, const Groove& b, int64_t bar, const Settings&);
    const std::vector<PlanHit>& hits() const { return plan; }
    const selecta::GuardResult& guardResult() const { return guarded; }
    static constexpr int kMaxHits = 1024;
private:
    struct Info { float pitch; int length; };
    void render (const Groove&, int64_t bar, int64_t placeAt, const Settings&, std::vector<selecta::Hit>& out);
    std::vector<Info> info;
    std::vector<selecta::Hit> hitsA, hitsB, written;
    struct Start { double b; int lane; };
    std::vector<Start> starts;
    std::vector<PlanHit> plan;
    std::vector<double> strength;
    std::vector<uint32_t> hash;
    std::vector<int> order;
    std::vector<char> usedB;
    selecta::GuardResult guarded;
};
/** How long a MIDI note is held for a hit of this lane, in ticks: half of one tuplet hit's space. */
int noteLength (const Lane&, const Step&, int n, double bpm);
} // namespace polly
