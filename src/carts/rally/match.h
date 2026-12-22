#pragma once
#include "../../core/input.h"
#include <algorithm>
#include <cmath>

namespace uri::rally {
enum Mode { Rally, Quick, Arcade, Target, Training, Modes };
enum Stroke { Spin, Slice, Lob, Drive, Smash };
enum Event { None, Contact, Perfect, Bounce, Point, Miss, Leap };
struct Rival { const char* name; float speed; int delay, pace, reach, depth; };
constexpr Rival team[]={
    {"レン",1.50f,17,54,18,96},{"ゴウ",1.36f,16,41,20,99},
    {"ミオ",2.1f,13,51,19,96},{"シン",1.9f,11,47,20,54},
    {"レイ",1.88f,10,45,22,88},{"ゼロ",2.2f,7,40,24,91}
};
struct Player {
    float x=0,y=100,vx=0,vy=0;
    int swing=0,side=1;
};
struct Ball {
    float x=0,y=0,z=0;
};
struct Flight {
    Ball from;
    float tx=0,ty=0;
    int age=0,duration=0;
    bool incoming=false;
    Stroke kind=Spin;
    // Two parabolic arcs share a ground contact at the intended landing spot.
    Ball sample(int frame) const {
        float u=float(frame)/duration;
        float h=kind==Lob?92:kind==Slice?22:kind==Smash?16:33;
        float curve=kind==Slice?12.f:kind==Spin?-5.f:0.f;
        float v=std::min(u,1.f), b=std::max(0.f,u-1);
        float run=v+b*(kind==Slice?.56f:.74f);
        float z=from.z*(1-v)+4*h*v*(1-v);
        if(b>0) z=(kind==Slice?8:kind==Smash?31:19)*4*b*(.60f-b)/.36f;
        return {from.x+(tx-from.x)*run+curve*v*(1-v)*(tx>=0?1:-1)*4,
                from.y+(ty-from.y)*run,std::max(0.f,z)};
    }
};
struct Match {
    Mode mode=Rally;
    int rival=0,score=0,against=0,streak=0,longest=0,round=0,stars=0;
    int freeze=0,wait=0,charge=0,dive=0,cool=0,buffer=0,pressedAgo=100;
    int burst=0;
    bool serving=true,over=false,win=false,lastWon=false,just=false;
    Player me,bot{0,-96};
    Ball ball{12,100,17},trail[7]{};
    Flight shot{};
    Stroke queued=Spin;
    int targetX() const { constexpr int spots[]={-57,57,0,57,-57,0,-57,57,0,-57}; return spots[round%10]; }
    int targetY() const { return round%3==1?-45:-84; }
    bool friendly() const { return mode==Training || mode==Rally; }
    bool incoming() const { return !serving && !wait && shot.incoming; }
    void ready() {
        me={}; bot={0,-96}; ball={12,100,17};
        serving=true; charge=buffer=streak=freeze=dive=cool=burst=0;
        pressedAgo=100; shot={}; just=false;
    }
    Event result(bool won) {
        lastWon=won; ++round;
        if(won) ++score; else ++against;
        wait=mode==Training?23:54;
        if(mode==Target) { over=round==10; win=score>=6; }
        if(mode==Quick || mode==Arcade) {
            over=score==5 || against==5;
            win=score==5;
        }
        return won?Point:Miss;
    }
    void fire(float x,float y,int frames,Stroke kind,bool toward) {
        shot={ball,x,y,0,frames,toward,kind};
        for(auto& p:trail) p=ball;
        serving=false;
        Player& hitter=toward?bot:me;
        hitter.side=ball.x<hitter.x?-1:1;
        hitter.swing=15;
        burst=12;
    }
    Event hit(int dir,int depth) {
        float gap=std::abs(ball.y-me.y);
        just=!serving && pressedAgo<=9 && gap<=13 && std::abs(ball.x-me.x)<=21;
        if(just) ++stars;
        Stroke k=queued;
        if(!serving && ball.z>28 && k!=Lob) k=Smash;
        else if(charge>=22 && k==Spin) k=Drive;
        float x=dir*(just || k==Drive || k==Smash?74.f:57.f);
        float y=depth>0?-45.f:depth<0?-98.f:-84.f;
        int pace=k==Smash?27:k==Lob?73:k==Slice?59:k==Drive?35:49;
        if(just) pace-=6;
        if(!serving) { ++streak; longest=std::max(streak,longest); }

        int frames=std::max(18,int(pace*(me.y-y)/184.f));
        fire(x,y,frames,k,false);
        freeze=just?4:2;
        buffer=charge=0;
        return just?Perfect:Contact;
    }
    Event tick(const Input& in) {
        if(wait) {
            if(!--wait && !over) ready();
            return None;
        }
        if(over) return None;
        if(freeze) { --freeze; return None; }
        for(int* n:{&burst,&me.swing,&bot.swing,&cool,&dive,&buffer}) if(*n) --*n;
        int dx=in.held(kRight)-in.held(kLeft),dy=in.held(kDown)-in.held(kUp);
        if(in.pressed(kA) || in.pressed(kB)) { pressedAgo=0; buffer=13; }
        else pressedAgo=std::min(100,pressedAgo+1);
        bool held=in.held(kA|kB);
        if(held) queued=in.held(kA)&&in.held(kB)?Lob:in.held(kB)?Slice:Spin;
        charge=in.held(kR)?std::min(36,charge+1):0;
        if(serving) {
            if(held || buffer) return hit(dx,dy);
            return None;
        }
        Event e=None;
        if(!cool && in.pressed(kL)) {
            dive=12; cool=58;
            me.vx=5.2f*(dx?dx:(ball.x<me.x?-1:1));
            e=Leap;
        }
        float rate=charge?1.38f:2.75f;
        if(dx && dy) rate*=.79f;
        if(!dive) me.vx+=(dx*rate-me.vx)*(dx?.34f:.48f);
        me.vy+=(dy*rate-me.vy)*.33f;
        me.x=std::clamp(me.x+me.vx,-95.f,95.f);
        me.y=std::clamp(me.y+me.vy,17.f,117.f);
        for(int i=6;i>0;--i) trail[i]=trail[i-1];
        trail[0]=ball;
        ball=shot.sample(++shot.age);
        bool bounced=shot.age>=shot.duration;
        if(shot.age==shot.duration) {
            e=Bounce;
            if(mode==Target) return result(std::abs(ball.x-targetX())<21 && std::abs(ball.y-targetY())<19);
        }
        if(shot.incoming) {
            float reach=dive?40:mode==Training?38:27;
            float dyBall=ball.y-me.y;
            // Held shots connect at the body. Fresh taps get a wider timing window.
            if((buffer || held) && ball.y>0 && dyBall>=(buffer?-12:-4) && dyBall<=19 &&
               std::abs(ball.x-me.x)<=reach && ball.z<= (dive?22:43)) return hit(dx,dy);
            bot.x+=std::clamp(-bot.x,-.95f,.95f);
        } else if(mode!=Target) {
            auto r=team[rival];
            float target=shot.tx;
            // Cross-court rallies stretch the defender. A lob forces a retreat.
            float depth=shot.kind==Lob?-101.f:shot.ty>-60?-59.f:-float(r.depth);
            if(friendly()) depth=shot.ty;
            if(shot.age>(friendly()?0:r.delay)) {
                float speed=friendly()?4.5f:r.speed;
                bot.x+=std::clamp(target-bot.x,-speed,speed);
                bot.y+=std::clamp(depth-bot.y,-speed,speed);
            }
            bool contact=friendly()?bounced:
                ball.y<0 && ball.z<=37 && std::abs(ball.y-bot.y)<16 &&
                std::abs(ball.x-bot.x)<=r.reach && ball.y<=bot.y+8;
            if(contact) {
                int n=round+streak;
                constexpr int pattern[]={1,-1,-1,1,-1,1,1,-1};
                int side=pattern[(n+rival)%8];
                int offset=mode==Training?0:mode==Rally?std::min(58,streak*6):
                    (n%5==1?24:rival==5?66:51);
                if(!friendly() && streak>=3 && n%3==0) {
                    side=me.x>0?-1:1;
                    offset=68;
                }
                Stroke k=mode==Training?Spin:(n%6==4?Lob:(rival==4 || n%4==2)?Slice:Spin);
                int pace=mode==Training?66:mode==Rally?std::max(46,68-streak):std::max(34,r.pace-streak);
                float landing=k==Slice?72.f:82.f;
                if(!friendly() && n%5==3) landing=48.f;
                ball.z=std::max(ball.z,15.f);
                fire(float(side*offset),landing,pace+(k==Lob?18:0),k,true);
                just=false;
                return Contact;
            }
        }
        if(shot.age*5>=shot.duration*8 || std::abs(ball.y)>136 || std::abs(ball.x)>120)
            return result(!shot.incoming);
        return e;
    }
};
}
