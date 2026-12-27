#include "game/screens.h"
#include "game/mod_config.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace tt::game {
namespace {

class ModsScreen final : public Screen {
    App& app_;
    ModConfig mod_;
    PageRows rows_;
    bool dirty_ = false;

    static std::string one_decimal(float value) {
        char out[32];
        std::snprintf(out, sizeof out, "%.1f", value);
        return out;
    }

    void changed() {
        mod_.store(app_.config());
        app_.save_config();
        dirty_ = true;
    }

    void build() {
        rows_.rows.clear();
        rows_.heading("MotoGP grid mod");
        rows_.pick("Mods", {{"off", "Off"}, {"on", "On"}}, mod_.enabled ? "on" : "off", [this](const std::string& v) {
            mod_.enabled = v == "on";
            changed();
        });

        std::vector<std::pair<std::string, std::string>> grids{{"0", "Vanilla"}, {"4", "4"}, {"6", "6"}, {"8", "8"},
            {"10", "10"}, {"12", "12"}, {"16", "16"}, {"20", "20"}, {"24", "24"}};
        const std::string grid = std::to_string(mod_.grid_size);
        if (std::none_of(grids.begin(), grids.end(), [&](const auto& o) { return o.first == grid; }))
            grids.emplace_back(grid, grid);
        rows_.pick("Grid size", grids, grid, [this](const std::string& v) {
            mod_.grid_size = std::stoi(v);
            changed();
        });

        rows_.pick("MotoGP standing grid", {{"off", "Off"}, {"on", "On"}}, mod_.motogp_grid ? "on" : "off",
                   [this](const std::string& v) {
            mod_.motogp_grid = v == "on";
            changed();
        });
        rows_.pick("Pole side", {{"left", "Left"}, {"right", "Right"}}, mod_.pole_on_left ? "left" : "right",
                   [this](const std::string& v) {
            mod_.pole_on_left = v == "left";
            changed();
        });

        std::vector<std::pair<std::string, std::string>> spacings{{"6.0", "6.0 m"}, {"7.5", "7.5 m"}, {"9.0", "9.0 m"},
            {"10.5", "10.5 m"}, {"12.0", "12.0 m"}};
        const std::string spacing = one_decimal(mod_.row_spacing);
        if (std::none_of(spacings.begin(), spacings.end(), [&](const auto& o) { return o.first == spacing; }))
            spacings.emplace_back(spacing, spacing + " m");
        rows_.pick("Row spacing", spacings, spacing, [this](const std::string& v) {
            mod_.row_spacing = std::stof(v);
            changed();
        });

        std::vector<std::pair<std::string, std::string>> staggers{{"1.0", "1.0 m"}, {"1.5", "1.5 m"}, {"2.0", "2.0 m"},
            {"2.5", "2.5 m"}, {"3.0", "3.0 m"}};
        const std::string stagger = one_decimal(mod_.slot_stagger);
        if (std::none_of(staggers.begin(), staggers.end(), [&](const auto& o) { return o.first == stagger; }))
            staggers.emplace_back(stagger, stagger + " m");
        rows_.pick("Slot stagger", staggers, stagger, [this](const std::string& v) {
            mod_.slot_stagger = std::stof(v);
            changed();
        });

        rows_.pick("Battle AI (2P)", {{"off", "Off"}, {"on", "On"}}, mod_.split_battle_ai ? "on" : "off",
                   [this](const std::string& v) {
            mod_.split_battle_ai = v == "on";
            changed();
        });

        rows_.action("Reset mod defaults", "Reset", "defaults", [this] {
            mod_ = ModConfig{};
            mod_.enabled = true;
            changed();
        });
    }

public:
    explicit ModsScreen(App& app) : app_(app), mod_(ModConfig::load(app.config())) { build(); }

    bool landscape_ui() const override { return true; }

    void update(App& app, double) override {
        if (!rows_.choosing() && app.menu().pressed(PadButton::Triangle)) return app.pop();
        rows_.update(app);
        if (dirty_) {
            mod_ = ModConfig::load(app.config());
            dirty_ = false;
            build();
        }
    }

    void render(App& app, Ui& ui) override {
        gt4r::page_header(app, ui, "Race & Grid", "TT Revisited");
        rows_.render(ui, gt3r::menu_body(ui));
        ui.footer(rows_.hint() + "   {Triangle} Back");
        rows_.overlay(ui);
    }
};

} // namespace

ScreenPtr make_mods_screen(App& app) { return std::make_unique<ModsScreen>(app); }

} // namespace tt::game
