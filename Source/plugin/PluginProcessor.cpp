// Copyright (c) 2026 Omnico Audio. All rights reserved.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "PollyData.h"

namespace polly
{
using namespace selecta;
using juce::String;

const std::array<Role, kLanes> kSlotRoles { Role::Kick, Role::Snare, Role::Rim, Role::Clap, Role::ClosedHat, Role::Tom, Role::Perc, Role::Cymbal };

static ControlOptions controlOptions() { ControlOptions o; o.patterns = kPatterns; o.decay = false; o.lanePrefix = "l"; o.laneLabel = "Lane"; return o; }
static juce::AudioProcessorValueTreeState::ParameterLayout layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto perform = performanceControls (controlOptions());
    // Drifting lanes are what Polly is for, so its Phrase Lock starts off. The other Selectas start at 16 bars.
    for (auto& c : perform) if (c.id == "phraseLength") c.def = 0;
    host::addControls (l, perform);
    // The lane controls sit on top of each pattern's own settings: 1 = as the pattern has it
    auto lanes = laneControls (std::vector<std::string> (kSlotNames.begin(), kSlotNames.end()), controlOptions());
    for (auto& c : lanes) if (c.id.ends_with ("_level")) c.def = 1;
    host::addControls (l, lanes);
    std::vector<ControlSpec> own { { "volume", "Volume", "", ControlSpec::Kind::Float, 0, 1, 0.8f, 0, 0, {} }, { "floorGuard", "Floor guard", "", ControlSpec::Kind::Bool, 0, 1, 0, 1, 0, {} } };
    for (int g = 1; g <= 8; ++g) own.push_back ({ "group" + std::to_string (g), "Mute group " + std::to_string (g), "", ControlSpec::Kind::Bool, 0, 1, 0, 1, 0, {} });
    host::addControls (l, own);
    return l;
}
static juce::StringArray learnable()
{
    juce::StringArray a { "morph", "hold", "latch", "pattern", "snapshot", "phraseLength", "floorGuard", "volume" };
    for (int i = 1; i <= kLanes; ++i) { a.add ("l" + String (i) + "_mute"); a.add ("l" + String (i) + "_level"); }
    for (int i = 1; i <= 8; ++i) a.add ("group" + String (i));
    return a;
}

void Processor::setRoles (Groove& g, const Bank& b)
{
    for (int i = 0; i < kLanes; ++i)
    {
        auto& l = g.lanes[(size_t) i];
        if (l.sound < 0 || l.sound >= (int) b.size()) l.sound = kSlotSounds[(size_t) i];
        l.prepare(); g.roles[(size_t) i] = b[(size_t) l.sound].role;
    }
}
Model Processor::firstModel() const
{
    Model m; m.kept.fill (-1);
    static const auto kit = []   // rendered once for all instances
    {
        Bank b;
        for (int i = 0; i < kNumKitSounds; ++i)
        {
            auto s = std::make_shared<SoundData>(); s->name = kitSound (i).name; s->rate = kKitRate; s->l = renderKitSound (i);
            BankSound e; e.raw = s; e.role = kitSound (i).role; b.push_back (std::move (e));
        }
        return std::make_shared<const Bank> (std::move (b));
    }();
    m.bank = kit;
    Groove init; init.lanes = initLanes(); setRoles (init, *kit);
    const auto empty = std::make_shared<const Groove> (init);
    m.patterns.fill (empty);
    if (! lib.empty())
    {
        Groove g; g.name = lib[0].name; g.bpm = lib[0].bpm; g.preset = 0; g.lanes = lib[0].lanes; setRoles (g, *kit);
        m.patterns[0] = std::make_shared<const Groove> (std::move (g));
    }
    return m;
}
static std::vector<Preset> readLibrary() { return loadPresets (std::string (PollyData::presets_json, (size_t) PollyData::presets_jsonSize)); }

Processor::Processor()
    : AudioProcessor (host::makeBuses (BusesProperties())), history (Model {}), params (*this, nullptr, "Params", layout()), lib (readLibrary())
{
    formats.registerBasicFormats();
    history.reset (firstModel());
    learn = std::make_unique<host::LearnBridge> (params, learnable());
    for (int l = 0; l < kLanes; ++l) for (auto [k, n] : { std::pair { 0, "tune" }, { 1, "level" }, { 2, "pan" }, { 3, "mute" } })
        lanePar[(size_t) l][(size_t) k] = params.getRawParameterValue ("l" + String (l + 1) + "_" + n);
    for (int g = 0; g < 8; ++g) groupPar[(size_t) g] = params.getRawParameterValue ("group" + String (g + 1));
    applyDevice (Device::GeneralMidi, kSlotRoles, routing.routes);
    routing.groups.byRole (kSlotRoles);
    setRouting (routing);
    hits.reserve (1024); barHits.reserve (2048);
    publish();
    startTimerHz (20);
}
Processor::~Processor() { stopTimer(); pool.removeAllJobs (true, 10000); }

void Processor::prepareToPlay (double rate, int maxBlock)
{
    sr = rate > 0 ? rate : 44100;
    midiOut.prepare (sr); duck.prepare (sr); voices.prepare (sr);
    duckBuf.assign ((size_t) std::max (1, maxBlock), 0);
    gainWas.fill (-1); expected = -1; wasPlaying = false;
}

// ---- editing ----------------------------------------------------------------------------------------------------------
void Processor::publish()
{
    auto l = std::make_unique<Live>(); l->m = model(); l->serial = ++serial;
    for (const auto& s : *l->m.bank)
    {
        if (std::find (archive.begin(), archive.end(), s.raw) == archive.end()) archive.push_back (s.raw);
        l->play.push_back (clubbed (*l->m.bank, s, l->m.club, false));
    }
    live.publish (std::move (l));
    ++changes;
}
void Processor::edit (const String& what, const std::function<void (Model&)>& change, const String& gesture)
{
    Model m = model(); change (m);
    history.commit (std::move (m), what.toStdString(), gesture.toStdString());
    publish();
}
void Processor::editGroove (const String& what, const std::function<void (Groove&)>& change, const String& gesture)
{
    edit (what, [&] (Model& m)
    {
        auto& slot = m.patterns[(size_t) patternIndex()];
        auto g = std::make_shared<Groove> (*slot); change (*g); g->dirty = true; setRoles (*g, *m.bank); slot = std::move (g);
    }, gesture);
}
/** Slots whose sound you chose keep it across presets, at its own pitch. */
static void applyKept (Groove& g, const Model& m) { for (int i = 0; i < kLanes; ++i) if (const int k = m.kept[(size_t) i]; k >= 0) { g.lanes[(size_t) i].sound = k; g.lanes[(size_t) i].tune = 0; } }

void Processor::loadPreset (int index)
{
    Groove g; g.preset = index;
    if (index >= 0 && index < (int) lib.size()) { const auto& p = lib[(size_t) index]; g.name = p.name; g.bpm = p.bpm; g.lanes = p.lanes; }
    else { g.preset = -1; g.lanes = initLanes(); }
    edit ("Load " + String::fromUTF8 (g.name.c_str()), [&] (Model& m) { applyKept (g, m); setRoles (g, *m.bank); m.patterns[(size_t) patternIndex()] = std::make_shared<const Groove> (std::move (g)); });
    if (! hostPlaying) seek (0);
}

// ---- sounds -----------------------------------------------------------------------------------------------------------
int Processor::addSound (Model& m, SoundPtr s, Role role) const
{
    auto b = std::make_shared<Bank> (*m.bank); BankSound e; e.raw = std::move (s); e.role = role; e.user = true; b->push_back (std::move (e));
    m.bank = std::move (b); return (int) m.bank->size() - 1;
}
static SoundPtr readAudio (juce::AudioFormatReader& r, const String& name, bool& trimmed)
{
    const int n = (int) std::min<juce::int64> (r.lengthInSamples, (juce::int64) (r.sampleRate * 30));
    trimmed = n < r.lengthInSamples;
    if (n < 2 || r.sampleRate <= 0) return nullptr;
    const int ch = std::min (2, (int) r.numChannels);
    juce::AudioBuffer<float> b (ch, n); if (! r.read (&b, 0, n, 0, true, ch > 1)) return nullptr;
    auto s = std::make_shared<SoundData>(); s->name = name.substring (0, 40).toStdString(); s->rate = r.sampleRate;
    s->l.assign (b.getReadPointer (0), b.getReadPointer (0) + n);
    if (ch > 1) s->r.assign (b.getReadPointer (1), b.getReadPointer (1) + n);
    for (auto* v : { &s->l, &s->r }) for (auto& x : *v) if (! std::isfinite (x)) x = 0;
    return s;
}
String Processor::loadSamples (juce::StringArray files, int start)
{
    juce::StringArray audio;
    for (auto& f : files) if (juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3;m4a")) audio.add (f);
    const int skipped = files.size() - audio.size(), room = kLanes - start, extra = std::max (0, audio.size() - room);
    std::sort (audio.begin(), audio.end(), [] (const String& a, const String& b) { return juce::File (a).getFileName().compareNatural (juce::File (b).getFileName()) < 0; });
    std::vector<SoundPtr> ok; juce::StringArray failed; int trimmed = 0;
    for (int i = 0; i < std::min (room, audio.size()); ++i)
    {
        const juce::File f (audio[i]); std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f)); bool t = false;
        if (auto s = r != nullptr ? readAudio (*r, f.getFileNameWithoutExtension(), t) : nullptr) { ok.push_back (s); trimmed += t; } else failed.add (f.getFileName());
    }
    if (! ok.empty())
        edit (ok.size() > 1 ? "Load samples" : "Load sample", [&] (Model& m)
        {
            auto& slot = m.patterns[(size_t) patternIndex()]; auto g = std::make_shared<Groove> (*slot);
            for (size_t k = 0; k < ok.size(); ++k)
            {
                const size_t li = (size_t) start + k; auto& l = g->lanes[li];
                l.sound = m.kept[li] = addSound (m, ok[k], kSlotRoles[li]); l.tune = 0; if (! l.hasHits) l.pattern[0].v = 1;
            }
            g->dirty = true; setRoles (*g, *m.bank); slot = std::move (g);
        });
    juce::StringArray msg; const int n = (int) ok.size();
    if (n == 1) msg.add ("Loaded " + String::fromUTF8 (ok[0]->name.c_str()) + " into lane " + String (start + 1) + ". It stays there when you change preset.");
    if (n > 1) msg.add ("Loaded " + String (n) + " samples into lanes " + String (start + 1) + " to " + String (start + n) + ". They stay there when you change preset.");
    if (extra > 0) msg.add (String (extra) + " didn't fit" + (start > 0 ? ". Drop onto lane 1 to use all 8." : "."));
    if (trimmed > 0) msg.add (String (trimmed) + " trimmed to 30 s.");
    if (! failed.isEmpty()) msg.add ("Couldn't read " + failed.joinIntoString (", ") + ".");
    if (skipped > 0) msg.add (String (skipped) + " non-audio file" + (skipped > 1 ? "s" : "") + " skipped.");
    return msg.isEmpty() ? "No audio files found." : msg.joinIntoString (" ");
}
void Processor::setLaneSound (int lane, int index)
{
    edit ("Change sound", [&] (Model& m)
    {
        const int n = (int) m.bank->size(), s = ((index % n) + n) % n; auto& slot = m.patterns[(size_t) patternIndex()]; auto g = std::make_shared<Groove> (*slot);
        g->lanes[(size_t) lane].sound = s; m.kept[(size_t) lane] = s; g->dirty = true; setRoles (*g, *m.bank); slot = std::move (g);
    });
    if (! uiPlaying) audition (lane);
}
void Processor::keepSound (int lane, bool keep) { edit (keep ? "Keep sound" : "Release sound", [&] (Model& m) { m.kept[(size_t) lane] = keep ? m.patterns[(size_t) patternIndex()]->lanes[(size_t) lane].sound : -1; }); }
double Processor::soundSeconds (int i) const { const auto& b = *model().bank; return i >= 0 && i < (int) b.size() ? b[(size_t) i].raw->frames() / b[(size_t) i].raw->rate : 0; }

Processor::ClubDone Processor::runClub (const ClubKey& k)
{
    const auto toAudio = [] (const SoundData& s) { Audio a; a.sampleRate = s.rate; a.ch.push_back (s.l); if (! s.r.empty()) a.ch.push_back (s.r); return a; };
    Audio a = toAudio (*k.raw); if (k.layer != nullptr) addLayer (a, toAudio (*k.layer));
    ClubSettings c; c.key = k.mix.key; c.punch = k.mix.punch; c.sub = k.mix.sub;
    const auto report = clubPass (a, soundKind (k.role), c);
    auto s = std::make_shared<SoundData>(); s->name = k.raw->name; s->rate = a.sampleRate; s->l = a.ch[0]; if (a.ch.size() > 1) s->r = a.ch[1];
    return { k, s, String::fromUTF8 (report.text.c_str()) };
}
SoundPtr Processor::clubbed (const Bank& b, const BankSound& s, const ClubMix& mix, bool wait)
{
    if (! s.club) return s.raw;
    const ClubKey k { s.raw, s.layer >= 0 && s.layer < (int) b.size() ? b[(size_t) s.layer].raw : nullptr, s.role, mix };
    const auto same = [&] (const ClubKey& o) { return o.raw == k.raw && o.layer == k.layer && o.role == k.role && o.mix == k.mix; };
    for (auto& d : clubCache) if (same (d.key)) return d.sound;
    if (wait) { clubCache.push_back (runClub (k)); archive.push_back (clubCache.back().sound); return clubCache.back().sound; }
    for (auto& a : clubAsked) if (same (a)) return s.raw;
    clubAsked.push_back (k); ++clubJobs;
    pool.addJob ([this, k] { auto d = runClub (k); { const juce::ScopedLock l (clubLock); clubArrived.push_back (std::move (d)); } --clubJobs; });
    return s.raw;                                    // the plain sound plays until the new one is ready
}
String Processor::clubReport (int i) const
{
    const auto& b = *model().bank; if (i < 0 || i >= (int) b.size() || ! b[(size_t) i].club) return {};
    for (auto& d : clubCache) if (d.key.raw == b[(size_t) i].raw && d.key.role == b[(size_t) i].role && d.key.mix == model().club) return d.report;
    return "Working...";
}

// ---- message-thread housekeeping ----------------------------------------------------------------------------------------
void Processor::timerCallback()
{
    capture.drain();
    bool arrived = false;
    {
        const juce::ScopedLock l (clubLock);
        for (auto& d : clubArrived)
        {
            std::erase_if (clubAsked, [&] (auto& a) { return a.raw == d.key.raw && a.layer == d.key.layer && a.role == d.key.role && a.mix == d.key.mix; });
            archive.push_back (d.sound); clubCache.push_back (std::move (d)); arrived = true;
        }
        clubArrived.clear();
    }
    while (clubCache.size() > 64) clubCache.erase (clubCache.begin());
    if (arrived) publish();

    // A snapshot the audio thread has already switched to: write it into the controls, then hand them back
    if (const auto s = overSerial.load(); s != overDone.load())
    {
        const auto& snap = model().snapshots[(size_t) std::clamp (snapshotToWrite.load(), 0, 7)];
        if (snap.filled)
        {
            const auto moved = overMoved.load(); const auto put = [&] (int index, const String& id, float v) { if (! ((moved >> index) & 1u)) setParam (id, v); };
            put (Override::kPattern, "pattern", (float) snap.pattern); put (Override::kMorph, "morph", snap.morph); solo = snap.solo;
            for (int i = 0; i < kLanes; ++i)
            {
                const String id = "l" + String (i + 1) + "_";
                put (i * 4 + 1, id + "level", snap.level[(size_t) i]); put (i * 4 + 2, id + "pan", snap.pan[(size_t) i]); put (i * 4, id + "tune", snap.tune[(size_t) i]); put (i * 4 + 3, id + "mute", (snap.mutes >> i) & 1u ? 1.f : 0.f);
            }
            for (int g = 0; g < 8; ++g) put (kLanes * 4 + g, "group" + String (g + 1), (snap.groups >> g) & 1u ? 1.f : 0.f);
        }
        overDone = s;
    }
    live.collect(); liveRouting.collect();
    for (size_t i = 0; i < archive.size();) if (archive[i].use_count() == 1) { archive[i] = archive.back(); archive.pop_back(); } else ++i;
}
void Processor::setParam (const String& id, float v)
{
    auto* p = params.getParameter (id); if (p == nullptr) return;
    const float to = p->convertTo0to1 (v); if (std::abs (to - p->getValue()) < 1e-6f) return;
    p->beginChangeGesture(); p->setValueNotifyingHost (to); p->endChangeGesture();
}
uint32_t Processor::mutedLanes() const
{
    MuteGroups g = routing.groups; for (int i = 0; i < 8; ++i) g.set (i, groupPar[(size_t) i]->load() > 0.5f);
    uint32_t m = g.mutedLanes(); for (int i = 0; i < kLanes; ++i) if (laneMuteParam (i)) m |= 1u << i;
    return m;
}
/** A preset can bring a lane in muted; M then switches that lane on, and after that it works as the live mute. */
void Processor::toggleMute (int lane)
{
    if (groove().lanes[(size_t) lane].mute) { editLane ("Unmute", lane, [] (Lane& l) { l.mute = false; }); setParam ("l" + String (lane + 1) + "_mute", 0); }
    else setParam ("l" + String (lane + 1) + "_mute", laneMuteParam (lane) ? 0.f : 1.f);
    ++changes;
}
void Processor::storeSnapshot (int slot)
{
    Snapshot s; s.filled = true; s.pattern = patternIndex(); s.morph = raw ("morph"); s.solo = solo;
    for (int i = 0; i < kLanes; ++i)
    {
        const auto& p = lanePar[(size_t) i]; s.tune[(size_t) i] = p[0]->load(); s.level[(size_t) i] = p[1]->load(); s.pan[(size_t) i] = p[2]->load(); if (p[3]->load() > 0.5f) s.mutes |= 1u << i;
    }
    for (int g = 0; g < 8; ++g) if (groupPar[(size_t) g]->load() > 0.5f) s.groups |= 1u << g;
    edit ("Store snapshot " + String (slot + 1), [&] (Model& m) { m.snapshots[(size_t) slot] = s; });
}
void Processor::setRouting (const Routing& r) { routing = r; liveRouting.publish (std::make_unique<Routing> (r)); ++changes; }
static PhraseLock lockFrom (float length, float landing)
{
    static constexpr int bars[] { 0, 8, 16, 32 };
    PhraseLock p; p.bars = bars[juce::jlimit (0, 3, (int) length)]; p.landing = landing > 0.5f ? Landing::Cadence : Landing::Cut; return p;
}
PhraseLock Processor::phraseLock() const { return lockFrom (raw ("phraseLength"), raw ("landing")); }

Lanes Processor::heardLanes() const
{
    auto l = groove().lanes; const double by = uiSlip.load() * uiBpm.load() / 60;
    if (by != 0) for (auto& x : l) if (slips (x) && (x.drift || ! phraseLock().on())) x.offsetBeats += by * x.tempo;
    return l;
}

// ---- audio ------------------------------------------------------------------------------------------------------------
float Processor::control (int i) const
{
    if (i < kLanes * 4) return lanePar[(size_t) (i / 4)][(size_t) (i % 4)]->load();
    return i < Override::kPattern ? groupPar[(size_t) (i - kLanes * 4)]->load() : raw (i == Override::kPattern ? "pattern" : "morph");
}
float Processor::lanePart (int lane, int k) const
{
    const auto n = (size_t) lane; if (! overridden (lane * 4 + k)) return lanePar[n][(size_t) k]->load();
    return k == 0 ? over.s.tune[n] : k == 1 ? over.s.level[n] : k == 2 ? over.s.pan[n] : (float) ((over.s.mutes >> lane) & 1u);
}
void Processor::applySnapshot (const Live& lv, int number)
{
    const auto& s = lv.m.snapshots[(size_t) (number - 1)]; if (! s.filled) return;
    over.s = s; over.moved = 0; overMoved = 0; for (int i = 0; i < Override::kControls; ++i) over.was[(size_t) i] = control (i);
    over.on = true; over.soloWas = solo; pattern = askedPattern = wantedPattern(); patternChange.cancel(); snapshotToWrite = number - 1; ++overSerial;
}
void Processor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = audio.getNumSamples();
    audio.clear();
    learn->process (midi);

    const Live* lv = live.acquire();
    if (const auto* r = liveRouting.acquire(); r != nullptr && r != seenRouting) { midiOut.routes = r->routes; outs = r->outs; groups = r->groups; duck.settings = r->duck; seenRouting = r; }
    if (lv == nullptr || n == 0) { midi.clear(); return; }

    // Where are we? The host while it plays, otherwise Polly's own [PLAY]
    double ppq = 0, bpm = 0; bool hostPlays = false;
    if (auto* head = getPlayHead()) if (const auto pos = head->getPosition()) { hostPlays = pos->getIsPlaying(); ppq = pos->getPpqPosition().orFallback (0); bpm = pos->getBpm().orFallback (0); }
    const bool hostTempo = bpm > 0; hasHostTempo = hostTempo; hostPlaying = hostPlays;
    bpm = juce::jlimit (20.0, 400.0, hostTempo ? bpm : lv->m.patterns[(size_t) pattern]->bpm);
    if (hostPlays) internalPlay = false;                // the host takes over, and Polly stops when it does
    const bool playing = hostPlays || internalPlay.load();
    if (! hostPlays)
    {
        if (const double s = seekTo.exchange (-1); s >= 0) internalPos = s;
        ppq = internalPos;
    }
    lock = lockFrom (raw ("phraseLength"), raw ("landing"));
    const bool sendMidi = raw ("midiOut") > 0.5f;
    if (gainWas[0] < 0) for (int i = 0; i < kLanes; ++i) gainWas[(size_t) i] = raw ("volume") * lanePart (i, 1);   // no fade into the first hit
    const uint32_t play = auditions.exchange (0);
    // Notes that match a lane's MIDI note play that lane's sound, where they fall and as hard as they were played
    for (const auto m : midi) if (const auto msg = m.getMessage(); msg.isNoteOn()) for (int i = 0; i < kLanes; ++i) if (midiOut.routes[(size_t) i].note == msg.getNoteNumber()) { startVoice (*lv, *lv->m.patterns[(size_t) pattern], i, juce::jlimit (0, n - 1, m.samplePosition), msg.getFloatVelocity(), 0); break; }
    midi.clear();
    if (midiOut.enabled && ! sendMidi) host::releaseMidi (midiOut, 0, midi);
    midiOut.enabled = sendMidi; midiOut.internalSounds = raw ("internal") > 0.5f;
    hits.clear();
    for (int i = 0; i < kLanes; ++i) if ((play >> i) & 1u) startVoice (*lv, *lv->m.patterns[(size_t) pattern], i, 0, 0.8f, 0);

    // The message thread has written the last snapshot into the controls, so they take over again
    if (over.on && overDone.load() == overSerial.load()) over.on = false;
    if (over.on) { for (int i = 0; i < Override::kControls; ++i) if (control (i) != over.was[(size_t) i]) over.moved |= 1ull << i; overMoved = over.moved; }
    const int loadStage = stateLoad.load();
    if (loadStage == 2) { askedSnapshot = (int) raw ("snapshot"); snapshotChange.cancel(); stateLoad = 0; }   // the project already holds what the snapshot did, and your changes since

    const double spt = sr * 60.0 / (bpm * kPPQ), start = ppq * kPPQ, end = start + n / spt;
    if (playing)
    {
        const bool jumped = ! wasPlaying || std::abs (start - expected) > 2.0;
        // A host can report a loop start a rounding error late; within a sample of a tick, it is that tick
        const double tick = std::round (start), from = ! jumped ? expected : std::abs (start - tick) <= 1 / spt ? tick : start;            // continuous blocks share an edge exactly, so no hit is lost or doubled
        const int64_t now = (int64_t) std::ceil (from - 1e-6);
        const auto at = (Quantize) juce::jlimit (0, 3, (int) raw ("changeAt"));
        const int p = wantedPattern(), snap = (int) raw ("snapshot");
        if (jumped)
        {
            host::releaseMidi (midiOut, 0, midi); capture.startTake(); barHits.clear(); kickGate.reset(); currentBar = (int64_t) std::floor (from / kTicksBar);
            pattern = askedPattern = p; patternChange.cancel(); slipSecs = 0;
            snapshotChange.poll (now, INT64_MAX, [&] (int v, int64_t) { applySnapshot (*lv, v); });   // a loop shorter than the wait: it changes when the loop comes round
        }
        else if (slipBpm > 0 && bpm != slipBpm) slipSecs += from / kPPQ * (60 / slipBpm - 60 / bpm);
        slipBpm = bpm;
        if (! jumped && p != askedPattern) { askedPattern = p; patternChange.request (p, at, now, lock); }
        if (snap != askedSnapshot && loadStage != 1) { askedSnapshot = snap; if (snap > 0) snapshotChange.request (snap, at, now, lock); else snapshotChange.cancel(); }
        if (const bool down = raw ("hold") > 0.5f; down != holdCtl.isHeld()) { if (down) holdCtl.press (now, lock); else holdCtl.release (now, lock); }
        if (raw ("latch") > 0.5f) { if (holdCtl.isHeld()) holdCtl.latch(); } else if (holdCtl.isLatched() && ! holdCtl.isHeld()) holdCtl.cancel();

        const juce::SpinLock::ScopedTryLockType ml (morphLock);
        if (ml.isLocked())
        {
            const int c = morphCommand.exchange (0);
            if (c == 1) morphLane.startRecording (now, (int64_t) (lock.on() ? lock.bars : 16) * kTicksBar);
            if (c == 2) morphLane.stopRecording();
            if (c == 3) morphLane.clear();
            if (morphLane.isRecording()) morphLane.write (now, raw ("morph") / 100.f);
            morphRecording = morphLane.isRecording(); morphHasData = morphLane.hasData();
        }

        // Split at bar lines and queued changes, so both land exactly
        for (double a = from; a < end;)
        {
            const int64_t bar = (int64_t) std::floor (a / kTicksBar);
            double cut = std::min (end, (double) (bar + 1) * kTicksBar);
            if (patternChange.pending() && (double) patternChange.dueAt() > a) cut = std::min (cut, (double) patternChange.dueAt());
            if (snapshotChange.pending() && (double) snapshotChange.dueAt() > a) cut = std::min (cut, (double) snapshotChange.dueAt());
            const int64_t here = (int64_t) std::ceil (a - 1e-6);
            patternChange.poll (here, here + 1, [&] (int v, int64_t) { pattern = v; });
            snapshotChange.poll (here, here + 1, [&] (int v, int64_t)
            {
                applySnapshot (*lv, v);
            });
            if (bar != currentBar) finishBar (*lv, bar);
            playRange (*lv, a, cut, start, spt, n, bpm, ml.isLocked());
            a = cut;
        }
        capture.advance ((int64_t) end);
        expected = end;
        if (! hostPlays) internalPos = end / kPPQ;
    }
    else
    {
        if (wasPlaying) { host::releaseMidi (midiOut, 0, midi); holdCtl.cancel(); }
        pattern = askedPattern = wantedPattern(); slipSecs = 0;
        // Stopped: a snapshot applies at once, so you can set one up before you press play
        if (const int snap = (int) raw ("snapshot"); snap != askedSnapshot && loadStage != 1)
        {
            askedSnapshot = snap;
            if (snap > 0) applySnapshot (*lv, snap);
        }
    }
    wasPlaying = playing;
    uiBeat = playing ? start / kPPQ : internalPos; uiBpm = bpm; uiPlaying = playing; uiSlip = slipSecs;

    std::sort (hits.begin(), hits.end(), [] (const LaneHit& x, const LaneHit& y) { return x.offset < y.offset; });
    host::writeMidi (midiOut, hits, n, midi);

    // Sound
    const uint32_t on = host::enabledOutputs (*this);
    std::array<float*, kLanes> L {}, R {}; std::array<float, kLanes> gain {};
    const float volume = raw ("volume");
    for (int i = 0; i < kLanes; ++i)
    {
        auto out = getBusBuffer (audio, false, outs.outputFor (i, on)); L[(size_t) i] = out.getWritePointer (0); R[(size_t) i] = out.getWritePointer (1);
        gain[(size_t) i] = volume * lanePart (i, 1);
    }
    voices.render (n, gainWas.data(), gain.data(), [&] (int lane, float*& l, float*& r) { l = L[(size_t) lane]; r = R[(size_t) lane]; });
    gainWas = gain;
    // Main only: a soft ceiling for the few presets that pile up past full scale. Nothing under 80% is touched.
    auto main = getBusBuffer (audio, false, 0);
    for (int c = 0; c < main.getNumChannels(); ++c)
        for (auto* x = main.getWritePointer (c), * stop = x + n; x < stop; ++x)
            if (const float a = std::abs (*x); a > 0.8f) *x = std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f), *x);
    if (const int d = outs.duckOutput; d > 0 && ((on >> d) & 1u) && n <= (int) duckBuf.size())
    {
        duck.render (duckBuf.data(), nullptr, n); auto out = getBusBuffer (audio, false, d);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, duckBuf.data(), n);
    }
    else duck.render (nullptr, nullptr, n);
}

void Processor::startVoice (const Live& lv, const Groove& g, int lane, int at, float vel, float pitch)
{
    const auto& l = g.lanes[(size_t) lane]; if (l.sound < 0 || l.sound >= (int) lv.play.size()) return;
    const float tune = lanePart (lane, 0), pan = lanePart (lane, 2);
    voices.start (lane, lv.play[(size_t) l.sound], at, { vel * l.level, juce::jlimit (-1.f, 1.f, l.pan + pan), l.tune + tune + pitch, l.decay, l.cutoff });
}

void Processor::playRange (const Live& lv, double t0, double t1, double start, double spt, int n, double bpm, bool morphReady)
{
    const int64_t bar = (int64_t) std::floor (t0 / kTicksBar);
    uint32_t muted = 0;
    for (int g = 0; g < 8; ++g) groups.set (g, overridden (kLanes * 4 + g) ? ((over.s.groups >> g) & 1u) != 0 : groupPar[(size_t) g]->load() > 0.5f);
    muted = groups.mutedLanes(); for (int i = 0; i < kLanes; ++i) if (lanePart (i, 3) > 0.5f) muted |= 1u << i;
    const uint32_t soloed = over.on && solo == over.soloWas ? over.s.solo : solo.load();

    const Groove& A = *lv.m.patterns[(size_t) pattern]; const Groove& B = *lv.m.patterns[(size_t) ((pattern + 1) % kPatterns)];
    BarPlanner::Settings s; s.lock = lock; s.bpm = bpm; s.slip = slipSecs * bpm / 60; s.guard = raw ("floorGuard") > 0.5f; s.muted = muted; s.solo = soloed;
    if (planSerial != lv.serial || planBar != bar || planPattern != pattern || ! (planSettings == s)) { planner.build (A, B, bar, s); planSerial = lv.serial; planBar = bar; planPattern = pattern; planSettings = s; }

    // Hold = all the way to the next pattern, for as long as you hold it
    const int64_t tick = (int64_t) std::ceil (t0 - 1e-6);
    float x = (overridden (Override::kMorph) ? over.s.morph : raw ("morph")) / 100.f;
    if (morphReady && morphHasData && ! morphRecording) x = morphLane.read (tick, x);
    if (holdCtl.active (tick)) x = 1.f;
    uiMorph = x;
    const bool kickB = kickGate.update (tick, x);
    const double barStart = (double) bar * kTicksBar;
    const bool first = t0 <= barStart, last = t1 >= barStart + kTicksBar;
    for (const auto& h : planner.hits())
    {
        const double t = h.m.hit.time();
        if ((t < t0 && ! first) || (t >= t1 && ! last)) continue;
        const float vel = MorphPlan::plays (h.m, x, kickB); if (vel <= 0) continue;
        const int lane = h.m.hit.lane; const auto bit = 1u << lane;
        const bool fromB = h.usesB (x, kickB) && ! B.empty(); const Groove& g = fromB ? B : A;
        const int at = juce::jlimit (0, n - 1, (int) std::lround ((t - start) * spt));
        const auto& l = g.lanes[(size_t) lane];
        if (g.roles[(size_t) lane] == Role::Kick && ! l.mute) duck.trigger (at, vel);      // ducks even when you mute the kick
        if (l.mute || (muted & bit) || (soloed != 0 && ! (soloed & bit)) || hits.size() == hits.capacity()) continue;
        hits.push_back ({ lane, at, vel, ticksToSeconds (h.m.hit.length, bpm) });
        Hit played = h.m.hit; played.velocity = vel; capture.push (played);
        if (barHits.size() < barHits.capacity()) barHits.push_back (played);
        if (midiOut.playsInternally (lane)) startVoice (lv, g, lane, at, vel / 127.f, fromB ? h.pitchB : h.pitchA);
    }
}

void Processor::finishBar (const Live& lv, int64_t nextBar)
{
    if (planPattern >= 0)
        if (const juce::SpinLock::ScopedTryLockType l (readingLock); l.isLocked())
        {
            reading = measureFloor (barHits, lv.m.patterns[(size_t) planPattern]->roles, currentBar * kTicksBar); guardSeen = planner.guardResult();
            heardBar = lock.barInPhrase (currentBar * kTicksBar); heardBars = lock.on() ? lock.bars : 16; ++heardSerial;
        }
    barHits.clear(); currentBar = nextBar;
}

// ---- clips ------------------------------------------------------------------------------------------------------------
std::vector<Hit> Processor::renderBars (int64_t firstBar, int bars) const
{
    std::vector<Hit> out; const auto& m = model(); const int p = patternIndex(); const auto& A = *m.patterns[(size_t) p]; const auto& B = *m.patterns[(size_t) ((p + 1) % kPatterns)];
    BarPlanner::Settings s; s.lock = phraseLock(); s.bpm = uiBpm; s.guard = raw ("floorGuard") > 0.5f; s.muted = mutedLanes(); s.solo = solo;
    auto plan = std::make_unique<BarPlanner>(); const float x = raw ("morph") / 100.f; const bool kickB = x >= 0.5f;
    for (int64_t b = firstBar; b < firstBar + bars; ++b)
    {
        plan->build (A, B, b, s);
        for (const auto& h : plan->hits())
        {
            const float vel = MorphPlan::plays (h.m, x, kickB); const int lane = h.m.hit.lane; const auto& l = (h.usesB (x, kickB) && ! B.empty() ? B : A).lanes[(size_t) lane];
            if (vel <= 0 || l.mute || ((s.muted >> lane) & 1u) || (s.solo != 0 && ! ((s.solo >> lane) & 1u))) continue;
            Hit k = h.m.hit; k.velocity = vel; k.tick -= firstBar * kTicksBar; out.push_back (k);
        }
    }
    std::sort (out.begin(), out.end(), [] (const Hit& a, const Hit& b) { return a.time() < b.time(); });
    return out;
}
juce::File Processor::makeClip (bool asPlayed)
{
    ClipOptions o; o.name = groove().name; o.bpm = uiBpm; std::vector<Hit> h;
    if (asPlayed) { capture.drain(); auto t = capture.lastBars (8); if (t.bars == 0) return {}; h = std::move (t.hits); o.lengthTicks = (int64_t) t.bars * kTicksBar; }
    else
    {
        // One whole phrase; without the lock, up to where the lanes meet again if that is within 32 bars
        int bars = phraseLock().bars;
        if (bars == 0) { const auto f = forecast (groove().lanes, soundingLanes (groove().lanes, mutedLanes(), solo), 1e-3, uiBpm, 33); const double b = f.full ? *f.full / 4 : 0; bars = b >= 1 && b <= 32 && std::abs (b - std::round (b)) < 1e-6 ? (int) std::round (b) : 16; }
        h = renderBars (0, bars); o.lengthTicks = (int64_t) bars * kTicksBar;
    }
    return host::writeClipFile (writeMidiClip (h, routing.routes, o), (asPlayed ? "As played, " : "") + juce::File::createLegalFileName (currentPresetName()), "Polly Selecta MIDI");
}

// ---- saving -----------------------------------------------------------------------------------------------------------
static juce::MemoryBlock toFlac (const SoundData& s)
{
    juce::MemoryBlock out; const int ch = s.r.empty() ? 1 : 2;
    float peak = 0; for (auto* v : { &s.l, &s.r }) for (float x : *v) peak = std::max (peak, std::abs (x));
    juce::AudioBuffer<float> b (ch, s.frames()); b.copyFrom (0, 0, s.l.data(), s.frames()); if (ch > 1) b.copyFrom (1, 0, s.r.data(), s.frames());
    if (peak > 1) b.applyGain (1 / peak);
    juce::FlacAudioFormat flac; auto stream = std::unique_ptr<juce::OutputStream> (new juce::MemoryOutputStream (out, false));
    if (auto w = flac.createWriterFor (stream, juce::AudioFormatWriterOptions {}.withSampleRate (s.rate).withNumChannels (ch).withBitsPerSample (24))) { w->writeFromAudioSampleBuffer (b, 0, s.frames()); w.reset(); }
    return out;
}
static SoundPtr fromFlac (const juce::MemoryBlock& data, const String& name, float gain)
{
    juce::FlacAudioFormat flac; bool t = false;
    std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (data, false), true));
    auto s = r != nullptr ? readAudio (*r, name, t) : nullptr; if (s == nullptr || gain == 1) return s;
    auto c = std::make_shared<SoundData> (*s); for (auto* v : { &c->l, &c->r }) for (auto& x : *v) x *= gain; return c;
}
static juce::ValueTree soundTree (const BankSound& s, int index)
{
    float peak = 1; for (auto* v : { &s.raw->l, &s.raw->r }) for (float x : *v) peak = std::max (peak, std::abs (x));
    juce::ValueTree t ("Sound"); t.setProperty ("index", index, nullptr).setProperty ("name", String::fromUTF8 (s.raw->name.c_str()), nullptr).setProperty ("role", (int) s.role, nullptr)
        .setProperty ("club", s.club, nullptr).setProperty ("layer", s.layer, nullptr).setProperty ("user", s.user, nullptr);
    if (s.user) t.setProperty ("gain", peak, nullptr).setProperty ("flac", juce::var (toFlac (*s.raw)), nullptr);
    return t;
}
static Preset asPreset (const Groove& g) { Preset p; p.name = g.name; p.bpm = g.bpm; p.lanes = g.lanes; return p; }
static Groove asGroove (const Preset& p) { Groove g; g.name = p.name; g.bpm = p.bpm; g.lanes = p.lanes; return g; }

/** Adds the sounds in `t` to the bank and returns where each saved index went. */
static std::map<int, int> restoreSounds (Model& m, const juce::ValueTree& t)
{
    std::map<int, int> at; auto b = std::make_shared<Bank> (*m.bank);
    for (auto s : t)
    {
        const int i = s["index"];
        if (s["user"]) { BankSound e; e.user = true; e.raw = s["flac"].isBinaryData() ? fromFlac (*s["flac"].getBinaryData(), s["name"].toString(), (float) s.getProperty ("gain", 1.0)) : nullptr; if (e.raw == nullptr) continue; b->push_back (std::move (e)); at[i] = (int) b->size() - 1; }
        else if (i >= 0 && i < kNumKitSounds) at[i] = i;
        else continue;
        auto& e = (*b)[(size_t) at[i]]; e.role = (Role) juce::jlimit (0, (int) Role::Count - 1, (int) s["role"]); e.club = s["club"];
    }
    for (auto s : t) if (at.count (s["index"])) { const int l = s["layer"]; (*b)[(size_t) at[s["index"]]].layer = l >= 0 && at.count (l) ? at[l] : l >= 0 && l < kNumKitSounds ? l : -1; }
    m.bank = std::move (b); return at;
}
static void remap (Groove& g, const std::map<int, int>& at) { for (int i = 0; i < kLanes; ++i) { auto& s = g.lanes[(size_t) i].sound; if (const auto it = at.find (s); it != at.end()) s = it->second; else if (s >= kNumKitSounds) s = kSlotSounds[(size_t) i]; } }
static void addUsed (std::vector<char>& used, const Bank& b, int i) { if (i >= 0 && i < (int) b.size() && ! used[(size_t) i]) { used[(size_t) i] = 1; addUsed (used, b, b[(size_t) i].layer); } }

void Processor::getStateInformation (juce::MemoryBlock& out)
{
    const Model& m = model();
    juce::ValueTree root ("PollySelecta"); root.setProperty ("version", 1, nullptr).setProperty ("solo", (int) solo.load(), nullptr)
        .setProperty ("w", editorSize.x, nullptr).setProperty ("h", editorSize.y, nullptr).setProperty ("view", savedView, nullptr).setProperty ("window", savedWindow, nullptr);
    root.appendChild (params.copyState(), nullptr);
    std::vector<char> used (m.bank->size(), 0);
    juce::ValueTree pats ("Patterns");
    for (const auto& g : m.patterns)
    {
        juce::ValueTree t ("P"); t.setProperty ("json", String::fromUTF8 (presetToJson (asPreset (*g)).c_str()), nullptr).setProperty ("factory", g->preset >= 0 ? String::fromUTF8 (lib[(size_t) g->preset].name.c_str()) : String(), nullptr).setProperty ("edited", g->dirty, nullptr);
        pats.appendChild (t, nullptr); for (auto& l : g->lanes) addUsed (used, *m.bank, l.sound);
    }
    root.appendChild (pats, nullptr);
    juce::ValueTree kept ("Kept"); for (int i = 0; i < kLanes; ++i) { kept.setProperty ("k" + String (i), m.kept[(size_t) i], nullptr); addUsed (used, *m.bank, m.kept[(size_t) i]); } root.appendChild (kept, nullptr);
    juce::ValueTree sounds ("Sounds"); for (size_t i = 0; i < m.bank->size(); ++i) if (const auto& s = (*m.bank)[i]; used[i] && (s.user || s.club || s.layer >= 0)) sounds.appendChild (soundTree (s, (int) i), nullptr);
    root.appendChild (sounds, nullptr);
    juce::ValueTree club ("Club"); club.setProperty ("key", m.club.key, nullptr).setProperty ("punch", m.club.punch, nullptr).setProperty ("sub", m.club.sub, nullptr); root.appendChild (club, nullptr);
    juce::ValueTree snaps ("Snapshots");
    for (int i = 0; i < 8; ++i) if (const auto& s = m.snapshots[(size_t) i]; s.filled)
    {
        juce::ValueTree t ("S"); t.setProperty ("slot", i, nullptr).setProperty ("pattern", s.pattern, nullptr).setProperty ("morph", s.morph, nullptr).setProperty ("mutes", (int) s.mutes, nullptr).setProperty ("groups", (int) s.groups, nullptr).setProperty ("solo", (int) s.solo, nullptr);
        for (int l = 0; l < kLanes; ++l) { t.setProperty ("level" + String (l), s.level[(size_t) l], nullptr); t.setProperty ("pan" + String (l), s.pan[(size_t) l], nullptr); t.setProperty ("tune" + String (l), s.tune[(size_t) l], nullptr); }
        snaps.appendChild (t, nullptr);
    }
    root.appendChild (snaps, nullptr);
    SelectaOut tmp; tmp.routes = routing.routes; root.appendChild (host::toState (tmp, routing.outs, routing.groups, kLanes), nullptr);
    juce::ValueTree dk ("Duck"); dk.setProperty ("signal", (int) routing.duck.signal, nullptr).setProperty ("release", routing.duck.releaseMs, nullptr).setProperty ("device", routing.device, nullptr); root.appendChild (dk, nullptr);
    root.appendChild (learn->toState(), nullptr);
    { const juce::SpinLock::ScopedLockType l (morphLock); juce::ValueTree t ("Morph"); t.appendChild (host::toState (morphLane), nullptr); root.appendChild (t, nullptr); }
    juce::MemoryOutputStream os (out, false); root.writeToStream (os);
}
void Processor::setStateInformation (const void* data, int size)
{
    const auto root = juce::ValueTree::readFromData (data, (size_t) size);
    if (! root.hasType ("PollySelecta")) return;
    Model m = firstModel();
    const auto at = restoreSounds (m, root.getChildWithName ("Sounds"));
    const auto pats = root.getChildWithName ("Patterns");
    for (int i = 0; i < std::min (kPatterns, pats.getNumChildren()); ++i)
        try
        {
            const auto t = pats.getChild (i); auto g = asGroove (presetFromJson (t["json"].toString().toStdString())); g.dirty = t["edited"];
            const auto name = t["factory"].toString().toStdString(); for (size_t k = 0; k < lib.size(); ++k) if (! name.empty() && lib[k].name == name) g.preset = (int) k;
            remap (g, at); setRoles (g, *m.bank); m.patterns[(size_t) i] = std::make_shared<const Groove> (std::move (g));
        }
        catch (const std::exception&) {}             // a damaged pattern stays empty, the rest still load
    const auto kept = root.getChildWithName ("Kept");
    for (int i = 0; i < kLanes; ++i) { const int k = kept.getProperty ("k" + String (i), -1); const auto it = at.find (k); m.kept[(size_t) i] = it != at.end() ? it->second : k < kNumKitSounds ? k : -1; }
    const auto club = root.getChildWithName ("Club"); m.club = { juce::jlimit (-1, 23, (int) club.getProperty ("key", -1)), juce::jlimit (0.f, 1.f, (float) club.getProperty ("punch", 0.5f)), juce::jlimit (0.f, 1.f, (float) club.getProperty ("sub", 0.4f)) };
    for (auto t : root.getChildWithName ("Snapshots"))
        if (const int i = t["slot"]; i >= 0 && i < 8)
        {
            auto& s = m.snapshots[(size_t) i]; s.filled = true; s.pattern = juce::jlimit (0, kPatterns - 1, (int) t["pattern"]); s.morph = t["morph"]; s.mutes = (uint32_t) (int) t["mutes"]; s.groups = (uint32_t) (int) t["groups"]; s.solo = (uint32_t) (int) t["solo"];
            for (int l = 0; l < kLanes; ++l) { s.level[(size_t) l] = t.getProperty ("level" + String (l), 1.f); s.pan[(size_t) l] = t.getProperty ("pan" + String (l), 0.f); s.tune[(size_t) l] = t.getProperty ("tune" + String (l), 0.f); }
        }
    stateLoad = 1; overDone = overSerial.load();
    if (auto p = root.getChildWithName (params.state.getType()); p.isValid()) params.replaceState (p.createCopy());
    solo = (uint32_t) (int) root["solo"];
    SelectaOut tmp; tmp.routes = routing.routes; auto r = routing; host::fromState (root.getChildWithName ("Routing"), tmp, r.outs, r.groups, kLanes); r.routes = tmp.routes;
    const auto dk = root.getChildWithName ("Duck"); r.duck.signal = (int) dk["signal"] == 1 ? DuckSettings::Signal::Envelope : DuckSettings::Signal::Key; r.duck.releaseMs = juce::jlimit (20.f, 1000.f, (float) dk.getProperty ("release", 180.f)); r.device = dk["device"];
    setRouting (r);
    learn->fromState (root.getChildWithName ("MidiLearn"));
    { const juce::SpinLock::ScopedLockType l (morphLock); if (auto t = root.getChildWithName ("Morph"); t.getNumChildren() > 0) host::fromState (t.getChild (0), morphLane); else morphLane.clear(); morphHasData = morphLane.hasData(); }
    editorSize = { juce::jlimit (900, 3000, (int) root.getProperty ("w", 1280)), juce::jlimit (640, 2200, (int) root.getProperty ("h", 860)) }; savedView = root.getProperty ("view", "grid"); savedWindow = root.getProperty ("window", 2);
    for (const auto& s : *m.bank) clubbed (*m.bank, s, m.club, true);    // now, so a bounce straight after loading is right
    history.reset (std::move (m)); publish(); stateLoad = 2;
}

// ---- your presets -------------------------------------------------------------------------------------------------------
juce::File Processor::userFolder()
{
    if (testFolder != juce::File()) return testFolder;
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Omnico Audio").getChildFile ("Polly Selecta").getChildFile ("Presets");
}
std::vector<UserPreset> Processor::userPresets() const
{
    std::vector<UserPreset> v; for (const auto& f : userFolder().findChildFiles (juce::File::findFiles, false, "*.pollypreset")) v.push_back ({ f, f.getFileNameWithoutExtension(), f.getLastModificationTime().toMilliseconds() });
    std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.name.compareNatural (b.name) < 0; }); return v;
}
String Processor::saveUserPreset (const String& name, const juce::File& overwrite)
{
    const auto folder = userFolder(); if (! folder.isDirectory() && folder.createDirectory().failed()) return "Couldn't make the presets folder: " + folder.getFullPathName();
    const auto clean = juce::File::createLegalFileName (name.trim().substring (0, 60)); if (clean.isEmpty()) return "That name can't be used.";
    auto f = folder.getChildFile (clean + ".pollypreset"); if (f != overwrite && f.existsAsFile()) f = f.getNonexistentSibling (false);
    Groove g = groove(); g.name = f.getFileNameWithoutExtension().toStdString();
    juce::ValueTree root ("PollyPreset"); root.setProperty ("version", 1, nullptr).setProperty ("json", String::fromUTF8 (presetToJson (asPreset (g)).c_str()), nullptr);
    std::vector<char> used (model().bank->size(), 0); for (auto& l : g.lanes) addUsed (used, *model().bank, l.sound);
    juce::ValueTree sounds ("Sounds"); for (size_t i = 0; i < used.size(); ++i) if (const auto& s = (*model().bank)[i]; used[i] && (s.user || s.club || s.layer >= 0)) sounds.appendChild (soundTree ((*model().bank)[i], (int) i), nullptr);
    root.appendChild (sounds, nullptr);
    juce::TemporaryFile tmp (f);                      // written beside it, then swapped in, so a full disk can't destroy the old one
    { juce::FileOutputStream os (tmp.getFile()); if (! os.openedOk()) return "Couldn't write " + f.getFullPathName(); root.writeToStream (os); os.flush(); if (os.getStatus().failed()) return "Couldn't write the preset: " + os.getStatus().getErrorMessage(); }
    if (! tmp.overwriteTargetFileWithTemporary()) return "Couldn't write " + f.getFullPathName();
    if (overwrite.existsAsFile() && overwrite != f) overwrite.deleteFile();
    edit ("Save preset", [&] (Model& m) { g.dirty = false; g.preset = -1; m.patterns[(size_t) patternIndex()] = std::make_shared<const Groove> (g); });
    return {};
}
String Processor::loadUserPreset (const juce::File& f)
{
    juce::MemoryBlock data; if (! f.loadFileAsData (data)) return "Couldn't read " + f.getFileName();
    const auto root = juce::ValueTree::readFromData (data.getData(), data.getSize()); if (! root.hasType ("PollyPreset")) return f.getFileName() + " isn't a Polly Selecta preset.";
    try
    {
        auto g = asGroove (presetFromJson (root["json"].toString().toStdString())); g.name = f.getFileNameWithoutExtension().toStdString();
        edit ("Load " + f.getFileNameWithoutExtension(), [&] (Model& m) { remap (g, restoreSounds (m, root.getChildWithName ("Sounds"))); applyKept (g, m); setRoles (g, *m.bank); m.patterns[(size_t) patternIndex()] = std::make_shared<const Groove> (std::move (g)); });
    }
    catch (const std::exception&) { return f.getFileName() + " is damaged."; }
    if (! hostPlaying) seek (0);
    return {};
}
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace polly

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new polly::Processor(); }
