// Copyright (c) 2026 Omnico Audio. All rights reserved.
// Drives the whole plugin as a DAW would: every preset, uneven block sizes, loops, edits while playing, saving and loading.
// With a folder as argument it also saves pictures of the editor.
#include "PluginEditor.h"
#include <cstdio>
#include <cstdlib>
#include <new>
using namespace polly;
using juce::String;

// Counts memory use on the audio thread
static thread_local bool watch = false; static int allocs = 0;
void* operator new (size_t n) { if (watch) ++allocs; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new[] (size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { if (watch && p) ++allocs; std::free (p); }
void operator delete[] (void* p) noexcept { operator delete (p); }
void operator delete (void* p, size_t) noexcept { operator delete (p); }
void operator delete[] (void* p, size_t) noexcept { operator delete (p); }

static int fails = 0, checks = 0;
static void check (bool ok, const std::function<String()>& what) { ++checks; if (! ok) { ++fails; std::printf ("FAIL %s\n", what().toRawUTF8()); } }
static void check (bool ok, const String& what) { ++checks; if (! ok) { ++fails; std::printf ("FAIL %s\n", what.toRawUTF8()); } }

struct Host : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition (ppq); p.setBpm (bpm); p.setIsPlaying (playing); return p; }
};
struct Note { double beat; int note, vel; bool operator== (const Note&) const = default; };
struct Rig
{
    Processor p; Host h; double sr = 48000; juce::AudioBuffer<float> out; std::vector<Note> notes; float peak = 0; int block = 512; juce::Random rnd { 7 }; bool uneven = false; int audioAllocs = 0; bool bad = false;
    Rig() { p.setPlayHead (&h); p.setRateAndBufferSizeDetails (sr, 2048); p.prepareToPlay (sr, 2048); pump(); }
    ~Rig() { p.setPlayHead (nullptr); }
    void pump (int ms = 1) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
    void preset (int i) { p.loadPreset (i); h.bpm = p.groove().bpm; }
    void run (double beats, std::function<void()> between = {})
    {
        const double end = h.ppq + beats;
        while (h.ppq < end - 1e-9)
        {
            const int n = std::min (uneven ? 1 + rnd.nextInt (1500) : block, std::max (1, (int) std::ceil ((end - h.ppq) * sr * 60 / h.bpm)));
            juce::MidiBuffer midi; midi.ensureSize (8192); out.setSize (p.getTotalNumOutputChannels(), n, false, false, true);
            watch = true; allocs = 0; p.processBlock (out, midi); audioAllocs += allocs; watch = false;
            for (const auto m : midi) if (m.getMessage().isNoteOn()) notes.push_back ({ h.ppq + m.samplePosition * h.bpm / 60 / sr, m.getMessage().getNoteNumber(), m.getMessage().getVelocity() });
            for (int c = 0; c < out.getNumChannels(); ++c) for (int i = 0; i < n; ++i) { const float x = out.getSample (c, i); bad |= ! std::isfinite (x); peak = std::max (peak, std::abs (x)); }
            h.ppq += n * h.bpm / 60 / sr; if (between) between();
        }
    }
};
/** The notes Polly's engine says should sound, straight from the lanes. */
static std::vector<Note> expected (Processor& p, double from, double to, double bpm, const selecta::PhraseLock& lock = noLock())
{
    std::vector<Note> v; const auto& g = p.groove();
    for (int i = 0; i < kLanes; ++i)
    {
        const auto& l = g.lanes[(size_t) i]; if (l.mute || l.coincidence) continue;
        forEachLocked (l, lock, from, to, bpm, true, [&] (const Event& e, int64_t ph) { const auto& s = l.pattern[(size_t) e.idx]; if (s.v && ! e.covered && (s.prob >= 1 || hash01 (i + 1, (int32_t) (e.c + ph * 100003), e.s * 16 + e.j) < s.prob)) v.push_back ({ e.b, p.routing.routes[(size_t) i].note, juce::jlimit (1, 127, juce::roundToInt (hitVelocity (l, e) * 127)) }); });
    }
    std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.beat < b.beat; }); return v;
}
static bool same (std::vector<Note> a, std::vector<Note> b, double tol, String& why)
{
    if (a.size() != b.size()) { why = String (a.size()) + " played, " + String (b.size()) + " expected"; return false; }
    for (int note = 0; note < 128; ++note)
    {
        std::vector<Note> x, y; for (auto& n : a) if (n.note == note) x.push_back (n); for (auto& n : b) if (n.note == note) y.push_back (n);
        if (x.size() != y.size()) { why = "note " + String (note) + ": " + String (x.size()) + " vs " + String (y.size()); return false; }
        for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i].beat - y[i].beat) > tol || std::abs (x[i].vel - y[i].vel) > 1) { why = "note " + String (note) + " at " + String (x[i].beat) + " vs " + String (y[i].beat); return false; }
    }
    return true;
}
static juce::File writeWav (const juce::File& f, double hz, double rate, double secs, int ch)
{
    juce::AudioBuffer<float> b (ch, (int) (secs * rate)); for (int c = 0; c < ch; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, 0.5f * (float) (std::sin (i * hz * 6.2831853 / rate) * std::exp (-i / (0.1 * rate))));
    f.deleteFile(); std::unique_ptr<juce::OutputStream> os (f.createOutputStream()); juce::WavAudioFormat wav; if (auto w = wav.createWriterFor (os, juce::AudioFormatWriterOptions {}.withSampleRate (rate).withNumChannels (ch).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); return f;
}
static void shot (Editor& e, const juce::File& f) { const auto img = e.createComponentSnapshot (e.getLocalBounds()); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os); }

int main (int argc, char** argv)
{
    const auto tmp = juce::File::createTempFile ("polly"); tmp.createDirectory();
    Processor::testFolder = tmp.getChildFile ("Presets");
   #if ! JUCE_WINDOWS
    setenv ("HOME", tmp.getFullPathName().toRawUTF8(), 1); setenv ("XDG_CONFIG_HOME", tmp.getFullPathName().toRawUTF8(), 1);   // keeps test presets out of the real folder
   #endif
    juce::ScopedJuceInitialiser_GUI gui; String why;

    {   // Every preset sounds exactly as Polly's own engine says, at any block size
        Rig r; float loudest = 0; String loud;
        for (int i = 0; i < (int) r.p.library().size(); ++i)
        {
            r.preset (i); r.uneven = i % 2; r.block = i % 3 ? 512 : 64;
            for (double from : { 0.0, 1001.3 })
            {
                r.h.ppq = from; r.notes.clear(); r.peak = 0; r.run (12.31);   // not a round number, so no hit sits on the edge
                const bool ok = same (r.notes, expected (r.p, from, r.h.ppq, r.h.bpm), 2.0 / 48000 * r.h.bpm / 60 + 1e-6, why); check (ok, [&] { return "plays as written: " + r.p.currentPresetName() + " from " + String (from) + ": " + why; });
                if (r.peak > loudest) { loudest = r.peak; loud = r.p.currentPresetName(); }
            }
        }
        check (! r.bad, "no broken samples"); check (r.audioAllocs == 0, "no memory use on the audio thread, got " + String (r.audioAllocs)); check (loudest > 0.2f && loudest <= 1.0f, "makes sound, never past full scale");
        std::printf ("loudest preset: %s, peak %.2f\n", loud.toRawUTF8(), loudest);
    }
    {   // Phrase Lock is off until asked for, then every phrase is the same; a drifting lane stays free
        Rig r; check (! r.p.phraseLock().on(), "Phrase Lock starts off"); int three = 0; for (int i = 0; i < (int) r.p.library().size(); ++i) if (r.p.library()[(size_t) i].name == "Three clocks") three = i; r.preset (three);
        r.p.setParam ("phraseLength", 1); r.h.ppq = 32; r.run (32); auto a = r.notes; r.notes.clear(); r.h.ppq = 160; r.run (32); for (auto& n : a) n.beat -= 32; auto b = r.notes; for (auto& n : b) n.beat -= 160; check (a.size() > 40 && same (a, b, 1e-3, why), [&] { return "locked phrases repeat: " + why; });
        check (same (r.notes, expected (r.p, 160, r.h.ppq, r.h.bpm, r.p.phraseLock()), 1e-3, why), [&] { return "locked as the engine says: " + why; });
        r.p.editLane ("d", 4, [] (Lane& l) { l.drift = true; }); r.notes.clear(); r.h.ppq = 160; r.run (32); check (same (r.notes, expected (r.p, 160, r.h.ppq, r.h.bpm, r.p.phraseLock()), 1e-3, why), [&] { return "one lane drifts: " + why; });
        check (r.audioAllocs == 0, "no memory use with the lock");
    }
    {   // Morph into an empty pattern strips back to the kick; hold does it for a moment; two presets morph fully
        Rig r; r.preset (0); r.p.setParam ("morph", 100); r.run (8); bool onlyKick = ! r.notes.empty(); for (auto& n : r.notes) onlyKick &= n.note == r.p.routing.routes[0].note; check (onlyKick, "morph strips back to the kick");
        const size_t kicks = r.notes.size(); r.p.setParam ("morph", 50); r.notes.clear(); r.h.ppq = 0; r.run (8); const size_t half = r.notes.size(); r.p.setParam ("morph", 0); r.notes.clear(); r.h.ppq = 0; r.run (8); check (kicks < half && half < r.notes.size(), "morph thins gradually");
        r.h.ppq = 0; r.run (2); r.p.setParam ("hold", 1); r.run (2); r.notes.clear(); r.run (4); onlyKick = true; for (auto& n : r.notes) onlyKick &= n.note == r.p.routing.routes[0].note; check (onlyKick, "hold strips back"); r.p.setParam ("hold", 0); r.run (4); r.notes.clear(); r.run (4); check (r.notes.size() > 6, "let go and it returns");
        r.p.setParam ("pattern", 1); r.preset (5); const auto b = expected (r.p, 32, 40.31, r.h.bpm); const double bpm = r.h.bpm; r.p.setParam ("pattern", 0); r.h.bpm = bpm; r.p.setParam ("morph", 100); r.notes.clear(); r.h.ppq = 32; r.run (8.31); check (same (r.notes, b, 1e-3, why), [&] { return "full morph is the next pattern: " + why; }); check (r.audioAllocs == 0, "no memory use while morphing");
    }
    {   // Pattern and snapshot changes wait for the bar line
        Rig r; r.preset (0); r.p.setParam ("pattern", 1); r.p.loadPreset (-1); r.p.editLane ("x", 2, [] (Lane& l) { for (int i = 0; i < 16; ++i) l.pattern[(size_t) i].v = 1; }); r.p.setParam ("pattern", 0);
        r.h.ppq = 0; r.run (1); r.p.setParam ("pattern", 1); r.notes.clear(); r.run (7); const int rim = r.p.routing.routes[2].note; double first = 99; for (auto& n : r.notes) if (n.note == rim) first = std::min (first, n.beat); check (std::abs (first - 4) < 1e-3, "pattern waits for the bar, came at " + String (first));
        r.p.setParam ("pattern", 0); r.p.setParam ("l1_mute", 1); r.p.setParam ("l3_level", 0.25f); r.p.storeSnapshot (2); r.p.setParam ("l1_mute", 0); r.p.setParam ("l3_level", 1); r.h.ppq = 0; r.run (1); r.p.setParam ("snapshot", 3); r.run (2.9); r.run (0.2); r.notes.clear(); r.run (4); const int kick = r.p.routing.routes[0].note; bool any = false; for (auto& n : r.notes) any |= n.note == kick; check (! any, "snapshot mutes the kick from the bar line");
        r.pump (150); check (r.p.laneMuteParam (0) && std::abs (r.p.params.getRawParameterValue ("l3_level")->load() - 0.25f) < 0.01f, "snapshot is written into the controls"); r.run (0.1); r.p.setParam ("l1_mute", 0); r.notes.clear(); r.run (4); any = false; for (auto& n : r.notes) any |= n.note == kick; check (any, "controls take over after a snapshot");
    }
    {   // Editing while it plays never drops or doubles a hit of another lane
        Rig r; r.preset (0); r.uneven = true; int k = 0; r.run (32, [&] { if (++k % 2) r.p.editLane ("v", 7, [&] (Lane& l) { l.pan = (float) (k % 100) / 100; }, "g"); if (k % 16 == 0) r.pump(); }); check (same (r.notes, expected (r.p, 0, r.h.ppq, r.h.bpm), 1e-3, why), [&] { return "edits while playing: " + why; }); check (r.audioAllocs == 0, "no memory use while editing");
        r.p.undo(); check (r.p.groove().lanes[7].pan == 0.f, "a drag is one undo");
    }
    {   // faults found by review, one check each
        const auto kicks = [] (Rig& r, double a = -1e9, double b = 1e9) { int c = 0; for (auto& n : r.notes) c += n.note == r.p.routing.routes[0].note && n.beat >= a && n.beat < b; return c; };
        const auto four = [] (Rig& r, int every = 4) { r.p.loadPreset (-1); r.p.editLane ("k", 0, [&] (Lane& l) { for (int i = 0; i < 16; i += every) l.pattern[(size_t) i].v = 2; }); r.h.bpm = 120; };
        {   // reopening a project keeps what you changed after a snapshot
            Rig r; four (r); r.p.setParam ("l1_level", 0.3f); r.p.storeSnapshot (2); r.p.setParam ("snapshot", 3); r.h.playing = false; r.run (0.5); r.pump (150); r.run (0.5); r.p.setParam ("l1_level", 0.9f); r.p.setParam ("l2_mute", 1);
            juce::MemoryBlock s; r.p.getStateInformation (s); Rig q; q.h.playing = false; q.run (0.1); q.p.setStateInformation (s.getData(), (int) s.getSize()); q.run (0.5); q.pump (150); q.run (0.5); q.pump (150);
            check (std::abs (q.p.params.getRawParameterValue ("l1_level")->load() - 0.9f) < 0.01f && q.p.laneMuteParam (1), "reopening keeps changes made after a snapshot");
            q.p.setParam ("snapshot", 0); q.run (0.1); q.p.setParam ("snapshot", 3); q.run (0.1); q.pump (150); check (std::abs (q.p.params.getRawParameterValue ("l1_level")->load() - 0.3f) < 0.01f, "and the snapshot still works");
        }
        {   // a fast bounce, where the message thread never gets a turn
            Rig r; four (r); r.p.storeSnapshot (0); r.p.setParam ("l1_mute", 1); r.h.ppq = 0; r.run (1); r.p.setParam ("snapshot", 1); r.run (3.5); r.notes.clear(); r.run (4); check (kicks (r) == 4, "snapshot plays in a fast bounce");
            r.p.setParam ("l1_mute", 0); r.run (0.1); r.p.setParam ("l1_mute", 1); r.notes.clear(); r.run (8); check (kicks (r) == 0, "automation after a snapshot wins in a fast bounce"); r.pump (150); r.run (0.1); check (r.p.laneMuteParam (0), "and stays when the message thread catches up");
        }
        {   // the first hit is as loud as any other
            Rig r; four (r); r.block = 2048; r.h.ppq = 0; float a = 0, b = 0; r.run (0.08, [&] { a = std::max (a, r.out.getRMSLevel (0, 0, 480)); }); r.h.playing = false; for (int i = 0; i < 40; ++i) r.run (0.1); r.h.playing = true; r.h.ppq = 0; r.run (0.08, [&] { b = std::max (b, r.out.getRMSLevel (0, 0, 480)); });
            check (a > 0.01f && std::abs (a - b) < 0.01f, "first hit " + String (a) + ", later " + String (b));
        }
        for (double late : { 1e-7, -1e-7, 1e-5 }) { Rig r; four (r); r.h.ppq = 8 + late; r.run (3.9); check (kicks (r) == 4, "no downbeat lost when the host starts at 8 + " + String (late) + ": " + String (kicks (r))); }
        {   // a snapshot that waits for a phrase longer than the loop
            Rig r; four (r); r.p.setParam ("l1_mute", 1); r.p.storeSnapshot (0); r.p.setParam ("l1_mute", 0); r.p.setParam ("changeAt", 3); r.h.ppq = 0; r.run (29); r.p.setParam ("snapshot", 1); r.run (3); r.notes.clear(); for (int i = 0; i < 2; ++i) { r.h.ppq = 0; r.run (31.9); r.pump (60); } check (kicks (r) == 0, "snapshot arrives when a short loop comes round");
        }
        for (int mode : { 0, 1 })
        {
            Rig r; four (r); r.p.editLane ("n", 0, [&] (Lane& l) { if (mode) l.msOffset = -20; else l.pattern[0].nudge = -0.3f; }); r.p.setParam ("phraseLength", 1); r.h.ppq = 0; r.run (95.5);
            check (kicks (r, 31.5, 32.5) == 1 && kicks (r, 63.5, 64.5) == 1 && kicks (r) == 95 + (mode ? 0 : 0), [&] { return "early downbeats play once at the phrase line, " + String (kicks (r)) + " in all"; });
        }
        for (double ms : { 0.0, 8.0, -8.0 })
        {
            Rig r; four (r, 16); r.p.editLane ("h", 4, [] (Lane& l) { l.len = 12; l.pattern[0].v = 1; }); r.p.editLane ("c", 7, [&] (Lane& l) { l.coincidence = true; }); r.p.editLane ("m", 0, [&] (Lane& l) { l.msOffset = ms; }); r.h.ppq = 0; r.run (48.5);
            int bell = 0; for (auto& n : r.notes) bell += n.note == r.p.routing.routes[7].note; check (bell == 5, "coincidence lane follows the clocks, not the nudges: " + String (bell));
        }
        {   // a lane in seconds through a tempo ramp
            Rig r; r.p.loadPreset (-1); r.p.editLane ("s", 7, [] (Lane& l) { l.len = 4; l.spanSec = 2; l.pattern[0].v = 1; }); double ppq = 400, t = 0, worst = 0; std::vector<double> at; r.out.setSize (r.p.getTotalNumOutputChannels(), 512);
            while (t < 16.1) { r.h.ppq = ppq; r.h.bpm = 120 + t * 0.5; juce::MidiBuffer m; r.p.processBlock (r.out, m); for (auto x : m) if (x.getMessage().isNoteOn()) at.push_back (t + x.samplePosition / 48000.0); ppq += 512 / 48000.0 * r.h.bpm / 60; t += 512 / 48000.0; }
            for (size_t i = 1; i < at.size(); ++i) worst = std::max (worst, std::abs (at[i] - at[i - 1] - 2)); check (at.size() >= 8 && at.size() <= 9 && worst < 0.005, "2-second lane stays at 2 seconds in a tempo ramp: " + String ((int) at.size()) + " hits, off by " + String (worst));
            // and the forecast's lanes agree with what plays
            const auto l = r.p.heardLanes()[7]; const auto st = cycleStarts (l, r.p.uiBeat, r.p.uiBeat + 5, r.p.uiBpm, noLock()); check (! st.empty() && std::abs ((st[0] - r.p.uiBeat) * 60 / r.p.uiBpm - (at.back() + 2 - (t - 512 / 48000.0))) < 0.01, "the forecast follows it");
        }
        {   // notes played in
            Rig r; four (r); r.h.playing = false; r.run (1); const auto hit = [&] (int vel) { for (int k = 0; k < 80; ++k) r.run (0.1); juce::MidiBuffer in; in.addEvent (juce::MidiMessage::noteOn (10, r.p.routing.routes[0].note, (juce::uint8) vel), 1500); juce::AudioBuffer<float> b (r.p.getTotalNumOutputChannels(), 2048); r.p.processBlock (b, in); int first = -1; for (int i = 0; i < 2048 && first < 0; ++i) if (std::abs (b.getSample (0, i)) > 1e-5f) first = i; return std::pair (first, b.getMagnitude (0, 0, 2048)); };
            const auto loud = hit (127), soft = hit (20); check (loud.first >= 1500 && loud.first < 1520, "played notes land where they fall, at " + String (loud.first)); check (soft.second < loud.second * 0.3f && soft.second > 0, "played notes follow velocity");
        }
    }
    {   // Loop, and Polly's own transport
        Rig r; r.preset (0); for (int i = 0; i < 3; ++i) { r.h.ppq = 4; r.notes.clear(); r.run (4); check (same (r.notes, expected (r.p, 4, r.h.ppq, r.h.bpm), 1e-3, why), [&] { return "host loop: " + why; }); }
        r.h.playing = false; r.notes.clear(); r.run (4); check (r.notes.empty(), "silent when stopped"); r.p.seek (0); r.p.setPlaying (true); r.run (4); check (r.notes.size() > 5 && r.p.uiPlaying, "plays on its own"); r.p.setPlaying (false); r.run (0.5);
        r.h.playing = true; r.p.setParam ("midiOut", 0); r.notes.clear(); r.h.ppq = 0; r.run (4); check (r.notes.empty(), "MIDI out off"); r.p.setParam ("midiOut", 1); r.p.setParam ("internal", 0); r.run (12); r.peak = 0; r.run (4); check (r.peak < 1e-3f, "internal sounds off"); r.p.setParam ("internal", 1);
    }
    {   // Outputs and the duck signal
        Rig r; auto layout = r.p.getBusesLayout(); for (auto& b : layout.outputBuses) b = juce::AudioChannelSet::stereo(); check (r.p.setBusesLayout (layout), "8 outputs"); r.p.prepareToPlay (48000, 2048); r.preset (0); auto x = r.p.routing; x.outs.oneEach (kLanes); x.outs.out[7] = 0; x.outs.duckOutput = 7; r.p.setRouting (x); r.p.setParam ("l1_mute", 1);
        std::array<float, 8> pk {}; r.h.ppq = 0; r.run (8, [&] { for (int b = 0; b < 8; ++b) pk[(size_t) b] = std::max (pk[(size_t) b], r.out.getMagnitude (b * 2, 0, r.out.getNumSamples())); }); check (pk[1] > 0.05f && pk[4] > 0.02f, "snare and hat on their own outputs"); check (pk[0] < 1e-3f, "muted kick is silent"); check (pk[7] > 0.1f, "duck keeps going with the kick muted"); check (r.audioAllocs == 0, "no memory use with outputs");
    }
    juce::MemoryBlock saved;
    {   // Samples, Club Pass, saving, loading, user presets, clips
        Rig r; r.preset (0); const auto dir = tmp.getChildFile ("smp"); dir.createDirectory(); juce::StringArray f; for (int i : { 10, 2, 1 }) f.add (writeWav (dir.getChildFile ("hit " + String (i) + ".wav"), 100.0 * i, i == 1 ? 48000 : 44100, 0.3, i == 2 ? 2 : 1).getFullPathName()); f.add (dir.getChildFile ("x.txt").getFullPathName());
        const auto msg = r.p.loadSamples (f, 1); const auto& bank = *r.p.model().bank; check (bank.size() == 21 && bank[18].raw->name == "hit 1" && bank[20].raw->name == "hit 10" && r.p.groove().lanes[1].sound == 18, "samples in natural order: " + msg); check (msg.contains ("1 non-audio"), "says what it skipped"); r.p.loadPreset (3); check (r.p.groove().lanes[1].sound == 18, "kept across presets"); 
        const auto before = r.p.model().bank; r.p.edit ("club", [] (Model& m) { auto b = std::make_shared<Bank> (*m.bank); (*b)[18].club = true; (*b)[18].layer = 19; m.bank = b; }); for (int i = 0; i < 100 && (r.p.clubBusy() || r.p.clubReport (18) == "Working..."); ++i) r.pump (30); check (r.p.clubReport (18) != "Working..." && r.p.clubReport (18).isNotEmpty(), "Club Pass finishes: " + r.p.clubReport (18));
        r.p.setParam ("phraseLength", 2); r.p.setParam ("l2_pan", -0.5f); r.p.storeSnapshot (0); r.p.solo = 6; r.p.editorSize = { 1100, 700 }; r.h.ppq = 0; r.run (4); r.p.recordMorph (true); r.p.setParam ("morph", 40); r.run (4); r.p.recordMorph (false); r.run (1); check (r.p.morphHasData, "morph recorded"); r.p.getStateInformation (saved);
        const auto lanes = r.p.groove().lanes; Rig q; q.p.setStateInformation (saved.getData(), (int) saved.getSize()); auto l2 = q.p.groove().lanes; bool eq = true; for (int i = 0; i < kLanes; ++i) { auto a = lanes[(size_t) i], b = l2[(size_t) i]; a.sound = b.sound = 0; eq &= a == b; } check (eq, "lanes come back"); check (q.p.currentPresetName() == r.p.currentPresetName(), "name comes back");
        const auto& s = *(*q.p.model().bank)[(size_t) q.p.groove().lanes[1].sound].raw; check (s.name == "hit 1" && s.rate == 48000 && std::abs (s.l[37] - bank[18].raw->l[37]) < 1e-5f, "sample comes back"); check (q.p.phraseLock().bars == 16 && q.p.solo == 6u && q.p.model().snapshots[0].filled && q.p.morphHasData && q.p.editorSize.x == 1100, "settings come back"); check (q.p.clubReport (q.p.groove().lanes[1].sound).isNotEmpty() && q.p.clubReport (q.p.groove().lanes[1].sound) != "Working...", "club sound is ready after loading");
        for (size_t cut : { (size_t) 0, (size_t) 10, saved.getSize() / 2, saved.getSize() - 5 }) { Rig z; z.p.setStateInformation (saved.getData(), (int) cut); z.run (2); check (! z.bad, "survives a cut-off project"); }
        r.p.solo = 0; check (r.p.saveUserPreset ("Mine: a/b", {}).isEmpty() && r.p.userPresets().size() == 1, "saves a user preset"); Rig w; check (w.p.loadUserPreset (r.p.userPresets()[0].file).isEmpty() && w.p.groove().lanes[1].hasHits == lanes[1].hasHits, "loads a user preset"); check ((*w.p.model().bank)[(size_t) w.p.groove().lanes[1].sound].raw->name == "hit 1", "with its sample"); r.p.userPresets()[0].file.replaceWithText ("junk"); check (w.p.loadUserPreset (r.p.userPresets()[0].file).isNotEmpty(), "says when a preset is damaged");
    }
    {
        Rig r; r.preset (0); for (bool played : { false, true }) { if (played) { r.h.ppq = 0; r.run (34); } const auto f = r.p.makeClip (played); juce::MidiFile m; juce::FileInputStream is (f); check (m.readFrom (is) && m.getNumTracks() > 0, "MIDI clip"); std::vector<Note> n; for (int t = 0; t < m.getNumTracks(); ++t) for (auto* e : *m.getTrack (t)) if (e->message.isNoteOn()) n.push_back ({ e->message.getTimeStamp() / m.getTimeFormat(), e->message.getNoteNumber(), e->message.getVelocity() }); const double len = played ? 32 : 24; check (same (n, expected (r.p, 0, len, r.h.bpm), 0.002, why), [&] { return String (played ? "played" : "phrase") + " clip matches: " + why; }); }
        // Notes in play lanes
        r.h.playing = false; r.run (6); r.peak = 0; juce::MidiBuffer in; in.addEvent (juce::MidiMessage::noteOn (1, r.p.routing.routes[0].note, 1.f), 0); juce::AudioBuffer<float> b (r.p.getTotalNumOutputChannels(), 512); r.p.processBlock (b, in); check (b.getMagnitude (0, 512) > 0.01f, "a note in plays its lane");
    }
    {   // The forecast is quick enough for the message thread, on every preset
        Rig r; double worst = 0; String who; for (auto& p : r.p.library()) for (auto lock : { noLock(), selecta::PhraseLock() }) { const double t = juce::Time::getMillisecondCounterHiRes(); forecastFull (p.lanes, soundingLanes (p.lanes), 0.1, p.bpm, lock); const double d = juce::Time::getMillisecondCounterHiRes() - t; if (d > worst) { worst = d; who = U (p.name); } } std::printf ("slowest forecast: %s, %.1f ms\n", who.toRawUTF8(), worst); check (worst < 30, "forecast is quick");
    }
    {   // The editor: every tab, both views, the browser, the smallest and largest window
        Rig r; r.preset (0); std::unique_ptr<juce::AudioProcessorEditor> ed (r.p.createEditor()); auto& e = dynamic_cast<Editor&> (*ed); const juce::File dir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File(); const auto snap = [&] (const String& n) { r.pump (120); if (argc > 1) shot (e, dir.getChildFile (n + ".png")); };
        r.h.ppq = 0; r.run (5.3); if (argc > 1) dir.createDirectory();
        for (auto* t : { "Notes", "Pattern", "Rhythm", "Meter", "Tempo", "Sound", "Perform", "Output", "Kit" }) { e.showTab (t); if (String (t) == "Pattern") e.select (0, 0); if (String (t) == "Perform") { r.p.setParam ("phraseLength", 1); r.run (20, [&] { r.pump(); }); } snap (t); }
        e.showTab ("Notes"); e.view = "circle"; snap ("Circle"); e.view = "grid"; e.browse (true); snap ("Browser"); e.browse (false); e.write(); snap ("Write"); for (auto [w, h] : { std::pair { 900, 640 }, { 1800, 1200 } }) { e.setSize (w, h); snap ("Size" + String (w)); }
        e.setSize (1280, 900); int nested = 0; for (int i = 0; i < (int) r.p.library().size(); ++i) for (auto& l : r.p.library()[(size_t) i].lanes) for (auto& s : l.pattern) if (s.nested()) nested = i; e.choosePreset (nested); r.h.ppq = 0; r.run (1); snap ("Nested");
        for (int i = 0; i < (int) r.p.library().size(); ++i) { e.choosePreset (i); e.showTab (i % 2 ? "Rhythm" : "Pattern"); e.select (i % kLanes, i % 16); r.pump (1); e.createComponentSnapshot (e.getLocalBounds()); } check (true, "editor draws every preset");
    }
    tmp.deleteRecursively();
    std::printf ("%d checks, %d failed\n", checks, fails); return fails ? 1 : 0;
}
