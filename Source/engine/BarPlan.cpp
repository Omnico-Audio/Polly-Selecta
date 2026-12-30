// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "BarPlan.h"

namespace polly
{
using namespace selecta;

int noteLength (const Lane& l, const Step& st, int n, double bpm)
{
    return std::clamp ((int) (stepDur (l, bpm) / l.tempo * kPPQ * st.span / std::max (1, n) / 2), 10, kPPQ);
}

BarPlanner::BarPlanner()
{
    info.reserve (3 * kMaxHits); hitsA.reserve (2 * kMaxHits); hitsB.reserve (kMaxHits); written.reserve (kMaxHits); starts.reserve (kMaxHits);
    plan.reserve (3 * kMaxHits); strength.reserve (3 * kMaxHits); hash.reserve (3 * kMaxHits); order.reserve (3 * kMaxHits); usedB.reserve (kMaxHits);
}

void BarPlanner::render (const Groove& g, int64_t bar, int64_t placeAt, const Settings& s, std::vector<Hit>& out)
{
    out.clear(); starts.clear();
    const double b1 = (double) bar * 4, b2 = b1 + 4;
    const int64_t shift = (placeAt - bar) * kTicksBar;
    bool listeners = false; for (auto& l : g.lanes) listeners |= l.coincidence;
    const uint32_t audible = soundingLanes (g.lanes, s.muted, s.solo);
    const auto put = [&] (int lane, double b, double bend, float vel, float pitch, int length)
    {
        if ((int) out.size() >= kMaxHits || info.size() == info.capacity()) return;
        Hit h; h.lane = lane; h.velocity = std::clamp (vel * 127.f, 1.f, 127.f);
        h.tick = std::llround ((b - bend) * kPPQ); h.offset = b * kPPQ - (double) h.tick; h.tick += shift;
        h.length = (int) info.size();                      // borrowed as an index until the plan is made
        info.push_back ({ pitch, length }); out.push_back (h);
    };
    for (int li = 0; li < kLanes; ++li)
    {
        const auto& l = g.lanes[(size_t) li];
        if (l.coincidence || ! l.hasHits) continue;
        forEachLocked (l, s.lock, b1, b2, s.bpm, true, [&] (const Event& e, int64_t phrase)
        {
            const auto& st = l.pattern[(size_t) e.idx];
            if (! st.v || e.covered) return;
            if (st.prob < 1 && hash01 (li + 1, (int32_t) (e.c + phrase * 100003), e.s * 16 + e.j) >= st.prob) return;
            // Worked out again in every block of a tempo ramp, so rounded: the same hit must not fall on both sides of a block edge, or neither
            const double at = s.slip != 0 && slips (l) ? std::round (e.b * kPPQ * 4096) / (kPPQ * 4096.0) : e.b;
            put (li, at, e.bend, hitVelocity (l, e), st.pitch, noteLength (l, st, e.n, s.bpm));
        }, s.slip);
        // Where the cycles start, by the clock: a nudged or delayed hit doesn't move the meeting
        if (listeners && ((audible >> li) & 1u))
            forEachLocked (l, s.lock, b1, b2, s.bpm, false, [&] (const Event& e, int64_t) { if (e.cycleStart && starts.size() < starts.capacity()) starts.push_back ({ e.b, li }); }, s.slip);
    }
    if (listeners)
    {
        // A coincidence lane fires when lanes with different cycles start together
        std::sort (starts.begin(), starts.end(), [] (auto& x, auto& y) { return x.b < y.b; });
        int numAudible = 0; for (int i = 0; i < kLanes; ++i) numAudible += (audible >> i) & 1u;
        for (size_t k = 0; k < starts.size();)
        {
            uint32_t ids = 0; const double at = starts[k].b; size_t e = k;
            for (; e < starts.size() && starts[e].b - at < 1e-6; ++e) ids |= 1u << starts[e].lane;
            int n = 0; bool differ = false; double first = -1;
            for (int i = 0; i < kLanes; ++i) if ((ids >> i) & 1u) { const double p = songPeriod (g.lanes[(size_t) i], s.bpm, s.lock); if (n++ == 0) first = p; else differ |= std::abs (p - first) > 1e-9; }
            if (n >= 2 && (differ || n == numAudible))
                for (int i = 0; i < kLanes; ++i) if (g.lanes[(size_t) i].coincidence) put (i, at, 0, 1, 0, kTicks16);
            k = e;
        }
    }
}

void BarPlanner::build (const Groove& a, const Groove& b, int64_t bar, const Settings& s)
{
    info.clear(); plan.clear(); strength.clear(); hash.clear(); guarded = {};
    render (a, bar, bar, s, hitsA);
    if (s.guard)
    {
        // "As written" is the bar before any drift: what these lanes play in the first bar, moved here
        render (a, 0, bar, s, written);
        guarded = guardFloor (hitsA, written, a.roles, bar * kTicksBar);
    }
    const bool stripped = b.empty();
    if (stripped) hitsB.clear(); else render (b, bar, bar, s, hitsB);

    usedB.assign (hitsB.size(), 0);
    const auto add = [&] (const Hit& h, MorphHit::From from, Role role, bool anchored)
    {
        PlanHit p; const auto& i = info[(size_t) h.length];
        p.m.hit = h; p.m.hit.length = i.length; p.m.from = from; p.m.anchored = anchored; p.pitchA = p.pitchB = i.pitch;
        strength.push_back (hitStrength (h, role)); hash.push_back ((uint32_t) (selecta::hash01 ((uint32_t) h.tick, (uint32_t) h.lane) * 4294967295.0));
        plan.push_back (p); return plan.size() - 1;
    };
    for (const auto& h : hitsA)
    {
        const auto role = a.roles[(size_t) h.lane]; const bool kick = role == Role::Kick;
        const size_t at = add (h, MorphHit::From::A, role, kick);
        if (stripped) { if (kick) { plan[at].m.from = MorphHit::From::Both; plan[at].m.velocityB = h.velocity; } continue; }
        for (size_t j = 0; j < hitsB.size(); ++j)
            if (! usedB[j] && hitsB[j].lane == h.lane && hitsB[j].tick == h.tick)
            {
                usedB[j] = 1; plan[at].m.from = MorphHit::From::Both; plan[at].m.velocityB = hitsB[j].velocity; plan[at].pitchB = info[(size_t) hitsB[j].length].pitch; break;
            }
    }
    for (size_t j = 0; j < hitsB.size(); ++j) if (! usedB[j]) { const auto role = b.roles[(size_t) hitsB[j].lane]; add (hitsB[j], MorphHit::From::B, role, role == Role::Kick); }

    for (auto side : { MorphHit::From::A, MorphHit::From::B })
    {
        order.clear();
        for (size_t i = 0; i < plan.size(); ++i) if (plan[i].m.from == side && ! plan[i].m.anchored) order.push_back ((int) i);
        std::sort (order.begin(), order.end(), [&] (int x, int y)
        {
            const auto X = (size_t) x, Y = (size_t) y;
            return strength[X] != strength[Y] ? strength[X] < strength[Y] : hash[X] != hash[Y] ? hash[X] < hash[Y] : x < y;
        });
        for (size_t k = 0; k < order.size(); ++k) plan[(size_t) order[k]].m.rank = (float) (((double) k + 0.5) / (double) order.size());
    }
}
} // namespace polly
