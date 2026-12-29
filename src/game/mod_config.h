#pragma once

namespace gt3r { class IniDocument; }

namespace tt::game {

// The [mod] section shared by the race and the Custom UI page.
struct ModConfig {
    bool enabled = false;
    int grid_size = 20;
    bool custom_grid = true;
    bool pole_on_left = true;
    float row_spacing = 9.f;
    float slot_stagger = 2.f;
    bool split_battle_ai = false;

    static ModConfig load(gt3r::IniDocument& config);
    void store(gt3r::IniDocument& config) const;
};

} // namespace tt::game
