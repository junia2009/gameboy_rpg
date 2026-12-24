#pragma once
#include "../../core/input.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace uri::party {
enum Game { Sumo, Harvest, Smash, Storm, King, Goal, Count };
constexpr const char* names[]={"ぶっとびずもう","どんぐりラッシュ","タルおとし","いがぐりあらし","おうさまのいす","こおりホッケー"};
constexpr const char* tips[]={"ライバルを ぜんいん おとせ！","どんぐりを 10こ あつめよう","タルを 5こ そとへ はじこう","あかい まとから にげよう！","まんなかに 10びょう いよう","しろい たまを みぎの ゴールへ"};
constexpr const char* hints[]={"★を とると つぎの A が つよい","おちると じかんを ロス！","タルどうしも ぶつかるよ","ちゃくちで ふっとばされるよ","あいてを おとすと すこし らく","3ゴールで クリア！ B で とまる"};
constexpr int limits[]={24,20,20,20,25,30};
struct Random {
    uint32_t seed=78591;
    int pick(int n) {
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return int(seed%unsigned(n));
    }
    void draw(int* list) {
        for(int i=0;i<Count;++i) list[i]=i;
        for(int i=0;i<3;++i) std::swap(list[i],list[i+pick(Count-i)]);
    }
};
struct V {
    float x=0,y=0;
    V operator+(V o) const {return {x+o.x,y+o.y};}
    V operator-(V o) const {return {x-o.x,y-o.y};}
    V operator*(float a) const {return {x*a,y*a};}
    float dot(V o) const {return x*o.x+y*o.y;}
    float len() const {return std::sqrt(dot(*this));}
    V unit() const {float l=len();return l>.001f?*this*(1/l):V{1,0};}
    V cap(float m) const {return len()>m?unit()*m:*this;}
};
inline V radial(float angle,float r) {return {r*std::cos(angle),r*std::sin(angle)};}
struct Body {
    V p,v,face{0,-1};
    int dash=0,cool=0,stun=0,out=0,warn=0;
};
struct Hazard { V p; int timer=0; };
enum Effect {Quiet, Rush, Hit, Splash, Collect, Warning};
struct Round {
    Game game=Sumo;
    Body b[6]{};
    Hazard rain[5]{};
    V nut,spark;
    V splashes[6]{};
    int foam[6]{};
    int count=1,frame=0,score=0,progress=0,flash=0,freeze=0;
    float radius=98;
    bool done=false;
    int boost=-1;
    bool starReady() const {return game==Sumo && frame>=180 && boost==-1;}
    Effect effect=Quiet;
    int limit() const {return limits[game]*60;}
    void place(Random& r) {
        for(int tries=0;tries<20;++tries) {
            nut=radial(r.pick(628)*.01f,28+r.pick(56));
            if((nut-b[0].p).len()>69) break;
        }
    }
    void begin(Game g,Random& r) {
        *this=Round{};
        game=g;
        count=g==Sumo?4:g==Smash?6:g==King?3:g==Goal?2:1;
        if(g==Sumo || g==King) {
            for(int i=0;i<count;i++) {
                b[i].p=radial(1.570796f+6.283185f*i/count,59);
                b[i].face=(V{}-b[i].p).unit();
                b[i].cool=i?145+i*17+r.pick(45):0;
            }
        }
        if(g==Harvest) place(r);
        if(g==Sumo) nut=radial(r.pick(628)*.01f,22);
        if(g==Smash) for(int i=1;i<6;i++) b[i].p=radial(i*1.256637f,53);
        if(g==Goal) {b[0].p={-55,0}; b[0].face={1,0};}
    }
    void burst(V p,Effect e) {spark=p;flash=10;effect=e;}
    void propel(int id,V dir,bool dash,bool brake) {
        Body& a=b[id];
        bool cpu=id!=0;
        if(a.cool) --a.cool;
        if(a.stun) {--a.stun; a.v=a.v*.94f;}
        else if(a.dash) {--a.dash; a.v=a.v*.95f;}
        else {
            if(dir.len()>.01f) a.face=dir.unit();
            if(dash && !a.cool) {
                a.dash=7; a.cool=cpu?90:43;
                bool powered=boost==id;
                a.v=a.face*(powered?7.8f:cpu?4.0f:6.1f);
                if(powered) boost=-2;
                if(!cpu) effect=Rush;
            } else if(brake) a.v=a.v*.47f;
            else {
                float drag=game==Goal?.95f:.84f;
                a.v=a.v*drag+dir*(cpu?.20f:game==Goal?.135f:.40f);
            }
        }
    }
    void rival(int i) {
        auto& a=b[i];
        V target=game==King?V{}:b[0].p;
        if(game==Sumo) {
            float best=(target-a.p).len();
            for(int j=1;j<count;j++) if(j!=i && !b[j].out) {
                float dist=(b[j].p-a.p).len();
                if(dist+(frame<180?-15:6)<best) {best=dist;target=b[j].p;}
            }
        } else if(b[0].p.len()<40) target=b[0].p;
        V toward=target-a.p;
        bool go=false;
        if(a.warn) {
            go=!--a.warn;
            toward=a.face;
        } else if(!a.cool && !a.stun && toward.len()<61 && toward.len()>7 &&
                  (a.p+toward.unit()*34).len()<radius-6) {
            a.warn=17;
            a.face=toward.unit();
        }
        V dir=a.warn?V{}:toward.unit();
        if(!go && !a.warn && a.p.len()>radius-17) dir=(V{}-a.p).unit();
        propel(i,dir,go,false);
    }
    void collide(int i,int j) {
        auto& a=b[i]; auto& z=b[j];
        V d=z.p-a.p;
        float dist=d.len();
        if(dist>=24) return;
        V n=d.unit();
        a.p=a.p-n*((24-dist)*.5f);
        z.p=z.p+n*((24-dist)*.5f);
        float closing=(a.v-z.v).dot(n);
        if(closing<=0) return;
        float force=closing*.90f;
        bool punch=a.dash && !z.dash,back=z.dash && !a.dash;
        a.v=a.v-n*(force*(punch?.71f:back?1.32f:1.f));
        z.v=z.v+n*(force*(back?.71f:punch?1.32f:1.f));
        if(closing>1.35f) {
            a.stun=punch?3:12; z.stun=back?3:12;
            a.warn=z.warn=a.dash=z.dash=0;
            burst(a.p+n*12,Hit);
            if(!i && (punch || back)) freeze=3;
        }
    }
    void weather(Random& r) {
        if(frame%(frame<400?51:frame<800?36:25)==1) {
            for(auto& h:rain) if(!h.timer) {
                h.p=(b[0].p+b[0].v*9+radial(r.pick(628)*.01f,r.pick(15))).cap(80);
                h.timer=52; effect=Warning; break;
            }
        }
        for(auto& h:rain) if(h.timer && !--h.timer) {
            V d=b[0].p-h.p;
            if(d.len()<31) {
                b[0].v=d.unit()*7; b[0].stun=17; b[0].dash=0;
            }
            burst(h.p,Hit);
        }
    }
    void animate() {
        if(flash) --flash;
        for(int& f:foam) if(f) --f;
    }
    void tick(const Input& in,Random& r) {
        if(done) return;
        effect=Quiet;
        if(freeze) {--freeze;return;}
        ++frame;
        animate();
        if(game==Sumo) radius=98-65.f*frame/limit();
        if(game==Storm) {radius=98-32.f*frame/limit();weather(r);}
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            if(a.out) {
                if((game==King || game==Harvest || game==Goal) && !--a.out) {
                    a=Body{};
                    a.p=i?V{i==1?-60.f:60.f,-36}:game==Goal?V{-56,0}:V{0,57};
                    if(game==Goal) {a.face={1,0}; if(i) a.p={0,float(r.pick(55)-27)};}
                }
                continue;
            }
            if(!i) {
                V dir{float(in.held(kRight)-in.held(kLeft)),float(in.held(kDown)-in.held(kUp))};
                propel(i,dir.cap(1),in.pressed(kA),in.held(kB));
            } else if(game==Smash || game==Goal) a.v=a.v*(game==Goal?.987f:.97f);
            else if(frame>38) rival(i);
            a.v=a.v.cap(8);
            a.p=a.p+a.v;
        }
        for(int i=0;i<count;i++) for(int j=i+1;j<count;j++)
            if(!b[i].out && !b[j].out) collide(i,j);
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            if(a.out || a.p.len()<=radius) continue;
            if(!i && game==Sumo && frame<175) {
                a.v=a.p.unit()*-2.8f; a.p=a.p.unit()*radius;
                burst(a.p,Hit);continue;
            }
            if(game==Goal && i) {
                if(a.p.x>0 && std::abs(a.p.y)<32) {
                    ++progress; burst(a.p,Collect);
                    a={}; a.out=30;
                } else {
                    V n=a.p.unit();
                    a.p=n*radius; a.v=a.v-n*(1.9f*a.v.dot(n));
                }
                continue;
            }
            if(i==boost) boost=-1;
            a.out=45; splashes[i]=a.p; foam[i]=26; burst(a.p,Splash);
            if(!i && (game==Sumo || game==Smash || game==Storm)) done=true;
            if(i && (game==Sumo || game==Smash)) ++progress;
        }
        if(starReady()) for(int i=0;i<count;i++) {
            if(!b[i].out && (b[i].p-nut).len()<19) {
                boost=i; b[i].cool=0; burst(nut,Collect); break;
            }
        }
        if(game==Harvest && !b[0].out && (b[0].p-nut).len()<21) {
            ++progress; burst(nut,Collect); place(r);
        }
        if(game==King && !b[0].out && b[0].p.len()<30) ++progress;
        switch(game) {
            case Sumo: score=progress==3 && !b[0].out?100:std::min(90,progress*30);break;
            case Smash: score=progress*20;break;
            case Harvest: score=progress*10;break;
            case Storm: score=frame*100/limit();break;
            case King: score=progress/6;break;
            case Goal: score=progress==3?100:progress*33;break;
            default:break;
        }
        done=done || score>=100 || frame>=limit();
    }
};
}
