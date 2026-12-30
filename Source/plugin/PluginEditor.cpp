// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "PluginEditor.h"
#include "Browser.h"

namespace polly
{
using juce::String; using selecta::ui::mono;
static const char* kTabs[][2] { { "Notes", "Where this preset comes from, the numbers behind it and what to listen for" }, { "Pattern", "The selected lane's steps, tuplets, nudges, velocity and probability" }, { "Rhythm", "Polyrhythm: steps per beat, spans, the Groups builder, swing" },
    { "Meter", "Polymeter: lane length, meter chains, reset policy, rotation" }, { "Tempo", "Polytempo: tempo ratio to the host, pivots, staircases" }, { "Sound", "The selected lane's level, pan, tune, decay, filter and Club Pass" }, { "Perform", "Snapshots, morph, Phrase Lock, mute groups and the floor meter" },
    { "Output", "MIDI out to your own drum machine, separate outputs and the duck signal" }, { "Kit", "All eight lanes' sounds in one place: pick, keep across presets, or drop in your own samples" } };

juce::TextButton* Editor::button (const String& t, const String& tip, std::function<void()> f)
{
    auto* b = buttons.add (new juce::TextButton (t)); b->setTooltip (tip); b->onClick = std::move (f); b->setWantsKeyboardFocus (false); addAndMakeVisible (b); return b;
}
Editor::Editor (Processor& p) : AudioProcessorEditor (p), proc (p), view (p.savedView), window (p.savedWindow), lanes (*this), pane (*this)
{
    look.setColour (juce::ScrollBar::thumbColourId, C (col::beat).brighter (0.3f)); look.setColour (juce::TextEditor::highlightedTextColourId, C (col::ink)); look.setColour (juce::CaretComponent::caretColourId, C (col::acc));
    setLookAndFeel (&look);
    play = button ("PLAY", "Play or stop. In a DAW, Polly follows the DAW while it plays; this plays Polly on its own.", [this] { proc.setPlaying (! proc.uiPlaying); });
    bar1 = button ("Bar 1", "Move the playhead back to bar 1", [this] { if (proc.hostPlaying) say ("The DAW is playing, so move its playhead."); else proc.seek (0); });
    grid = button ("Grid", "Show the lanes as a timeline", [this] { view = proc.savedView = "grid"; repaint(); }); circle = button ("Circle", "Show each lane as a ring, one turn per cycle", [this] { view = proc.savedView = "circle"; repaint(); });
    undoB = button ("Undo", {}, [this] { say (U (proc.history.undoText())); proc.undo(); }); redoB = button ("Redo", {}, [this] { say (U (proc.history.redoText())); proc.redo(); });
    prev = button (U ("\u2039"), U ("Previous preset (\u2190)"), [this] { step (-1); }); preset = button ("Presets", "Browse presets by collection, technique, genre, origin and level", [this] { browse (browser == nullptr || ! browser->isVisible()); }); next = button (U ("\u203a"), U ("Next preset (\u2192)"), [this] { step (1); });
    writeB = button ("Write", "Save your changes to this user preset (Ctrl+S). Factory presets ask to save a new one instead.", [this] { write(); }); copyB = button ("Copy", "Copy this preset into User so you can change it", [this] { copy(); });
    jump = button ("Jump to realignment", "Jump to one bar before the next full realignment", [this]
    {
        if (proc.hostPlaying) { say ("The DAW is playing, so move its playhead to one bar before the realignment."); return; }
        const auto t = fc.full ? fc.full : fc.partial ? std::optional<double> (fc.partial->b) : std::nullopt; if (! t) { say ("Nothing to jump to: no realignment within 10,000 bars."); return; } proc.seek (*t - 4);
    });
    setFlag = button ("Set flag", "Offset each lane so they all start together at that bar", [this]
    {
        if (proc.phraseLock().on()) { say ("Phrase Lock already brings the lanes together. Turn it off in the Perform tab to use the flag."); return; }
        const int bar = juce::jlimit (1, 100000, flagBar.getText().getIntValue()); proc.editGroove ("Set convergence flag", [&] (Groove& g) { converge (g.lanes, bar, proc.uiBpm); const double by = proc.uiSlip.load() * proc.uiBpm.load() / 60; for (auto& l : g.lanes) if (slips (l)) l.offsetBeats -= by * l.tempo; }); say ("Lanes on their own clocks now start together at bar " + String (bar) + ". Lanes set to Truncate or Cadence keep restarting as they did.");
    });
    clearFlag = button ("Clear", "Clear all lane offsets", [this] { proc.editGroove ("Clear flag", [] (Groove& g) { for (auto& l : g.lanes) l.offsetBeats = 0; }); });
    for (auto& t : kTabs) { auto* b = tabs.add (new juce::TextButton (t[0])); b->setTooltip (t[1]); b->setWantsKeyboardFocus (false); b->onClick = [this, n = String (t[0])] { showTab (n); }; addAndMakeVisible (b); }
    for (int b : { 1, 2, 4, 8 }) bars.addItem (String (b) + (b > 1 ? " bars" : " bar"), b); bars.setSelectedId (window, juce::dontSendNotification); bars.setTooltip ("How many bars the grid shows"); bars.onChange = [this] { window = proc.savedWindow = bars.getSelectedId(); }; addAndMakeVisible (bars);
    for (int i = 0; i < kPatterns; ++i) slot.addItem ("Pattern " + String::charToString ((juce::juce_wchar) ('A' + i)), i + 1); slot.setTooltip ("Eight patterns, each with its own preset and clocks. The change waits for the moment set in the Perform tab."); addAndMakeVisible (slot);
    slotA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.params, "pattern", slot);
    dragPhrase.makeFile = [this] { return proc.makeClip (false); }; dragPhrase.setTooltip ("Drag onto a MIDI track. Drops one phrase from bar 1: the Phrase Lock length, or until the lanes meet again (up to 32 bars)."); dragPhrase.onClick = [this] { say ("Drag this button onto a MIDI track in your DAW."); };
    dragPlayed.makeFile = [this] { return proc.makeClip (true); }; dragPlayed.setTooltip ("Drag onto a MIDI track. Drops exactly what you heard in the last 8 bars, with every change you made."); dragPlayed.onClick = dragPhrase.onClick; addAndMakeVisible (dragPhrase); addAndMakeVisible (dragPlayed);
    for (auto* l : { &bpm, &flagBar }) { l->setEditable (true); l->setColour (juce::Label::textColourId, C (col::ink)); l->setColour (juce::TextEditor::textColourId, C (col::ink)); l->setColour (juce::TextEditor::backgroundColourId, C (col::track)); l->setColour (juce::Label::outlineWhenEditingColourId, C (col::acc)); addAndMakeVisible (l); }
    bpm.setFont (mono (22)); bpm.setMinimumHorizontalScale (1); bpm.setTooltip ("Tempo in BPM. A DAW sets its own; without one, this is the pattern's tempo."); bpm.onTextChange = [this] { const double v = bpm.getText().getDoubleValue(); if (proc.hasHostTempo) say ("The DAW sets the tempo."); else if (v > 0) proc.editGroove ("Tempo", [v] (Groove& g) { g.bpm = juce::jlimit (30.0, 300.0, v); }); stale = true; };
    flagBar.setFont (mono (13)); flagBar.setText ("9", juce::dontSendNotification); flagBar.setColour (juce::Label::backgroundColourId, C (col::track)); flagBar.setTooltip ("Bar where every lane should start its cycle together");
    addAndMakeVisible (lanes); scroll.setViewedComponent (&pane, false); scroll.setScrollBarsShown (true, false); scroll.setScrollBarThickness (8); addAndMakeVisible (scroll);
    const auto size = proc.editorSize;      // before the limits below resize the window and overwrite it
    setWantsKeyboardFocus (true); setResizable (true, true); setResizeLimits (900, 640, 3000, 2200); setSize (size.x, size.y);
    timerCallback(); startTimerHz (30);
}
Editor::~Editor() { stopTimer(); dialog.reset(); browser.reset(); setLookAndFeel (nullptr); }

void Editor::say (const String& s) { message = s; messageUntil = juce::Time::getMillisecondCounterHiRes() + 7000; repaint (status); }
void Editor::showTab (const String& t) { tab = t; paneDirty = true; scroll.setViewPosition (0, 0); }
void Editor::choosePreset (int i) { proc.loadPreset (i); currentUserFile = juce::File(); selected = 0; pick = -1; if (i >= 0 && proc.library()[(size_t) i].converge > 0) flagBar.setText (String (proc.library()[(size_t) i].converge), juce::dontSendNotification); }
void Editor::chooseUserPreset (const juce::File& f) { if (const auto err = proc.loadUserPreset (f); err.isNotEmpty()) { say (err); return; } currentUserFile = f; selected = 0; pick = -1; }
void Editor::step (int d)
{
    std::vector<int> v; if (browser != nullptr) v = browser->stepList(); else for (int i = 0; i < (int) proc.library().size(); ++i) v.push_back (i);
    const auto it = std::find (v.begin(), v.end(), proc.groove().preset); const int n = (int) v.size(), at = it == v.end() ? (d > 0 ? -1 : 0) : (int) (it - v.begin()); choosePreset (v[(size_t) (((at + d) % n + n) % n)]); if (browser != nullptr) browser->refresh();
}
void Editor::browse (bool show)
{
    if (show && browser == nullptr) { browser = std::make_unique<Browser> (*this); addChildComponent (browser.get()); }
    if (browser != nullptr) { if (show) browser->refresh(); browser->setVisible (show); browser->toFront (show); }
    resized();
}
void Editor::ask (const String& t, const String& tx, const String& ok, const String* name, std::function<void (String)> f, bool danger)
{
    dialog = std::make_unique<Dialog> (t, tx, ok, name, danger, std::move (f), [safe = juce::Component::SafePointer (this)] { if (safe != nullptr) safe->dialog.reset(); });
    addAndMakeVisible (dialog.get()); dialog->setBounds (getLocalBounds()); dialog->toFront (true); dialog->focus();
}
void Editor::write()
{
    const auto save = [this] (const juce::File& over) { return [this, over] (String n) { const auto err = proc.saveUserPreset (n, over); if (err.isNotEmpty()) { say (err); return; } currentUserFile = Processor::userFolder().getChildFile (proc.currentPresetName() + ".pollypreset"); say ("Saved \"" + proc.currentPresetName() + "\" to User."); if (browser != nullptr) browser->refresh(); }; };
    const auto now2 = proc.currentPresetName();
    if (currentUserFile.existsAsFile() && proc.groove().preset < 0) { const String n = currentUserFile.getFileNameWithoutExtension(); ask ("Overwrite \"" + n + "\"?", "This replaces the saved version of your preset with what you hear now. It can't be undone.", "Write", &n, save (currentUserFile)); return; }
    const bool init = proc.groove().preset < 0; const String n = init ? "My preset" : now2 + " (mine)"; ask (init ? "Save as a new preset" : "Factory presets are read-only", init ? "It goes into User, with any samples you loaded." : "\"" + now2 + "\" can't be overwritten. Save your version as a new preset in User instead?", "Save as new", &n, save ({}));
}
void Editor::copy()
{
    const String n = proc.currentPresetName() + " copy"; ask ("Copy to User", "Make an editable copy of \"" + proc.currentPresetName() + "\"" + (proc.groove().dirty ? ", including your unsaved changes" : "") + ". The original stays as it is.", "Copy", &n, [this] (String t) { const auto err = proc.saveUserPreset (t, {}); if (err.isEmpty()) currentUserFile = Processor::userFolder().getChildFile (proc.currentPresetName() + ".pollypreset"); say (err.isNotEmpty() ? err : "Copied to \"" + proc.currentPresetName() + "\"."); if (browser != nullptr) browser->refresh(); });
}
void Editor::askDelete (const juce::File& f) { ask ("Delete \"" + f.getFileNameWithoutExtension() + "\"?", "It goes to your computer's trash. Factory presets are not affected.", "Delete", nullptr, [this, f] (String) { say (f.moveToTrash() ? "Deleted \"" + f.getFileNameWithoutExtension() + "\"." : "Couldn't delete " + f.getFileName() + "."); if (currentUserFile == f) currentUserFile = juce::File(); if (browser != nullptr) browser->refresh(); }, true); }
void Editor::chooseFiles (int lane)
{
    chooser = std::make_unique<juce::FileChooser> ("Load samples", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.m4a");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems, [this, lane] (const juce::FileChooser& c) { juce::StringArray a; for (auto& f : c.getResults()) a.add (f.getFullPathName()); if (! a.isEmpty()) say (proc.loadSamples (a, a.size() > 1 ? 0 : lane)); });
}
bool Editor::keyPressed (const juce::KeyPress& k)
{
    if (dialog != nullptr) return true;
    const bool cmd = k.getModifiers().isCommandDown();
    if (cmd && k.getKeyCode() == 'Z') { if (k.getModifiers().isShiftDown()) proc.redo(); else proc.undo(); return true; }
    if (cmd && k.getKeyCode() == 'Y') { proc.redo(); return true; }
    if (cmd && k.getKeyCode() == 'S') { write(); return true; }
    if (k == juce::KeyPress::escapeKey && browser != nullptr && browser->isVisible()) { browse (false); return true; }
    if (k == juce::KeyPress::spaceKey && juce::JUCEApplicationBase::isStandaloneApp()) { play->triggerClick(); return true; }   // in a DAW, Space belongs to the DAW
    if (k == juce::KeyPress::leftKey) { step (-1); return true; } if (k == juce::KeyPress::rightKey) { step (1); return true; }
    return false;
}
void Editor::mouseDown (const juce::MouseEvent& e) { grabKeyboardFocus(); if (browser != nullptr && browser->isVisible() && ! browser->getBounds().contains (e.getPosition())) browse (false); }

void Editor::updateForecast (bool force)
{
    const double ms = juce::Time::getMillisecondCounterHiRes();
    if (! force && ! (fc.full && now > *fc.full) && ! (fc.partial && now > fc.partial->b) && ms - fcTime < 4000) return;
    const auto& g = proc.groove(); fc = forecastFull (proc.heardLanes(), soundingLanes (g.lanes, proc.mutedLanes(), proc.solo), now, proc.uiBpm, proc.phraseLock()); fcTime = ms;
}
void Editor::timerCallback()
{
    const double was = now; now = proc.uiBeat; ++frame;
    const bool changed = seen != proc.changes || seenPattern != proc.patternIndex();
    if (changed)
    {
        if (! pane.own || seenPattern != proc.patternIndex()) paneDirty = true; pane.own = false; seen = proc.changes; seenPattern = proc.patternIndex(); stale = true;
    }
    if (stale)
    {
        stale = false; const auto& g = proc.groove(); preset->setButtonText (proc.currentPresetName() + (g.dirty ? " *" : "") + U (" \u25be"));
        undoB->setEnabled (proc.history.canUndo()); undoB->setTooltip (U (proc.history.undoText())); redoB->setEnabled (proc.history.canRedo()); redoB->setTooltip (U (proc.history.redoText())); writeB->setToggleState (g.dirty, juce::dontSendNotification);
        if (! bpm.isBeingEdited()) bpm.setText (U (number (proc.hasHostTempo ? proc.uiBpm.load() : g.bpm, 1)), juce::dontSendNotification); resized();
    }
    if (paneDirty) { paneDirty = false; for (auto* b : tabs) b->setToggleState (b->getButtonText() == tab, juce::dontSendNotification); const int y = scroll.getViewPositionY(); pane.rebuild(); layoutPane(); scroll.setViewPosition (0, y); }
    grid->setToggleState (view == "grid", juce::dontSendNotification); circle->setToggleState (view == "circle", juce::dontSendNotification); play->setToggleState (proc.uiPlaying, juce::dontSendNotification); play->setButtonText (proc.uiPlaying ? "STOP" : "PLAY");
    updateForecast (changed || now < was); lanes.advance (now, proc.uiPlaying); pane.refresh();
    if (frame % 3 == 0) { repaint (status); if (proc.hasHostTempo && ! bpm.isBeingEdited()) bpm.setText (U (number (proc.uiBpm, 1)), juce::dontSendNotification); }
}

void Editor::layoutPane() { pane.layoutFor (std::max (200, scroll.getWidth() - 14)); }
void Editor::resized()
{
    proc.editorSize = { getWidth(), getHeight() };
    const auto wide = [] (juce::TextButton* b) { return juce::GlyphArrangement::getStringWidthInt (mono (13, true), "[" + b->getButtonText() + "]") + 10; };
    auto r = getLocalBounds().reduced (28, 0).withTrimmedTop (16);
    const auto rightRow = [&] (juce::Rectangle<int>& row, std::initializer_list<juce::Component*> items) { for (auto* c : items) { auto* b = dynamic_cast<juce::TextButton*> (c); c->setBounds (row.removeFromRight (b != nullptr ? wide (b) : c == &slot ? 112 : 84).reduced (0, 3)); row.removeFromRight (6); } };
    auto top = r.removeFromTop (32); brand = top.removeFromLeft (166); play->setBounds (top.removeFromLeft (64).reduced (0, 3)); bpm.setBounds (top.removeFromLeft (74)); bpmUnit = top.removeFromLeft (34); rightRow (top, { &bars, circle, grid, bar1, redoB, undoB });
    auto row = r.removeFromTop (32); prev->setBounds (row.removeFromLeft (30).reduced (0, 3)); preset->setBounds (row.removeFromLeft (std::min (330, wide (preset))).reduced (0, 3)); next->setBounds (row.removeFromLeft (30).reduced (0, 3)); rightRow (row, { copyB, writeB, &dragPlayed, &dragPhrase, &slot }); family = row.reduced (8, 0);
    status = r.removeFromTop (34); lanes.setBounds (r.removeFromTop (LanesView::kHeight).withTrimmedLeft (-6).withTrimmedRight (-6)); r.removeFromTop (6);
    legend = r.removeFromTop (18); auto t = r.removeFromTop (30); { std::vector<juce::Component*> v (tabs.begin(), tabs.end()); selecta::ui::flow (v, t.reduced (0, 3)); }
    auto re = r.removeFromTop (32); rightRow (re, { clearFlag, setFlag }); flagBar.setBounds (re.removeFromRight (54).reduced (0, 5)); flagLabel = re.removeFromRight (128); rightRow (re, { jump }); realign = re;
    rule = r.getY() + 4; r.removeFromTop (14); scroll.setBounds (r.withTrimmedRight (-14)); layoutPane();
    if (browser != nullptr) browser->setBounds (28, 84, std::min (1040, getWidth() - 56), std::min (600, getHeight() - 110)); if (dialog != nullptr) dialog->setBounds (getLocalBounds());
}
static String barLabel (double b) { return String ((int64_t) std::floor (b / 4 + 1e-9) + 1) + "." + String ((int) std::floor (std::fmod (b + 1e-9, 4.0)) + 1); }
void Editor::paint (juce::Graphics& g)
{
    g.fillAll (C (col::bg));
    g.setColour (C (col::ink)); g.setFont (mono (15, true)); g.drawText ("POLLY_SELECTA", brand, juce::Justification::centredLeft); g.setFont (mono (11)); g.setColour (C (col::mute)); g.drawText (String (JucePlugin_VersionString).upToLastOccurrenceOf (".", false, false), brand.withTrimmedLeft (128), juce::Justification::centredLeft); g.drawText ("BPM", bpmUnit, juce::Justification::centredLeft);
    const auto& gr = proc.groove();
    if (gr.preset >= 0) { const auto& p = proc.library()[(size_t) gr.preset]; juce::StringArray t; for (size_t i = 0; i < std::min<size_t> (2, p.tech.size()); ++i) t.add (U (p.tech[i])); if (! p.genre.empty()) t.add (U (p.genre[0])); if (! p.origin.empty()) t.add (U (p.origin[0])); g.drawText (t.joinIntoString (U (" \u00b7 ")), family, juce::Justification::centredLeft); }

    // Status: where we are, then either a message or the forecast
    const double ms = juce::Time::getMillisecondCounterHiRes(), bpmNow = proc.uiBpm; const auto& l = lane(); int hits = 0; for (auto& x : gr.lanes) if (! x.coincidence) for (int i = 0; i < x.len; ++i) hits += x.pattern[(size_t) i].v && ! x.covered[(size_t) i];
    String s = "BAR *" + barLabel (now) + "*   STEP *" + String (lanes.phaseOf (selected, now).step + 1) + "*/" + String (l.len) + " " + U (l.name) + "   HITS *" + String (hits) + "*   ";
    if (ms < messageUntil) s << "*" << message.replaceCharacter ('*', ' ') << "*";
    else if (fc.lanes.size() < 2) s << U ("REALIGN *\u2013* add hits to two or more lanes to see when they meet");
    else
    {
        const auto n = String (fc.lanes.size()); const auto time = [&] (double beats) { const int sec = (int) (beats * 60 / bpmNow); return sec >= 3600 ? String (sec / 3600) + " h " + String (sec % 3600 / 60) + " m" : String (sec / 60) + ":" + String (sec % 60).paddedLeft ('0', 2); };
        if (! fc.full) s << "REALIGN *" << n << " lanes*: no full realignment within 10,000 bars";
        else
        {
            const double b = std::max (0.0, (*fc.full - now) / 4); s << "REALIGN " << n << " lanes at bar *" << barLabel (*fc.full) << "*, in *" << (b < 10 ? String (b, 1) : String ((int) std::ceil (b))) << "* bars" << U (" \u00b7 ");
            s << (! fc.period ? (fc.after ? "then again at bar " + barLabel (*fc.after) : String ("then not again within 10,000 bars")) : std::abs (*fc.period - 4) < 1e-6 ? String ("they share every bar line") : "every " + U (number (*fc.period / 4, 2)) + " bars (" + time (*fc.period) + ")");
        }
        if (fc.partial) { juce::StringArray nm; for (size_t i = 0; i < std::min<size_t> (3, fc.partial->lanes.size()); ++i) nm.add (U (gr.lanes[(size_t) fc.partial->lanes[i]].name)); s << "   PARTIAL " << nm.joinIntoString (" + ") << (fc.partial->lanes.size() > 3 ? " and more" : "") << " at bar *" << barLabel (fc.partial->b) << "*"; }
        if (proc.phraseLock().on()) s << "   LOCKED every *" << proc.phraseLock().bars << "* bars";
    }
    rich (s, 11, col::mute, col::ink, juce::Justification::centredLeft).draw (g, status.toFloat());
    g.setFont (mono (11)); g.setColour (C (col::mute)); g.drawText (U (view == "grid" ? "circle size = velocity \u00b7 dotted trail = sound length \u00b7 bracket = tuplet \u00b7 tick = cycle start \u00b7 amber = lanes realigning" : "one ring per lane, one turn per cycle \u00b7 dashed hand = the bar \u00b7 amber = lanes realigning"), legend, juce::Justification::centredLeft);
    g.drawText ("REALIGN", realign.withWidth (64), juce::Justification::centredLeft); g.drawText ("Lanes with different clocks drift apart and meet again. The status line counts down to it.", realign.withTrimmedLeft (68), juce::Justification::centredLeft); g.drawText ("CONVERGE AT BAR", flagLabel, juce::Justification::centredLeft);
    g.setColour (C (col::faint)); g.drawHorizontalLine (rule, 28, (float) getWidth() - 28);
}
} // namespace polly
