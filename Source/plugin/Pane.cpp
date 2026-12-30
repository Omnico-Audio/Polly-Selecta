// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "PluginEditor.h"

namespace polly
{
using juce::String; using selecta::ui::mono; using namespace selecta;

juce::AttributedString rich (const String& t, float size, uint32_t normal, uint32_t bright, juce::Justification j)
{
    juce::AttributedString a; a.setJustification (j); a.setWordWrap (juce::AttributedString::byWord); a.setLineSpacing (size * 0.35f);
    bool on = false; for (auto rest = t; rest.isNotEmpty();) { const int k = rest.indexOfChar ('*'); a.append (k < 0 ? rest : rest.substring (0, k), mono (size, false), C (on ? bright : normal)); on = ! on; rest = k < 0 ? String() : rest.substring (k + 1); }
    return a;
}
int heightOf (const juce::AttributedString& a, int w) { juce::TextLayout t; t.createLayout (a, (float) std::max (20, w)); return (int) std::ceil (t.getHeight()); }

struct Pane::Item : juce::Component
{
    String label, help, value; bool full = false; juce::AttributedString body; bool hasBody = false; int fixed = 0; uint32_t helpCol = col::mute;
    juce::OwnedArray<juce::Component> kids;
    template <typename T> T* own (T* c) { kids.add (c); addAndMakeVisible (c); return c; }
    int top() const { return label.isEmpty() ? 0 : 20; }
    int place (int w)
    {
        int h = top();
        if (hasBody) h += heightOf (body, w) + 4;
        if (fixed > 0) { for (auto* k : kids) k->setBounds (0, h, w, fixed); h += fixed; }
        else if (kids.size() > 0) { std::vector<juce::Component*> v (kids.begin(), kids.end()); h += ui::flow (v, { 0, h, w, 1000 }, 24, 6); }
        if (help.isNotEmpty()) h += 6 + heightOf (rich (help, 11, helpCol, col::ink), w);
        return h;
    }
    void paint (juce::Graphics& g) override
    {
        const auto w = getWidth();
        if (label.isNotEmpty()) { g.setFont (mono (11)); g.setColour (C (col::mute)); g.drawText (label, 0, 0, w, 16, juce::Justification::centredLeft); if (value.isNotEmpty()) { g.setColour (C (col::ink)); g.setFont (mono (14)); g.drawText (value, 0, 0, w, 16, juce::Justification::centredRight); } }
        if (hasBody) body.draw (g, { 0, (float) top(), (float) w, (float) getHeight() });
        if (help.isNotEmpty()) { const auto a = rich (help, 11, helpCol, col::ink); const int h = heightOf (a, w); a.draw (g, { 0, (float) (getHeight() - h), (float) w, (float) h + 4 }); }
    }
};

/** A thin bar that fills from the left, or from the middle for settings that go both ways. Double-click resets. */
struct Bar : juce::Slider
{
    Bar() { setSliderStyle (juce::Slider::LinearHorizontal); setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); setScrollWheelEnabled (false); }
    void paint (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), cy = (float) getHeight() / 2, p = (float) valueToProportionOfLength (getValue()) * w, z = getMinimum() < 0 && getMaximum() > 0 ? (float) valueToProportionOfLength (0) * w : 0;
        g.setColour (C (col::track).brighter (0.08f)); g.fillRoundedRectangle (0, cy - 3, w, 6, 3); g.setColour (C (col::acc)); g.fillRoundedRectangle (std::min (p, z), cy - 3, std::abs (p - z), 6, 3);
        g.setColour (C (col::ink)); g.fillRect (juce::jlimit (0.f, w - 2, p - 1), cy - 7, 2.f, 14.f);
    }
};

/** Every step of the lane as a circle you can click, with its tuplet and nudge. */
struct Steps : juce::Component, juce::SettableTooltipClient
{
    explicit Steps (Editor& e) : ed (e) { setTooltip ("Click to switch a step on or off, Shift-click to accent, right-click to edit it below."); }
    static constexpr int d = 30, gap = 4;
    int perRow (int w) const { return std::max (1, (w + gap) / (d + gap)); }
    int heightFor (int w) const { return (ed.lane().len + perRow (w) - 1) / perRow (w) * (d + gap); }
    juce::Rectangle<int> cell (int i) const { const int n = perRow (getWidth()); return { i % n * (d + gap), i / n * (d + gap), d, d }; }
    void paint (juce::Graphics& g) override
    {
        const auto& l = ed.lane(); const auto c = C (col::row[(size_t) ed.selected]);
        for (int i = 0; i < l.len; ++i)
        {
            const auto r = cell (i).toFloat().reduced (1.5f); const auto& s = l.pattern[(size_t) i]; const bool cov = l.covered[(size_t) i];
            const float a = s.v == 0 ? 0 : s.vel >= 0 ? std::max (0.35f, s.vel) : s.v == 2 ? 1.f : 0.6f;
            if (cov) { g.setColour (C (col::beat)); g.drawEllipse (r, 1); } else { g.setColour (s.v ? c.withAlpha (a) : C (col::faint)); g.fillEllipse (r); }
            g.setFont (mono (10)); g.setColour (s.v && ! cov ? C (col::bg) : C (col::mute)); g.drawText (String (i + 1), r, juce::Justification::centred, false);
            g.setFont (mono (9, true)); g.setColour (C (col::ink));
            if (s.v && (s.sub > 1 || s.span > 1)) g.drawText (String (s.sub) + (s.span > 1 ? ":" + String (s.span) : String()) + (s.nested() ? "*" : ""), r.translated (6, -9), juce::Justification::centredRight, false);
            if (s.v && s.prob < 1) g.drawText ("?", r.translated (6, 9), juce::Justification::centredRight, false);
            if (s.v && s.nudge != 0) { g.setColour (C (col::ink)); g.fillRect (r.getCentreX() + s.nudge * 24 - 1.5f, r.getBottom() - 4, 3.f, 3.f); }
            if (l.groupStart[(size_t) i]) { g.setColour (C (col::ink2)); g.fillRect (r.getX() + 8, r.getBottom(), r.getWidth() - 16, 1.5f); }
            if (i == ed.pick) { g.setColour (C (col::ink)); g.drawEllipse (r.expanded (1), 1.4f); } else if (i == playing) { g.setColour (C (col::acc)); g.drawEllipse (r.expanded (1), 1.4f); }
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < ed.lane().len; ++i) if (cell (i).contains (e.getPosition()))
        {
            ed.select (ed.selected, i); if (e.mods.isPopupMenu() || e.mods.isAltDown()) return;
            const bool accent = e.mods.isShiftDown();
            ed.proc.editLane (accent ? "Accent" : "Step", ed.selected, [&] (Lane& l) { auto& s = l.pattern[(size_t) i]; s.v = accent ? (s.v == 2 ? 1 : 2) : (s.v ? 0 : 1); }); return;
        }
    }
    Editor& ed; int playing = -1;
};

Pane::Pane (Editor& e) : ed (e), proc (e.proc) {}
Pane::~Pane() = default;

Pane::Item& Pane::add (const String& label, const String& help, bool full)
{
    items.push_back (std::make_unique<Item>()); auto& i = *items.back(); i.label = label.toUpperCase(); i.help = help; i.full = full; addAndMakeVisible (i); return i;
}
void Pane::words (Item& i, const String& t) { i.body = rich (t, 12, col::ink2, col::ink); i.hasBody = true; }
void Pane::title (const String& big, const String& small) { auto& i = add ({}, {}, true); i.body = rich ("*" + big + "*   " + small, 12, col::mute, col::ink); i.hasBody = true; }
juce::TextButton* Pane::button (Item& i, const String& t, const String& tip, std::function<void()> f, bool on)
{
    auto* b = i.own (new juce::TextButton (t)); b->setTooltip (tip); b->setToggleState (on, juce::dontSendNotification); b->onClick = std::move (f); return b;
}
void Pane::combo (Item& i, const juce::StringArray& opts, int sel, std::function<void (int)> f, int w)
{
    auto* c = i.own (new juce::ComboBox()); c->addItemList (opts, 1); c->setSelectedItemIndex (sel, juce::dontSendNotification); c->setSize (w, 24); c->onChange = [c, f = std::move (f)] { if (c->getSelectedItemIndex() >= 0) f (c->getSelectedItemIndex()); };
}
static juce::TextEditor* field (const String& v, int w)
{
    auto* t = new juce::TextEditor(); t->setFont (mono (13)); t->setSize (w, 24); t->setIndents (4, 4); t->setSelectAllWhenFocused (true);
    t->setColour (juce::TextEditor::backgroundColourId, C (col::track)); t->setColour (juce::TextEditor::textColourId, C (col::ink)); t->setColour (juce::TextEditor::outlineColourId, C (col::beat)); t->setColour (juce::TextEditor::focusedOutlineColourId, C (col::acc));
    t->setColour (juce::TextEditor::highlightColourId, C (col::acc, 0.4f)); t->setText (v, false); return t;
}
void Pane::text (Item& i, const String& v, const String& hint, std::function<void (String)> f, int w, bool live)
{
    auto* t = i.own (field (v, w)); t->setTextToShowWhenEmpty (hint, C (0x5A5C52));
    auto last = std::make_shared<String> (v); const auto commit = [t, f = std::move (f), last] { if (t->getText() != *last) { *last = t->getText(); f (*last); } };
    if (live) t->onTextChange = commit; t->onReturnKey = commit; t->onFocusLost = commit;
}
void Pane::number (Item& i, double v, double lo, double hi, int dec, std::function<void (double)> f, int w)
{
    text (i, U (polly::number (v, dec)), {}, [this, lo, hi, f = std::move (f)] (String s) { const double x = s.replaceCharacter (',', '.').getDoubleValue(); f (juce::jlimit (lo, hi, std::isfinite (x) ? x : lo)); ed.paneDirty = true; }, w);
}
void Pane::check (Item& i, const String& label, bool on, std::function<void (bool)> f) { button (i, (on ? U ("\u25cf ") : U ("\u25cb ")) + label, {}, [f = std::move (f), on] { f (! on); }, on); }
void Pane::slider (const String& label, double v, double lo, double hi, double step, double def, std::function<String (double)> fmt, std::function<void (double, String)> f, const String& help)
{
    auto& i = add (label, help); i.value = fmt (v); i.fixed = 20;
    auto* s = i.own (new Bar()); s->setRange (lo, hi, step); s->setValue (v, juce::dontSendNotification); s->setDoubleClickReturnValue (true, def); if (help.isNotEmpty()) s->setTooltip (help + " Double-click to reset."); s->setTitle (label);
    s->onDragStart = [this] { ++gesture; }; s->onDragEnd = [this] { proc.history.endGesture(); };
    s->onValueChange = [this, s, &i, fmt = std::move (fmt), f = std::move (f), label] { own = true; f (s->getValue(), label + String (gesture)); i.value = fmt (s->getValue()); i.repaint(); };
}

static String pct (double v) { return String (juce::roundToInt (v * 100)) + "%"; }
static String signedPct (double v) { return (v > 0 ? "+" : "") + pct (v); }

void Pane::rebuild()
{
    for (auto& i : items) for (auto* k : i->kids) if (auto* t = dynamic_cast<juce::TextEditor*> (k)) { t->onFocusLost = nullptr; t->onReturnKey = nullptr; t->onTextChange = nullptr; }
    floor = nullptr; steps = nullptr; readout = nullptr; record = nullptr; guardItem = nullptr; items.clear();
    const auto& t = ed.tab;
    if (t == "Notes") notes(); else if (t == "Pattern") pattern(); else if (t == "Rhythm") rhythm(); else if (t == "Meter") meter(); else if (t == "Tempo") tempo();
    else if (t == "Sound") sound(); else if (t == "Kit") kit(); else if (t == "Perform") perform(); else output();
}
int Pane::layoutFor (int w)
{
    const int cols = std::max (1, (w + 28) / 288), cw = (w - (cols - 1) * 28) / cols; int y = 0, c = 0, rowH = 0;
    for (auto& i : items)
    {
        if (i->full && c > 0) { y += rowH + 20; c = 0; rowH = 0; }
        const int iw = i->full ? w : cw; i->setSize (iw, 10); if (auto* s = dynamic_cast<Steps*> (steps); s != nullptr && i->kids.contains (s)) i->fixed = s->heightFor (iw);
        const int h = i->place (iw); i->setBounds (i->full ? 0 : c * (cw + 28), y, iw, h); rowH = std::max (rowH, h);
        if (i->full) { y += h + 16; rowH = 0; } else if (++c == cols) { y += rowH + 20; c = 0; rowH = 0; }
    }
    if (c > 0) y += rowH + 20;
    setSize (w, y + 12); return y + 12;
}
void Pane::refresh()
{
    if (auto* s = dynamic_cast<Steps*> (steps)) { const int k = proc.uiPlaying ? ed.lanes.phaseOf (ed.selected, ed.now).step : -1; if (k != s->playing) { s->playing = k; s->repaint(); } }
    if (floor != nullptr && proc.heardSerial.load() != seenBar)
    {
        seenBar = proc.heardSerial; floor->setBar (proc.heardBar, proc.heardBars, proc.lastReading());
        if (guardItem != nullptr) { const auto n = U (guardNote (proc.lastGuard())); const auto h = n.isEmpty() ? String ("Off the floor? The guard puts back as little of the first, undrifted bar as it takes: kick first, then snare, then hats.") : n; if (h != guardItem->help) { guardItem->help = h; guardItem->repaint(); } }
    }
    if (record != nullptr) { record->setToggleState (proc.morphRecording, juce::dontSendNotification); record->setButtonText (proc.morphRecording ? "Stop recording" : proc.morphHasData ? "Record again" : "Record morph"); }
}

// ---- Notes --------------------------------------------------------------------------------------------------------------
void Pane::notes()
{
    const auto& g = proc.groove(); const auto& lib = proc.library();
    auto& start = add ("Start here", {}, true);
    std::vector<int> order; for (size_t i = 0; i < lib.size(); ++i) if (std::find (lib[i].sets.begin(), lib[i].sets.end(), "Start here") != lib[i].sets.end()) order.push_back ((int) i);
    std::sort (order.begin(), order.end(), [&] (int a, int b) { return lib[(size_t) a].startOrder < lib[(size_t) b].startOrder; });
    std::vector<PresetFacts> facts; for (int i : order) { PresetFacts f; f.index = i; f.name = lib[(size_t) i].name; f.family = lib[(size_t) i].tech.empty() ? "" : lib[(size_t) i].tech[0]; f.bpm = lib[(size_t) i].bpm; facts.push_back (f); }
    auto* list = start.own (new ui::StartHereList()); list->set (facts, order); list->onPick = [this] (int i) { ed.choosePreset (i); }; start.fixed = 54;
    if (g.preset < 0)
    {
        title (U (g.name), {}); auto& i = add ({}, {}, true);
        words (i, g.name == "Init" ? "An empty starting point: eight lanes in the standard order, all 16 steps, nothing playing. Build from here, then [Write] it as your own preset."
                                   : "Your preset. Write saves over your own presets only, and Copy makes a new one. Factory presets are never changed. Samples you dropped in are saved inside it.");
        return;
    }
    const auto& p = lib[(size_t) g.preset]; title (U (p.name), g.dirty ? "edited" : "");
    juce::StringArray tags; for (auto* v : { &p.sets, &p.tech, &p.genre, &p.origin }) for (auto& t : *v) tags.add (U (t)); tags.add (juce::StringArray { "Beginner", "Intermediate", "Advanced", "Extreme" }[juce::jlimit (0, 3, p.level - 1)]);
    auto& i = add ({}, {}, true); auto t = tags.joinIntoString (U (" \u00b7 ")) + "\n\n" + U (p.what); if (! p.numbers.empty()) t << "\n\n*The numbers.* " << U (p.numbers); if (! p.listen.empty()) t << "\n\n*Listen.* " << U (p.listen); words (i, t);
    if (! p.sources.empty()) { auto& s = add ("Sources", {}, true); for (auto& [n, u] : p.sources) button (s, U (n), U (u), [u = u] { juce::URL (U (u)).launchInDefaultBrowser(); }); }
}

// ---- Pattern ------------------------------------------------------------------------------------------------------------
static String laneTitle (const Lane& l, double bpm) { return String (conceptName (conceptOf (l, bpm))) + U (" \u00b7 ") + U (rhythmLabel (l)) + (! l.tempoMap.empty() ? U (" \u00b7 tempo staircase") : l.tempo != 1 ? U (" \u00b7 tempo ") + U (ratioLabel (l.tempo)) : String()); }
void Pane::pattern()
{
    const auto& l = ed.lane(); const int li = ed.selected; title (U (l.name).toUpperCase(), laneTitle (l, proc.uiBpm));
    auto& st = add ({}, {}, true); steps = st.own (new Steps (ed)); st.fixed = 34;
    auto& b = add ({}, ed.pick < 0 ? "Right-click a step, here or in the grid, for tuplets, nesting, nudge, velocity, pitch and probability." : "", true);
    button (b, "Clear lane", "Remove every hit from this lane", [this, li] { proc.editLane ("Clear lane", li, [] (Lane& x) { x.pattern.fill ({}); }); });
    button (b, "Every step", "Turn on every step", [this, li] { proc.editLane ("Every step", li, [] (Lane& x) { for (int i = 0; i < x.len; ++i) if (! x.pattern[(size_t) i].v) x.pattern[(size_t) i].v = 1; }); });
    button (b, U ("Shift \u2190"), "Move the pattern one step earlier", [this, li] { proc.editLane ("Shift", li, [] (Lane& x) { rotatePattern (x, -1); }); });
    button (b, U ("Shift \u2192"), "Move the pattern one step later", [this, li] { proc.editLane ("Shift", li, [] (Lane& x) { rotatePattern (x, 1); }); });
    if (ed.pick < 0 || ed.pick >= l.len) return;
    const int k = ed.pick; const auto& s = l.pattern[(size_t) k];
    const auto set = [this, li, k] (const String& what, std::function<void (Step&)> f, const String& g = {}) { proc.editLane (what, li, [&] (Lane& x) { f (x.pattern[(size_t) k]); }, g); };
    auto& on = add ("Step " + String (k + 1)); combo (on, { "Off", "On", "Accent" }, s.v, [set] (int v) { set ("Step", [v] (Step& x) { x.v = (uint8_t) v; }); }, 120);
    auto& tu = add ("Tuplet", String (s.sub) + " in the space of " + String (s.span) + " step" + (s.span > 1 ? "s" : "") + ". A tuplet across several steps silences the steps it covers.");
    juce::StringArray subs, spans; for (int i = 1; i <= kMaxSub; ++i) subs.add (i == 1 ? "Single hit" : String (i) + " hits"); for (int i = 1; i <= 8; ++i) spans.add ("across " + String (i) + (i > 1 ? " steps" : " step"));
    combo (tu, subs, s.sub - 1, [set] (int v) { set ("Tuplet", [v] (Step& x) { x.sub = (uint8_t) (v + 1); x.nest = {}; if (! x.v && v > 0) x.v = 1; }); }, 120); combo (tu, spans, s.span - 1, [set] (int v) { set ("Tuplet", [v] (Step& x) { x.span = (uint8_t) (v + 1); if (! x.v && v > 0) x.v = 1; }); }, 130);
    juce::StringArray nest, eg; for (int i = 0; i < s.sub; ++i) { if (s.nested()) nest.add (String (s.nest[(size_t) i])); eg.add (s.sub == 3 ? (i < 2 ? "5" : "6") : "2"); }
    auto& ne = add ("Nested split", "Split each of the " + String (s.sub) + " parts again, for example " + eg.joinIntoString (",") + (s.sub == 3 ? " (The Black Page)" : "") + ". One number per part, 1 to 9.");
    text (ne, nest.joinIntoString (","), eg.joinIntoString (","), [this, set, n = (int) s.sub] (String t)
    {
        juce::StringArray a; a.addTokens (t, ", /", ""); a.removeEmptyStrings();
        if (! a.isEmpty() && a.size() != n) { ed.say ("Enter " + String (n) + " number" + (n > 1 ? "s" : "") + " from 1 to 9, one per part."); ed.paneDirty = true; return; }
        for (auto& x : a) if (x.getIntValue() < 1 || x.getIntValue() > 9) { ed.say ("Each part can be split into 1 to 9."); ed.paneDirty = true; return; }
        set ("Nested split", [a] (Step& x) { x.nest = {}; for (int i = 0; i < a.size(); ++i) x.nest[(size_t) i] = (uint8_t) a[i].getIntValue(); if (! x.v) x.v = 1; });
    }, 150);
    slider ("Nudge", s.nudge, -0.5, 0.5, 0.01, 0, signedPct, [set] (double v, String g) { set ("Nudge", [v] (Step& x) { x.nudge = (float) v; }, g); }, "Early or late by a share of the step. Drawn shifted against its slot in the grid.");
    slider ("Velocity", s.velocity(), 0.1, 1, 0.01, s.v == 2 ? 1 : 0.72, pct, [set] (double v, String g) { set ("Velocity", [v] (Step& x) { x.vel = (float) v; }, g); }, "Low values make ghost notes. Drawn as the size of the circle.");
    slider ("Pitch", s.pitch, -24, 24, 1, 0, [] (double v) { return (v > 0 ? "+" : "") + String ((int) v) + " st"; }, [set] (double v, String g) { set ("Pitch", [v] (Step& x) { x.pitch = (float) v; }, g); }, "Added to the lane's tune for this step only.");
    slider ("Probability", s.prob, 0.05, 1, 0.05, 1, pct, [set] (double v, String g) { set ("Probability", [v] (Step& x) { x.prob = (float) v; }, g); }, "Seeded, so the same bar always plays the same way. Faint circles have a chance below 100%.");
}

// ---- Rhythm and the Groups builder ----------------------------------------------------------------------------------------
static String readBuild (const GroupSpec& s, bool& ok)
{
    const auto b = buildGroups (s); ok = b.ok(); if (! ok) return U (b.err);
    const auto q = renotate (b, s.bars); juce::StringArray lens, reads, alt; for (auto& g : b.groups) lens.add (String (g.n)); for (auto& r : q.reads) reads.add (U (r)); for (auto& r : q.alt) alt.add (U (r));
    String t = "*" + String (b.len / (q.den == 8 ? 2 : 1)) + "/" + String (q.den) + "* in " + String (b.groups.size()) + " groups (" + lens.joinIntoString (" ") + ")";
    if (s.bars > 1) t << U (" \u00b7 written over ") << U (q.nominal) << ", the group lines put the bar lines at *" << reads.joinIntoString (" + ") << "*" << (alt.isEmpty() ? String() : " (or " + alt.joinIntoString (" + ") + ")");
    if (s.offset != 0) t << U (" \u00b7 whole pattern ") << (s.offset > 0 ? "delayed" : "pulled early") << " by " << std::abs (s.offset) << " sixteenth" << (std::abs (s.offset) > 1 ? "s" : "");
    return t;
}
template <typename I> static void showBuild (I& item, const GroupSpec& s)
{
    bool ok = true; const bool blank = s.a.empty() && s.b.empty() && s.c.empty();
    const auto t = blank ? String ("Type a grouping in the first box, or pick an example below.") : readBuild (s, ok);
    item.hasBody = true; item.body = rich (t, 12, ok ? col::ink2 : col::warn, col::acc);
}
struct Example { const char* name; GroupSpec s; const char* tip; };
static const std::vector<Example>& examples()
{
    static const std::vector<Example> v {
        { "9/8 as 3 2 2 2", { "3 2 2 2", "", "", "A", 2, 0, 1, false }, "Count in twos and threes: 9/8 grouped 3+2+2+2 rather than three threes." },
        { "5/8, both ways", { "2 3", "3 2", "", "A B", 2, 0, 2, false }, "One 5/8 bar as 2+3, the next as 3+2." },
        { "12/8 as 2 3 2 2 3", { "2 3 2 2 3", "", "", "A", 2, 0, 2, true }, "Combine two bars of 6/8, then divide: the groups cross the middle bar line, so it reads as 5/8 + 7/8." },
        { "Two 7/8 as 3 2 3 3 3x", { "3 2 3 3 3x", "", "", "A", 2, 0, 2, false }, "Two bars of 7/8 regrouped; the last three becomes straight 8ths. Notated 5/8 + 9/8." },
        { "Two 4/4 as 3 3 3 2 3 2", { "3x 3x 3x 2 3x 2", "", "", "A", 2, 0, 2, false }, "Two bars of 4/4 regrouped and filled: reads as 9/8 + 7/8." },
        { "Delayed second bar", { "3 2 2 3", ">6 >4", "", "A B", 1, 0, 2, false }, "Two 5/8 bars in 16ths: the second bar's groups each come a 16th late (syncopation)." },
        { "Late downbeat", { "2 3 3", ">2 3 3", "", "A B", 2, 0, 2, false }, "The downbeat of bar 2 is delayed by a 16th, so the riff also reads as threes shifted by an 8th." },
        { "Motif LEGO", { "3 3 2 2", "2 3 2 3", "3 (3) 2 2", "A B C B A C A B", 1, 0, 8, false }, "Three 10-sixteenth motifs swapped in and out: replace one half, then the other, then come home." },
        { "Threes, then twos", { "3x", "2x", "", "A*4 B*2", 2, 0, 2, false }, "A three-note motif four times, then a two-note motif twice: 6/8, 6/8, 2/4." } };
    return v;
}
void Pane::builder()
{
    const int li = ed.selected; const auto spec = std::make_shared<GroupSpec> (ed.lane().build);
    title ("GROUPS", "Count in twos and threes, stretch groups across bar lines, delay them, and build riffs from motifs. Write it into this lane, then layer a different grouping on the next one.");
    const auto changed = [this, li, spec] (const String& g) { own = true; proc.editLane ("Edit groups", li, [&] (Lane& l) { l.build = *spec; }, g); if (readout != nullptr) { showBuild (*readout, *spec); readout->repaint(); } };
    auto& m = add ("Motifs A, B, C and the sequence", {}, true);
    text (m, U (spec->a), "3 2 2 2", [=] (String t) { spec->a = t.toStdString(); changed ("bA"); }, 170, true); text (m, U (spec->b), "2 3", [=] (String t) { spec->b = t.toStdString(); changed ("bB"); }, 130, true);
    text (m, U (spec->c), "(3) 2", [=] (String t) { spec->c = t.toStdString(); changed ("bC"); }, 130, true); text (m, U (spec->seq), "A A B A", [=] (String t) { spec->seq = t.toStdString(); changed ("bS"); }, 150, true);
    combo (m, { "in 8ths", "in 16ths" }, spec->unit == 1 ? 1 : 0, [=] (int v) { spec->unit = v == 1 ? 1 : 2; changed ({}); }, 100);
    juce::StringArray over, delay; for (int i = 1; i <= 8; ++i) over.add ("over " + String (i) + (i > 1 ? " bars" : " bar")); for (int i = -16; i <= 16; ++i) delay.add (i == 0 ? "no delay" : i > 0 ? String (i) + "/16 late" : String (-i) + "/16 early");
    combo (m, over, spec->bars - 1, [=] (int v) { spec->bars = v + 1; changed ({}); }, 120); combo (m, delay, juce::jlimit (0, 32, spec->offset + 16), [=] (int v) { spec->offset = v - 16; changed ({}); }, 120);
    check (m, "First of each group an octave up", spec->octave, [=, this] (bool v) { spec->octave = v; changed ({}); ed.paneDirty = true; });
    readout = &add ({}, {}, true); showBuild (*readout, *spec);
    auto& w = add ({}, "*3* one hit at the start of a group of three, *3x* a hit on every unit, *3t* last unit split into a triplet, *(3)* silent group, *>3* a 16th late, *>>3* an 8th late, *|* a bar marker. In the sequence, a star and a number repeat a motif.", true);
    button (w, "Write to lane", "Replace this lane's steps with the grouping. Its length becomes the total.", [this, li, spec]
    {
        std::string err; Lane test = ed.lane(); if (! writeBuild (test, *spec, err)) { ed.say (U (err)); return; }
        proc.editLane ("Write groups", li, [&] (Lane& l) { l = test; }); ed.say (U (test.name) + ": grouping written, " + String (test.len) + " sixteenths long.");
    });
    button (w, "Layer on next lane", "Write a different grouping of the same length into the next empty lane, so the two layers cross", [this, li, spec]
    {
        const auto b = layerOf (*spec); if (b.a.empty()) { ed.say ("Write a grouping in motif A first."); return; }
        const auto& ls = proc.groove().lanes; int k = -1; const auto free = [&] (int i) { return ! ls[(size_t) i].hasHits && ! ls[(size_t) i].coincidence && i != li; };
        for (int i = li + 1; i < kLanes && k < 0; ++i) if (free (i)) k = i; for (int i = 0; i < kLanes && k < 0; ++i) if (free (i)) k = i;
        if (k < 0) { ed.say ("No empty lane left to layer on."); return; }
        proc.editLane ("Layer groups", k, [&] (Lane& l) { std::string err; writeBuild (l, b, err); l.mute = false; }); ed.say ("Layered " + U (b.a) + " on " + U (ls[(size_t) k].name) + " against " + U (spec->a) + ".");
    });
    auto& ex = add ("Examples", {}, true); for (auto& e : examples()) button (ex, e.name, e.tip, [this, li, e] { proc.editLane ("Groups example", li, [&] (Lane& l) { l.build = e.s; }); ed.say (String ("Example \"") + e.name + "\" is in the builder. [Write to lane] to hear it."); });
}
void Pane::rhythm()
{
    const auto& l = ed.lane(); const int li = ed.selected; title (U (l.name).toUpperCase(), laneTitle (l, proc.uiBpm)); builder();
    const auto set = [this, li] (const String& what, std::function<void (Lane&)> f, const String& g = {}) { proc.editLane (what, li, f, g); };
    auto& m = add ("Mode", "Span mode makes polyrhythms: 3 steps in the space of 4 beats is 3 against 4."); combo (m, { "Grid: steps of a beat", "Span: steps across a time span" }, l.mode == Mode::Span ? 1 : 0, [set] (int v) { set ("Mode", [v] (Lane& x) { x.mode = v ? Mode::Span : Mode::Grid; }); }, 230);
    if (l.mode == Mode::Grid) { auto& d = add ("Steps per beat"); combo (d, { "1 (quarters)", "2 (8ths)", "3 (8th triplets)", "4 (16ths)", "5 (quintuplets)", "6 (16th triplets)", "7 (septuplets)", "8 (32nds)" }, l.div - 1, [set] (int v) { set ("Steps per beat", [v] (Lane& x) { x.div = v + 1; }); }, 170); }
    else { auto& d = add ("Span in beats", String (l.len) + " steps share " + U (polly::number (l.spanBeats, 3)) + " beats: ratio " + String (l.len) + ":" + U (polly::number (l.spanBeats, 3)) + " against quarter notes."); number (d, l.spanBeats, 0.25, 64, 4, [set] (double v) { set ("Span", [v] (Lane& x) { x.spanBeats = v; }); }); }
    auto& g = add ("Additive grouping", U ("Accents the first step of each group (Ligeti, Balkan aksak, Carnatic t\u0101la).")); text (g, U (l.groups), "3+2+3", [set] (String t) { set ("Grouping", [t] (Lane& x) { x.groups = t.toStdString(); }); }, 120);
    button (g, "Set length", "Make the lane as long as its groups", [set] { set ("Set length", [] (Lane& x) { int n = 0; for (int k : parseGroups (x.groups)) n += k; if (n > 0) x.len = std::min (n, kMaxSteps); }); });
    auto& mo = add (U ("12 \u2194 16 pulse morph"), l.len == 12 && l.mode == Mode::Span ? "" : "Needs a 12-step lane in Span mode.");
    if (l.len == 12 && l.mode == Mode::Span) { check (mo, "On", l.morphOn, [set] (bool v) { set ("Pulse morph", [v] (Lane& x) { x.morphOn = v; }); });
        slider ("Morph amount", l.morphAmt, 0, 1, 0.01, 0, pct, [set] (double v, String gs) { set ("Pulse morph", [v] (Lane& x) { x.morphAmt = v; }, gs); }, "0% is 12/8, 100% is the same strokes mapped to 4/4. The values between are real in-between feels."); }
    slider ("Swing", l.swing, 0, 0.6, 0.01, 0, pct, [set] (double v, String gs) { set ("Swing", [v] (Lane& x) { x.swing = v; }, gs); }, "Delays every second step (grid mode).");
    slider ("Micro-offset", l.msOffset, -60, 60, 1, 0, [] (double v) { return (v > 0 ? "+" : "") + String ((int) v) + " ms"; }, [set] (double v, String gs) { set ("Micro-offset", [v] (Lane& x) { x.msOffset = v; }, gs); }, "Moves the whole lane early or late by fixed milliseconds (J Dilla).");
}
void Pane::meter()
{
    const auto& l = ed.lane(); const int li = ed.selected; title (U (l.name).toUpperCase(), laneTitle (l, proc.uiBpm));
    const auto set = [this, li] (const String& what, std::function<void (Lane&)> f) { proc.editLane (what, li, f); };
    auto& n = add ("Length in steps", "Lanes of different lengths drift apart and realign after the least common multiple."); number (n, l.len, 1, kMaxSteps, 0, [set] (double v) { set ("Length", [v] (Lane& x) { x.len = (int) v; }); });
    auto& c = add ("Meter chain", "Bar lengths played in a row (Tool \"Lateralus\"). Sets the length to the total and accents each bar."); text (c, U (l.chain), "9+8+7", [set] (String t) { set ("Meter chain", [t] (Lane& x) { x.chain = t.toStdString(); }); }, 120);
    button (c, "Apply", "Set the length to the total and accent each bar", [set] { set ("Apply chain", [] (Lane& x) { const auto g = parseGroups (x.chain); int at = 0; for (int k : g) { if (at < kMaxSteps) x.pattern[(size_t) at].v = 2; at += k; } if (at > 0) { x.len = std::min (at, kMaxSteps); x.groups.clear(); } }); });
    auto& r = add ("Reset policy", "Meshuggah: Truncate cuts the cell at the phrase line. Cadence plays the pattern's ending so it lands on beat 1. This is per lane; Phrase Lock in the Perform tab does it for every lane at once.");
    combo (r, { "Free: run to the LCM", "Truncate at phrase end", "Cadence: play the ending" }, (int) l.reset, [set] (int v) { set ("Reset policy", [v] (Lane& x) { x.reset = (Reset) v; }); }, 220); number (r, l.frameBars, 1, 64, 0, [set] (double v) { set ("Reset phrase", [v] (Lane& x) { x.frameBars = (int) v; }); }, 44);
    auto& ro = add ("Rotate on wrap: steps, every N cycles", "Reich \"Clapping Music\": shift by 1 every 8 cycles."); number (ro, l.rotateAmt, -16, 16, 0, [set] (double v) { set ("Rotate", [v] (Lane& x) { x.rotateAmt = (int) v; }); }, 44); number (ro, l.rotateEvery, 1, 64, 0, [set] (double v) { set ("Rotate", [v] (Lane& x) { x.rotateEvery = (int) v; }); }, 44);
    auto& co = add ("Coincidence lane", "Fires only when lanes of different lengths start together, so this pad becomes a realignment bell. Its own pattern is ignored."); check (co, "On", l.coincidence, [set] (bool v) { set ("Coincidence lane", [v] (Lane& x) { x.coincidence = v; }); });
    auto& dr = add ("Phrase Lock", proc.phraseLock().on() ? "This lane can keep its own clock while the others come back on the phrase." : "Off now, so every lane drifts. Set a phrase length in the Perform tab to bring them back together every 8, 16 or 32 bars."); check (dr, "Let this lane drift", l.drift, [set] (bool v) { set ("Drift", [v] (Lane& x) { x.drift = v; }); });
}
void Pane::tempo()
{
    const auto& l = ed.lane(); const int li = ed.selected; title (U (l.name).toUpperCase(), laneTitle (l, proc.uiBpm));
    const auto set = [this, li] (const String& what, std::function<void (Lane&)> f) { proc.editLane (what, li, f); };
    auto& t = add ("Tempo ratio to the host: " + U (ratioLabel (l.tempo)), "The lane runs at this multiple of the DAW tempo and drifts against the other lanes."); number (t, l.tempo, 0.05, 8, 6, [set] (double v) { set ("Tempo ratio", [v] (Lane& x) { x.tempo = v; }); }, 100);
    auto& q = add ("Quick ratios", U ("Irrational ratios (\u221a2:2, e:\u03c0) never realign on their own: use the convergence flag, or Phrase Lock."));
    for (auto [v, n] : { std::pair { 1.0, "1:1" }, { 1.5, "3:2" }, { 2.0 / 3, "2:3" }, { 4.0 / 3, "4:3" }, { 0.75, "3:4" }, { 1.25, "5:4" }, { 1.005, "201:200" }, { 0.85, "17:20" }, { std::sqrt (2.0) / 2, "\u221a2:2" }, { std::exp (1.0) / juce::MathConstants<double>::pi, "e:\u03c0" } })
        button (q, U (n), "Run this lane at " + U (n) + " of the host tempo", [set, v = v] { set ("Tempo ratio", [v] (Lane& x) { x.tempo = v; x.tempoMap.clear(); }); }, std::abs (l.tempo - v) < 1e-9);
    auto& p = add ("Pivot modulation", "Elliott Carter: a note value before the change becomes the new pulse.");
    for (auto [v, n] : { std::pair { 1.5, "Triplet 8th \u2192 8th" }, { 2.0 / 3, "8th \u2192 triplet 8th" }, { 4.0 / 3, "Dotted 8th \u2192 quarter" }, { 0.75, "Quarter \u2192 dotted 8th" }, { 1.25, "Quintuplet 16th \u2192 16th" } })
        button (p, U (n), U ("Multiply this lane's tempo by ") + U (ratioLabel (v)), [set, v = v] { set ("Pivot", [v] (Lane& x) { x.tempo = std::clamp (x.tempo * v, 0.05, 8.0); }); });
    auto& tw = add ("Phase twin", "Copies this lane to the first empty pad, 0.5% faster and panned opposite (Reich, \"It's Gonna Rain\").");
    button (tw, "Make a twin at +0.5%", "Copy this lane slightly faster", [this, li]
    {
        const auto& ls = proc.groove().lanes; int k = -1; for (int i = 0; i < kLanes && k < 0; ++i) if (i != li && ! ls[(size_t) i].hasHits && ! ls[(size_t) i].coincidence) k = i;
        if (k < 0) { ed.say ("No empty pad left for the twin."); return; }
        proc.editGroove ("Phase twin", [&] (Groove& g) { auto& a = g.lanes[(size_t) li]; auto b = a; b.name += " twin"; b.tempo = a.tempo * 1.005; b.pan = a.pan != 0 ? -a.pan : 0.9f; if (a.pan == 0) a.pan = -0.9f; b.mute = false; g.lanes[(size_t) k] = b; });
    });
    auto& s = add ("Length in seconds", "Eno-style loops whose length ignores bars entirely. 0 turns it off."); number (s, l.spanSec, 0, 120, 3, [set] (double v) { set ("Length in seconds", [v] (Lane& x) { x.spanSec = v; }); }, 80);
    juce::StringArray map; for (auto& m : l.tempoMap) map.add ("bar " + U (polly::number (m.bar + 1, 2)) + U (" \u00d7") + U (polly::number (m.m, 3)));
    auto& st = add ("Tempo staircase", map.isEmpty() ? String ("Steps the tempo up every 4 bars, after Ives: x1, 1.25, 1.5, 1.875, 2.25, 2.75.") : map.joinIntoString (U (" \u00b7 ")));
    if (map.isEmpty()) button (st, "Add Ives staircase", {}, [set] { set ("Staircase", [] (Lane& x) { x.tempoMap = { { 0, 1 }, { 4, 1.25 }, { 8, 1.5 }, { 12, 1.875 }, { 16, 2.25 }, { 20, 2.75 } }; }); }); else button (st, "Remove", {}, [set] { set ("Staircase", [] (Lane& x) { x.tempoMap.clear(); }); });
}

// ---- Sound and Kit ------------------------------------------------------------------------------------------------------
static juce::StringArray soundNames (const Bank& b) { juce::StringArray a; for (auto& s : b) a.add (U (s.raw->name)); return a; }
void Pane::sound()
{
    const auto& l = ed.lane(); const int li = ed.selected, snd = l.sound; const auto& bank = *proc.model().bank; const auto& bs = bank[(size_t) snd]; title (U (l.name).toUpperCase(), U (bs.raw->name) + (proc.model().kept[(size_t) li] >= 0 ? U (" \u00b7 kept across presets") : String()));
    const auto set = [this, li] (const String& what, std::function<void (Lane&)> f, const String& g = {}) { proc.editLane (what, li, f, g); };
    auto& s = add ("Sound", "Picked sounds stay in their lane when you change preset. Drop a file on the lane to load your own."); combo (s, soundNames (bank), snd, [this, li] (int v) { proc.setLaneSound (li, v); }, 180); button (s, "Hear it", "Play this sound once", [this, li] { proc.audition (li); });
    auto& nm = add ("Name"); text (nm, U (l.name), "Lane name", [set] (String t) { set ("Rename lane", [t] (Lane& x) { x.name = t.substring (0, 40).toStdString(); }); });
    slider ("Level", l.level, 0, 1, 0.01, 0.8, pct, [set] (double v, String g) { set ("Level", [v] (Lane& x) { x.level = (float) v; }, g); });
    slider ("Pan", l.pan, -1, 1, 0.01, 0, [] (double v) { const int p = juce::roundToInt (std::abs (v) * 100); return p == 0 ? String ("C") : (v < 0 ? "L" : "R") + String (p); }, [set] (double v, String g) { set ("Pan", [v] (Lane& x) { x.pan = (float) v; }, g); });
    slider ("Tune", l.tune, -24, 24, 0.01, 0, [] (double v) { return (v > 0 ? "+" : "") + U (polly::number (v, 2)) + " st"; }, [set] (double v, String g) { set ("Tune", [v] (Lane& x) { x.tune = (float) v; }, g); });
    slider ("Decay", l.decay, 0.03, 1, 0.01, 1, [] (double v) { return v >= 0.999 ? String ("full") : pct (v); }, [set] (double v, String g) { set ("Decay", [v] (Lane& x) { x.decay = (float) v; }, g); });
    slider ("Low-pass filter", l.cutoff, 0, 1, 0.01, 1, [] (double v) { return String (juce::roundToInt (120 * std::pow (166.0, v))) + " Hz"; }, [set] (double v, String g) { set ("Filter", [v] (Lane& x) { x.cutoff = (float) v; }, g); });
    const auto bankEdit = [this, snd] (const String& what, std::function<void (BankSound&)> f) { proc.edit (what, [&] (Model& m) { auto b = std::make_shared<Bank> (*m.bank); f ((*b)[(size_t) snd]); m.bank = b; }); };
    auto& cp = add ("Club Pass", "Shapes a rough sample to sit next to commercial drums: role filters, punch, sub under kicks, and level. " + (bs.club ? "*" + proc.clubReport (snd) + "*" : String())); check (cp, "On for this sound", bs.club, [bankEdit] (bool v) { bankEdit ("Club Pass", [v] (BankSound& b) { b.club = v; }); });
    if (! bs.club) return;
    juce::StringArray roles; for (int i = 0; i < (int) Role::Count; ++i) roles.add (roleName ((Role) i));
    auto& ro = add ("Treat it as a", "Decides the filters, the target level and whether it gets a sub."); combo (ro, roles, (int) bs.role, [bankEdit] (int v) { bankEdit ("Sound role", [v] (BankSound& b) { b.role = (Role) v; }); }, 150);
    auto names = soundNames (bank); names.insert (0, "No layer"); auto& la = add ("Layer under it", "Mixed in 4 dB lower with the attacks lined up, before the rest of the pass."); combo (la, names, bs.layer + 1, [bankEdit, snd] (int v) { bankEdit ("Layer", [v, snd] (BankSound& b) { b.layer = v - 1 == snd ? -1 : v - 1; }); }, 180);
    const auto mix = proc.model().club; juce::StringArray keys { "Leave the pitch" }; for (int i = 0; i < 24; ++i) keys.add (U (keyName (i)));
    auto& ke = add ("Key, for every club sound", "Tunes kicks, toms and tones to the nearest root or fifth."); combo (ke, keys, mix.key + 1, [this] (int v) { proc.edit ("Key", [v] (Model& m) { m.club.key = v - 1; }); }, 150);
    slider ("Punch", mix.punch, 0, 1, 0.05, 0.5, pct, [this] (double v, String g) { proc.edit ("Punch", [v] (Model& m) { m.club.punch = (float) v; }, g); }, "For every club sound."); slider ("Sub", mix.sub, 0, 1, 0.05, 0.4, pct, [this] (double v, String g) { proc.edit ("Sub", [v] (Model& m) { m.club.sub = (float) v; }, g); }, "A sine under kicks, for every club sound.");
}
void Pane::kit()
{
    title ("KIT", "Lanes always run kick, snare, rim, clap, hat, low perc, high perc, bell. A sound you pick or load here stays in its lane when you change preset.");
    auto& d = add ({}, "Drop one file on a lane, or up to 8 at once to fill lanes in filename order. WAV, AIFF, FLAC, MP3 or OGG, first 30 s.", true);
    button (d, "Load samples...", "Choose files. One goes to the selected lane, several fill lanes from lane 1.", [this] { ed.chooseFiles (ed.selected); });
    button (d, "Release all lanes", "Let every preset choose its own sounds again", [this] { proc.edit ("Release lanes", [] (Model& m) { m.kept.fill (-1); }); ed.say ("All lanes released: presets choose their own sounds again."); });
    const auto& bank = *proc.model().bank; const auto names = soundNames (bank);
    for (int i = 0; i < kLanes; ++i)
    {
        const int snd = proc.groove().lanes[(size_t) i].sound; const bool kept = proc.model().kept[(size_t) i] >= 0, club = bank[(size_t) snd].club;
        auto& it = add (kSlotNames[(size_t) i]); combo (it, names, snd, [this, i] (int v) { proc.setLaneSound (i, v); }, 150);
        button (it, "Keep", kept ? "Kept across presets. Click to release." : "Keep this sound when you change preset", [this, i, kept] { proc.keepSound (i, ! kept); }, kept);
        button (it, "Club", "Run this sound through Club Pass. Its settings are in the Sound tab.", [this, snd, club] { proc.edit ("Club Pass", [&] (Model& m) { auto b = std::make_shared<Bank> (*m.bank); (*b)[(size_t) snd].club = ! club; m.bank = b; }); }, club);
    }
}

// ---- Perform and Output ---------------------------------------------------------------------------------------------------
void Pane::perform()
{
    const int p = proc.patternIndex(); const bool stripped = proc.model().patterns[(size_t) ((p + 1) % kPatterns)]->empty();
    title ("PERFORM", stripped ? "Morph moves from this pattern to just its kick, because pattern " + String::charToString ((juce::juce_wchar) ('A' + (p + 1) % kPatterns)) + " is empty. Load a preset there to morph between two." : "Morph moves from this pattern to pattern " + String::charToString ((juce::juce_wchar) ('A' + (p + 1) % kPatterns)) + ".");
    auto& r = add ({}, proc.phraseLock().on() ? "Phrase Lock brings every lane back together at the phrase line. Use *D* on a lane to let it keep drifting." : "Phrase Lock is off: lanes drift and realign on their own clocks, as the forecast shows. Pick a phrase length to bring them all back every 8, 16 or 32 bars.", true);
    auto* row = r.own (new ui::PerformRow (proc.params, proc.learn.get())); r.fixed = ui::PerformRow::kHeight; row->onStore = [this] (int s) { proc.storeSnapshot (s); ed.say ("Saved to snapshot " + String (s + 1) + "."); }; row->isFilled = [this] (int s) { return proc.model().snapshots[(size_t) s].filled; };
    auto& m = add ("Morph recording", "Records the morph over one phrase (16 bars without the lock) and plays it back in a loop."); record = button (m, "Record morph", "Then move Morph while it plays", [this] { proc.recordMorph (! proc.morphRecording); }); button (m, "Clear", "Forget the recording", [this] { proc.clearMorph(); });
    static const char* names[] { "Kick", "Snare+Clap", "Hats", "Open hats", "Shaker", "Rim", "Toms+Perc", "Rest" };
    auto& g = add ("Mute groups", "One button for several lanes. Automatable and learnable from your DAW.");
    for (int i = 0; i < 8; ++i) if (proc.routing.groups.lanes[(size_t) i] != 0) { const String id = "group" + String (i + 1); const bool on = proc.params.getRawParameterValue (id)->load() > 0.5f; button (g, names[i], on ? "Muted. Click to bring it back." : "Mute these lanes", [this, id, on] { proc.setParam (id, on ? 0.f : 1.f); ++proc.changes; }, on); }
    guardItem = &add ("Floor guard", "Off the floor? The guard puts back as little of the first, undrifted bar as it takes: kick first, then snare, then hats."); const bool gd = proc.params.getRawParameterValue ("floorGuard")->load() > 0.5f; check (*guardItem, "On", gd, [this] (bool v) { proc.setParam ("floorGuard", v ? 1.f : 0.f); ++proc.changes; });
    auto& f = add ({}, {}, true); floor = f.own (new ui::FloorView()); f.fixed = 96; seenBar = 0;
}
void Pane::output()
{
    const auto r = proc.routing; const auto change = [this] (std::function<void (Routing&)> f) { auto x = proc.routing; f (x); proc.setRouting (x); }; const auto par = [this] (const char* id) { return proc.params.getRawParameterValue (id)->load() > 0.5f; };
    title ("OUTPUT", "Play your own drum machine from Polly's clocks, send lanes to separate tracks, or drag the pattern out as MIDI.");
    auto& m = add ("MIDI out", U (deviceSetup ((Device) r.device))); juce::StringArray devs; for (int i = 0; i < (int) Device::Count; ++i) devs.add (deviceName ((Device) i));
    combo (m, devs, r.device, [this, change] (int v) { RouteReport rep; change ([&] (Routing& x) { x.device = v; for (int i = 0; i < kLanes; ++i) x.routes[(size_t) i].send = true; rep = applyDevice ((Device) v, kSlotRoles, x.routes); }); ed.say (rep.unrouted.empty() ? String ("Every lane has a slot.") : String (rep.unrouted.size()) + " lanes have no slot on that device, so they don't send."); }, 180);
    check (m, "Send MIDI", par ("midiOut"), [this] (bool v) { proc.setParam ("midiOut", v ? 1.f : 0.f); ++proc.changes; }); check (m, "Internal sounds", par ("internal"), [this] (bool v) { proc.setParam ("internal", v ? 1.f : 0.f); ++proc.changes; });
    auto& o = add ("Audio outputs", "Outputs 2 to 8 start off. Turn them on in your DAW; until then those lanes play on Main."); button (o, "All to Main", {}, [change] { change ([] (Routing& x) { x.outs.allToMain(); }); }); button (o, "By group", "Kicks 2, snares and claps 3, hats 4, rim 6, toms and percussion 7, the rest 8", [change] { change ([] (Routing& x) { x.outs.byGroup (kSlotRoles); }); }); button (o, "One each", "Lane 1 on output 1, lane 2 on output 2, and so on", [change] { change ([] (Routing& x) { x.outs.oneEach (kLanes); }); });
    juce::StringArray dk { "Off" }; for (int i = 2; i <= 8; ++i) dk.add ("Output " + String (i)); auto& d = add ("Duck output", "A signal from the kick pattern, to pump a bass or pad. It keeps going when you mute the kick."); combo (d, dk, r.outs.duckOutput, [change] (int v) { change ([v] (Routing& x) { x.outs.duckOutput = v; }); }, 110); combo (d, { "For a sidechain input", "As a control signal" }, (int) r.duck.signal, [change] (int v) { change ([v] (Routing& x) { x.duck.signal = (DuckSettings::Signal) v; }); }, 180);
    slider ("Duck release", r.duck.releaseMs, 20, 1000, 5, 180, [] (double v) { return String ((int) v) + " ms"; }, [change] (double v, String) { change ([v] (Routing& x) { x.duck.releaseMs = (float) v; }); });
    slider ("Volume", proc.params.getRawParameterValue ("volume")->load(), 0, 1, 0.01, 0.8, pct, [this] (double v, String) { proc.setParam ("volume", (float) v); });
    title ("LANES", "MIDI note, channel and audio output for each lane. Notes sent to Polly play the lane with the same note.");
    for (int i = 0; i < kLanes; ++i)
    {
        const auto& q = r.routes[(size_t) i]; auto& it = add (U (proc.groove().lanes[(size_t) i].name)); juce::StringArray ch, outs { "Main" }; for (int c = 1; c <= 16; ++c) ch.add ("ch " + String (c)); for (int c = 2; c <= 8; ++c) outs.add ("Out " + String (c));
        number (it, q.note, 0, 127, 0, [change, i] (double v) { change ([=] (Routing& x) { x.routes[(size_t) i].note = (int) v; }); }, 44); combo (it, ch, q.channel - 1, [change, i] (int v) { change ([=] (Routing& x) { x.routes[(size_t) i].channel = v + 1; }); }, 72); combo (it, outs, r.outs.out[(size_t) i], [change, i] (int v) { change ([=] (Routing& x) { x.outs.out[(size_t) i] = (uint8_t) v; }); }, 82);
        button (it, "MIDI", "Send this lane as MIDI", [change, i] { change ([=] (Routing& x) { x.routes[(size_t) i].send ^= true; }); }, q.send); button (it, "Sound", "Play Polly's own sound for this lane", [change, i] { change ([=] (Routing& x) { x.routes[(size_t) i].internal ^= true; }); }, q.internal);
    }
}
} // namespace polly
