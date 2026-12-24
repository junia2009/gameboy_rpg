#pragma once
#include "party_types.h"

namespace uri::party {
// Positions are in deck coordinates, shared by the renderer, CPU and physics.
struct Stage {
    Game id=River;
    int seed=0, time=0;
    V vents[3]{};
    static constexpr int cycle=174, sinkAt=132;
    void begin(Game game,Random& r) {
        id=game;
        seed=r.pick(10007);
    }
    int pick(int wave,int n) const {
        uint32_t x=uint32_t(seed)+uint32_t(wave)*2654435761u;
        x=(x^(x>>16))*2246822519u;
        return int((x^(x>>13))%unsigned(n));
    }
    static float deckWidth(float y) {
        return 93.f-std::max(0.f,-y-58)*.9f-std::max(0.f,y-80)*.55f;
    }
    static int tile(V p) {
        if(std::abs(p.x)>=99 || std::abs(p.y)>=99) return -1;
        return int((p.x+99)/66)+3*int((p.y+99)/66);
    }
    bool sinks(int cell,int wave) const {
        // Remove a pair, then a whole row or column. Keep an escape route.
        if(wave%3==2) return cell/3==pick(wave,3);
        if(wave%3==1) return cell%3==pick(wave,3);
        int a=pick(wave,9);
        return a==cell || (a+4)%9==cell;
    }
    bool solid(V p,int ahead=0,int margin=0) const {
        int f=time+ahead;
        if(id==River) return std::abs(p.y)<=100-margin && std::abs(p.x)<=deckWidth(p.y)-margin;
        if(id==Rotor || id==Vents) return p.len()<=100-margin;
        if(std::abs(p.x)>=99-margin || std::abs(p.y)>=99-margin) return false;
        return id!=Floes || f%cycle<sinkAt || !sinks(tile(p),f/cycle);
    }
    int riverPhase() const {return time%128;}
    int obstacle() const {return (time/128+seed)%4;}
    int lane() const {return (pick(time/128,3)-1)*50;}
    int side(int wave) const {return pick(wave+49,2)?1:-1;}
    float riverY() const {return -123+(riverPhase()-40)*3.25f;}
    bool wave() const {return obstacle()==3;}
    V obstaclePos() const {
        if(wave()) return {side(time/128)*riverY(),float(lane())};
        return {float(lane()),riverY()};
    }
    bool riverHit(V p) const {
        V d=p-obstaclePos();
        if(wave()) return std::abs(d.x)<17 && std::abs(d.y)<52;
        if(obstacle()==1) return std::abs(d.x)<46 && std::abs(d.y)<22;
        return d.len()<28;
    }
    static float rotation(int t) {
        int f=t%480;
        return .024f*(f<240?f:480-f);
    }
    V arm(int ahead=0) const {
        return radial(rotation(std::max(0,time+ahead-100))+seed%6,1);
    }
    static float beamDistance(V p,V axis) {
        float u=p.dot(axis);
        return (p-axis*std::clamp(u,33.f,91.f)).len();
    }
    int belt(V p,int ahead=0) const {
        int row=tile(p)/3;
        return ((row+(time+ahead)/180+seed)%2)?1:-1;
    }
    int pistonRow() const {return pick(time/120,3);}
    float pistonX() const {
        int f=time%120;
        return side(time/120)*(-118+std::clamp(36-std::abs(f-85),0,36)*3.f);
    }
    bool pressed(V p) const {
        int d=side(time/120);
        return time%120>=50 && time%120<=85 && std::abs(p.y-(pistonRow()-1)*66)<38 &&
               p.x*d<pistonX()*d+15;
    }
    int jets() const {return time<435?1:time<835?2:3;}
    bool update(V player) {
        ++time;
        if(id==Vents && time%100==35 && time>50) {
            V center=player.cap(63);
            vents[0]=center;
            float angle=center.len()>15?std::atan2(-center.y,-center.x):pick(time,6);
            for(int i=1;i<3;i++) vents[i]=radial(angle+(i==1?.85f:-.85f),60);
        }
        switch(id) {
            case River:return riverPhase()==1;
            case Rotor:return time%240==58;
            case Works:return time%120==12;
            case Floes:return time%cycle==36;
            case Vents:return time%100==35 && time>50;
            default:return false;
        }
    }
    V drift(V p) const {
        if(id==Works) return {belt(p)*(time<210?.56f:time<600?.83f:1.12f),0};
        if(id==Rotor && time>=100 && p.len()<21)
            return (p.len()<1?arm():p.unit())*.72f;
        if(id==River && time>120) return {.42f*std::sin(time*.027f),0};
        return {};
    }
    bool hit(Body& body) const {
        if(body.hazardLock) {--body.hazardLock;return false;}
        V p=body.p,kick;
        if(id==River && riverPhase()>=40 && riverHit(p)) {
            kick=wave()?V{float(side(time/128)),0}:V{(p.x-lane())*.012f,1};
        } else if(id==Rotor && time>=100 && beamDistance(p,arm())<17) {
            V a=arm();
            kick=V{-a.y,a.x}*((time-100)%480<240?1.f:-1.f)+a*.65f;
        } else if(id==Works && pressed(p)) {
            kick={float(side(time/120)),0};
        } else if(id==Vents && time%100==86 && time>100) {
            for(int j=0;j<jets();j++) if((p-vents[j]).len()<34) {
                kick=p-vents[j];
                if(kick.len()<1) kick=p.unit();
                break;
            }
        }
        if(kick.len()<.01f) return false;
        body.v=kick.unit()*(id==Vents?8.f:6.6f);
        body.stun=id==Vents?20:id==Rotor?9:14;
        body.hazardLock=29;
        body.dash=body.warn=0;
        return true;
    }
    // Look a short distance ahead. CPU opponents react at different times.
    V escape(V p,int i) const {
        if(id==River && riverPhase()>=18+i*5 && riverPhase()<112) {
            V o=obstaclePos();
            if(wave() && (p.x-o.x)*side(time/128)>-15 && std::abs(p.y-o.y)<55)
                return {0,p.y>o.y+1?1.f:-1.f};
            if(!wave() && p.y>o.y-12 && p.y<o.y+132 && std::abs(p.x-o.x)<(obstacle()==1?49:32))
                return {p.x>o.x?1.f:-1.f,0};
        }
        if(id==Rotor && time>75 && beamDistance(p,arm(18-i*3))<23)
            return (V{}-p).unit();
        if(id==Vents && time>100 && time%100>38+i*6 && time%100<87)
            for(int j=0;j<jets();j++) if((p-vents[j]).len()<38) return (p-vents[j]).unit();
        if(id==Works && time%120>22+i*4 && tile(p)/3==pistonRow())
            return {0,p.y>=0?-1.f:1.f};
        if(id==Floes && time%cycle>36+3*i && sinks(tile(p),time/cycle)) {
            V best{300,300};
            for(int j=0;j<9;j++) if(!sinks(j,time/cycle)) {
                V d=V{float(j%3-1)*66,float(j/3-1)*66}-p;
                if(d.len()<best.len()) best=d;
            }
            return best.unit();
        }
        return {};
    }
};
}
