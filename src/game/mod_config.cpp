#include "game/mod_config.h"

#include "base/config.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace tt::game {
namespace {

bool boolean(const std::string& text, bool fallback) {
    const std::string v = gt3r::to_lower(text);
    if (v == "on" || v == "1" || v == "true" || v == "yes") return true;
    if (v == "off" || v == "0" || v == "false" || v == "no") return false;
    return fallback;
}

int integer(const std::string& text, int fallback) {
    char* end = nullptr;
    const long n = std::strtol(text.c_str(), &end, 10);
    return end != text.c_str() ? int(n) : fallback;
}

float number(const std::string& text, float fallback) {
    char* end = nullptr;
    const float n = std::strtof(text.c_str(), &end);
    return end != text.c_str() ? n : fallback;
}

std::string decimal(float value) {
    char out[32];
    std::snprintf(out, sizeof out, "%.1f", value);
    return out;
}

} // namespace

ModConfig ModConfig::load(gt3r::IniDocument& config) {
    ModConfig out;
    // A [mod] section written before there was a master switch stays active.
    const bool section = config.find("mod") != nullptr;
    out.enabled = section;
    const auto boolean_key = [&](const char* key, bool fallback) {
        const auto v = config.get("mod", key);
        return v ? boolean(*v, fallback) : fallback;
    };
    out.enabled = boolean_key("enabled", out.enabled);
    if (const auto v = config.get("mod", "grid_size")) {
        const int n = integer(*v, out.grid_size);
        out.grid_size = n <= 0 ? 0 : std::clamp(n, 2, 24);
    }
    out.custom_grid = boolean_key("custom_grid", out.custom_grid);
    out.pole_on_left = boolean_key("pole_on_left", out.pole_on_left);
    if (const auto v = config.get("mod", "row_spacing")) out.row_spacing = std::clamp(number(*v, out.row_spacing), 3.f, 20.f);
    if (const auto v = config.get("mod", "slot_stagger")) out.slot_stagger = std::clamp(number(*v, out.slot_stagger), 0.f, 6.f);
    out.split_battle_ai = boolean_key("split_battle_ai", out.split_battle_ai);
    return out;
}

void ModConfig::store(gt3r::IniDocument& config) const {
    config.set("mod", "enabled", enabled ? "on" : "off");
    config.set("mod", "grid_size", std::to_string(grid_size));
    config.set("mod", "custom_grid", custom_grid ? "on" : "off");
    config.set("mod", "pole_on_left", pole_on_left ? "on" : "off");
    config.set("mod", "row_spacing", decimal(row_spacing));
    config.set("mod", "slot_stagger", decimal(slot_stagger));
    config.set("mod", "split_battle_ai", split_battle_ai ? "on" : "off");
}

} // namespace tt::game
