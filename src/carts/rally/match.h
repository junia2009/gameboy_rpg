#pragma once
#include "../../core/input.h"
#include <algorithm>
#include <cmath>

namespace uri::rally {
enum Mode { Rally, Quick, Arcade, Target, Training, Career, Modes };
enum Stroke { Spin, Slice, Lob, Drive, Smash, Drop, Volley };
enum Surface { Hard, Grass, Clay };
constexpr const char* courts[]={"HARD","GRASS","CLAY"};
constexpr const char* tactics[]={"バランス","パワー","しゅび","ネット","ぎこう","よみあい"};
enum Event { None, Contact, Perfect, Bounce, Point, Miss, Leap, Fault, Let };
struct Rival { const char* name; float speed; int delay, pace, reach, depth; };
constexpr Rival team[]={
    {"レン",1.50f,17,54,18,96},{"ゴウ",1.36f,16,41,20,99},
    {"ミオ",2.1f,13,51,19,96},{"シン",1.9f,11,47,20,54},
    {"レイ",1.88f,10,45,22,88},{"ゼロ",2.2f,7,40,24,91}
};
struct Ball { float x=0,y=0,z=0; };
struct Player {
    float x=0,y=102,vx=0,vy=0;
    int swing=0,side=1;
    Ball impact{};
};
struct Flight {
    Ball from;
    float tx=0,ty=0;
    int age=0,duration=1;
    bool incoming=false;
    Stroke kind=Spin;
    int air=30;
    float lift=24;
    Surface surface=Hard;
    Ball sample(int frame) const {
        float u=std::min(1.f,float(frame)/duration);
        float v=std::clamp(float(frame-duration)/air,0.f,1.f);
        float spin=kind==Slice?6.f:kind==Spin?-3.f:0.f;
        float roll=kind==Drop?.24f:kind==Slice?.49f:.64f;
        float run=u+v*air/duration*roll*(surface==Grass?1.17f:surface==Clay?.81f:1.f);
        float bounce=kind==Drop?7.f:kind==Slice?12.f:kind==Lob?26.f:kind==Smash?29.f:20.f;
        bounce*=surface==Grass?.74f:surface==Clay?1.25f:1.f;
        return {from.x+(tx-from.x)*run+spin*4*u*(1-u)*(tx>=0?1:-1),
                from.y+(ty-from.y)*run,from.z*(1-u)+4*lift*u*(1-u)+4*bounce*v*(1-v)};
    }
};
struct Match {
    Mode mode=Rally;
    Surface surface=Hard;
    bool finalCourt=false;
    bool gamePoint(bool player) const {
        int a=player?points:cpuPoints,b=player?cpuPoints:points;
        return duel() && a>=(tiebreak()?6:3) && a>b;
    }
    bool matchPoint(bool player) const {
        int a=player?games:theirs,b=player?theirs:games;
        return gamePoint(player) && (tiebreak() || (a>=5 && a>b));
    }
    int rival=0,score=0,against=0,streak=0,longest=0,round=0,stars=0;
    int freeze=0,wait=0,charge=0,dive=0,cool=0,buffer=0,pressedAgo=100;
    static constexpr int prepare=32, sweet=10, full=30;
    bool planted=false,loading=false,powerHit=false;
    bool powered() const { return charge>=full && queued==Spin; }
    int brace=0,releaseX=0,releaseY=0;
    int bounceAge=-1,burst=0,toss=0,aim=0,depth=0,ring=0,miss=0,wind=0;
    bool serving=true,over=false,win=false,lastWon=false,just=false;
    bool service=false;
    const char* reason="";
    Player me,bot{0,-98};
    Ball ball{14,102,17},trail[7]{};
    Flight shot{};
    Stroke queued=Spin;
    int targetX() const { constexpr int spots[]={-57,57,0,57,-57,0,-57,57,0,-57}; return spots[round%10]; }
    int targetY() const { return round%3==1?-45:-84; }
    bool friendly() const { return mode==Training || mode==Rally; }
    bool incoming() const { return !serving && !wait && shot.incoming; }
    bool duel() const { return mode==Quick || mode==Arcade || mode==Career; }
    int games=0,theirs=0,points=0,cpuPoints=0;
    bool second=false,tape=false,gameWon=false;
    float serveX=0,serveY=48;
    static constexpr int serviceLine=59;
    bool tiebreak() const { return games==6 && theirs==6; }
    bool cpuServe() const {
        if(!duel()) return false;
        return tiebreak()?((points+cpuPoints+1)/2)%2:(games+theirs)%2;
    }
    int serverSide() const { return (points+cpuPoints)%2?-1:1; }
    static bool inBox(float x,float y,int side,bool toward) {
        float depth=toward?y:-y;
        return depth>0 && depth<=serviceLine && std::abs(x)<=76 && (toward?x:-x)*side>=0;
    }
    static const char* pointsText(int own,int other) {
        constexpr const char* labels[]={"0","15","30","40"};
        if(own>=3 && other>=3) return own>other?"AD":own<other?"--":"40";
        return labels[std::min(own,3)];
    }
    void ready() {
        me={}; bot={0,-98};
        if(duel()) {
            me.x=serverSide()*24;
            bot.x=-me.x;
            if(cpuServe()) bot.y=-113; else me.y=113;
        }
        ball=cpuServe()?Ball{bot.x+serverSide()*12,bot.y,18}:Ball{me.x+14,me.y,17};
        serveX=-serverSide()*35.f; serveY=48;
        tape=gameWon=false;
        planted=false;
        loading=powerHit=false;
        brace=releaseX=releaseY=0;
        bounceAge=-1;
        serving=true; charge=buffer=streak=freeze=dive=cool=burst=0;
        pressedAgo=100; shot={}; just=service=false;
        toss=aim=depth=ring=wind=miss=0; reason="";
    }
    Event result(bool won,const char* why="") {
        reason=why;
        lastWon=won; ++round;
        if(won) ++score; else ++against;
        wait=mode==Training?38:65;
        if(mode==Target) { over=round==10; win=score>=6; }
        if(duel()) {
            second=false;
            if(won) ++points; else ++cpuPoints;
            bool breaker=tiebreak();
            gameWon=std::max(points,cpuPoints)>=(breaker?7:4) && std::abs(points-cpuPoints)>=2;
            if(gameWon) {
                if(won) ++games; else ++theirs;
                points=cpuPoints=0;
                over=breaker || (std::max(games,theirs)>=6 && std::abs(games-theirs)>=2);
                win=over && games>theirs;
                wait=96;
            }
        }
        return won?Point:Miss;
    }
    Event fault() {
        if(second) return result(shot.incoming,"DOUBLE FAULT");
        second=true; wait=62; reason="FAULT"; return Fault;
    }
    void fire(float x,float y,int frames,Stroke kind,bool toward) {
        service=serving && duel();
        tape=false;
        int air=kind==Drop?26:kind==Slice?40:kind==Lob?59:52;
        float lift=kind==Drop?21.f:kind==Volley?12.f:kind==Lob?73.f:kind==Smash?8.f:kind==Drive?13.f:kind==Slice?16.f:23.f;
        if(service) lift=second?14.f:9.f;
        // Keep the arc above the tape for the selected depth, even on short volleys.
        float net=ball.y/(ball.y-y);
        if(!service && net>0 && net<1 && !(kind==Drive && depth>0 && ball.z<13))
            lift=std::max(lift,(19-ball.z*(1-net))/(4*net*(1-net)));
        if(surface==Grass) air=air*9/10;
        if(surface==Clay) air=air*11/10;
        shot={ball,x,y,0,frames,toward,kind,air,lift,surface};
        for(auto& p:trail) p=ball;
        serving=false;
        Player& hitter=toward?bot:me;
        hitter.side=ball.x<hitter.x?-1:1;
        hitter.impact=ball;
        hitter.swing=19;
        burst=11;
        ring=wind=0;
        powerHit=!toward && kind==Drive;
        if(!toward) {
            planted=loading=false;
            buffer=charge=0;
        }
    }
    // Locate the next playable contact on the racket plane, not at the bounce.
    int untilHit() const {
        if(!incoming()) return 100;
        for(int i=0;i<=45 && shot.age+i<shot.duration+shot.air;++i) {
            Ball q=shot.sample(shot.age+i);
            if(q.y>me.y+15) break;
            if(q.y>=me.y-8 && q.z<=40 && (!service || shot.age+i>shot.duration)) return i;
        }
        return 100;
    }
    Ball contact() const { return shot.sample(shot.age+std::min(untilHit(),45)); }
    // The cue and contact test use the same lateral reach.
    bool reachable() const {
        int eta=untilHit();
        return eta<=45 && std::abs(contact().x-me.x)<=(dive?42:28);
    }
    float lane(int direction,bool strong) const {
        return direction?direction*(strong?68.f:54.f):0.f;
    }
    float length() const {
        if(!serving && queued==Drop) return -24.f;
        if(!serving && queued==Lob) return -97.f;
        return depth>0?-45.f:depth<0?-95.f:-76.f; }
    Event hit() {
        just=!serving && pressedAgo<=sweet && std::abs(ball.y-me.y+8)<=9 &&
             std::abs(ball.x-me.x)<=24 && !dive;
        if(just) ++stars;
        Stroke k=queued;
        if(!serving && ball.z>28 && k!=Lob && k!=Drop) k=Smash;
        else if(!serving && me.y<60 && shot.age<shot.duration && k==Spin) k=Volley;
        else if(powered() && !serving && !dive) k=Drive;
        bool power=k==Drive || k==Smash;
        float x=lane(aim,just || power);
        float y=length();
        int pace=k==Drop?91:k==Volley?41:k==Smash?33:k==Lob?85:k==Slice?67:k==Drive?37:60;
        if(k==Spin && !serving) pace-=charge*12/full;
        if(just) pace-=k==Drive?6:11;
        if(!serving) {
            ++streak; longest=std::max(streak,longest);
            // Don't let an aiming direction drag the player after contact.
            brace=7; releaseX=aim; releaseY=depth;
            if(!dive) me.vx=me.vy=0;
            if(std::abs(ball.y-me.y)>9 && depth<0 && !power && k!=Lob) y=-115;
        } else if(duel()) {
            x=serveX; y=-serveY; pace=second?64:51; k=Spin;
        } else if(mode==Target) {
            x=aim*57; y=depth>0?-45:-84;
        }
        if(!serving) bounceAge=shot.age-shot.duration;
        int frames=std::max(22,int(pace*(ball.y-y)/177.f));
        fire(x,y,frames,k,false);
        freeze=powerHit?4:just?3:1;
        return just?Perfect:Contact;
    }
    Event tick(const Input& in) {
        if(wait) {
            if(!--wait && !over) ready();
            return None;
        }
        if(over) return None;
        if(freeze) { --freeze; return None; }
        for(int* n:{&burst,&me.swing,&bot.swing,&cool,&dive,&ring,&miss,&wind}) if(*n) --*n;
        int dx=in.held(kRight)-in.held(kLeft),dy=in.held(kDown)-in.held(kUp);
        bool tap=in.pressed(kA) || in.pressed(kB);
        bool held=in.held(kA|kB);
        if(tap) pressedAgo=0;
        else pressedAgo=std::min(100,pressedAgo+1);
        if(tap) queued=in.pressed(kB)?Slice:Spin;
        if(serving) {
            if(cpuServe()) {
                if(++toss<60) {
                    ball.z=18+std::max(0,50-std::abs(51-toss)*2);
                    return None;
                }
                float width=second?32.f:float(18+(round*17+rival*9)%47);
                float length=!second && (round+2*rival)%13==8?63.f:49.f;
                fire(serverSide()*width,length,second?57:48,Spin,true);
                return Contact;
            }
            if(duel() && !toss) {
                serveX=std::clamp(serveX+dx*1.7f,-89.f,89.f);
                serveY=std::clamp(serveY-dy*1.1f,27.f,82.f);
            }
            if(!toss && !tap) return None;
            if(!toss) { aim=dx; depth=dy; }
            if(dx) aim=dx;
            if(dy) depth=dy;
            ++toss;
            float u=toss/26.f;
            ball.z=17+34*u+76*u*(1-u);
            if(toss>=26) return hit();
            return None;
        }
        Event e=None;
        if(!cool && in.pressed(kL)) {
            dive=12; cool=58;
            charge=0;
            loading=planted=false;
            me.vx=4.6f*(dx?dx:(ball.x<me.x?-1:1));
            e=Leap;
        }
        int eta=untilHit();
        if(brace) {
            --brace;
            if(dx!=releaseX) releaseX=0;
            if(dy!=releaseY) releaseY=0;
            if(dx==releaseX) dx=0;
            if(dy==releaseY) dy=0;
        }
        // Keep the chosen stroke when the thumb rolls from vertical to horizontal.
        // A fresh B press without a vertical direction always starts a slice.
        if((tap || buffer) && queued!=Spin && in.held(kB) && dy)
            queued=dy<0?Lob:Drop;
        // A new press sets the feet immediately, even before the CPU strikes.
        // Holding through our own contact never starts a second swing.
        if(tap) {
            buffer=prepare+2;
            aim=dx; depth=dy;
            wind=13;
            charge=0;
            loading=queued==Spin && !dive;
        }
        if(loading && (!in.held(kA) || queued!=Spin || dive)) loading=false;
        if(queued!=Spin) charge=0;
        if(loading) charge=std::min(full,charge+1);
        if(buffer && !held && --buffer==0) {
            miss=22; me.swing=12; me.impact={me.x+me.side*17,me.y,15};
            charge=0;
        }
        if(buffer && held) buffer=prepare+2;
        planted=!dive && buffer && (loading || (in.held(kB) && (queued==Lob || queued==Drop)) || (eta<=prepare && reachable()));
        if(planted) {
            if(dx) aim=dx;
            if(dy) depth=dy;
            me.vx=me.vy=0;
            if(eta<=45) me.side=contact().x<me.x?-1:1;
        } else {
            // Releasing out of range restores footwork and drops stored power.
            if(!loading && (dx || dy)) charge=0;
            float rate=3.25f;
            if(dx && dy) rate*=.74f;
            auto move=[rate](float v,int key) {
                if(!key) return v*.22f;
                return v+(key*rate-v)*(v*key<0?.8f:.58f);
            };
            if(!dive) me.vx=move(me.vx,dx);
            me.vy=move(me.vy,dy);
        }
        me.x=std::clamp(me.x+me.vx,-93.f,93.f);
        me.y=std::clamp(me.y+me.vy,24.f,115.f);
        for(int i=6;i>0;--i) trail[i]=trail[i-1];
        trail[0]=ball;
        Ball previous=ball;
        ball=shot.sample(++shot.age);
        if((shot.incoming && previous.y<0 && ball.y>=0) ||
           (!shot.incoming && previous.y>0 && ball.y<=0)) {
            float f=previous.y/(previous.y-ball.y);
            float crossing=previous.z+(ball.z-previous.z)*f;
            if(crossing<15.f) {
                ball.y=0; ball.z=crossing;
                return service?fault():result(shot.incoming,"NET");
            }
            tape=crossing<17.f;
        }
        bool bounced=shot.age>=shot.duration;
        if(shot.age==shot.duration) {
            ring=13; e=Bounce;
            if(mode==Target) return result(std::abs(ball.x-targetX())<21 && std::abs(ball.y-targetY())<19);
            if(service) {
                if(!inBox(ball.x,ball.y,serverSide(),shot.incoming)) return fault();
                if(tape) { wait=52; reason="LET"; return Let; }
            }
            if(std::abs(ball.x)>76 || std::abs(ball.y)>110) return result(shot.incoming,"OUT");
        }
        if(shot.age>=shot.duration+shot.air) return result(!shot.incoming,"2 BOUNCE");
        if(shot.incoming) {
            float gap=ball.y-me.y;
            if(buffer && gap>=-8 && gap<=15 && ball.y>0 && (!service || shot.age>shot.duration) &&
               std::abs(ball.x-me.x)<=(dive?42:28) && ball.z<=(dive?20:40))
                return hit();
            if(duel()) {
                float home=rival==3?-34.f:rival==2?-105.f:rival==5 && me.y>90?-62.f:-91.f;
                bot.y+=std::clamp(home-bot.y,-1.1f,1.1f);
            }
            bot.vx=std::clamp(-bot.x,-.95f,.95f);
            bot.x+=bot.vx;
        } else if(mode!=Target) {
            auto r=team[rival];
            float sign=shot.tx>=0?1:-1;
            float target=shot.tx-sign*10;
            if(service) {
                // Meet the serve after its bounce, allowing for lateral travel.
                float u=40.f/(-shot.ty+shot.from.y);
                target=std::clamp(shot.tx+(shot.tx-shot.from.x)*u-sign*10,-93.f,93.f);
            }
            float depthGoal=service?-90.f:shot.kind==Lob?-100.f:shot.ty>-60?-62.f:-float(r.depth);
            if(shot.kind==Drop) depthGoal=-31;
            if(friendly()) depthGoal=shot.ty-12;
            if(rival==3 && duel() && !service && shot.kind!=Lob && shot.kind!=Drop) depthGoal=-36;
            if(!service && depthGoal>shot.ty && shot.kind!=Lob) {
                float u=(shot.from.y-depthGoal)/(shot.from.y-shot.ty);
                target=shot.from.x+(shot.tx-shot.from.x)*u;
            }
            if(shot.age>(friendly()?0:r.delay)) {
                float speed=friendly()?3.4f:std::max(1.2f,r.speed-.09f*std::max(0,streak-4));
                bot.vx=std::clamp(target-bot.x,-speed,speed);
                bot.x+=bot.vx;
                // Turning to chase a lob takes time, especially after a rush.
                float backpedal=shot.kind==Lob && !friendly()?speed*(bot.y>-58?.14f:.60f):speed;
                bot.y+=std::clamp(depthGoal-bot.y,-backpedal,speed);
            }
            bool canPlay=ball.y<0 && ball.z<=38 && std::abs(ball.y-bot.y)<14 &&
                std::abs(ball.x-bot.x)<=(friendly()?28:r.reach) && ball.y<=bot.y+6 &&
                ((!service && !friendly()) || (bounced && shot.age>shot.duration+3));
            if(canPlay) {
                int n=round+streak;
                constexpr int pattern[]={1,-1,-1,1,-1,1,1,-1};
                int side=pattern[(n+rival)%8];
                int offset=mode==Training?0:mode==Rally?std::min(49,streak*8):
                    (n%5==1?23:rival==5?56:44);
                Stroke k=mode==Training?Spin:n%6==4?Lob:n%4==2?Slice:Spin;
                int pace=mode==Training?74:mode==Rally?std::max(53,72-streak):std::max(41,r.pace+8-streak);
                float landing=k==Slice?68.f:74.f;
                if(duel()) {
                    int open=me.x>0?-1:1;
                    bool netPlayer=me.y<60;
                    switch(rival) {
                    case 0: // Build a rally, then change direction.
                        if(streak>=3) { side=open; offset=56; }
                        break;
                    case 1: // Flat drives and short putaways.
                        k=ball.z>27?Smash:Drive; side=open; landing=84; offset=52;
                        pace=44;
                        break;
                    case 2: // Recover deep when stretched, pass a net rusher.
                        k=netPlayer || std::abs(bot.x)>43?Lob:Spin;
                        landing=91; side=open; offset=42; pace=65;
                        break;
                    case 3: // Close the net, then punch angles.
                        k=!bounced && bot.y>-61?Volley:Spin;
                        side=open; offset=59; landing=k==Volley?55:80;
                        pace=k==Volley?34:48;
                        break;
                    case 4: // Pull the receiver forward before lobbing.
                        k=netPlayer?Lob:me.y>82 && n%3==0?Drop:Slice;
                        side=open; landing=k==Drop?25:k==Lob?96:70;
                        pace=k==Drop?63:62;
                        break;
                    default: // Counter the receiver's positioning.
                        side=open;
                        k=netPlayer?Lob:me.y>94 && n%4==2?Drop:std::abs(me.x)>28?Drive:Spin;
                        landing=k==Drop?26:k==Lob?97:79;
                        offset=k==Drop?28:58; pace=k==Drop?62:k==Drive?42:48;
                    }
                }
                if(duel() && k==Volley) pace=std::max(25,int(pace*(landing-ball.y)/110));
                fire(float(side*offset),landing,pace+(k==Lob?18:0),k,true);
                just=false;
                freeze=0;
                return Contact;
            }
        }
        return e;
    }
};
}
