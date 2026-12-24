#pragma once
#include "sumo.h"
#include "roll.h"
#include "island.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace uri::party {
enum Game { Sumo, Harvest, Smash, Storm, King, Goal, Rolling, Count };
constexpr const char* names[]={"うりぼうずもう","どんぐりラッシュ","タルおとし","いがぐりあらし","おうさまのいす","こおりホッケー","ころころずもう"};
constexpr const char* tips[]={"どひょうの そとに おしだせ！","どんぐりを 10こ あつめよう","タルを 5こ そとへ はじこう","あかい まとから にげよう！","まんなかに 10びょう いよう","しろい たまを みぎの ゴールへ","3びきを おとせ！ ひびに ちゅうい"};
constexpr const char* hints[]={"3ばん しょうぶ！ ちゅうおうが ゆうり","おちると じかんを ロス！","タルどうしも ぶつかるよ","ちゃくちで ふっとばされるよ","あいてを おとすと すこし らく","3ゴールで クリア！ B で とまる","ぶつかる ちょくぜん B で はじく"};
constexpr int limits[]={24,20,20,20,25,30,24};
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
    Roll roll;
    V p,v,face{0,-1};
    int dash=0,cool=0,stun=0,out=0,warn=0;
};
struct Hazard { V p; int timer=0; };
enum Effect {Quiet, Rush, Hit, Splash, Collect, Warning};
struct Round {
    Game game=Sumo;
    Bout bout;
    Island island;
    Body b[6]{};
    Hazard rain[5]{};
    V nut,spark;
    V splashes[6]{};
    int foam[6]{};
    int count=1,frame=0,score=0,progress=0,flash=0,freeze=0;
    float radius=98;
    bool done=false;

    int impact=0,guard=0,guardWait=0;
    bool pigBody(int i) const {return !i || game==Rolling || game==King;}
    int size(int i) const {return pigBody(i)?Roll::radius:12;}
    V contact;
    int buffered=0;
    V queuedDir;
    static constexpr int recovery=30;

    Effect effect=Quiet;
    int limit() const {return game==Sumo?4500:limits[game]*60;}
    void place(Random& r) {
        for(int tries=0;tries<20;++tries) {
            nut=radial(r.pick(628)*.01f,28+r.pick(56));
            if((nut-b[0].p).len()>69) break;
        }
    }
    void begin(Game g,Random& r) {
        *this=Round{};
        game=g;
        if(g==Sumo) {bout.style=r.pick(44);bout.reset();return;}
        if(g==Rolling) {
            island.plan(r);
            radius=Island::outer;
        }
        count=g==Rolling?4:g==Smash?6:g==King?3:g==Goal?2:1;
        if(g==King || g==Rolling) {
            for(int i=0;i<count;i++) {
                b[i].p=radial(1.570796f+6.283185f*i/count,g==Rolling?68:59);
                b[i].face=(V{}-b[i].p).unit();
                b[i].cool=i?(g==Rolling?62:145)+i*17+r.pick(45):0;
            }
        }
        if(g==Harvest) place(r);

        if(g==Smash) for(int i=1;i<6;i++) b[i].p=radial(i*1.256637f,53);
        if(g==Goal) {b[0].p={-55,0}; b[0].face={1,0};}
    }
    void burst(V p,Effect e) {spark=p;flash=10;effect=e;}
    // The handset has four directions. Assist only at launch, never home in mid-flight.
    V aim(V forward) const {
        if(game==Goal || game==Storm || game==Harvest) return forward;
        V best=forward;
        float cost=1000;
        for(int i=1;i<count;i++) {
            if(b[i].out) continue;
            V to=b[i].p-b[0].p;
            float alignment=to.unit().dot(forward);
            float rank=to.len()+55*(1-alignment);
            if(alignment>=.72f && to.len()<61 && rank<cost) {
                best=to.unit();cost=rank;
            }
        }
        return best;
    }
    void propel(int id,V dir,bool dash,bool brake) {
        Body& a=b[id];
        bool cpu=id!=0;
        if(a.cool) --a.cool;
        if(a.stun) {--a.stun; a.v=a.v*.94f;}
        else if(!cpu && brake) {
            a.dash=0;
            a.v=a.v*.24f;
            if(dir.len()>.01f) a.face=dir.unit();
        }
        else if(a.dash) {
            --a.dash;
            a.v=a.v*.93f;
            if(!cpu && !a.dash) a.v=a.v*(game==Goal?.55f:.32f);
        }
        else {
            if(dir.len()>.01f) a.face=dir.unit();
            if(dash && !a.cool) {
                if(!cpu) a.face=aim(a.face);
                a.dash=cpu?7:6; a.cool=cpu?90:recovery;

                a.v=a.face*(cpu?4.0f:7.4f);

                if(!cpu) effect=Rush;
            }
            else {
                if(cpu) a.v=a.v*.84f+dir*.20f;
                else if(game==Goal) a.v=a.v*.92f+dir*.22f;
                else a.v=a.v*(a.v.dot(dir)<0?.24f:.60f)+dir*1.12f;
            }
        }
    }
    bool ground(V p,int ahead=0,int margin=0) const {
        if(game!=Rolling) return p.len()<=radius-margin;
        return island.supported(p.x,p.y,frame+ahead,margin);
    }
    void rival(int i) {
        auto& a=b[i];
        V target=b[0].p.len()<40?b[0].p:V{};
        if(game==Rolling) {
            target=b[0].p;
            float nearest=(target-a.p).len();
            for(int j=1;j<count;j++) if(j!=i && !b[j].out) {
                float d=(b[j].p-a.p).len();
                if(d<nearest) {target=b[j].p;nearest=d;}
            }
            // Circle before committing so the first seconds are playable.
            if(frame<93) target=radial(1.570796f*(i+1)+.55f,50);
        }
        V toward=target-a.p;
        bool go=false;
        if(a.warn) {
            go=!--a.warn;
            toward=a.face;
        } else if(!a.cool && !a.stun && toward.len()<61 && toward.len()>7 &&
                  ground(a.p+toward.unit()*34,26,6)) {
            a.warn=17;
            a.face=toward.unit();
        }
        V dir=a.warn?V{}:toward.unit();
        if(!go && !a.warn && (!ground(a.p,28,14) || !ground(a.p+dir*10,14,2))) dir=(V{}-a.p).unit();
        propel(i,dir,go,false);
    }
    void collide(int i,int j) {
        auto& a=b[i]; auto& z=b[j];
        V d=z.p-a.p;
        float dist=d.len();
        int reach=size(i)+size(j);
        if(dist>=reach) return;
        V n=d.unit();
        a.p=a.p-n*((reach-dist)*.5f);
        z.p=z.p+n*((reach-dist)*.5f);
        float closing=(a.v-z.v).dot(n);
        if(closing<=0) return;
        if(!i && guard && game==Rolling) {
            a.v=n*(-.45f); z.v=n*7.7f;
            z.stun=14;z.dash=z.warn=guard=0;
            freeze=4;contact=a.p+n*size(i);impact=14;
            burst(contact,Hit);return;
        }
        float force=closing*.90f;
        bool punch=a.dash && !z.dash,back=z.dash && !a.dash;
        a.v=a.v-n*(force*(punch?.71f:back?1.32f:1.f));
        z.v=z.v+n*(force*(back?.71f:punch?1.32f:1.f));
        if(!i && punch && closing>1.35f) {
            // Redirect momentum into the opponent. Keep the striker on the near side.
            float square=std::max(0.f,n.dot(a.face));
            z.v=z.v+n*(1.5f+square);
            a.v=n*(-1.2f);
            a.cool=std::min(a.cool,13);
            contact=a.p+n*size(i); impact=14;
        }
        if(closing>1.35f) {
            a.stun=punch?3:12; z.stun=back?3:12;
            if(game==Rolling && !i && punch) {
                z.v=z.v.cap(5.1f);
                z.stun=8;
            }
            a.warn=z.warn=a.dash=z.dash=0;
            burst(a.p+n*size(i),Hit);
            if(!i && (punch || back)) freeze=punch?4:2;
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
            if(d.len()<36) {
                b[0].v=d.unit()*7; b[0].stun=17; b[0].dash=0;
            }
            burst(h.p,Hit);
        }
    }
    void animate() {
        if(impact) --impact;
        if(flash) --flash;
        for(int& f:foam) if(f) --f;
    }
    void tick(const Input& in,Random& r) {
        if(done) return;
        effect=Quiet;
        if(game==Sumo) {
            bout.tick(in);
            score=bout.wins==3?100:bout.wins*33;
            effect=bout.clash?Hit:bout.signal?Warning:bout.breakTime==78?Collect:Quiet;
            done=bout.finished;
            return;
        }
        V dir{float(in.held(kRight)-in.held(kLeft)),float(in.held(kDown)-in.held(kUp))};
        if(in.held(kB) || b[0].out) buffered=0;
        else if(in.pressed(kA)) {
            buffered=7;
            queuedDir=dir.len()>0?dir.unit():b[0].face;
        }
        if(freeze) {--freeze;return;}
        ++frame;
        animate();

        if(game==Rolling) {
            for(auto& pair:island.falls) for(int at:pair) {
                if(frame==at-Island::warning) effect=Warning;
                if(frame==at) effect=Splash;
            }
            if(guard) --guard;
            if(guardWait) --guardWait;
            if(in.pressed(kB) && !guardWait && !b[0].stun) {guard=11;guardWait=45;}
        }
        if(game==Storm) {radius=98-32.f*frame/limit();weather(r);}
        V before[6];
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            before[i]=a.p;
            if(a.out) {
                if((game==King || game==Harvest || game==Goal) && !--a.out) {
                    a=Body{};
                    a.p=i?V{i==1?-60.f:60.f,-36}:game==Goal?V{-56,0}:V{0,57};
                    if(game==Goal) {a.face={1,0}; if(i) a.p={0,float(r.pick(55)-27)};}
                }
                before[i]=a.p;
                continue;
            }
            if(!i) {
                bool fire=buffered && !a.stun && !a.dash && a.cool<=1;
                propel(i,fire?queuedDir:dir.cap(1),fire,in.held(kB));
                if(fire) buffered=0;
                else if(buffered) --buffered;
            } else if(game==Smash || game==Goal) a.v=a.v*(game==Goal?.987f:.97f);
            else if(frame>38) rival(i);
            a.v=a.v.cap(8);
            a.p=a.p+a.v;
        }
        for(int i=0;i<count;i++) for(int j=i+1;j<count;j++)
            if(!b[i].out && !b[j].out) collide(i,j);
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            if(a.out) continue;
            if(pigBody(i)) {
                V step=a.p-before[i];
                a.roll.advance(step.x,step.y);
            }
            if(ground(a.p)) continue;
            if(!i && game==Rolling && frame<120) {
                a.p=a.p.unit()*radius;a.v=a.p.unit()*-2.4f;
                a.dash=0;burst(a.p,Hit);continue;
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

            a.out=45; splashes[i]=a.p; foam[i]=26; burst(a.p,Splash);
            if(!i && (game==Smash || game==Storm || game==Rolling)) done=true;
            if(i && (game==Smash || game==Rolling)) ++progress;
        }
        if(game==Harvest && !b[0].out && (b[0].p-nut).len()<26) {
            ++progress; burst(nut,Collect); place(r);
        }
        if(game==King && !b[0].out && b[0].p.len()<30) ++progress;
        switch(game) {
            case Rolling: score=progress==3 && !b[0].out?100:progress*30;break;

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
