#include "game/mod_config.h"
#include "base/config.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

static void check(bool ok, const char* what) {
    if (!ok) { std::fprintf(stderr, "FAIL: %s\n", what); std::exit(1); }
}

int main() {
    using tt::game::ModConfig;
    {
        auto ini = gt3r::IniDocument::parse("[mod]\ngrid_size=7\n");
        auto m = ModConfig::load(ini);
        check(m.grid_size == 7 && m.enabled, "m.grid_size == 7 && !m.enabled");
    }
    {
        auto ini = gt3r::IniDocument::parse("[mod]\n");
        auto m = ModConfig::load(ini);
        check(m.enabled && m.grid_size == 20 && m.motogp_grid && m.pole_on_left, "m.enabled && m.grid_size == 20 && m.motogp_grid && m.pole_on_left");
        check(m.row_spacing == 9.f && m.slot_stagger == 2.f && !m.split_battle_ai, "m.row_spacing == 9.f && m.slot_stagger == 2.f && !m.split_battle_ai");
    }
    {
        auto ini = gt3r::IniDocument::parse(
            "[mod]\nenabled=off\ngrid_size=99\nmotogp_grid=off\npole_on_left=off\n"
            "row_spacing=8.25\nslot_stagger=1.25\nsplit_battle_ai=on\n");
        auto m = ModConfig::load(ini);
        check(!m.enabled && m.grid_size == 24 && !m.motogp_grid && !m.pole_on_left, "!m.enabled && m.grid_size == 24 && !m.motogp_grid && !m.pole_on_left");
        check(std::fabs(m.row_spacing - 8.25f) < 0.001f && std::fabs(m.slot_stagger - 1.25f) < 0.001f, "std::fabs(m.row_spacing - 8.25f) < 0.001f && std::fabs(m.slot_stagger - 1.25f) < 0.001f");
        check(m.split_battle_ai, "m.split_battle_ai");
    }
    {
        auto ini = gt3r::IniDocument::parse("[mod]\ngrid_size=0\n");
        ModConfig m = ModConfig::load(ini);
        check(m.grid_size == 0, "m.grid_size == 0");
        m.grid_size = 7;
        m.enabled = true;
        m.store(ini);
        auto round = ModConfig::load(ini);
        check(round.enabled && round.grid_size == 7 && round.motogp_grid && round.pole_on_left, "round.enabled && round.grid_size == 7 && round.motogp_grid && round.pole_on_left");
        check(round.row_spacing == 9.f && round.slot_stagger == 2.f && !round.split_battle_ai, "round.row_spacing == 9.f && round.slot_stagger == 2.f && !round.split_battle_ai");
    }
    return 0;
}
