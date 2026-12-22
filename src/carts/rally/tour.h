#pragma once
#include "match.h"
#include <sstream>
#include <string>

namespace uri::rally {
struct Stop {
    const char* name;
    Surface surface;
    int semi,final,prize;
};
constexpr Stop stops[]={
    {"SYDNEY",Hard,0,1,200},{"PARIS",Clay,2,4,250},{"LONDON",Grass,0,3,250},
    {"NEW YORK",Hard,1,5,300},{"TOKYO FINALS",Hard,4,5,500}
};
constexpr int venues=5;
constexpr auto tourKey="rally.tour.v1";
struct Tour {
    int best[venues]{};
    int city=0,stage=0; // 0 menu, 1 semi, 2 final
    int games=0,theirs=0,points=0,cpu=0;
    bool second=false;
    int round=0;
    int total() const {
        int n=0;
        for(int i=0;i<venues;++i) n+=best[i]*stops[i].prize/2;
        return n;
    }
    int rank() const { return best[4]==2?1:std::max(2,100-total()*98/1000); }
    bool locked() const { return city==4 && total()<700; }
    int opponent() const { return stage==2?stops[city].final:stops[city].semi; }
    void resetScore() { games=theirs=points=cpu=round=0; second=false; }
    void resume(Match& g) const {
        g.mode=Career; g.surface=stops[city].surface; g.rival=opponent();
        g.finalCourt=stage==2;
        g.games=games; g.theirs=theirs; g.points=points; g.cpuPoints=cpu;
        g.round=round;
        g.second=second;
        g.ready();
    }
    void record(const Match& g) {
        if(!g.over) {
            games=g.games; theirs=g.theirs; points=g.points; cpu=g.cpuPoints; second=g.second; round=g.round;
            return;
        }
        if(g.win) best[city]=std::max(best[city],stage);
        stage=g.win && stage==1?2:0;
        resetScore();
    }
    std::string encode() const {
        std::ostringstream out;
        for(int n:best) out<<n<<' ';
        out<<city<<' '<<stage<<' '<<games<<' '<<theirs<<' '<<points<<' '<<cpu<<' '<<second<<' '<<round;
        return out.str();
    }
    void load(const std::string& value) {
        Tour v;
        std::istringstream in(value);
        for(auto& n:v.best) if(!(in>>n) || n<0 || n>2) return;
        if(!(in>>v.city>>v.stage>>v.games>>v.theirs>>v.points>>v.cpu>>v.second)) return;
        if(v.city<0 || v.city>=venues || v.stage<0 || v.stage>2 || v.locked()) return;
        if(v.games<0 || v.games>6 || v.theirs<0 || v.theirs>6 ||
           (std::max(v.games,v.theirs)==6 && std::abs(v.games-v.theirs)>=2)) return;
        int limit=v.games==6 && v.theirs==6?7:4;
        if(v.points<0 || v.cpu<0 || std::max(v.points,v.cpu)>99999 ||
           (std::max(v.points,v.cpu)>=limit && std::abs(v.points-v.cpu)>=2)) return;
        if(!(in>>v.round)) v.round=(v.games+v.theirs)*4+v.points+v.cpu;
        if(v.round<0 || v.round>1000000) return;
        *this=v;
    }
};
}
