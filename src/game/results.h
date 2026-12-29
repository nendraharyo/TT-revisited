#pragma once
#include "game/race_ui.h"
#include "game/visual.h"
#include "tt/race_result.h"
#include "gt4r/race/license_trophy.h"
#include "gt4r/race/race_flow.h"

namespace tt::game {
class Results {
    using Player=gt4r::race::StrobePlayer;
    using Movie=gt4r::race::StrobeMovie;
    using V=Player::Value;
    static constexpr size_t kPageSize=10;
    size_t page_=0;
    struct Row {
        int bike;
        int place,points;
        bool changed=true;
        std::string name,time;
    };
    std::vector<Row> rows;
    std::vector<int> before;
    std::vector<size_t> previous_order,total_order;
    gt4r::race::ResultBoard board;
    std::shared_ptr<const Movie> movie;
    std::unique_ptr<Player> player;
    std::string action;
    tt::race::TestBoard test;
    bool school=false,challenge=false,championship=false,first_round=false;
    int phase=0;
    HudState goals;
    std::unique_ptr<render::View3D> view;
    std::unique_ptr<render::GpuModel> trophy;
    gt4r::race::LicenseTrophy movement;
    App& host;
    RaceHud& hud;
    V call(std::string op,const std::vector<V>& args);
    std::string points(int n,bool add)const;
    Row& displayed(size_t index);
    size_t slot(size_t index)const{return page_*kPageSize+index;}
    size_t page_count()const{return rows.size()>kPageSize?(rows.size()+kPageSize-1)/kPageSize:1;}
    void set_page(size_t page);
    void load_trophy();
    void models(Ui&,std::span<const RaceHud::MovieExternal>,const std::vector<std::unique_ptr<BikeVisual>>&,render::DrawOptions);
public:
    Results(App&,RaceHud&,const tt::race::Session&,const Ride&,const std::vector<const Bike*>&);
    bool is_test()const{return school || challenge;}
    bool has_movie()const{return bool(player);}
    bool orbit()const{return test.orbit;}
    int grade()const{return test.grade;}
    bool test_exit(gt3r::u32 edges){return challenge && test.step(edges);}
    void follow(const tt::race::Session&,const std::vector<const Bike*>&);
    bool settled()const {return board.all_fixed() || phase>=2;}
    std::string step(double dt);
    void draw(Ui&,const std::vector<std::unique_ptr<BikeVisual>>&,render::DrawOptions);
};
} // namespace tt::game
