// The C++ engine, library and kit against what the browser prototype plays (tests/reference/engine.txt, written by
// tools/make_reference.cjs), then Phrase Lock on every factory preset.
#include "Kit.h"
#include "Presets.h"
#include "selecta/PhraseLock.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <cstdlib>

using namespace polly;
static int fails = 0, checks = 0;
static void check (bool ok, const std::string& what) { ++checks; if (! ok && ++fails <= 25) std::printf ("FAIL %s\n", what.c_str()); }
static std::string slurp (const std::string& p) { std::ifstream f (p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::string join (const std::vector<std::string>& v) { std::string s; for (auto& x : v) s += (s.empty() ? "" : " + ") + x; return s; }

int main (int, char** argv)
{
    const std::string root = argv[1];
    const auto lib = loadPresets (slurp (root + "/presets/presets.json"));
    check (lib.size() == 118, "118 presets, got " + std::to_string (lib.size()));
    std::istringstream in (slurp (root + "/tests/reference/engine.txt"));
    const Preset* p = nullptr; std::string line; GroupSpec g; int hits = 0;
    while (std::getline (in, line))
    {
        std::istringstream s (line.substr (2)); const char kind = line[0];
        const std::string where = p != nullptr ? p->name : "";
        if (kind == 'P') { int i; s >> i; p = &lib.at ((size_t) i); check (line.find (p->name) != std::string::npos, "name " + p->name); }
        else if (kind == 'E')
        {
            int li; double a, b; s >> li >> a >> b; const auto& l = p->lanes[(size_t) li];
            // The prototype adds the millisecond offset when it plays; here it is part of the event.
            const double ms = l.msOffset / 1000 * p->bpm / 60;
            auto ev = laneEvents (l, a + ms, b + ms, p->bpm); std::erase_if (ev, [&] (auto& e) { return ! l.pattern[(size_t) e.idx].v || e.covered; });
            std::string tok; size_t k = 0; bool ok = true;
            while (s >> tok)
            {
                long long t, idx, c, v, h; std::sscanf (tok.c_str(), "%lld:%lld:%lld:%lld:%lld", &t, &idx, &c, &v, &h); ++hits;
                if (k >= ev.size()) { ok = false; break; }
                const auto& e = ev[k++];
                ok &= std::llabs (std::llround ((e.b - ms) * 1e6) - t) <= 1 && e.idx == idx && e.c == c && std::llabs (std::llround (hitVelocity (l, e) * 10000) - v) <= 1
                    && std::llabs (std::llround (hash01 (li + 1, (int32_t) e.c, e.s * 16 + e.j) * 1e6) - h) <= 1;
            }
            check (ok && k == ev.size(), "events: " + where + " lane " + std::to_string (li + 1) + " from beat " + std::to_string (a));
        }
        else if (kind == 'L') { int li; std::string c; s >> li >> c; const auto k = conceptOf (p->lanes[(size_t) li], p->bpm); check ((k == Concept::Rhythm ? "rhythm" : k == Concept::Meter ? "meter" : k == Concept::Tempo ? "tempo" : "base") == c, "concept: " + where); }
        else if (kind == 'F')
        {
            double now; std::string full, part; s >> now >> full >> part;
            const auto f = forecast (p->lanes, soundingLanes (p->lanes), now, p->bpm, 2000);
            check (full == "none" ? ! f.full : f.full && std::llabs (std::llround (*f.full * 1e6) - std::stoll (full)) <= 2, "forecast: " + where + " wants " + full);
            std::string mine = "none"; if (f.partial) { auto ids = f.partial->lanes; std::sort (ids.begin(), ids.end()); mine.clear(); for (int i : ids) mine += (mine.empty() ? "" : ",") + std::to_string (i); }
            check (part == "none" ? ! f.partial : f.partial && std::llabs (std::llround (f.partial->b * 1e6) - std::stoll (part)) <= 2 && part.substr (part.find (':') + 1) == mine, "partial: " + where + " wants " + part + " got " + mine);
        }
        else if (kind == 'G')
        {
            std::vector<std::string> f; std::string x; std::istringstream t (line.substr (2)); while (std::getline (t, x, '\t')) f.push_back (x);
            g = { f[0], f[1], f[2], f[3], std::stoi (f[4]), std::stoi (f[5]), std::stoi (f[6]), f[7] == "1" };
        }
        else if (kind == 'R')
        {
            const auto b = buildGroups (g); std::string o;
            if (! b.ok()) o = "err " + b.err;
            else
            {
                const auto q = renotate (b, g.bars); o = std::to_string (b.len) + " ";
                for (auto& st : b.steps) o += std::to_string (st.v) + (st.sub == 3 ? "t" : "") + (st.pitch != 0 ? "o" : "");
                o += " "; for (size_t i = 0; i < b.starts.size(); ++i) o += (i ? "," : "") + std::to_string (b.starts[i]);
                o += " " + q.nominal + " = " + join (q.reads) + (q.alt.empty() ? "" : " or " + join (q.alt));
            }
            check (o == line.substr (2), "groups: want " + line.substr (2) + "\n            got " + o);
        }
        else if (kind == 'Q') { double x; std::string l; s >> x >> l; check (ratioLabel (x) == l, "ratio " + l + " got " + ratioLabel (x)); }
        else if (kind == 'K')
        {
            int i; size_t n; double e, z; s >> i >> n >> e >> z; const auto d = renderKitSound (i); double e2 = 0, z2 = 0;
            for (size_t k = 0; k < d.size(); ++k) { e2 += (double) d[k] * d[k]; if (k % 97 == 0) z2 += d[k] * (double) (k % 13 + 1); }
            check (d.size() == n && std::abs (e - e2) < 0.01 * std::max (1.0, e) && std::abs (z - z2) < 0.02, std::string ("kit: ") + kitSound (i).name);
        }
    }
    check (hits > 5000, "reference has hits");

    // Phrase Lock: every preset comes back together on every phrase line, plays the same from any window, and the ending mode keeps the length
    for (const auto& q : lib)
        for (int bars : { 8, 16, 32 })
            for (auto landing : { selecta::Landing::Cut, selecta::Landing::Cadence })
            {
                selecta::PhraseLock lock; lock.bars = bars; lock.landing = landing; const double P = bars * 4.0;
                const auto f = forecast (q.lanes, soundingLanes (q.lanes), 0.5, q.bpm, 2000, lock);
                if (f.lanes.size() >= 2) check (f.full && *f.full <= P + 1e-6, "lock meets by the phrase line: " + q.name + " " + std::to_string (bars));
                for (const auto& l : q.lanes)
                {
                    if (! l.hasHits) continue;
                    std::vector<double> a, b, c;
                    const auto on = [&] (const Event& e) { return l.pattern[(size_t) e.idx].v && ! e.covered; };
                    forEachLocked (l, lock, P, 2 * P, q.bpm, true, [&] (const Event& e, int64_t) { if (on (e)) a.push_back (e.b - P); });
                    forEachLocked (l, lock, 5 * P, 6 * P, q.bpm, true, [&] (const Event& e, int64_t) { if (on (e)) b.push_back (e.b - 5 * P); });
                    for (double t = P; t < 2 * P; t += 0.37) forEachLocked (l, lock, t, std::min (2 * P, t + 0.37), q.bpm, true, [&] (const Event& e, int64_t) { if (on (e)) c.push_back (e.b - P); });
                    for (auto* v : { &a, &b, &c }) std::sort (v->begin(), v->end());
                    const auto eq = [] (auto& x, auto& y) { if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i] - y[i]) > 1e-6) return false; return true; };
                    check (eq (a, b), "phrases repeat: " + q.name + ", " + l.name); check (eq (a, c), "lock in small windows: " + q.name + ", " + l.name + " " + std::to_string (a.size()) + "/" + std::to_string (c.size()));
                }
            }
    // Saving and loading a preset changes nothing
    for (const auto& q : lib) { auto r = presetFromJson (presetToJson (q)); check (r.lanes == q.lanes && r.bpm == q.bpm && r.name == q.name, "saved and loaded: " + q.name); }

    // The lock off, and a lane set to drift, are the plain engine
    {
        auto l = lib[0].lanes[4]; selecta::PhraseLock on; const auto want = laneEvents (l, 60, 70, 112);
        for (int k = 0; k < 2; ++k) { l.drift = k == 1; std::vector<Event> v; forEachLocked (l, k ? on : noLock(), 60, 70, 112, true, [&] (const Event& e, int64_t) { v.push_back (e); }); check (v.size() == want.size() && v[0].idx == want[0].idx, "drift is untouched"); }
    }
    std::printf ("%d checks, %d failed, %d reference hits\n", checks, fails, hits);
    return fails ? 1 : 0;
}
