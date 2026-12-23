#pragma once
#include "flight.h"
#include <sstream>
namespace uri::sky {
inline constexpr auto checkpointKey="sky.sector.v1";
// Only sector boundaries are saved. No live enemies, projectiles or timers.
inline std::string encode(const Flight& g) {
    std::ostringstream out;
    out<<g.stage<<' '<<g.hp<<' '<<g.charge<<' '<<g.score<<' '<<g.rng<<' '<<g.route<<' '<<g.used;
    for(int i=0;i<g.used;i++) out<<' '<<int(g.slots[i]);
    return out.str();
}
inline bool decode(const std::string& text,Flight& target) {
    std::istringstream in(text);
    Flight f;
    if(!(in>>f.stage>>f.hp>>f.charge>>f.score>>f.rng>>f.route>>f.used)
        || f.stage<1 || f.stage>finale || f.hp<1 || f.charge<0 || f.charge>100
        || f.score<0 || f.score>99999999 || f.used<0 || f.used>3) return false;
    for(int i=0;i<f.used;i++) {
        int m;
        if(!(in>>m) || m<Wide || m>Hull) return false;
        f.slots[i]=Mod(m);
    }
    if(f.hp>f.maxHp() || !(in>>std::ws).eof()) return false;
    target=std::move(f);
    return true;
}
}
