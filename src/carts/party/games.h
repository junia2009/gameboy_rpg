#pragma once
#include "stages.h"

namespace uri::party {
struct Round {
    Game game=Sumo;
    Bout bout;
    Island island;
    Stage stage;
    bool battle() const {return game==Rolling || survival(game);}
    bool survived() const {return survival(game) && !b[0].out && frame>=limit();}
    const char* outcome() const {
        if(b[0].out) return "RING OUT";
        return progress==3?"LAST ONE":"SURVIVE!";
    }
    Body b[4]{};
    V spark;
    V splashes[4]{};
    int foam[4]{};
    int count=1,frame=0,score=0,progress=0,flash=0,freeze=0;
    float radius=98;
    bool done=false;

    int impact=0,guard=0,guardWait=0;
    V contact;
    int buffered=0;
    V queuedDir;
    static constexpr int recovery=30;

    Effect effect=Quiet;
    int limit() const {return game==Sumo?4500:limits[game]*60;}
    void begin(Game g,Random& r) {
        *this=Round{};
        game=g;
        if(g==Sumo) {bout.style=r.pick(44);bout.reset();return;}
        if(g==Rolling) {
            island.plan(r);
            radius=Island::outer;
        }
        if(survival(g)) {stage.begin(g,r);radius=100;}
        count=battle()?4:3;
        for(int i=0;i<count;i++) {
            b[i].p=radial(1.570796f+6.283185f*i/count,battle()?68:59);
            b[i].face=(V{}-b[i].p).unit();
            b[i].cool=i?(battle()?62:145)+i*17+r.pick(45):0;
        }
    }
    void burst(V p,Effect e) {spark=p;flash=10;effect=e;}
    // The handset has four directions. Assist only at launch, never home in mid-flight.
    V aim(V forward) const {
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
            if(!cpu && !a.dash) a.v=a.v*.32f;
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
                else a.v=a.v*(a.v.dot(dir)<0?.24f:.60f)+dir*1.12f;
            }
        }
    }
    bool ground(V p,int ahead=0,int margin=0) const {
        if(survival(game)) return stage.solid(p,ahead,margin);
        if(game!=Rolling) return p.len()<=radius-margin;
        return island.supported(p.x,p.y,frame+ahead,margin);
    }
    // Evaluate possible paths against the swept blade, including reversals.
    // Use the same acceleration, rim and blade hitbox as the player.
    void windmillRival(int i) {
        auto& a=b[i];
        if(a.braceWait) --a.braceWait;
        if(a.brace) --a.brace;
        if(a.stun || a.dash) {a.brace=0;propel(i,{},false,false);return;}
        if(a.warn) {
            bool go=!--a.warn;
            propel(i,go?a.face:V{},go,false);
            return;
        }
        V prey=b[0].p;
        float cost=(prey-a.p).len();
        for(int j=1;j<count;j++) if(i!=j && !b[j].out) {
            float d=(b[j].p-a.p).len();
            if(d+16<cost) {prey=b[j].p;cost=d;}
        }
        V towards=(prey-a.p).unit();
        bool approaching=stage.time>=64 && Stage::beamDistance(a.p,stage.arm(20))<33;
        // A visible, short guard. Bait it and strike during the cooldown.
        if(!a.braceWait && b[0].cool<10 && (a.p-b[0].p).len()<60 &&
           (a.p-b[0].p).unit().dot(b[0].face)>-.55f && (stage.seed+i+frame/45)%5!=0) {
            a.brace=22;a.braceWait=83;
        }
        if(!a.cool && !a.brace && !approaching && cost<59 && cost>12 &&
           (a.p+towards*37).len()<83 &&
           Stage::beamDistance(a.p+towards*18,stage.arm(21))>24) {
            a.warn=15;
            a.face=towards;
            propel(i,{},false,false);
            return;
        }
        // Commit to a short course between decisions instead of jittering.
        if((frame+i)%5==0 || a.route.len()<.1f) {
            V desired=prey-towards*25;
            if(cost>65) desired=desired*.74f;
            float best=1e6f;
            V axes[6];
            for(int n=0;n<6;n++) axes[n]=stage.arm((n+1)*5);
            for(int k=0;k<12;k++) {
                V dir=radial(k*.523599f,1);
                V q=a.p,v=a.v;
                float risk=0;
                for(int n=0;n<6;n++) {
                    for(int f=0;f<5;f++) {v=v*.84f+dir*.20f;q=q+v;}
                    risk+=std::max(0.f,q.len()-77)*3;
                    if(stage.time+(n+1)*5>=100)
                        risk+=std::max(0.f,23-Stage::beamDistance(q,axes[n]))*(6-n);
                    for(int j=1;j<count;j++) if(j!=i && !b[j].out)
                        risk+=std::max(0.f,34-(q-b[j].p).len())*.55f;
                }
                risk+=(q-desired).len()+.26f*q.len()-a.route.dot(dir)*3;
                if(risk<best) {best=risk;a.route=dir;}
            }
        }
        propel(i,a.route,false,false);
    }
    void rival(int i) {
        if(game==Rotor) {windmillRival(i);return;}
        auto& a=b[i];
        V target=b[0].p.len()<40?b[0].p:V{};
        if(battle()) {
            target=b[0].p;
            float nearest=(target-a.p).len();
            for(int j=1;j<count;j++) if(j!=i && !b[j].out) {
                float d=(b[j].p-a.p).len();
                if(d<nearest) {target=b[j].p;nearest=d;}
            }
            // Green guards the inside, purple flanks near the rim, pink presses.
            if(survival(game) && frame>=132 && target.len()>51) {
                if(i==2) target=target*.45f;
                if(i==3) target=target*.73f+V{-target.y,target.x}*.22f;
            }
            // Circle before committing so the first seconds are playable.
            if(frame<(survival(game)?132:93)) target=radial(1.570796f*(i+1)+.55f,50);
        }
        V dodge=survival(game)?stage.escape(a.p,i):V{};
        if(dodge.len()>.1f && !a.warn) {
            // Route along the deck if the first escape would go overboard.
            if(!ground(a.p+dodge*16,0,4) && game!=Floes) dodge=(V{}-a.p).unit();
            propel(i,dodge,false,false);
            return;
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
        if(!go && !a.warn && (!ground(a.p,28,14) || !ground(a.p+dir*10,14,2))) {
            dir=(V{}-a.p).unit();
            if(game==Floes && !ground(a.p+dir*14,18)) {
                V safe=V{float(Stage::tile(a.p)%3-1)*66,float(Stage::tile(a.p)/3-1)*66};
                dir=(safe-a.p).unit();
            }
        }
        if(game==Works && !a.warn && !go) dir=(dir-stage.drift(a.p)*.7f).cap(1);
        propel(i,dir,go,false);
    }
    void collide(int i,int j) {
        auto& a=b[i]; auto& z=b[j];
        V d=z.p-a.p;
        float dist=d.len();
        int reach=2*Roll::radius;
        if(dist>=reach) return;
        V n=d.unit();
        a.p=a.p-n*((reach-dist)*.5f);
        z.p=z.p+n*((reach-dist)*.5f);
        float closing=(a.v-z.v).dot(n);
        if(closing<=0) return;
        if(!i && guard && battle()) {
            a.v=n*(-.45f); z.v=n*7.7f;
            z.stun=14;z.dash=z.warn=guard=0;
            freeze=4;contact=a.p+n*Roll::radius;impact=14;
            burst(contact,Hit);return;
        }
        if(game==Rotor && !i && a.dash && z.brace) {
            z.brace=0;z.v=n*.8f;
            a.v=n*(-6.7f);a.stun=13;a.dash=0;freeze=3;
            burst(a.p+n*Roll::radius,Hit);return;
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
            contact=a.p+n*Roll::radius; impact=14;
        }
        if(closing>1.35f) {
            a.stun=punch?3:12; z.stun=back?3:12;
            if(survival(game) && !i && back) {
                a.v=a.v.cap(5.1f);a.stun=9;
            }
            if(battle() && !i && punch) {
                z.v=z.v.cap(game==Works?3.65f:survival(game)?4.25f:5.1f);
                z.stun=survival(game)?7:8;
            }
            a.warn=z.warn=a.dash=z.dash=0;
            burst(a.p+n*Roll::radius,Hit);
            if(!i && (punch || back)) freeze=punch?4:2;
        }
    }
    void animate() {
        if(impact) --impact;
        if(flash) --flash;
        for(int& f:foam) if(f) --f;
    }
    void tick(const Input& in) {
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
        }
        if(survival(game) && stage.update(b[0].p)) effect=Warning;
        if(battle()) {
            if(guard) --guard;
            if(guardWait) --guardWait;
            if(in.pressed(kB) && !guardWait && !b[0].stun) {guard=11;guardWait=45;}
        }
        V before[4];
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            before[i]=a.p;
            if(a.out) {
                if(game==King && !--a.out) {
                    a=Body{};
                    a.p=i?V{i==1?-60.f:60.f,-36}:V{0,57};
                }
                before[i]=a.p;
                continue;
            }
            if(!i) {
                bool fire=buffered && !a.stun && !a.dash && a.cool<=1;
                propel(i,fire?queuedDir:dir.cap(1),fire,in.held(kB));
                if(fire) buffered=0;
                else if(buffered) --buffered;
            } else if(frame>38) rival(i);
            a.v=a.v.cap(8);
            a.p=a.p+a.v;
            if(survival(game)) {
                a.p=a.p+stage.drift(a.p);
                if(stage.hit(a)) burst(a.p,Hit);
            }
        }
        for(int i=0;i<count;i++) for(int j=i+1;j<count;j++)
            if(!b[i].out && !b[j].out) collide(i,j);
        for(int i=0;i<count;i++) {
            auto& a=b[i];
            if(a.out) continue;
            V step=a.p-before[i];
            a.roll.advance(step.x,step.y);
            if(ground(a.p)) continue;
            if(!i && game==Rolling && frame<120) {
                a.p=a.p.unit()*radius;a.v=a.p.unit()*-2.4f;
                a.dash=0;burst(a.p,Hit);continue;
            }
            a.out=45; splashes[i]=a.p; foam[i]=26; burst(a.p,Splash);
            if(!i && battle()) done=true;
            if(i && battle()) ++progress;
        }
        if(game==King && !b[0].out && b[0].p.len()<30) ++progress;
        if(survival(game)) {
            done=b[0].out || progress==3 || frame>=limit();
            // A fall always takes priority, even on the same tick as the last CPU.
            score=b[0].out?std::min(75,progress*15+frame*30/limit()):
                  progress==3?100:survived()?80+progress*10:progress*15+frame*30/limit();
            return;
        }
        switch(game) {
            case Rolling: score=progress==3 && !b[0].out?100:progress*30;break;

            case King: score=progress/6;break;
            default:break;
        }
        done=done || score>=100 || frame>=limit();
    }
};
}
