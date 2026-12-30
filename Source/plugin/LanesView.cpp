// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "PluginEditor.h"

namespace polly
{
using juce::String; using selecta::ui::mono;

LanesView::LanesView (Editor& e) : ed (e), proc (e.proc) {}

juce::Rectangle<int> LanesView::partArea (Part p, int y)
{
    static constexpr int x[] { 0, 116, 204, 240, 255, 272, 289, 306, 323, kLabels };
    return { x[(int) p], y, x[(int) p + 1] - x[(int) p], kRow };
}
LanesView::Part LanesView::partAt (int x) const { for (int p = 0; p < (int) None; ++p) if (partArea ((Part) p, 0).contains (x, 1)) return (Part) p; return None; }

String LanesView::getTooltip()
{
    const auto m = getMouseXYRelative(); if (m.y < kTop) return {};
    const int i = laneAt (m.y); const auto& l = proc.groove().lanes[(size_t) i]; const auto nm = U (l.name);
    switch (partAt (m.x))
    {
        case Name:    return nm + ". Click to select this lane, or drop samples on it.";
        case ClockMenu:   return String (conceptName (conceptOf (l, proc.uiBpm))) + ": " + U (rhythmLabel (l)) + ". Pick a new clock for this lane.";
        case PatternMenu: return "Write a pattern into this lane: Euclidean, named rhythms, rotate, invert or clear";
        case Prev:    return "Previous sound for " + nm;
        case Next:    return "Next sound for " + nm;
        case Keep:    return proc.model().kept[(size_t) i] >= 0 ? "Kept: this sound stays in lane " + String (i + 1) + " when you change preset. Click to release." : "Keep this sound in lane " + String (i + 1) + " when you change preset";
        case Drift:   return proc.phraseLock().on() ? (l.drift ? "Drifting: this lane ignores Phrase Lock and keeps its own clock. Click to lock it." : "Let this lane drift: it keeps its own clock while the others come back on the phrase")
                                                    : "Phrase Lock is off, so every lane drifts already. Turn it on in the Perform tab.";
        case Mute:    return "Mute " + nm;
        case Solo:    return "Solo " + nm;
        case None:    break;
    }
    return {};
}

void LanesView::paint (juce::Graphics& g)
{
    for (int i = 0; i < kLanes; ++i)
    {
        const juce::Rectangle<int> r (0, kTop + i * kRow, getWidth(), kRow);
        if (i == ed.selected) { g.setColour (C (col::panel)); g.fillRect (r); }
        if (flashFor > 0 && ((flashLanes >> i) & 1u)) { g.setColour (C (col::sync, 0.12f)); g.fillRect (r); }
        if (i == dropLane) { g.setColour (C (col::acc)); g.drawRect (r); }
    }
    drawLabels (g);
    const auto right = getLocalBounds().withTrimmedLeft (kLabels);
    if (ed.view == "circle") drawCircle (g, right); else drawGrid (g, right);
}

LanesView::Phase LanesView::phaseOf (int i, double now) const
{
    const auto heard = proc.heardLanes(); const auto& l = heard[(size_t) i]; const double bpm = proc.uiBpm, cyc = cycleLen (l, bpm);
    if (cyc <= 0) return {};
    const double lp = lanePosition (l, proc.phraseLock(), now, bpm), in = lp - std::floor (lp / cyc) * cyc;
    double rate = l.tempo; if (! l.tempoMap.empty()) rate = Clock (l).rate (now);
    const double start = now - in / std::max (0.01, rate), off = start - std::round (start / 4) * 4;
    return { std::clamp ((int) std::floor (in / stepDur (l, bpm) + 1e-6), 0, l.len - 1), off * 60000 / bpm };
}

void LanesView::drawLabels (juce::Graphics& g)
{
    const auto& gr = proc.groove(); const auto& bank = *proc.model().bank; const uint32_t solo = proc.solo; const bool locked = proc.phraseLock().on();
    for (int i = 0; i < kLanes; ++i)
    {
        const int y = kTop + i * kRow; const auto& l = gr.lanes[(size_t) i]; const bool has = l.hasHits || l.coincidence, sel = i == ed.selected;
        g.setColour (C (col::row[(size_t) i], has ? 1.f : 0.35f)); g.fillEllipse (2, (float) y + kRow / 2 - 3.5f, 7, 7);
        g.setColour (C (sel ? col::ink : has ? col::ink2 : col::mute)); g.setFont (mono (13, sel));
        g.drawText (U (l.name) + (l.coincidence ? U (" \u25ce") : String()), 16, y + 5, 98, 16, juce::Justification::centredLeft);
        String sub = U (bank[(size_t) l.sound].raw->name);
        if (l.hasHits) { const auto p = phaseOf (i, ed.now); const int ms = juce::roundToInt (p.ms); sub << U (" \u00b7 ") << p.step + 1 << "/" << l.len; if (ms != 0) sub << (ms > 0 ? " +" : " ") << ms << "ms"; }
        g.setColour (C (col::mute)); g.setFont (mono (10)); g.drawText (sub, 16, y + 21, 98, 13, juce::Justification::centredLeft);
        g.setFont (mono (11)); g.setColour (C (col::ink2)); g.drawText (U (clockLabel (l)) + U (" \u25be"), partArea (ClockMenu, y), juce::Justification::centredLeft);
        g.setColour (C (col::mute)); g.drawText (U ("pat\u25be"), partArea (PatternMenu, y), juce::Justification::centredLeft);
        const bool kept = proc.model().kept[(size_t) i] >= 0, muted = l.mute || proc.laneMuteParam (i), grouped = ! muted && ((proc.mutedLanes() >> i) & 1u);
        const std::tuple<Part, const char*, uint32_t> marks[] { { Prev, "\u2039", col::mute }, { Next, "\u203a", col::mute }, { Keep, "L", kept ? col::acc : col::mute },
            { Drift, "D", locked && l.drift ? col::acc : locked ? col::mute : col::beat }, { Mute, "M", muted || grouped ? col::warn : col::mute }, { Solo, "S", (solo >> i) & 1u ? col::sync : col::mute } };
        for (auto [part, t, c] : marks) { g.setColour (C (c, part == Mute && grouped ? 0.6f : 1.f)); g.setFont (mono (12, c == col::acc || c == col::warn || c == col::sync)); g.drawText (U (t), partArea (part, y), juce::Justification::centred); }
    }
}

static float dotSize (float v) { return 7 + 9 * juce::jlimit (0.f, 1.f, v); }
static void dot (juce::Graphics& g, float x, float cy, float size, juce::Colour c, bool current = false)
{
    g.setColour (c); g.fillEllipse (x - size / 2, cy - size / 2, size, size);
    if (current) { g.setColour (C (col::ink)); g.drawEllipse (x - size / 2 - 2.5f, cy - size / 2 - 2.5f, size + 5, size + 5, 1); }
}
static void trail (juce::Graphics& g, float x0, float x1, float cy, juce::Colour c)
{
    if (x1 - x0 < 4) return;
    g.setColour (c.withMultipliedAlpha (0.55f)); for (float x = x0 + 3; x < x1; x += 5) g.fillRect (std::round (x), cy - 1, std::min (2.f, x1 - x), 2.f);
}

void LanesView::drawTuplet (juce::Graphics& g, const Step& st, float xa, float y, float cw, float slot, juce::Colour c, float a, float ring, float right)
{
    const int n = st.sub; const float part = cw / (float) n, nx = st.nudge * slot, cy = y + kRow / 2 + 3, mid = xa + cw / 2, by = y + 7, v = st.velocity();
    const String lab = st.span > 1 ? String (n) + ":" + String (st.span) : String (n);
    g.setFont (mono (9)); const float tw = (float) juce::GlyphArrangement::getStringWidthInt (mono (9), lab) + 6;
    if (cw > tw + 8)
    {
        g.setColour (c.withAlpha (0.7f));
        g.fillRect (xa, by, 1.f, 4.f); g.fillRect (xa, by, cw / 2 - tw / 2, 1.f); g.fillRect (mid + tw / 2, by, cw / 2 - tw / 2, 1.f); g.fillRect (xa + cw - 1, by, 1.f, 4.f);
        g.setColour (C (col::ink2)); g.drawText (lab, juce::Rectangle<float> (tw, 12).withCentre ({ mid, by }), juce::Justification::centred, false);
    }
    const bool nested = st.nested();
    for (int j = 0; j < n; ++j)
    {
        const float px = xa + (float) j * part; const int m = nested ? std::max<int> (1, st.nest[(size_t) j]) : 1;
        if (m > 1 && part > 14)
        {
            const float ny = y + 14, t2 = 10, m2 = px + part / 2;
            g.setColour (C (col::ink2, 0.4f)); g.fillRect (px + 2, ny, std::max (0.f, part / 2 - 2 - t2 / 2), 1.f); g.fillRect (m2 + t2 / 2, ny, std::max (0.f, part / 2 - 2 - t2 / 2), 1.f);
            g.setColour (C (col::mute)); g.drawText (String (m), juce::Rectangle<float> (12, 10).withCentre ({ m2, ny }), juce::Justification::centred, false);
        }
        for (int k = 0; k < m; ++k)
        {
            const float hx = px + (float) k * part / (float) m + nx, size = std::max (3.f, std::min (dotSize (j || k ? v * 0.8f : v), part / (float) m - 1.5f));
            if (j == n - 1 && k == m - 1) trail (g, hx + size / 2, std::min (right, hx + ring), cy, c);
            dot (g, hx, cy, size, c.withMultipliedAlpha (a));
        }
    }
}

void LanesView::drawGrid (juce::Graphics& g, juce::Rectangle<int> r)
{
    const auto& gr = proc.groove(); const double bpm = proc.uiBpm, W = ed.window * 4, ws = std::floor (ed.now / W) * W, we = ws + W; const auto lock = proc.phraseLock();
    const float x0 = (float) r.getX() + 10, x1 = (float) r.getRight() - 10; const auto X = [&] (double b) { return x0 + (float) ((b - ws) / W) * (x1 - x0); }; const float pxBeat = (x1 - x0) / (float) W;
    if (const int lk = lock.bars * 2 + (int) lock.landing; evChanges != proc.changes || evStart != ws || evLen != W || evBpm != bpm || evLock != lk || evSlip != proc.uiSlip)
    {
        const auto heard = proc.heardLanes(); evSlip = proc.uiSlip;
        evChanges = proc.changes; evStart = ws; evLen = W; evBpm = bpm; evLock = lk;
        for (int i = 0; i < kLanes; ++i)
        {
            auto& v = events[(size_t) i]; v.clear(); forEachLocked (heard[(size_t) i], lock, ws, we, bpm, false, [&] (const Event& e, int64_t) { v.push_back (e); });
            std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.b < b.b; });
        }
    }
    g.setFont (mono (10));
    for (int k = 0; k < (int) W; ++k)
    {
        const int b = (int) ws + k; const float x = X (b); const bool isBar = b % 4 == 0, phrase = isBar && lock.on() && (b / 4) % lock.bars == 0;
        if (isBar) { g.setColour (C (phrase ? col::acc : col::ink2)); g.drawText (String (b / 4 + 1), juce::Rectangle<float> (40, 14).withCentre ({ x, 10 }), juce::Justification::centred, false); }
        else if (pxBeat > 26) { g.setColour (C (col::mute)); g.drawText ("." + String (b % 4 + 1), juce::Rectangle<float> (30, 14).withCentre ({ x, 10 }), juce::Justification::centred, false); }
        if (isBar && k > 0) { g.setColour (phrase ? C (col::acc, 0.5f) : C (col::faint)); g.fillRect (std::round (x), (float) kTop, 1.f, (float) kRow * kLanes); }
    }
    boxes.clear();
    const uint32_t muted = proc.mutedLanes(), solo = proc.solo; const bool playing = proc.uiPlaying;
    for (int li = 0; li < kLanes; ++li)
    {
        const auto& l = gr.lanes[(size_t) li]; const auto& ev = events[(size_t) li]; const float y = (float) (kTop + li * kRow), cy = y + kRow / 2; const auto c = C (col::row[(size_t) li]);
        const bool audible = ! l.mute && ! ((muted >> li) & 1u) && (solo == 0 || ((solo >> li) & 1u)); const double rate = std::max (0.01, Clock (l).rate (ed.now)), d = stepDur (l, bpm) / rate;
        for (int pass = 0; pass < 2; ++pass)          // trails and empty steps first, hits on top
            for (size_t k = 0; k < ev.size(); ++k)
            {
                const auto& e = ev[k]; const float xa = X (e.b), slot = (k + 1 < ev.size() ? X (ev[k + 1].b) : std::min (X (we), X (e.b + d))) - xa; const auto& st = l.pattern[(size_t) e.idx];
                if (pass == 0)
                {
                    if (e.cycleStart && l.hasHits) { g.setColour (C (col::ink2, 0.5f)); g.fillRect (std::round (xa), y + 4, 1.f, 6.f); }
                    if (l.groupStart[(size_t) e.idx]) { g.setColour (C (col::beat)); g.fillRect (std::round (xa), y + kRow - 6, std::max (3.f, slot - 3), 1.f); }
                }
                if (e.covered) continue;
                const float cw = std::max (2.f, slot * (float) (st.v ? st.span : 1) - 1);
                if (pass == 0)
                {
                    boxes.push_back ({ xa, std::max (8.f, st.v && st.span > 1 ? cw : slot), li, e.idx });
                    if (! st.v || st.nudge != 0) { g.setColour (C (std::abs (e.b - std::round (e.b)) < 1e-6 ? 0x5A5C52 : col::beat)); g.fillEllipse (xa - 1.6f, cy - 1.6f, 3.2f, 3.2f); }
                }
                if (! st.v) continue;
                const double secs = proc.soundSeconds (l.sound) / std::pow (2.0, (l.tune + st.pitch) / 12.0) * (l.decay < 0.999f ? l.decay : 1.f);
                const float ring = (float) (secs * bpm / 60) * pxBeat, a = (audible ? 1.f : 0.3f) * (st.prob < 1 ? 0.45f : 1.f);
                if (st.span == 1 && st.sub == 1 && ! st.nested())
                {
                    const float size = std::min (dotSize (st.velocity()), std::max (3.f, slot - 1)), hx = xa + st.nudge * slot;
                    if (pass == 0) trail (g, hx + size / 2, std::min (x1, hx + ring), cy, c);
                    else dot (g, hx, cy, size, c.withAlpha (a), playing && ed.now >= e.b && ed.now < e.b + d);
                }
                else if (pass == 1) drawTuplet (g, st, xa, y, cw, slot, c, a, ring, x1);
            }
    }
    const bool full = flashFor > 0 && flashFull; g.setColour (C (full ? col::sync : col::acc)); g.fillRect (std::round (X (ed.now)), (float) kTop - 4, full ? 2.f : 1.f, (float) kRow * kLanes + 4);
}

void LanesView::drawCircle (juce::Graphics& g, juce::Rectangle<int> r)
{
    boxes.clear();
    const auto& gr = proc.groove(); const auto heard = proc.heardLanes(); const double bpm = proc.uiBpm; const auto lock = proc.phraseLock();
    std::vector<int> act; for (int i = 0; i < kLanes; ++i) if (gr.lanes[(size_t) i].hasHits || i == ed.selected) act.push_back (i);
    const float cx = (float) r.getCentreX(), cy = (float) r.getCentreY(), R = (float) std::min (r.getWidth(), r.getHeight()) / 2 - 18, r0 = std::max (28.f, R * 0.22f), tau = juce::MathConstants<float>::twoPi; const int n = (int) act.size();
    const auto at = [&] (float turn, float rad) { const float a = turn * tau - tau / 4; return juce::Point<float> (cx + std::cos (a) * rad, cy + std::sin (a) * rad); };
    { const float dash[] { 3, 4 }; g.setColour (C (col::mute, 0.5f)); g.drawDashedLine ({ { cx, cy }, at ((float) (ed.now / 4 - std::floor (ed.now / 4)), R + 6) }, dash, 2); }
    std::array<double, kMaxSteps> offs; std::array<StepHit, kMaxStepHits> sh;
    for (int k = 0; k < n; ++k)
    {
        const int i = act[(size_t) k]; const auto& l = heard[(size_t) i]; const float rad = n == 1 ? R : r0 + (R - r0) * (float) k / (float) (n - 1); const auto c = C (col::row[(size_t) i]);
        const double cyc = cycleLen (l, bpm), lp = lanePosition (l, lock, ed.now, bpm), d = stepDur (l, bpm); const auto turn = (int64_t) std::floor (lp / cyc); const float ph = (float) (lp / cyc - (double) turn);
        stepOffsets (l, bpm, offs);
        const bool flash = flashFor > 0 && ((flashLanes >> i) & 1u);
        g.setColour (C (flash ? col::sync : i == ed.selected ? col::mute : col::beat)); g.drawEllipse (cx - rad, cy - rad, rad * 2, rad * 2, flash ? 2.f : 1.f);
        const float dr = juce::jlimit (2.5f, 6.f, (R - r0) / (float) std::max (1, n) / 3.2f);
        for (int s = 0; s < l.len; ++s)
        {
            const int pi = patternIndex (l, s, turn); const auto& st = l.pattern[(size_t) pi]; const bool cov = l.covered[(size_t) pi], on = st.v && ! cov; if (cov) continue;
            const int hits = on ? stepHits (st, d, sh) : 1; if (! on) sh[0] = {};
            for (int h = 0; h < hits; ++h)
            {
                const auto p = at ((float) ((offs[(size_t) s] + (on ? st.nudge * d : 0) + sh[(size_t) h].o) / cyc), rad); const bool big = on && st.v == 2 && h == 0;
                const float q = on ? (big ? dr * 1.25f : hits > 1 ? dr * 0.75f : dr) : dr * 0.45f;
                g.setColour (on ? c.withAlpha (big ? 1.f : st.vel >= 0 ? std::max (0.3f, st.vel) : 0.65f) : C (col::beat)); g.fillEllipse (p.x - q, p.y - q, q * 2, q * 2);
            }
        }
        g.setColour (c); g.drawLine ({ at (ph, rad - 7), at (ph, rad + 7) }, 2);
        g.setColour (C (i == ed.selected ? col::ink : col::mute)); g.setFont (mono (11)); g.drawText (U (l.name), (int) cx + 7, (int) (cy - rad) - 8, 120, 16, juce::Justification::centredLeft);
    }
    const auto text = [&] (const String& t, float dy, float size, uint32_t cc) { g.setColour (C (cc)); g.setFont (mono (size, size > 12)); g.drawText (t, juce::Rectangle<float> (150, 18).withCentre ({ cx, cy + dy }), juce::Justification::centred, false); };
    if (ed.fc.full) { const double b = (*ed.fc.full - ed.now) / 4; text (b < 10 ? String (std::max (0.0, b), 1) : String ((int) std::ceil (b)), -8, 15, flashFor > 0 && flashFull ? col::sync : col::ink); text ("bars to realign", 9, 10, col::mute); }
    else if (ed.fc.lanes.size() > 1) text ("no realignment", 0, 10, col::mute);
}

void LanesView::advance (double beat, bool playing)
{
    flashFor = std::max (0.0, flashFor - 1.0 / 30);
    if (playing && beat > lastBeat && beat - lastBeat < 1)
    {
        const auto heard = proc.heardLanes(); const auto lock = proc.phraseLock(); const uint32_t on = soundingLanes (heard, proc.mutedLanes(), proc.solo); const double bpm = proc.uiBpm;
        std::vector<std::pair<double, int>> starts;
        for (int i = 0; i < kLanes; ++i) if ((on >> i) & 1u) for (double b : cycleStarts (heard[(size_t) i], lastBeat, beat, bpm, lock)) starts.push_back ({ b, i });
        std::sort (starts.begin(), starts.end());
        for (size_t k = 0; k < starts.size();)
        {
            uint32_t ids = 0; size_t e = k; bool differ = false; double first = -1;
            for (; e < starts.size() && starts[e].first - starts[k].first < 1e-6; ++e) { ids |= 1u << starts[e].second; const double p = songPeriod (heard[(size_t) starts[e].second], bpm, lock); if (first < 0) first = p; else differ |= std::abs (p - first) > 1e-9; }
            if (differ) { flashFor = 0.3; flashLanes = ids; flashFull = ids == on; }
            k = e;
        }
    }
    lastBeat = beat; repaint();
}

const LanesView::Box* LanesView::boxAt (juce::Point<int> p) const
{
    const int li = (p.y - kTop) / kRow; if (p.y < kTop || li >= kLanes) return nullptr;
    for (auto& b : boxes) if (b.lane == li && (float) p.x >= b.x - 8 && (float) p.x <= b.x + b.w - (b.w > 16 ? 8 : 0)) return &b;
    return nullptr;
}
void LanesView::mouseDown (const juce::MouseEvent& e)
{
    drag = {};
    if (e.y < kTop || e.y >= kTop + kRow * kLanes) return;
    const int i = laneAt (e.y);
    if (e.x < kLabels)
    {
        ed.select (i);
        switch (partAt (e.x))
        {
            case ClockMenu:   clockMenu (i); break;
            case PatternMenu: patternMenu (i); break;
            case Prev: case Next: { proc.setLaneSound (i, proc.groove().lanes[(size_t) i].sound + (partAt (e.x) == Next ? 1 : -1)); const auto& l = proc.groove().lanes[(size_t) i]; ed.say (U (l.name) + ": " + U ((*proc.model().bank)[(size_t) l.sound].raw->name) + ". Kept in lane " + String (i + 1) + " across presets (L to release)."); break; }
            case Keep:    { const bool k = proc.model().kept[(size_t) i] < 0; proc.keepSound (i, k); ed.say (k ? "Lane " + String (i + 1) + " keeps its sound when you change preset." : "Lane " + String (i + 1) + " released: presets choose its sound again."); break; }
            case Drift:   if (! proc.phraseLock().on()) { ed.say ("Every lane drifts while Phrase Lock is off. Set a phrase length in the Perform tab first."); break; }
                          { const bool d = ! proc.groove().lanes[(size_t) i].drift; proc.editLane (d ? "Let lane drift" : "Lock lane", i, [d] (Lane& l) { l.drift = d; }); ed.say (d ? U (proc.groove().lanes[(size_t) i].name) + " keeps drifting while the others come back on the phrase." : "Back on the phrase."); } break;
            case Mute:    proc.toggleMute (i); break;
            case Solo:    proc.solo ^= 1u << i; ++proc.changes; break;
            default: break;
        }
        return;
    }
    if (ed.view != "grid") return;
    const auto* b = boxAt (e.getPosition());
    if (b == nullptr) { ed.select (i); return; }
    const auto hit = *b;
    if (e.mods.isPopupMenu()) { ed.select (hit.lane, hit.step); ed.showTab ("Pattern"); return; }
    const auto& st = proc.groove().lanes[(size_t) hit.lane].pattern[(size_t) hit.step];
    drag = { true, false, e.mods.isShiftDown(), st.v != 0, hit.lane, hit.step, e.y, st.velocity() }; ++gesture;
}
void LanesView::mouseDrag (const juce::MouseEvent& e)
{
    if (! drag.on || ! drag.hit) return;
    const int dy = drag.y - e.y; if (! drag.moved && std::abs (dy) < 4) return;
    drag.moved = true;
    const float v = std::round (juce::jlimit (0.1f, 1.f, drag.v0 + (float) dy / (e.mods.isShiftDown() ? 400.f : 100.f)) * 100) / 100;
    proc.editLane ("Velocity", drag.lane, [&] (Lane& l) { l.pattern[(size_t) drag.step].vel = v; }, "vel" + String (gesture));
    ed.say (U (proc.groove().lanes[(size_t) drag.lane].name) + " step " + String (drag.step + 1) + ": velocity " + String (juce::roundToInt (v * 127)) + " of 127");
}
void LanesView::mouseUp (const juce::MouseEvent&)
{
    if (! drag.on) return;
    const auto d = drag; drag = {}; if (d.moved) { proc.history.endGesture(); return; }
    ed.select (d.lane);
    proc.editLane (d.accent ? "Accent" : d.hit ? "Remove hit" : "Add hit", d.lane, [&] (Lane& l) { auto& s = l.pattern[(size_t) d.step]; s.v = d.accent ? (s.v == 2 ? 1 : 2) : (s.v ? 0 : 1); });
}
void LanesView::filesDropped (const juce::StringArray& f, int, int y) { dropLane = -1; const int i = laneAt (y); ed.say (proc.loadSamples (f, i)); ed.select (i); }

void LanesView::clockMenu (int i)
{
    juce::PopupMenu m; const auto& l = proc.groove().lanes[(size_t) i];
    struct Pick { int kind; double a, b; }; auto picks = std::make_shared<std::vector<Pick>>();
    const auto item = [&] (const String& t, Pick p, bool tick = false) { picks->push_back (p); m.addItem ((int) picks->size(), t, true, tick); };
    m.addSectionHeader ("Polymeter: steps"); for (int n : { 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 16, 24, 32 }) item (String (n) + " steps", { 0, (double) n, 0 }, l.mode == Mode::Grid && l.spanSec == 0 && l.len == n);
    m.addColumnBreak(); m.addSectionHeader ("Polyrhythm: notes in a span"); for (auto [n, b] : { std::pair { 2, 4 }, { 3, 4 }, { 5, 4 }, { 6, 4 }, { 7, 4 }, { 3, 2 }, { 4, 3 }, { 5, 3 }, { 7, 8 } }) item (String (n) + " in " + String (b) + " beats", { 1, (double) n, (double) b }, l.mode == Mode::Span && l.len == n && l.spanBeats == b);
    m.addColumnBreak(); m.addSectionHeader ("Polytempo: ratio to host");
    for (auto [v, n] : { std::pair { 1.0, "1:1" }, { 1.5, "3:2" }, { 4.0 / 3, "4:3" }, { 1.25, "5:4" }, { 2.0 / 3, "2:3" }, { 0.75, "3:4" }, { 1.005, "201:200 (phase twin)" }, { std::sqrt (2.0) / 2, "\u221a2:2" } }) item (U ("\u00d7 ") + U (n), { 2, v, 0 }, l.tempoMap.empty() && std::abs (l.tempo - v) < 1e-9);
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (partArea (ClockMenu, kTop + i * kRow))), [safe = juce::Component::SafePointer (this), picks, i] (int r)
    {
        if (r <= 0 || safe == nullptr) return;
        const auto p = (*picks)[(size_t) r - 1];
        safe->proc.editLane ("Change clock", i, [&] (Lane& l)
        {
            const auto ensure = [&] (bool all) { for (int k = 0; k < l.len; ++k) if (l.pattern[(size_t) k].v) return; for (int k = 0; k < (all ? l.len : 1); ++k) l.pattern[(size_t) k].v = k ? 1 : 2; };
            if (p.kind == 0) { if (l.mode != Mode::Grid || l.spanSec > 0) l.div = 4; l.mode = Mode::Grid; l.spanSec = 0; l.len = (int) p.a; ensure (false); }
            else if (p.kind == 1) { l.mode = Mode::Span; l.spanSec = 0; l.len = (int) p.a; l.spanBeats = p.b; ensure (true); }
            else { l.tempo = p.a; l.tempoMap.clear(); }
        });
    });
}
void LanesView::patternMenu (int i)
{
    juce::PopupMenu m; const int n = proc.groove().lanes[(size_t) i].len; auto picks = std::make_shared<std::vector<std::string>>();
    const auto item = [&] (const String& t, const std::string& p) { picks->push_back (p); m.addItem ((int) picks->size(), t); };
    m.addSectionHeader ("Euclidean: k hits over " + String (n));
    for (int k = 1, shown = 0; k < n && shown < 12; ++k) if (n <= 16 || k % std::max (1, juce::roundToInt (n / 16.0)) == 0) { item ("E(" + String (k) + "," + String (n) + ")", euclid (k, n)); ++shown; }
    m.addColumnBreak(); m.addSectionHeader ("Named patterns");
    for (auto& p : namedPatterns()) { const int len = (int) std::strlen (p.p); if (len == n || (n % len == 0 && n <= 32)) item (U (p.name), p.p); }
    m.addSectionHeader ("Edit"); item ("Downbeat only", "X" + std::string ((size_t) n - 1, '.')); item ("Every step", "X" + std::string ((size_t) n - 1, 'x')); item (U ("Rotate \u2192"), ">"); item (U ("Rotate \u2190"), "<"); item ("Invert", "!"); item ("Clear", ".");
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (partArea (PatternMenu, kTop + i * kRow))), [safe = juce::Component::SafePointer (this), picks, i] (int r)
    {
        if (r <= 0 || safe == nullptr) return;
        const auto p = (*picks)[(size_t) r - 1];
        safe->proc.editLane (p == "." ? "Clear lane" : "Write pattern", i, [&] (Lane& l)
        {
            if (p == ">" || p == "<") rotatePattern (l, p == ">" ? 1 : -1);
            else if (p == "!") for (int k = 0; k < l.len; ++k) l.pattern[(size_t) k].v = l.pattern[(size_t) k].v ? 0 : 1;
            else writePattern (l, p);
        });
    });
}
} // namespace polly
