// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "Browser.h"
#include <set>

namespace polly
{
using juce::String; using selecta::ui::mono;
static const char* kLevels[] { "Beginner", "Intermediate", "Advanced", "Extreme" };
static String dots (int n) { String s; for (int i = 0; i < 4; ++i) s << U (i < n ? "\u25cf" : "\u25cb"); return s; }
static String firstLine (const std::string& s) { const auto t = U (s); int i = 0; for (; i < t.length(); ++i) if ((t[i] == '.' || t[i] == '!' || t[i] == '?') && (i + 1 == t.length() || t[i + 1] == ' ')) break; return t.substring (0, std::min (150, i + 1)); }
static const std::vector<std::string>& tagsOf (const Preset& p, const String& g) { return g == "Collections" ? p.sets : g == "Technique" ? p.tech : g == "Genre" ? p.genre : p.origin; }
static bool has (const std::vector<std::string>& v, const String& s) { return std::find (v.begin(), v.end(), s.toStdString()) != v.end(); }

Browser::Browser (Editor& e) : ed (e)
{
    static const std::pair<const char*, const char*> g[] { { "All", "Every factory preset" }, { "Start here", "Eight short presets, one per idea, in the order to learn them" }, { "Collections", "Hand-picked sets: Tool's twos and threes, 16-bar resolutions, artist studies and more" }, { "Technique", "By the timing idea a preset shows" },
        { "Genre", "By musical style" }, { "Origin", "By where the rhythm comes from" }, { "User", "Presets you have written or copied, and the empty Init patch" } };
    for (auto [n, tip] : g) { auto* b = groups.add (new juce::TextButton (n)); b->setTooltip (tip); b->onClick = [this, n = String (n)] { group = n; sub = {}; search.setText ({}, false); refresh(); }; addAndMakeVisible (b); }
    for (int i = 0; i < 4; ++i) { auto* b = levels.add (new juce::TextButton (dots (i + 1) + " " + kLevels[i])); b->setTooltip (String ("Show only ") + String (kLevels[i]).toLowerCase() + " presets. Pick several, or none for all."); b->onClick = [this, i] { lv ^= 1u << i; refresh(); }; addAndMakeVisible (b); }
    search.setFont (mono (13)); search.setTextToShowWhenEmpty ("Search names, ideas, genres, places", C (col::mute)); search.setColour (juce::TextEditor::backgroundColourId, C (col::track)); search.setColour (juce::TextEditor::textColourId, C (col::ink)); search.setColour (juce::TextEditor::outlineColourId, C (col::beat)); search.setColour (juce::TextEditor::focusedOutlineColourId, C (col::acc));
    search.onTextChange = [this] { refresh(); }; search.onReturnKey = [this] { if (! rows.empty()) returnKeyPressed (0); }; search.onEscapeKey = [this] { ed.browse (false); };
    close.onClick = [this] { ed.browse (false); }; close.setTooltip ("Close (Esc)"); left.setRowHeight (28); right.setRowHeight (52);
    for (auto* l : { &left, &right }) { l->setColour (juce::ListBox::backgroundColourId, C (col::panel)); addAndMakeVisible (l); }
    addAndMakeVisible (search); addAndMakeVisible (close); refresh();
}
std::vector<int> Browser::filtered() const
{
    const auto& lib = ed.proc.library(); std::vector<int> v; const auto q = search.getText().trim();
    for (size_t i = 0; i < lib.size(); ++i)
    {
        const auto& p = lib[i]; const bool level = lv == 0 || ((lv >> (p.level - 1)) & 1u);
        if (q.isNotEmpty())
        {
            String hay = U (p.name) + " " + kLevels[juce::jlimit (0, 3, p.level - 1)] + " " + firstLine (p.what); for (auto* t : { &p.sets, &p.tech, &p.genre, &p.origin }) for (auto& x : *t) hay << " " << U (x);
            if (level && hay.containsIgnoreCase (q)) v.push_back ((int) i);
        }
        else if (group == "Start here") { if (has (p.sets, group)) v.push_back ((int) i); }
        else if (group == "All") { if (level) v.push_back ((int) i); }
        else if (group != "User" && level && has (tagsOf (p, group), sub)) v.push_back ((int) i);
    }
    if (group == "Start here" && q.isEmpty()) std::sort (v.begin(), v.end(), [&] (int a, int b) { return lib[(size_t) a].startOrder < lib[(size_t) b].startOrder; });
    return v;
}
std::vector<int> Browser::stepList() const { auto v = filtered(); if (v.size() < 2 || std::find (v.begin(), v.end(), ed.proc.groove().preset) == v.end()) { v.clear(); for (int i = 0; i < (int) ed.proc.library().size(); ++i) v.push_back (i); } return v; }
void Browser::refresh()
{
    const auto& lib = ed.proc.library(); const bool flat = group == "All" || group == "Start here" || group == "User" || search.getText().trim().isNotEmpty();
    subs.list.clear();
    if (! flat)
    {
        std::vector<String> order; std::map<String, int> n; for (auto& p : lib) if (lv == 0 || ((lv >> (p.level - 1)) & 1u)) for (auto& t : tagsOf (p, group)) if (t != "Start here") { if (n[U (t)]++ == 0) order.push_back (U (t)); }
        for (auto& o : order) subs.list.push_back ({ o, n[o] }); std::stable_sort (subs.list.begin(), subs.list.end(), [] (auto& a, auto& b) { return a.second > b.second; });
        if (std::none_of (subs.list.begin(), subs.list.end(), [&] (auto& s) { return s.first == sub; })) sub = subs.list.empty() ? String() : subs.list[0].first;
    }
    rows.clear(); const auto v = filtered(); const auto q = search.getText().trim();
    if (group == "User" && q.isEmpty())
    {
        rows.push_back ({ -1, {}, "Init", "Empty starting point, read-only", {} }); for (auto& u : ed.proc.userPresets()) rows.push_back ({ -2, u.file, u.name, "Saved " + juce::Time (u.modified).toString (true, false), {} });
        heading = rows.size() < 2 ? "No presets of your own yet. Change any preset and press [Write], or press [Copy]." : "Your presets. Right-click one to delete it. Factory presets are read-only; Copy one to change it.";
    }
    else for (int i : v) { const auto& p = lib[(size_t) i]; juce::StringArray m; for (size_t k = 0; k < std::min<size_t> (2, p.tech.size()); ++k) m.add (U (p.tech[k])); if (! p.genre.empty()) m.add (U (p.genre[0])); rows.push_back ({ i, {}, (group == "Start here" && q.isEmpty() ? String (rows.size() + 1) + ". " : String()) + U (p.name), dots (p.level) + " " + m.joinIntoString (U (" \u00b7 ")), firstLine (p.what) }); }
    if (q.isNotEmpty()) heading = String (rows.size()) + (rows.size() == 1 ? " result" : " results") + " for \"" + q + "\""; else if (group == "Start here") heading = "New here? Play these in order: each adds one idea."; else if (group == "All") heading = String (rows.size()) + " presets"; else if (group != "User") heading = sub + U (" \u00b7 ") + String (rows.size());
    for (auto* b : groups) b->setToggleState (q.isEmpty() && b->getButtonText() == group, juce::dontSendNotification);
    for (int i = 0; i < 4; ++i) { levels[i]->setToggleState ((lv >> i) & 1u, juce::dontSendNotification); levels[i]->setVisible (group != "User" && group != "Start here"); }
    left.setVisible (! flat); left.updateContent(); right.updateContent(); left.repaint(); resized(); repaint();
}
void Browser::Subs::paintListBoxItem (int r, juce::Graphics& g, int w, int h, bool) { if (r < 0 || r >= (int) list.size()) return; const auto& [n, k] = list[(size_t) r]; g.setFont (mono (12)); g.setColour (C (n == owner.sub ? col::acc : col::ink2)); g.drawText (n, 6, 0, w - 36, h, juce::Justification::centredLeft); g.setColour (C (col::mute)); g.drawText (String (k), 0, 0, w - 8, h, juce::Justification::centredRight); }
void Browser::paintListBoxItem (int r, juce::Graphics& g, int w, int, bool)
{
    if (r < 0 || r >= (int) rows.size()) return; const auto& x = rows[(size_t) r]; const auto& cur = ed.proc.groove(); const bool on = x.index >= 0 ? cur.preset == x.index : x.file != juce::File() ? ed.currentUserFile == x.file && cur.preset < 0 : false;
    if (on) { g.setColour (C (col::track)); g.fillRect (0, 0, w, 50); }
    g.setFont (mono (13)); g.setColour (C (on ? col::acc : col::ink)); g.drawText (x.name, 8, 3, w - 16, 16, juce::Justification::centredLeft); g.setFont (mono (11)); g.setColour (C (col::sync)); const auto dotPart = x.meta.substring (0, 4); const bool lvd = x.index >= 0;
    if (lvd) g.drawText (dotPart, 8, 19, 40, 14, juce::Justification::centredLeft); g.setColour (C (col::mute)); g.drawText (lvd ? x.meta.substring (5) : x.meta, lvd ? 44 : 8, 19, w - 52, 14, juce::Justification::centredLeft); g.setColour (C (col::ink2)); g.drawText (x.line, 8, 34, w - 16, 14, juce::Justification::centredLeft);
}
void Browser::returnKeyPressed (int r) { const auto x = rows[(size_t) r]; if (x.file != juce::File()) ed.chooseUserPreset (x.file); else ed.choosePreset (x.index); right.repaint(); }
void Browser::listBoxItemClicked (int r, const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) { if (const auto f = rows[(size_t) r].file; f != juce::File()) ed.askDelete (f); return; } returnKeyPressed (r); }
void Browser::paint (juce::Graphics& g) { g.fillAll (C (col::panel)); g.setColour (C (col::beat)); g.drawRect (getLocalBounds()); g.setFont (mono (11)); g.setColour (C (col::mute)); g.drawText (heading, right.getX() + 8, right.getY() - 20, right.getWidth(), 18, juce::Justification::centredLeft); g.drawText (U ("Click a preset to load it and keep browsing. [\u2039] [\u203a] and the arrow keys step through the list you are looking at."), 14, getHeight() - 24, getWidth() - 28, 18, juce::Justification::centredLeft); }
void Browser::resized()
{
    auto r = getLocalBounds().reduced (14, 12); auto top = r.removeFromTop (26); close.setBounds (top.removeFromRight (70)); search.setBounds (top.withTrimmedRight (10)); r.removeFromTop (6);
    std::vector<juce::Component*> v (groups.begin(), groups.end()); r.removeFromTop (selecta::ui::flow (v, r) + 4); if (levels[0]->isVisible()) { std::vector<juce::Component*> l (levels.begin(), levels.end()); r.removeFromTop (selecta::ui::flow (l, r) + 4); }
    r.removeFromBottom (18); r.removeFromTop (20); if (left.isVisible()) { left.setBounds (r.removeFromLeft (210)); r.removeFromLeft (14); } right.setBounds (r);
}

Dialog::Dialog (const String& t, const String& tx, const String& o, const String* n, bool danger, std::function<void (String)> d, std::function<void()> c) : title (t), text (tx), hasName (n != nullptr), ok (o), done (std::move (d)), closed (std::move (c))
{
    if (hasName) { name.setText (*n, false); name.setFont (mono (13)); name.setInputRestrictions (60); name.setSelectAllWhenFocused (true); name.setColour (juce::TextEditor::backgroundColourId, C (col::track)); name.setColour (juce::TextEditor::textColourId, C (col::ink)); name.setColour (juce::TextEditor::focusedOutlineColourId, C (col::acc)); name.onReturnKey = [this] { finish (true); }; name.onEscapeKey = [this] { finish (false); }; addAndMakeVisible (name); }
    ok.setColour (juce::TextButton::textColourOffId, C (danger ? col::warn : col::ink)); ok.onClick = [this] { finish (true); }; cancel.onClick = [this] { finish (false); }; addAndMakeVisible (ok); addAndMakeVisible (cancel); setWantsKeyboardFocus (true);
}
void Dialog::focus() { if (! isShowing()) return; if (hasName) name.grabKeyboardFocus(); else grabKeyboardFocus(); }
void Dialog::finish (bool yes) { const auto n = name.getText().trim(); if (yes && hasName && n.isEmpty()) return; juce::MessageManager::callAsync ([d = done, c = closed, yes, n] { c(); if (yes) d (n); }); setEnabled (false); }
bool Dialog::keyPressed (const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) finish (false); else if (k == juce::KeyPress::returnKey) finish (true); return true; }
void Dialog::paint (juce::Graphics& g) { g.fillAll (juce::Colours::black.withAlpha (0.65f)); const auto b = box(); g.setColour (C (col::panel)); g.fillRect (b); g.setColour (C (col::beat)); g.drawRect (b); auto r = b.reduced (22, 18); g.setColour (C (col::ink)); g.setFont (mono (14, true)); g.drawText (title, r.removeFromTop (22), juce::Justification::centredLeft); rich (text, 12, col::ink2, col::ink).draw (g, r.withTrimmedTop (6).toFloat()); }
void Dialog::resized() { auto r = box().reduced (22, 18); auto b = r.removeFromBottom (26); ok.setBounds (b.removeFromRight (130)); cancel.setBounds (b.removeFromRight (90)); if (hasName) name.setBounds (r.removeFromBottom (40).withHeight (26)); }
} // namespace polly
