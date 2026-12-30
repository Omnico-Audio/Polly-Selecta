// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// The editor, drawn natively in the prototype's layout: top row, preset row, status line, lanes with the grid or circle
// view, panel tabs, the realignment row and the selected lane's settings.
#include "PluginProcessor.h"
#include "selecta_juce/Controls.h"

namespace polly
{
namespace col
{
constexpr uint32_t acc = 0xA98BDB, sync = 0xF2D27A, ink = 0xE8E6DA, ink2 = 0xBDBBAF, mute = 0x8C8D80, faint = 0x1A1B17, beat = 0x34362E, track = 0x171814, bg = 0x070807, panel = 0x0D0E0B, warn = 0xF09A86;
constexpr std::array<uint32_t, kLanes> row { 0xF09A86, 0xEBB487, 0xD9C27A, 0xB7C784, 0x93D8CA, 0x93B6DD, 0xAECDA4, 0xDDA7B8 };
}
inline juce::Colour C (uint32_t rgb, float alpha = 1) { return selecta::ui::colour (rgb).withAlpha (alpha); }
inline juce::String U (const std::string& s) { return juce::String::fromUTF8 (s.c_str()); }
inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }
/** Text with *stars* around the parts to brighten. */
juce::AttributedString rich (const juce::String&, float size, uint32_t normal, uint32_t bright, juce::Justification = juce::Justification::topLeft);
int heightOf (const juce::AttributedString&, int width);

class Editor;

/** The eight lanes: names and buttons on the left, the grid or the circles on the right. */
class LanesView : public juce::Component, public juce::TooltipClient, public juce::FileDragAndDropTarget
{
public:
    explicit LanesView (Editor&);
    static constexpr int kRow = 40, kTop = 24, kLabels = 344, kHeight = kTop + kRow * kLanes + 6;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragMove (const juce::StringArray&, int, int y) override { dropLane = laneAt (y); repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropLane = -1; repaint(); }
    void filesDropped (const juce::StringArray&, int x, int y) override;
    /** Looks for lanes starting together since the last frame. */
    void advance (double beat, bool playing);
    struct Phase { int step = 0; double ms = 0; };
    Phase phaseOf (int lane, double beat) const;
private:
    enum Part { Name, ClockMenu, PatternMenu, Prev, Next, Keep, Drift, Mute, Solo, None };
    Part partAt (int x) const;
    static juce::Rectangle<int> partArea (Part, int y);
    int laneAt (int y) const { return y < kTop ? 0 : juce::jlimit (0, kLanes - 1, (y - kTop) / kRow); }
    void clockMenu (int lane); void patternMenu (int lane);
    void drawLabels (juce::Graphics&); void drawGrid (juce::Graphics&, juce::Rectangle<int>); void drawCircle (juce::Graphics&, juce::Rectangle<int>);
    void drawTuplet (juce::Graphics&, const Step&, float x, float y, float width, float slot, juce::Colour, float alpha, float ringPx, float right);
    struct Box { float x, w; int lane, step; };
    const Box* boxAt (juce::Point<int>) const;
    Editor& ed; Processor& proc;
    std::vector<Box> boxes;
    std::array<std::vector<Event>, kLanes> events; uint32_t evChanges = UINT32_MAX; double evStart = -1, evLen = 0, evBpm = 0, evSlip = 0; int evLock = -1;
    struct Drag { bool on = false, moved = false, accent = false, hit = false; int lane = 0, step = 0, y = 0; float v0 = 0; } drag;
    int dropLane = -1, gesture = 0;
    double lastBeat = 0, flashFor = 0; uint32_t flashLanes = 0; bool flashFull = false;
};

/** The panel under the tabs. Rebuilt from the model after every change except its own slider moves. */
class Pane : public juce::Component
{
public:
    explicit Pane (Editor&);
    ~Pane() override;
    void rebuild();
    int layoutFor (int width);
    void resized() override {}
    void refresh();                    // things that move while playing
    struct Item;
private:
    Item& add (const juce::String& label, const juce::String& help = {}, bool full = false);
    void title (const juce::String& big, const juce::String& small);
    juce::TextButton* button (Item&, const juce::String& text, const juce::String& tip, std::function<void()>, bool on = false);
    void combo (Item&, const juce::StringArray&, int selected, std::function<void (int)>, int width = 200);
    void number (Item&, double value, double lo, double hi, int decimals, std::function<void (double)>, int width = 64);
    void text (Item&, const juce::String& value, const juce::String& hint, std::function<void (juce::String)>, int width = 160, bool live = false);
    void check (Item&, const juce::String& label, bool on, std::function<void (bool)>);
    void slider (const juce::String& label, double value, double lo, double hi, double step, double def, std::function<juce::String (double)>, std::function<void (double, juce::String gesture)>, const juce::String& help = {});
    void words (Item&, const juce::String&);
    void notes(); void pattern(); void rhythm(); void meter(); void tempo(); void sound(); void kit(); void perform(); void output();
    void builder();
    Editor& ed; Processor& proc;
    std::vector<std::unique_ptr<Item>> items;
    selecta::ui::FloorView* floor = nullptr; juce::Component* steps = nullptr; Item* readout = nullptr; juce::TextButton* record = nullptr; Item* guardItem = nullptr;
    uint32_t seenBar = 0; int gesture = 0; bool own = false;
    friend class Editor;
};

class Browser;
class Dialog;

class Editor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Editor (Processor&);
    ~Editor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent&) override;

    void say (const juce::String&);
    void select (int lane, int step = -1) { selected = lane; pick = step; paneDirty = true; repaint(); }
    void showTab (const juce::String&);
    void choosePreset (int index);              // factory index, -1 Init
    void chooseUserPreset (const juce::File&);
    void step (int direction);
    void write(); void copy(); void askDelete (const juce::File&);
    void ask (const juce::String& title, const juce::String& text, const juce::String& ok, const juce::String* name, std::function<void (juce::String)>, bool danger = false);
    void chooseFiles (int lane);
    void browse (bool show);
    const Lane& lane() const { return proc.groove().lanes[(size_t) selected]; }

    Processor& proc;
    int selected = 0, pick = -1; juce::String tab = "Notes", view = "grid"; int window = 2;
    bool paneDirty = true; double now = 0;
    Forecast fc; double fcTime = 0;
    juce::File currentUserFile;
    selecta::ui::Look look { selecta::themeFor ("Polly") };
private:
    void timerCallback() override;
    void updateForecast (bool force);
    void layoutPane();
    juce::TextButton* button (const juce::String& text, const juce::String& tip, std::function<void()>);
    juce::OwnedArray<juce::TextButton> buttons, tabs;
    juce::TextButton *play, *bar1, *grid, *circle, *undoB, *redoB, *prev, *next, *preset, *writeB, *copyB, *jump, *setFlag, *clearFlag;
    selecta::host::DragOutButton dragPhrase { "Drag MIDI" }, dragPlayed { "Drag last 8 bars" };
    juce::ComboBox bars, slot; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> slotA;
    juce::Label bpm, flagBar;
    LanesView lanes; Pane pane; juce::Viewport scroll;
    std::unique_ptr<Browser> browser; std::unique_ptr<Dialog> dialog; std::unique_ptr<juce::FileChooser> chooser;
    juce::TooltipWindow tips { this, 600 };
    juce::String message; double messageUntil = 0; uint32_t seen = UINT32_MAX; int seenPattern = -1, frame = 0; bool stale = true;
    juce::Rectangle<int> brand, bpmUnit, family, status, legend, realign, flagLabel; int rule = 0;
    friend class Pane;
};
} // namespace polly
