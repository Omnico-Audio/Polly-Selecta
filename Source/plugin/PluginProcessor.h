// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// Polly Selecta, the plugin: Polly's engine playing through the shared Selecta modules.
//
//   Model (message thread, undoable) -> publish() -> Live (audio thread) -> BarPlanner -> morph, mutes -> voices, MIDI out
#include "BarPlan.h"
#include "Kit.h"
#include "Presets.h"
#include "Voices.h"
#include "selecta/ClubPass.h"
#include "selecta/FirstSession.h"
#include "selecta/LiveState.h"
#include "selecta_juce/HostKit.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <map>

namespace polly
{
using selecta::Role;
constexpr int kPatterns = 8;
extern const std::array<Role, kLanes> kSlotRoles;     // what each lane is, for MIDI notes and outputs

/** Every sound a lane can use: the 18 built-in ones, then what was dropped in. */
struct BankSound
{
    SoundPtr raw;
    Role role = Role::Perc;
    bool club = false;           // run it through Club Pass
    int layer = -1;              // another sound mixed under it, before Club Pass
    bool user = false;
};
using Bank = std::vector<BankSound>;
struct ClubMix { int key = -1; float punch = 0.5f, sub = 0.4f; bool operator== (const ClubMix&) const = default; };

struct Snapshot
{
    bool filled = false; int pattern = 0; float morph = 0; uint32_t mutes = 0, groups = 0, solo = 0;
    std::array<float, kLanes> level {}, pan {}, tune {};
};

/** Everything that undo covers. */
struct Model
{
    std::array<std::shared_ptr<const Groove>, kPatterns> patterns;
    std::array<int, kLanes> kept;                     // bank sound a lane keeps when the preset changes, -1 = follow the preset
    std::shared_ptr<const Bank> bank;
    ClubMix club;
    std::array<Snapshot, 8> snapshots {};
};

/** What the audio thread reads. */
struct Live { Model m; std::vector<SoundPtr> play; uint64_t serial = 0; };

struct Routing
{
    std::array<selecta::LaneRoute, selecta::kMaxLanes> routes {};
    selecta::OutputMap outs; selecta::MuteGroups groups; selecta::DuckSettings duck; int device = 0;
};

struct UserPreset { juce::File file; juce::String name; juce::int64 modified = 0; };

class Processor : public juce::AudioProcessor, private juce::Timer
{
public:
    Processor();
    ~Processor() override;
    const juce::String getName() const override { return "Polly Selecta"; }
    void prepareToPlay (double sampleRate, int maxBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return selecta::host::isLayoutOk (l); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 2; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- editing (message thread) ----
    const Model& model() const { return *history.now(); }
    int patternIndex() const { return juce::jlimit (0, kPatterns - 1, (int) raw ("pattern")); }
    const Groove& groove() const { return *model().patterns[(size_t) patternIndex()]; }
    void edit (const juce::String& what, const std::function<void (Model&)>&, const juce::String& gesture = {});
    /** Changes the current pattern and marks it as edited. */
    void editGroove (const juce::String& what, const std::function<void (Groove&)>&, const juce::String& gesture = {});
    void editLane (const juce::String& what, int lane, const std::function<void (Lane&)>& f, const juce::String& gesture = {}) { editGroove (what, [&] (Groove& g) { f (g.lanes[(size_t) lane]); }, gesture); }
    void undo() { history.undo(); publish(); }
    void redo() { history.redo(); publish(); }
    selecta::UndoHistory<Model> history;
    /** Goes up with every change, so the editor knows when to redraw. */
    std::atomic<uint32_t> changes { 0 };

    const std::vector<Preset>& library() const { return lib; }
    /** Loads a factory preset into the current pattern. -1 = the empty Init. */
    void loadPreset (int index);
    static juce::File userFolder();
    inline static juce::File testFolder;              // the tests' own presets folder, so they never touch yours
    std::vector<UserPreset> userPresets() const;
    juce::String saveUserPreset (const juce::String& name, const juce::File& overwrite);   // returns an error, or nothing
    juce::String loadUserPreset (const juce::File&);
    juce::String currentPresetName() const { return juce::String::fromUTF8 (groove().name.c_str()); }

    // ---- sounds ----
    /** Puts audio files into lanes from `startLane` on, in natural filename order. Returns the line to show. */
    juce::String loadSamples (juce::StringArray files, int startLane);
    void setLaneSound (int lane, int bankIndex);
    void keepSound (int lane, bool keep);
    double soundSeconds (int bankIndex) const;
    bool clubBusy() const { return clubJobs.load() > 0; }
    juce::String clubReport (int bankIndex) const;

    // ---- playing ----
    selecta::PhraseLock phraseLock() const;
    uint32_t mutedLanes() const;                                   // from the M buttons and mute groups
    bool laneMuteParam (int lane) const { return lanePar[(size_t) lane][3]->load() > 0.5f; }
    void setParam (const juce::String& id, float realValue);
    void toggleMute (int lane);
    std::atomic<uint32_t> solo { 0 };
    void storeSnapshot (int slot);
    void setRouting (const Routing&);
    Routing routing;
    void setPlaying (bool shouldPlay) { internalPlay = shouldPlay; }
    void seek (double beat) { seekTo = std::max (0.0, beat); if (! uiPlaying) uiBeat = std::max (0.0, beat); }
    void audition (int lane) { auditions.fetch_or (1u << lane); }
    std::atomic<double> uiBeat { 0 }, uiBpm { 120 }, uiSlip { 0 };   // uiSlip: see forEachLocked, in seconds
    /** The current lanes as they are really running, for drawing and forecasts. */
    Lanes heardLanes() const;
    std::atomic<bool> uiPlaying { false }, hostPlaying { false }, internalPlay { false }, hasHostTempo { false };
    std::atomic<float> uiMorph { 0 };

    enum class MorphRec { Off, Waiting, Recording };
    void recordMorph (bool on) { morphCommand = on ? 1 : 2; }
    void clearMorph() { morphCommand = 3; }
    std::atomic<bool> morphRecording { false }, morphHasData { false };

    /** The phrase from bar 1 as a MIDI file, or the last eight bars that really played. */
    juce::File makeClip (bool asPlayed);
    std::vector<selecta::Hit> renderBars (int64_t firstBar, int bars) const;
    selecta::MidiCapture capture;

    std::atomic<uint32_t> heardSerial { 0 }; std::atomic<int> heardBar { 0 }, heardBars { 16 };
    selecta::FloorReading lastReading() const { const juce::SpinLock::ScopedLockType l (readingLock); return reading; }
    selecta::GuardResult lastGuard() const { const juce::SpinLock::ScopedLockType l (readingLock); return guardSeen; }

    juce::AudioProcessorValueTreeState params;
    std::unique_ptr<selecta::host::LearnBridge> learn;
    juce::Point<int> editorSize { 1280, 860 };
    juce::String savedView = "grid"; int savedWindow = 2;

private:
    void timerCallback() override;
    void publish();
    Model firstModel() const;
    static void setRoles (Groove&, const Bank&);
    float raw (const char* id) const { return params.getRawParameterValue (id)->load(); }
    std::string presetText (const Groove&, juce::ValueTree* sounds) const;
    int addSound (Model&, SoundPtr, Role) const;

    // Club Pass results, made in the background
    struct ClubKey { SoundPtr raw, layer; Role role; ClubMix mix; };
    struct ClubDone { ClubKey key; SoundPtr sound; juce::String report; };
    SoundPtr clubbed (const Bank&, const BankSound&, const ClubMix&, bool wait);
    static ClubDone runClub (const ClubKey&);
    std::vector<ClubDone> clubCache;
    std::vector<ClubKey> clubAsked;
    juce::CriticalSection clubLock; std::vector<ClubDone> clubArrived;
    std::atomic<int> clubJobs { 0 };
    juce::ThreadPool pool { juce::ThreadPoolOptions {}.withNumberOfThreads (1).withThreadName ("Club Pass") };

    std::vector<Preset> lib;
    std::vector<SoundPtr> archive;                    // the last reference is always let go of here, never on the audio thread
    juce::AudioFormatManager formats;
    selecta::LiveState<Live> live;
    selecta::LiveState<Routing> liveRouting;
    uint64_t serial = 0;
    std::array<std::array<std::atomic<float>*, 4>, kLanes> lanePar {};   // tune, level, pan, mute
    std::array<std::atomic<float>*, 8> groupPar {};
    std::atomic<int> morphCommand { 0 };
    std::atomic<double> seekTo { -1 };
    std::atomic<uint32_t> auditions { 0 };

    // audio thread
    /** A snapshot in force until the message thread has written it into the controls. A control you or the host move
        after the snapshot wins at once, even in a bounce where the message thread is far behind. */
    struct Override
    {
        static constexpr int kPattern = kLanes * 4 + 8, kMorph = kPattern + 1, kControls = kMorph + 1;
        bool on = false; Snapshot s; std::array<float, kControls> was {}; uint64_t moved = 0; uint32_t soloWas = 0;
    };
    float control (int index) const;                   // the parameter itself
    bool overridden (int index) const { return over.on && ! ((over.moved >> index) & 1u); }
    float lanePart (int lane, int k) const;            // tune, level, pan, mute, snapshot included
    int wantedPattern() const { return overridden (Override::kPattern) ? juce::jlimit (0, kPatterns - 1, over.s.pattern) : juce::jlimit (0, kPatterns - 1, (int) raw ("pattern")); }
    void applySnapshot (const Live&, int number);
    void playRange (const Live&, double t0, double t1, double start, double spt, int n, double bpm, bool morphReady);
    void finishBar (const Live&, int64_t nextBar);
    void startVoice (const Live&, const Groove&, int lane, int at, float vel, float pitch);
    double sr = 44100, expected = -1, internalPos = 0; bool wasPlaying = false;
    selecta::PhraseLock lock;
    selecta::SelectaOut midiOut; selecta::DuckSource duck; selecta::HoldControl holdCtl; selecta::KickGate kickGate; selecta::ControlLane morphLane;
    selecta::QueuedChange<int> patternChange, snapshotChange;
    int pattern = 0, askedPattern = 0, askedSnapshot = 0;
    Override over; std::atomic<int> snapshotToWrite { 0 }; std::atomic<uint32_t> overSerial { 0 }, overDone { 0 }; std::atomic<uint64_t> overMoved { 0 };
    std::atomic<int> stateLoad { 0 };                  // 1 = being loaded, 2 = just loaded
    double slipSecs = 0, slipBpm = 0;
    selecta::OutputMap outs; selecta::MuteGroups groups; const Routing* seenRouting = nullptr;
    BarPlanner planner; uint64_t planSerial = 0; int64_t planBar = INT64_MIN; int planPattern = -1; BarPlanner::Settings planSettings;
    std::vector<selecta::LaneHit> hits; std::vector<selecta::Hit> barHits; int64_t currentBar = 0;
    Voices voices; std::array<float, kLanes> gainWas {}; std::vector<float> duckBuf;
    juce::SpinLock morphLock;                          // state saving reads the recorded morph; audio only tries it
    mutable juce::SpinLock readingLock; selecta::FloorReading reading; selecta::GuardResult guardSeen;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace polly
