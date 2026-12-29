#include "online/lobby.h"
#include "game/opening.h"
#include "base/log.h"
#include <cmath>

namespace tt::game {
namespace rr=gt4r::race;
void Opening::load(const rr::CourseScene& track) {
    for(int i=0;i<2;++i){
        const auto data=track.section(i?rr::kSlotReplayStartMotion:rr::kSlotStartMotion);
        if(!rr::CameraMotion::is_motion(data))continue;
        try {
            if(i) {
                replay=rr::CameraMotion::parse(data);
                continue;
            }
            live=rr::CameraMotion::parse(data);
            mirrored=live;
            // 3267E8, 326A68, 326BC4. On an odd-numbered grid
            // place mirror X on the live countdown clips. The long
            // introduction and all replay clips keep their sign.
            for(size_t k=1;k<mirrored.clips.size();++k){
                auto& channels=mirrored.clips[k].channels;
                for(size_t c=0;c<channels.size() && c<9;c+=3){
                    auto& ch=channels[c];
                    ch.first=-ch.first;
                    for(auto& p:ch.pieces) {
                        p.c1=-p.c1;
                        p.c2=-p.c2;
                        p.end_value=-p.end_value;
                    }
                }
            }
        }
        catch(const std::exception& e){ LOG_WARN("TT start motion %d: %s", i, e.what()); }
    }
}

void Opening::skip() {
    views=0;
    for(auto& camera:cameras)camera={};
    snapshot[0]=snapshot[1]=false;
    dissolve=0;
}

void Opening::begin(const Ride& ride,const tour::Events& events,const tt::race::Session& race) {
    skip();
    type=rr::StartType::Rolling;
    total=camera_ticks=0;
    if(!race.rules.standing || ride.develop)return;
    // Race +B4/+B8 select Ten (2,10) on Split Battle.
    type=(ride.split() || ride.online)?rr::StartType::Ten:rr::StartType::Eight;
    int seconds=0;
    // A Custom grid always runs its full standing-start hold, even when
    // the mode's event row carries a rolling or shortened start. Career uses the disc row.
    if(!(ride.allow_grid_mod && race.rules.custom_grid && race.rules.standing) &&
       !ride.event.empty())
        rr::row_start(events.event(ride.event).data.bytes,type,seconds);
    // Recorded input owns the length. A recording that starts on
    // the line has no hidden pre-roll to advance during a seek.
    const int duration=rr::start_hold_steps(type,seconds);
    total=ride.replay?int(ride.replay->countdown.size()):tt::race::start_hold_ticks(duration);
    if(total<=0)return;
    camera_ticks=total==tt::race::start_hold_ticks(duration)?duration:total;
    views=ride.halves()?2:1;
    for(int i=0;i<views;++i) {
        const int subject=ride.online?ride.online->local:i;
        const int place=ride.online?ride.online->seats.at(subject).place:i;
        const auto& s=race.field.bikes.at(subject).state;
        rr::CarState body{};
        body.position={s.get(0x7f0),s.get(0x7f4),s.get(0x7f8)};
        body.forward={-std::sin(s.get(0x590)),0,-std::cos(s.get(0x590))};
        // The long clip is also anchored to the followed machine
        // (Q+198). Each half owns its motion and dissolve snapshot.
        gt4r::course::Runway::Place anchor{};
        anchor.pos=body.position;
        anchor.heading=rr::car_heading(body);
        cameras[i].begin(ride.replay?&replay:(place&1)?&mirrored:&live,bool(ride.replay),
                         camera_ticks,anchor,body);
    }
    initial=cameras;
}

void Opening::seek(unsigned frame) {
    // The timeline starts at release. During the first second the
    // motion is still attached to the original starting position.
    snapshot[0]=snapshot[1]=false;
    dissolve=0;
    cameras={};
    if(!total || frame>unsigned(camera_ticks+60-total))return;
    cameras=initial;
    for(unsigned i=0;i<unsigned(total)+frame;++i)step();
}

void Opening::step() {
    if(dissolve>0)--dissolve;
    for(int i=0;i<views;++i) {
        auto& camera=cameras[i];
        if(!camera.active())continue;
        camera.step();
        if(camera.dissolve()>0) {
            dissolve=std::lround(camera.dissolve()*60);
            snapshot[i]=true;
        }
    }
}
bool Opening::pose(rr::ViewPose& out,int player) const {
    if(player>=views || !cameras[player].pose(out))return false;
    out.fov=rr::shown_angle(out.fov);
    out.near=.05f;
    out.on_board=false;
    return true;
}
void Opening::draw(gt3r::render::DrawOptions& options,int player) {
    if(player>=views)return;
    options.snapshot=snapshot[player];
    snapshot[player]=false;
    const float weight=dissolve/60.f;
    options.dissolve=weight*weight;
}
} // namespace tt::game
