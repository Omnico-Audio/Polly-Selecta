// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// The factory library: presets/presets.json, exported from the prototype by tools/export_presets.cjs.
#include "PollyEngine.h"
#include <string>
#include <vector>

namespace polly
{
struct Preset
{
    std::string name;
    double bpm = 120;
    int converge = 0;                                    // bar of the convergence flag, 0 = none
    int level = 1, startOrder = -1;                      // 1..4; place in Start here, -1 = not in it
    std::vector<std::string> sets, tech, genre, origin;
    std::string what, numbers, listen;
    std::vector<std::pair<std::string, std::string>> sources;
    Lanes lanes;
};
/** Throws std::runtime_error if the file is damaged. */
std::vector<Preset> loadPresets (const std::string& json);
/** One preset as JSON, in the same form as presets.json. Projects and your own presets are stored with it. */
std::string presetToJson (const Preset&);
Preset presetFromJson (const std::string& json);
/** Eight empty lanes in the family order: kick, snare, rim, clap, hat, low perc, high perc, bell or cymbal. */
Lanes initLanes();
extern const std::array<const char*, kLanes> kSlotNames;
extern const std::array<int, kLanes> kSlotSounds;
} // namespace polly
