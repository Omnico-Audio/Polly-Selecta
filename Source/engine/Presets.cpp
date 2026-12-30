// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "Presets.h"
#include "Json.h"
#include <cstdio>

namespace polly
{
const std::array<const char*, kLanes> kSlotNames { "Kick", "Snare", "Rim", "Clap", "Hat", "Low perc", "High perc", "Bell / cymbal" };
const std::array<int, kLanes> kSlotSounds { 0, 1, 5, 2, 3, 8, 7, 10 };

Lanes initLanes()
{
    Lanes ls;
    for (int i = 0; i < kLanes; ++i) { ls[(size_t) i].name = kSlotNames[(size_t) i]; ls[(size_t) i].sound = kSlotSounds[(size_t) i]; ls[(size_t) i].prepare(); }
    return ls;
}
static std::vector<std::string> strings (const json::Value& v) { std::vector<std::string> o; for (auto& x : v.a) o.push_back (x.s); return o; }
static Lane readLane (const json::Value& v)
{
    Lane l;
    l.name = v.str ("name"); l.sound = (int) v.num ("sound"); l.len = std::clamp ((int) v.num ("len", 16), 1, kMaxSteps);
    l.mode = v.str ("mode") == "span" ? Mode::Span : Mode::Grid; l.div = (int) v.num ("div", 4);
    l.spanBeats = v.num ("spanBeats", 4); l.spanSec = v.num ("spanSec"); l.tempo = v.num ("tempo", 1);
    for (auto& t : v["tempoMap"].a) l.tempoMap.push_back ({ t.num ("bar"), t.num ("m", 1) });
    l.offsetBeats = v.num ("offsetBeats"); l.msOffset = v.num ("msOffset"); l.swing = v.num ("swing");
    l.groups = v.str ("groups"); l.chain = v.str ("chain");
    l.morphOn = v["morph"].num ("on") > 0; l.morphAmt = v["morph"].num ("amt");
    l.rotateAmt = (int) v["rotate"].num ("amt"); l.rotateEvery = (int) v["rotate"].num ("every", 1);
    const auto pol = v["reset"].str ("policy", "free");
    l.reset = pol == "truncate" ? Reset::Truncate : pol == "cadence" ? Reset::Cadence : Reset::Free;
    l.frameBars = (int) v["reset"].num ("frameBars", 4);
    l.coincidence = v.num ("coincidence") > 0; l.mute = v.num ("mute") > 0; l.drift = v.num ("drift") > 0;
    l.level = (float) v.num ("level", 0.8); l.pan = (float) v.num ("pan"); l.tune = (float) v.num ("tune"); l.decay = (float) v.num ("decay", 1); l.cutoff = (float) v.num ("cutoff", 1);
    const auto con = v.str ("concept");
    l.labelled = con == "rhythm" ? Concept::Rhythm : con == "meter" ? Concept::Meter : con == "tempo" ? Concept::Tempo : con == "base" ? Concept::Base : Concept::Auto;
    if (auto* b = v.find ("build"); b != nullptr && b->isObject())
        l.build = { b->str ("A"), b->str ("B"), b->str ("C"), b->str ("seq", "A"), (int) b->num ("unit", 2), (int) b->num ("offset"), (int) b->num ("bars", 1), b->num ("octave") > 0 };
    for (auto& s : v["steps"].a)      // [index, v, {sub, span, nest, prob, vel, nudge, pitch}]
    {
        const int i = (int) s[0].n; if (i < 0 || i >= kMaxSteps) continue;
        auto& st = l.pattern[(size_t) i]; st.v = (uint8_t) s[1].n;
        if (s.size() > 2)
        {
            const auto& x = s[2];
            st.sub = (uint8_t) x.num ("sub", 1); st.span = (uint8_t) x.num ("span", 1); st.prob = (float) x.num ("prob", 1);
            st.vel = (float) x.num ("vel", -1); st.nudge = (float) x.num ("nudge"); st.pitch = (float) x.num ("pitch");
            const auto& nest = x["nest"]; for (size_t k = 0; k < std::min<size_t> (nest.a.size(), kMaxSub); ++k) st.nest[k] = (uint8_t) nest.a[k].n;
        }
    }
    l.prepare();
    return l;
}
static Preset readPreset (const json::Value& v)
{
    Preset p; p.name = v.str ("name"); p.bpm = std::clamp (v.num ("bpm", 120), 20.0, 400.0); p.converge = (int) v.num ("converge"); p.startOrder = (int) v.num ("startOrder", -1);
    const auto& t = v["tags"]; p.level = (int) t.num ("level", 1); p.sets = strings (t["set"]); p.tech = strings (t["tech"]); p.genre = strings (t["genre"]); p.origin = strings (t["origin"]);
    const auto& n = v["notes"]; p.what = n.str ("what"); p.numbers = n.str ("numbers"); p.listen = n.str ("listen");
    for (auto& s : n["src"].a) p.sources.push_back ({ s[0].s, s[1].s });
    for (size_t i = 0; i < std::min<size_t> (kLanes, v["lanes"].a.size()); ++i) p.lanes[i] = readLane (v["lanes"][i]);
    if (p.converge > 0) { converge (p.lanes, p.converge, p.bpm); for (auto& l : p.lanes) l.prepare(); }
    return p;
}
Preset presetFromJson (const std::string& text) { return readPreset (json::parse (text)); }

static std::string quoted (const std::string& s)
{
    std::string o = "\"";
    for (const char c : s)
    {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if ((unsigned char) c < 0x20) { char b[8]; std::snprintf (b, sizeof b, "\\u%04x", c); o += b; }
        else o += c;
    }
    return o + "\"";
}
/** Builds {"key":value,...}, leaving out values that equal their default. */
struct Obj
{
    std::string s = "{";
    Obj& raw (const char* k, const std::string& v) { if (s.size() > 1) s += ','; s += quoted (k) + ':' + v; return *this; }
    Obj& num (const char* k, double v, double def) { if (v == def) return *this; char b[40]; std::snprintf (b, sizeof b, "%.17g", v); for (char& c : b) if (c == ',') c = '.'; return raw (k, b); }
    Obj& numf (const char* k, float v, float def) { if (v == def) return *this; char b[40]; std::snprintf (b, sizeof b, "%.9g", (double) v); for (char& c : b) if (c == ',') c = '.'; return raw (k, b); }
    Obj& str (const char* k, const std::string& v) { return v.empty() ? *this : raw (k, quoted (v)); }
    std::string end() const { return s + "}"; }
};
static std::string laneToJson (const Lane& l)
{
    const Lane d; Obj o;
    o.str ("name", l.name).num ("sound", l.sound, 0).num ("len", l.len, 16).num ("div", l.div, 4).num ("spanBeats", l.spanBeats, 4).num ("spanSec", l.spanSec, 0).num ("tempo", l.tempo, 1)
     .num ("offsetBeats", l.offsetBeats, 0).num ("msOffset", l.msOffset, 0).num ("swing", l.swing, 0).str ("groups", l.groups).str ("chain", l.chain)
     .num ("coincidence", l.coincidence, 0).num ("mute", l.mute, 0).num ("drift", l.drift, 0)
     .numf ("level", l.level, d.level).numf ("pan", l.pan, 0).numf ("tune", l.tune, 0).numf ("decay", l.decay, 1).numf ("cutoff", l.cutoff, 1);
    if (l.mode == Mode::Span) o.raw ("mode", "\"span\"");
    if (! l.tempoMap.empty()) { std::string t = "["; for (auto& x : l.tempoMap) t += (t.size() > 1 ? "," : "") + Obj().num ("bar", x.bar, -1).num ("m", x.m, -1).end(); o.raw ("tempoMap", t + "]"); }
    if (l.morphOn || l.morphAmt != 0) o.raw ("morph", Obj().num ("on", l.morphOn, 0).num ("amt", l.morphAmt, 0).end());
    if (l.rotateAmt != 0 || l.rotateEvery != 1) o.raw ("rotate", Obj().num ("amt", l.rotateAmt, 0).num ("every", l.rotateEvery, 1).end());
    if (l.reset != Reset::Free || l.frameBars != 4) o.raw ("reset", Obj().str ("policy", l.reset == Reset::Truncate ? "truncate" : l.reset == Reset::Cadence ? "cadence" : "free").num ("frameBars", l.frameBars, 4).end());
    if (l.labelled != Concept::Auto) o.str ("concept", l.labelled == Concept::Rhythm ? "rhythm" : l.labelled == Concept::Meter ? "meter" : l.labelled == Concept::Tempo ? "tempo" : "base");
    if (! (l.build == GroupSpec {})) o.raw ("build", Obj().str ("A", l.build.a).str ("B", l.build.b).str ("C", l.build.c).str ("seq", l.build.seq).num ("unit", l.build.unit, 2).num ("offset", l.build.offset, 0).num ("bars", l.build.bars, 1).num ("octave", l.build.octave, 0).end());
    std::string steps = "[";
    for (int i = 0; i < kMaxSteps; ++i)
    {
        const auto& s = l.pattern[(size_t) i]; if (s == Step {}) continue;
        Obj x; x.num ("sub", s.sub, 1).num ("span", s.span, 1).numf ("prob", s.prob, 1).numf ("vel", s.vel, -1).numf ("nudge", s.nudge, 0).numf ("pitch", s.pitch, 0);
        if (s.nested()) { std::string n = "["; for (int k = 0; k < s.sub; ++k) n += (k ? "," : "") + std::to_string (s.nest[(size_t) k]); x.raw ("nest", n + "]"); }
        steps += (steps.size() > 1 ? ",[" : "[") + std::to_string (i) + "," + std::to_string (s.v) + (x.s.size() > 1 ? "," + x.end() : "") + "]";
    }
    return o.raw ("steps", steps + "]").end();
}
std::string presetToJson (const Preset& p)
{
    std::string lanes = "["; for (auto& l : p.lanes) lanes += (lanes.size() > 1 ? "," : "") + laneToJson (l);
    return Obj().str ("name", p.name).num ("bpm", p.bpm, 0).raw ("notes", Obj().str ("what", p.what).str ("numbers", p.numbers).str ("listen", p.listen).end()).raw ("lanes", lanes + "]").end();
}

std::vector<Preset> loadPresets (const std::string& text)
{
    const auto root = json::parse (text);
    std::vector<Preset> out;
    for (auto& v : root["presets"].a) out.push_back (readPreset (v));
    return out;
}
} // namespace polly
