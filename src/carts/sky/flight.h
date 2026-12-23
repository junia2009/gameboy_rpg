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
struct Burst {
    const char *code,*name,*effect;
    int bonus=0, heal=0, guard=62, refund=0;
    int rapid=0, wing=0, main=0, sweep=0;
};
inline constexpr Burst bursts[]={
    {.code="---",.name="BREAK",.effect="たまけし"},
    {.code="WWW",.name="STORM",.effect="2びょう そくしゃ",.rapid=120},
    {.code="WWC",.name="FANG",.effect="2びょう はね+2",.wing=120},
    {.code="WWH",.name="GALE",.effect="2びょう たまけし",.sweep=120},
    {.code="WCC",.name="LANCE",.effect="2びょう しゅほう+3",.main=120},
    {.code="WCH",.name="NOVA",.effect="HP+1 ゲージ+20",.heal=1,.refund=20},
    {.code="WHH",.name="AEGIS",.effect="3びょう むてき",.guard=180},
    {.code="CCC",.name="METEOR",.effect="ボスに +38",.bonus=38},
    {.code="CCH",.name="FORGE",.effect="ボス+22 むてき2びょう",.bonus=22,.guard=120},
    {.code="CHH",.name="EMBER",.effect="ボス+15 HP+1",.bonus=15,.heal=1},
    {.code="HHH",.name="LIFE",.effect="HP+3",.heal=3}
};
struct Spark : Dot { int life; };
enum Special { Dive=4, Cross, Mine, Ace };
struct Enemy {
    float x,y,home;
    int type,hp,age=0,flash=0;
};
enum Phase { Flying, Victory, Lost, Complete };
struct Sector { const char *name,*boss; int armor,width; float drift; };
inline constexpr Sector sectors[]={
    {"01 BLUE REEF","MANTA",150,32,.022f},
    {"02 IRON DUSK","GOLIATH",215,32,.022f},
    {"03 ZERO ORBIT","GEMINI",280,32,.022f},
    {"04 FROST SPIRE","FENRIR",300,40,.018f},
    {"05 MAGMA RIFT","VULCAN",325,43,.024f},
    {"06 JADE RUINS","ORACLE",345,38,.019f},
    {"07 ION STORM","RAIJIN",360,42,.028f},
    {"08 NEON GRID","BASTION",390,50,.015f},
    {"09 BLACK TIDE","KRAKEN",410,45,.021f},
    {"10 SOLAR CROWN","HELIOS",480,48,.020f}
};
inline constexpr int finale=std::size(sectors)-1;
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
    const Burst& burst(int extra=-1) const {
        if(used+(extra>=0)!=3) return bursts[0];
        int w=count(Wide)+(extra==Wide), c=count(Cannon)+(extra==Cannon);
        // Each row groups recipes by decreasing number of wide, then cannon modules.
        int h=3-w-c;
        return bursts[1+(3-w)*(4-w)/2+h];
    }
    int rapid=0,wing=0,mainBoost=0,sweep=0;
    int laser=0, counter=0, repaired=0;
    static constexpr int laserRadius=8;
    static constexpr int hitRadius=4;
    float lockX=0;
    static constexpr int warn=60, beam=22;
    bool lasing() const { return laser>0 && laser<=beam; }
    void activate() {
        const auto& b=burst();
        charge=b.refund; blast=34; shake=6;
        hp=std::min(maxHp(),hp+b.heal);
        inv=std::max(inv,b.guard);
        rapid=b.rapid; wing=b.wing; mainBoost=b.main; sweep=b.sweep;
        if(lasing()) { counter=48; score+=2000; }
        laser=0;
        for(auto& p:bullets) { score+=50; explode(p.x,p.y,3); }
        bullets.clear();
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
        shots.push_back({{x,y-7,0,-7},1+2*cannon+(mainBoost?3:0)});
        // Each pair fires every other volley. Focus narrows the spread.
        int wide=count(Wide);
        if((volleys++%2)==0) for(int i=1;i<=wide;i++) {
            float spread=focus?.16f*i:1.1f*i;
            for(int side:{-1,1})
                shots.push_back({{x+side*(3.f+i),y-3,side*spread,-6.5f},wing?3:1});
        }
        cooldown=rapid?3:6+cannon; fired=true;
    }
    int volleys=0;
    int armor() const { return sectors[stage].armor; }
    void add(int n) { charge=std::min(100,charge+n); }
    void explode(float a,float b,int n) {
        for(int i=0;i<n;i++) {
            float angle=i*2.4f+tick, speed=0.6f+(i%8)*0.46f;
            sparks.push_back({{a,b,speed*std::cos(angle),speed*std::sin(angle)},10+i%17});
        }
    }
    void damage() {
        if(inv) return;
        hit=true; shake=9; inv=124; combo=0;
        add(25+10*count(Hull)); explode(x,y,24);
        if(--hp==0) phase=Lost;
    }
    // Keep the route independent from the item stream and the number of pickups.
    uint32_t route=0;
    std::array<int,4> raids{Dive,Cross,Mine,Ace};
    int aceBonus=0;
    int threat() const { return std::min(3,stage); }
    int aceHp() const { return 22+threat()*6; }
    void plan() {
        if(!route) route=rng^0x73d2e541u;
        auto draw=[&](int limit) {
            route=route*1664525u+1013904223u;
            return int((uint64_t(route)*limit)>>32);
        };
        for(int i=2;i>0;--i) std::swap(raids[i],raids[draw(i+1)]);
    }
    static constexpr std::array<int,4> starts{320,800,1280,1600};
    int upcoming() const {
        for(int i=0;i<4;i++)
            if(tick>=starts[i]-85 && tick<starts[i]) return raids[i];
        return 0;
    }
    void special(Enemy& e) {
        int n=e.age;
        float side=e.home<120?1.f:-1.f;
        if(e.type==Dive) {
            if(n<=40) e.y+=1.8f;
            else if(n<=80) e.x+=std::clamp(x-e.x,-1.6f,1.6f);
            else if(n>112) e.y+=4.5f+threat()*.35f;
        } else if(e.type==Cross) {
            e.x+=side*2.25f;
            e.y+=.53f;
            if(n==43 || n==81) bullets.push_back({e.x,e.y,0,2.25f+threat()*.25f});
            if(n>=126) e.y=320;
        } else if(e.type==Mine) {
            if(n<=56) e.y+=1.94f;
            if(n==127) {
                int rays=8+2*threat();
                for(int i=0;i<rays;i++) {
                    float a=(i+.5f)*6.283185f/rays;
                    bullets.push_back({e.x,e.y,1.58f*std::sin(a),1.58f*std::cos(a)});
                }
                explode(e.x,e.y,12);
                e.y=320;
            }
        } else {
            e.x=120+side*83*std::sin(n*.032f);
            e.y=std::min(79.f,e.y+1.65f);
            if(n>205) e.y=79+(n-205)*3.6f;
            if(n==80 || n==158) {
                float aim=std::atan2(x-e.x,y-e.y);
                for(int i=-1;i<=1;i++) bullets.push_back({e.x,e.y,2*std::sin(aim+.28f*i),2*std::cos(aim+.28f*i)});
            }
        }
    }
    void pattern(Enemy& e) {
        if(e.type>=Dive) { special(e); return; }
        int n=e.age;
        if(e.type==3) {
            e.y=std::min(65.f,e.y+1.3f);
            if(stage>=3 && n>76) e.y=65+13*std::sin((n-76)*.033f);
            e.x=120+66*std::sin(n*sectors[stage].drift);
        } else {
            e.y+=e.type==2?0.88f:e.type==1?1.45f:1.92f;
            e.x=e.home+(e.type==1?37:12)*std::sin(n*.045f+e.home*.05f);
        }
        if(e.y<30 || (e.type!=3 && e.y>y-42)) return;
        float aim=std::atan2(x-e.x,y-e.y);
        auto fan=[&](float dir,int count,float gap,float speed){
            for(int i=-count;i<=count;i++) {
                float a=dir+gap*i;
                bullets.push_back({e.x,e.y+6,speed*std::sin(a),speed*std::cos(a)});
            }
        };
        if(e.type<3) {
            if(stage==0 && (tick<1050 && e.type==0)) return;
            if(n==48 || (e.type==2 && stage>=2 && n==115)) fan(aim,e.type==2?1:0,.34f,1.42f+threat()*.18f);
            return;
        }
        if(n<85) return;
        if(n%210==118 && !blast) {
            lockX=x;
            laser=warn+beam;
            // Leave room for a sidestep when the warning appears.
            std::erase_if(bullets,[&](const Dot& b){
                return std::abs(b.x-lockX)<32 && std::abs(b.y-y)<38;
            });
        }
        // Stop laying new patterns while the laser is charging or firing.
        if(laser) return;
        bool angry=e.hp<armor()/2;
        if(stage>=3) {
            if(n%(angry?68:94)==0) fan(aim,1,.26f,2.1f);
            auto curtain=[&](int gap) {
                for(int i=0;i<11;i++) if(i%2==0 && std::abs(i-gap)>1)
                    bullets.push_back({10.f+22*i,28,0,1.68f});
            };
            auto twin=[&](float vx,float vy) {
                for(int d:{-1,1}) bullets.push_back({e.x+d*32,e.y+8,d*vx,vy});
            };
            switch(stage) {
                case 3: if(n%86==0) curtain(1+(n/86*3)%9); break;
                case 4: if(n%64<18 && n%6==0) twin((n%64)*.09f-1.2f,2.26f); break;
                case 5: if(n%45==0) {
                    fan(.67f,2,.22f,1.6f); fan(-.67f,2,.22f,1.6f);
                } break;
                case 6: if(n%70<28 && n%7==0) fan(aim,0,0,2.92f); break;
                case 7: if(n%100==0) curtain(5);
                        if(n%44==0) twin(-.53f,1.86f);
                        break;
                case 8: if(n%26==0) {
                    fan(.99f*std::sin(n*.041f),1,.32f,1.8f);
                    twin(.87f*std::cos(n*.041f),1.62f);
                } break;
                case finale:
                    if(!angry && n%42==0) fan(.025f*n,5,.5712f,1.69f);
                    if(angry && n%100==0) curtain(1+(n/100*5)%9);
                    if(angry && n%29==0) fan(.87f*std::sin(.05f*n),2,.32f,2.03f);
                    break;
            }
            return;
        }
        if(n%(angry?58:76)==0) fan(aim,stage==0?0:1,.32f,1.86f);
        if(stage==0 && n%84==0) fan(0,3,.31f,1.5f);
        if(stage==1 && n%21==0) fan(.86f*std::sin(n*.041f),1,.52f,1.66f);
        if(stage==2 && n%49==0) fan(n*.043f,5,.5712f,1.52f);
    }
    void wave() {
        if(tick==1) plan();
        if(tick==alarm) {
            // Stop stragglers crossing the warning and make the boss entrance safe.
            foes.clear();
            bullets.clear();
            int before=hp;
            hp=std::max(hp,3);
            repaired=hp-before;
        }
        if(tick==arrival) foes.push_back({120,-32,120,3,armor()});
        if(tick>=1920) return;
        int wave=tick/160, offset=tick%160;
        if(offset%14 || offset>56) return;
        int i=offset/14;
        for(int j=0;j<4;j++) if(wave*160==starts[j]) {
            int kind=raids[j];
            if(i==0 || (kind!=Ace && i==2)) {
                bool left=(i==0)!=bool((route>>j)&1);
                float home=left?48.f:192.f;
                int life=kind==Ace?aceHp():kind==Mine?6:4;
                if(kind==Cross) foes.push_back({left?-12.f:252.f,i==0?39.f:78.f,home,kind,life});
                else foes.push_back({home,-8,home,kind,life});
            } else {
                float pos=26+47*i;
                foes.push_back({pos,-8,pos,0,2});
            }
            return;
        }
        float a=(wave%3==0?120+(i%2?1:-1)*((i+1)/2)*38:
                wave%3==1?44+i*34:196-i*34);
        if(stage>=3) {
            if(stage%3==0) a=120+(i-2)*39;
            if(stage%3==1) a=wave%2?32+i*42:208-i*42;
            if(stage%3==2) a=120+(i%2?1:-1)*(88-i*18);
        }
        int type=(wave%4==3 && i==2)?2:(wave+stage)%2;
        foes.push_back({a,-8,a,type,type==2?13:type==1?(stage==0?3:4):2});
    }
    void step(const Input& in) {
        if(phase!=Flying) return;
        tick++; hit=destroyed=fired=near=false;
        for(int* timer:{&rapid,&wing,&mainBoost,&sweep,&counter,&aceBonus})
            if(*timer) --*timer;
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
        if(in.pressed(kB) && charge==100) activate();
        if(laser) --laser;
        for(auto& p:shots) { p.x+=p.u; p.y+=p.v; }
        for(auto& e:foes) {
            ++e.age;
            if(e.flash) --e.flash;
            pattern(e);
            if(e.y>304) continue;
            bool boss=e.type==3;
            int w=boss?sectors[stage].width:(e.type==2 || e.type==Ace)?15:9, h=boss?17:9;
            if(blast==34) e.hp-=boss?42+burst().bonus+(counter==48?20:0):20;
            for(auto& p:shots) {
                if(p.y<16 || std::abs(p.x-e.x)>w+2 || std::abs(p.y-e.y)>h+4) continue;
                e.hp-=p.damage; e.flash=3; explode(p.x,p.y,2); p.y=-100;
            }
            if(e.hp<=0) {
                destroyed=true; ++kills; streak=114; combo=std::min(10,combo+1);
                score+=(boss?2500:e.type==2?350:100)*combo;
                if(e.type==Ace) { score+=3000; add(30); aceBonus=80; }
                add(boss?50:4); explode(e.x,e.y,boss?86:21);
                if(boss) { phase=stage==finale?Complete:Victory; bullets.clear(); laser=0; }
            } else if(std::abs(x-e.x)<w-2 && std::abs(y-e.y)<h-2) damage();
        }
        std::erase_if(foes,[](auto& e){return e.hp<=0 || e.y>304;});
        std::erase_if(shots,[](auto& p){return p.y<16 || p.x<0 || p.x>240;});
        if(lasing() && std::abs(x-lockX)<laserRadius) damage();
        if(sweep) {
            for(auto& b:bullets) explode(b.x,b.y,3);
            bullets.clear();
        }
        for(auto& b:bullets) {
            b.x+=b.u; b.y+=b.v;
            float d=(b.x-x)*(b.x-x)+(b.y-y)*(b.y-y);
            if(d<hitRadius*hitRadius) { damage(); b.y=400; }
            else if(!b.grazed && !inv && d<225) {
                b.grazed=near=true; add(6); score+=75; explode(b.x,b.y,4);
            }
        }
        std::erase_if(bullets,[](auto& b){return b.y>300 || b.y<14 || b.x<-8 || b.x>248;});
    }
    void next(int remove=-1) {
        Flight f;
        f.stage=stage+1; f.score=score; f.charge=charge; f.rng=rng; f.route=route;
        for(int i=0;i<used;i++) if(i!=remove) f.slots[f.used++]=slots[i];
        f.hp=std::min(f.maxHp(),hp+3);
        *this=std::move(f);
    }
};
}
