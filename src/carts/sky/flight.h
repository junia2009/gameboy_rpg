#pragma once
#include "../../core/input.h"
#include <vector>
#include <array>
#include <cstdint>
#include <algorithm>
#include <cmath>

namespace uri::sky {
struct Dot { float x,y,u,v; bool grazed=false; };
struct Shot : Dot { int damage; };
enum Mod { Wide, Cannon, Hull };
struct Spark : Dot { int life; };
struct Enemy {
    float x,y,home;
    int type,hp,age=0,flash=0;
};
enum Phase { Flying, Victory, Lost, Complete };
struct Flight {
    int stage=0, tick=0, hp=5, charge=0, score=0, combo=0, streak=0;
    int inv=0, blast=0, cooldown=0, shake=0, kills=0;
    float x=120,y=232;
    bool focus=false, hit=false, destroyed=false, fired=false, near=false;
    Phase phase=Flying;
    std::vector<Enemy> foes;
    std::vector<Dot> bullets;
    std::vector<Shot> shots;
    std::vector<Spark> sparks;
    static constexpr int alarm=2040, arrival=2160;
    struct Item { float x,y; Mod kind; };
    std::vector<Item> items;
    std::array<Mod,3> slots{};
    int used=0, notice=0;
    bool picked=false;
    uint32_t rng=1;
    int count(Mod kind) const {
        return std::count(slots.begin(),slots.begin()+used,kind);
    }
    int maxHp() const { return 5+2*count(Hull); }
    // One independent roll per wave window. A missed drop is never replaced.
    static constexpr int offers=5;
    int rolled=0;
    Mod roll() {
        rng=rng*1664525u+1013904223u;
        return Mod((uint64_t(rng)*3)>>32);
    }
    void supply() {
        if(used==3 || rolled==offers || tick!=110+rolled*385) return;
        Mod kind=roll();
        ++rolled;
        float a=35+float((rng>>8)%171);
        items.push_back({a,26,kind});
    }
    void collect() {
        picked=false;
        if(notice) --notice;
        for(auto& p:items) {
            p.y+=1.2f;
            if(used<3 && std::abs(p.x-x)<13 && std::abs(p.y-y)<13) {
                slots[used++]=p.kind;
                if(p.kind==Hull) hp+=2;
                inv=std::max(inv,60);
                picked=true; notice=64; p.y=320;
                explode(x,y,16);
            }
        }
        std::erase_if(items,[](auto& p){return p.y>290;});
    }
    void fire() {
        int cannon=count(Cannon);
        shots.push_back({{x,y-7,0,-7},1+2*cannon});
        // Each pair fires every other volley. Focus narrows the spread.
        int wide=count(Wide);
        if((volleys++%2)==0) for(int i=1;i<=wide;i++) {
            float spread=focus?.16f*i:1.1f*i;
            for(int side:{-1,1})
                shots.push_back({{x+side*(3.f+i),y-3,side*spread,-6.5f},1});
        }
        cooldown=6+cannon; fired=true;
    }
    int volleys=0;
    int armor() const { return 150+stage*65; }
    void add(int n) { charge=std::min(100,charge+n); }
    void explode(float a,float b,int n) {
        for(int i=0;i<n;i++) {
            float angle=i*2.4f+tick, speed=0.6f+(i%8)*0.46f;
            sparks.push_back({{a,b,speed*std::cos(angle),speed*std::sin(angle)},10+i%17});
        }
    }
    void damage() {
        if(inv) return;
        hit=true; shake=9; inv=112; combo=0;
        add(25+10*count(Hull)); explode(x,y,24);
        if(--hp==0) phase=Lost;
    }
    void pattern(Enemy& e) {
        int n=e.age;
        if(e.type==3) {
            e.y=std::min(65.f,e.y+1.3f);
            e.x=120+66*std::sin(n*.022f);
        } else {
            e.y+=e.type==2?0.88f:e.type==1?1.45f:1.92f;
            e.x=e.home+(e.type==1?37:12)*std::sin(n*.045f+e.home*.05f);
        }
        if(e.y<30 || (e.type!=3 && e.y>y-18)) return;
        float aim=std::atan2(x-e.x,y-e.y);
        auto fan=[&](float dir,int count,float gap,float speed){
            for(int i=-count;i<=count;i++) {
                float a=dir+gap*i;
                bullets.push_back({e.x,e.y+6,speed*std::sin(a),speed*std::cos(a)});
            }
        };
        if(e.type<3) {
            if(stage==0 && (tick<1050 && e.type==0)) return;
            if(n==48 || (e.type==2 && n==115)) fan(aim,e.type==2?1:0,.34f,1.56f+stage*.24f);
            return;
        }
        if(n<85) return;
        bool angry=e.hp<armor()/2;
        if(n%(angry?43:58)==0) fan(aim,stage+1,.24f,2.05f);
        if(stage==0 && n%84==0) fan(0,5,.245f,1.5f);
        if(stage==1 && n%13==0) fan(1.13f*std::sin(n*.041f),1,.52f,1.66f);
        if(stage==2 && n%34==0) fan(n*.043f,8,.37f,1.52f);
    }
    void wave() {
        if(tick==arrival) foes.push_back({120,-32,120,3,armor()});
        if(tick>=1920) return;
        int wave=tick/160, offset=tick%160;
        if(offset%14 || offset>56) return;
        int i=offset/14;
        float a=(wave%3==0?120+(i%2?1:-1)*((i+1)/2)*38:
                wave%3==1?44+i*34:196-i*34);
        int type=(wave%4==3 && i==2)?2:(wave+stage)%2;
        foes.push_back({a,-8,a,type,type==2?13:type==1?(stage==0?3:4):2});
    }
    void step(const Input& in) {
        if(phase!=Flying) return;
        tick++; hit=destroyed=fired=near=false;
        if(inv) --inv;
        if(blast) --blast;
        if(shake) --shake;
        if(streak && !--streak) combo=0;
        for(auto& p:sparks) { p.x+=p.u; p.y+=p.v; --p.life; }
        std::erase_if(sparks,[](auto& p){return !p.life;});
        focus=in.held(kA);
        int dx=in.held(kRight)-in.held(kLeft),dy=in.held(kDown)-in.held(kUp);
        float speed=(focus?1.45f:3.25f)*(dx&&dy?.7071f:1.f);
        x=std::clamp(x+dx*speed,11.f,229.f);
        y=std::clamp(y+dy*speed,50.f,263.f);
        supply();
        collect();
        if(cooldown==0) fire();
        --cooldown;
        wave();
        if(in.pressed(kB) && charge==100) {
            charge=0; blast=34; shake=6; inv=std::max(inv,62);
            for(auto& b:bullets) { score+=50; explode(b.x,b.y,3); }
            bullets.clear();
        }
        for(auto& p:shots) { p.x+=p.u; p.y+=p.v; }
        for(auto& e:foes) {
            ++e.age;
            if(e.flash) --e.flash;
            pattern(e);
            bool boss=e.type==3;
            int w=boss?32:e.type==2?15:9, h=boss?17:9;
            if(blast==34) e.hp-=boss?42:20;
            for(auto& p:shots) {
                if(p.y<16 || std::abs(p.x-e.x)>w+2 || std::abs(p.y-e.y)>h+4) continue;
                e.hp-=p.damage; e.flash=3; explode(p.x,p.y,2); p.y=-100;
            }
            if(e.hp<=0) {
                destroyed=true; ++kills; streak=114; combo=std::min(10,combo+1);
                score+=(boss?2500:e.type==2?350:100)*combo;
                add(boss?50:4); explode(e.x,e.y,boss?86:21);
                if(boss) { phase=stage==2?Complete:Victory; bullets.clear(); }
            } else if(std::abs(x-e.x)<w && std::abs(y-e.y)<h) damage();
        }
        std::erase_if(foes,[](auto& e){return e.hp<=0 || e.y>304;});
        std::erase_if(shots,[](auto& p){return p.y<16 || p.x<0 || p.x>240;});
        for(auto& b:bullets) {
            b.x+=b.u; b.y+=b.v;
            float d=(b.x-x)*(b.x-x)+(b.y-y)*(b.y-y);
            if(d<30) { damage(); b.y=400; }
            else if(!b.grazed && !inv && d<225) {
                b.grazed=near=true; add(6); score+=75; explode(b.x,b.y,4);
            }
        }
        std::erase_if(bullets,[](auto& b){return b.y>300 || b.y<14 || b.x<-8 || b.x>248;});
    }
    void next(int remove=-1) {
        Flight f;
        f.stage=stage+1; f.score=score; f.charge=charge; f.rng=rng;
        for(int i=0;i<used;i++) if(i!=remove) f.slots[f.used++]=slots[i];
        f.hp=std::min(f.maxHp(),hp+2);
        *this=std::move(f);
    }
};
}
