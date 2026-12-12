// FCP SATH - preset di fabbrica. FILE GENERATO da tools/gen-presets.py (sorgente: presets.json): non modificarlo a mano.
// Copyright (C) 2026 Feliciano Chiriaco - AGPL-3.0-only (vedi LICENSE.txt e NOTICE.txt)
#pragma once
#include <cstddef>
#include <string>

#include "sath/Sath.h"

namespace sath {

struct PresetValue { const char* id; double value; };
struct Preset {
    const char* name;
    const char* group;
    const char* description;
    bool fc;                 // tra i preset di Feliciano Chiriaco
    PresetValue values[16];  // fino a 15 valori + chiusura; gli altri restano quelli di partenza
};

inline const Preset* presets(size_t& n) {
    static const Preset p[] = {
        {"Init", "", "Starting values", false, {{nullptr, 0}}},
        {"GEDEM body", "Rap", "Body at 200-250 Hz, clean mids and highs, high-pass 110 Hz", true, {{"style", 0}, {"drive", 15}, {"focus", 230}, {"width", 1.2}, {"harmonics", 1800}, {"mix", 35}, {"lowCut", 110}, {nullptr, 0}}},
        {"Parallel cannon", "Rap", "Saturator pushed to the limit and blended in parallel, only in the body zone", true, {{"style", 4}, {"drive", 30}, {"focus", 250}, {"width", 1.5}, {"harmonics", 3000}, {"mix", 22}, {"lowCut", 100}, {nullptr, 0}}},
        {"Rap vocal warm", "Rap", "Warm tube character on a rap lead", true, {{"style", 0}, {"drive", 12}, {"focus", 220}, {"width", 1.3}, {"harmonics", 2500}, {"mix", 30}, {"lowCut", 90}, {nullptr, 0}}},
        {"Doubles and ad-libs grit", "Rap", "More grit on doubles and ad-libs, wider zone", false, {{"style", 3}, {"drive", 20}, {"focus", 300}, {"width", 2}, {"harmonics", 5000}, {"mix", 40}, {"lowCut", 150}, {nullptr, 0}}},
        {"Thin voice fix", "Vocals", "Iron thickness for a thin voice", true, {{"style", 2}, {"drive", 14}, {"focus", 200}, {"width", 1}, {"harmonics", 1500}, {"mix", 45}, {"lowCut", 70}, {nullptr, 0}}},
        {"Sung vocal warmth", "Vocals", "Gentle tape warmth on sung vocals", true, {{"style", 1}, {"drive", 9}, {"focus", 250}, {"width", 1.5}, {"harmonics", 3500}, {"mix", 25}, {"lowCut", 80}, {nullptr, 0}}},
        {"Podcast chest", "Vocals", "Chest and presence for spoken word", false, {{"style", 1}, {"drive", 8}, {"focus", 180}, {"width", 1.2}, {"harmonics", 1500}, {"mix", 30}, {"lowCut", 70}, {nullptr, 0}}},
        {"Tube body", "Character", "Even harmonics, the classic", false, {{"style", 0}, {"drive", 18}, {"mix", 35}, {nullptr, 0}}},
        {"Console body", "Character", "Soft odd harmonics, console style", false, {{"style", 3}, {"drive", 16}, {"mix", 35}, {nullptr, 0}}},
        {"Fuzz body", "Character", "Aggressive, almost square: use a low Mix", false, {{"style", 4}, {"drive", 24}, {"mix", 18}, {nullptr, 0}}},
    };
    n = sizeof(p) / sizeof(p[0]);
    return p;
}

inline bool applyPreset(const std::string& name, Params& out) {
    size_t n = 0;
    const Preset* ps = presets(n);
    for (size_t i = 0; i < n; ++i)
        if (name == ps[i].name) {
            out = Params();
            for (const PresetValue& v : ps[i].values) {
                if (!v.id) break;
                out.set(v.id, v.value);
            }
            return true;
        }
    return false;
}

}  // namespace sath
