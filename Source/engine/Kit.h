// Copyright (c) 2026 Omnico Audio. All rights reserved.
#pragma once
// The synthesized starter kit: the same 18 sounds as the prototype (prototype/src/kit.js), 44.1 kHz mono.
#include "selecta/Core.h"
#include <vector>
namespace polly
{
constexpr int kNumKitSounds = 18;
constexpr double kKitRate = 44100;
struct KitSound { const char* id; const char* name; selecta::Role role; };
const KitSound& kitSound (int i);
std::vector<float> renderKitSound (int i);
} // namespace polly
