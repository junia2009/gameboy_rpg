#pragma once
#include <algorithm>
#include <cmath>

namespace uri::abyss {
struct Grotto {
    int x,y,gap;
    const char* name;
};
inline constexpr Grotto caves[]={
    {534,210,90,"あおの ゆりかご"},
    {66,1000,178,"こだまの かいろう"},
    {534,2010,116,"ほのおの さいだん"}
};
struct Behavior {
    const char *name,*action,*detail;
};
inline constexpr Behavior scenes[]={
    {"ひかりの ふか","けして じっと まつ","たまごの あかりが こに うつった。"},
    {"むれの たて","けしたまま サメを まつ","ちいさな さかなが いっせいに にげた。"},
    {"こだまの きゅうあい","L で よびかける","ふたつの うたが かさなった。"},
    {"おやこの たび","ひかりを つけてから けす","おやの ひかりを おって こが およぐ。"},
    {"ふんしゅつの しゅんかん","あかい けむりを まつ","ねっすいから いのちが ふきだした。"},
    {"ほしの さんらん","けして L で うたう","うみの そこに ほしが うまれた。"}
};
inline constexpr int behaviorCount=sizeof(scenes)/sizeof(Behavior);
struct Cavern {
    int recorded=0, id=-1, x=34,y=138, time=0, still=0, event=0, focus=0, flash=0;
    bool right=true, lit=false;
    static int mouth(int px,int depth) {
        for(int i=0;i<3;++i)
            if(std::abs(px-caves[i].x)<=34 && std::abs(depth-caves[i].y)<=32) return i;
        return -1;
    }
    static int school(int depth) {
        for(int i=0;i<3;++i) if(std::abs(depth-caves[i].y)<48) return i;
        return -1;
    }
    int subject() const { return 2*id+(x>230); }
    int anchor() const { return x>230?368:128; }
    int camera() const { return std::clamp(x-120,0,220); }
    bool close() const { return std::abs(x-anchor())<=57 && std::abs(y-142)<=52; }
    bool wall(int u,int v) const { return std::abs(u-230)<26 && std::abs(v-caves[id].gap)>23; }
    bool live() const {
        if(!close()) return false;
        switch(subject()) {
            case 0: return still>=60;
            case 1: return still>=12 && time%210>=88 && time%210<=175;
            case 4: return time%180>=85;
            default:return event>0;
        }
    }
    bool step(int dx,int dy,bool light,bool ping,bool hold,int& notes) {
        ++time;
        if(flash) --flash;
        if(event) --event;
        if(dx) right=dx>0;
        if(!wall(x+2*dx,y)) x=std::clamp(x+2*dx,20,440);
        if(!wall(x,y+2*dy)) y=std::clamp(y+2*dy,67,202);
        if(!close()) { still=event=focus=0; lit=false; return false; }
        still=light || dx || dy ? 0:still+1;
        int n=subject();
        if(n==2 && ping) event=168;
        if(n==3) {
            if(light) lit=true;
            else if(lit) { lit=false; event=168; }
        }
        if(n==5) {
            if(light) event=0;
            else if(ping) event=175;
        }
        if(!live() || !hold || (notes&(1<<n))) { focus=0; return false; }
        if(++focus<26) return false;
        recorded=n; notes|=1<<n;
        focus=0; flash=72;
        return true;
    }
};
}
