#pragma once
#include <algorithm>
#include <cmath>

namespace uri::pin {
struct V {
    float x,y;
    V operator+(V b) const {return {x+b.x,y+b.y};}
    V operator-(V b) const {return {x-b.x,y-b.y};}
    V operator*(float k) const {return {x*k,y*k};}
    float dot(V b) const {return x*b.x+y*b.y;}
};
struct Edge {V a,b;};
constexpr Edge rails[]={
    {{12,198},{12,78}},{{12,78},{33,47}},{{33,47},{73,33}},
    {{73,33},{167,33}},{{167,33},{207,47}},{{207,47},{228,78}},
    {{228,78},{228,198}},
    // End the rail tangent to the pivot (10 px contact radius vs 7 on the rail).
    {{12,198},{60.65f,229.49f}},{{228,198},{179.35f,229.49f}},
    {{37,171},{65,207}},{{203,171},{175,207}}
};
// The lower return lanes match across tables. Each island has its own upper rail.
constexpr V crest[3][6]={
    {{12,78},{33,47},{73,33},{167,33},{207,47},{228,78}},
    {{12,78},{12,36},{71,36},{120,52},{228,32},{228,78}},
    {{12,78},{61,78},{89,33},{151,33},{179,78},{228,78}}
};
inline Edge wall(int island,int i){
    if(i>=1 && i<=5)return {crest[island][i-1],crest[island][i]};
    return rails[i];
}
struct Layout {
    V targets[4];
    int count;
    V posts[9];
};
// First visit, one rescue, two rescues. After the third, rotate on each mission.
constexpr Layout layouts[3][3]={
    {
        {{{76,90},{164,90},{120,142},{120,60}},3,
         {{68,143},{172,143},{120,110}}},
        {{{69,128},{162,75},{174,140},{99,78}},5,
         {{52,76},{115,122},{142,146},{193,92},{99,151}}},
        {{{67,78},{120,113},{173,78},{120,151}},6,
         {{58,136},{182,136},{92,144},{148,144},{95,57},{145,57}}}
    },{
        {{{44,71},{195,68},{120,148},{120,91}},9,
         {{45,125},{76,100},{83,66},{158,68},{165,100},{195,126},{69,151},{171,151},{120,119}}},
        {{{53,125},{174,70},{120,148},{78,70}},7,
         {{37,65},{55,88},{88,107},{121,84},{151,108},{183,132},{204,105}}},
        {{{82,89},{170,104},{120,148},{203,57}},8,
         {{35,68},{49,103},{62,140},{116,72},{136,109},{161,55},{179,146},{207,126}}}
    },{
        {{{40,110},{200,110},{120,60},{120,152}},6,
         {{67,149},{173,149},{84,108},{108,108},{132,108},{156,108}}},
        {{{51,144},{190,143},{120,57},{120,142}},6,
         {{36,102},{204,102},{76,114},{100,94},{140,94},{164,114}}},
        {{{44,108},{196,108},{120,88},{120,151}},6,
         {{80,150},{160,150},{84,80},{108,119},{132,119},{156,80}}}
    }
};
inline V wavePath(int side,int frame){
    float a=3.14159265f*frame/54;
    return {120+(side?1:-1)*90*std::cos(a),116-72*std::sin(a)};
}
struct Table {
    int layout=0;
    int clock=0,ride=0,side=0,lock=0,broken=0,burst=0;
    int sparks[9]{};
    V trail[5]{};
    bool bonus=false;
    float exitSpeed=4.2f;
    const Layout& fieldData(int island) const {return layouts[island][layout];}
    V bumper(int island,int i) const {
        V p=fieldData(island).targets[i];
        if(island==1 && i==2)p.x+=20*std::sin(clock*.029f);
        return p;
    }
    bool rock(int island,int i) const {return island==2 && i>=2;}
    bool openVent() const {return (broken&0x3c)==0x3c;}
    bool visible(int i) const {return !(broken&(1<<i));}
    void event(){
        bonus=true;
        burst=150;
    }
    V ball{120,216},v{};
    float lift[2]{};
    int flash[4]{},hits=0,sound=0,stuck=0;
    static Edge bat(int side,float amount) {
        float angle=.42f-1.02f*amount,sign=side?-1:1;
        V pivot{side?181.f:59.f,232};
        return {pivot,pivot+V{sign*49*std::cos(angle),49*std::sin(angle)}};
    }
    // Closest point on a capsule. Reflect relative to the moving surface.
    bool contact(Edge e,float radius,float bounce,V tipVelocity={},float boost=0) {
        V axis=e.b-e.a;
        float u=std::clamp((ball-e.a).dot(axis)/std::max(.001f,axis.dot(axis)),0.f,1.f);
        V delta=ball-(e.a+axis*u);
        float d2=delta.dot(delta);
        if(d2>=radius*radius) return false;
        float d=std::sqrt(d2);
        V n=d<.001f?V{0,-1}:delta*(1/d);
        ball=ball+n*(radius-d+.01f);
        float speed=(v-tipVelocity*u).dot(n);
        if(speed>=0) return false;
        // At glancing angles keep only the along-surface motion. Powered
        // switches and rising flippers supply their own impulse.
        if(boost==0 && tipVelocity.dot(tipVelocity)==0 && speed> -1.2f)bounce=0;
        v=v+n*(boost-(1+bounce)*speed);
        return true;
    }
    void sling(Edge e) {
        // The switch runs along the upper, playfield-facing side, not the round caps.
        V axis=e.b-e.a, offset=ball-e.a;
        float along=offset.dot(axis);
        V inward=axis.x>0 ? V{axis.y,-axis.x} : V{-axis.y,axis.x};
        if(along>0 && along<axis.dot(axis) && offset.dot(inward)>0){
            if(contact(e,8,.81f,{},1.3f)) sound=2;
        } else {
            contact(e,8,.12f);
        }
    }
    void tick(int island,bool left,bool right) {
        hits=sound=0;bonus=false;
        for(int i=4;i>0;i--)trail[i]=trail[i-1];
        trail[0]=ball;
        clock=(clock+1)%36000;
        if(burst)--burst;
        if(lock)--lock;
        for(int& f:sparks)if(f)--f;
        for(int& f:flash) if(f) --f;
        if(ride){
            ball=wavePath(side,ride);
            if(++ride>54){
                ride=0;lock=42;
                v={side?exitSpeed:-exitSpeed,2.1f};
                event();
            }
            return;
        }
        constexpr int steps=6;
        for(int k=0;k<steps;k++){
            v.y+=.105f/steps;
            ball=ball+v*(1.f/steps);
            for(int i=0;i<2;i++){
                Edge old=bat(i,lift[i]);
                lift[i]=std::clamp(lift[i]+((i?right:left)?.23f:-.14f)/steps,0.f,1.f);
                Edge now=bat(i,lift[i]);
                bool rising=now.b.y<old.b.y;
                // Fade the motor in away from the pivot so early taps do not
                // keep pushing a returning ball back into the lane.
                float drive=std::clamp((std::abs(ball.x-now.a.x)-7.f)/12.f,0.f,1.f);
                if(contact(now,10,rising?.48f*drive:.15f,(now.b-old.b)*(steps*drive)) && rising)sound=1;
            }
            for(int i=0;i<9;i++)contact(wall(island,i),7,.12f);
            for(int i=9;i<11;i++)sling(rails[i]);
            if(island==0 && !lock && v.y<0 && ball.y<=121 && ball.y>=107 &&
               (ball.x<43 || ball.x>197)){
                // Retain some variation in entry speed to prevent repeating orbits.
                exitSpeed=3.2f-.11f*v.y;
                side=ball.x>120;ride=1;ball=wavePath(side,0);v={};return;
            }
            for(int i=0;i<fieldData(island).count;i++){
                if(!visible(i))continue;
                V p=fieldData(island).posts[i];
                bool block=rock(island,i);
                Edge e={p,p};
                if(block){e.a.x-=6;e.b.x+=6;}
                if(contact(e,block?10:9,.18f) && !sparks[i]){
                    sparks[i]=10;sound=1;
                    if(block){
                        broken|=1<<i;
                        if(openVent())event();
                    }
                }
            }
            for(int i=0;i<4;i++){
                V p=bumper(island,i);
                // Allow an ejected ball to travel through the open vent.
                if(island==2 && i==3 && openVent() && flash[i])continue;
                if(contact({p,p},i==3?16:20,flash[i]?.12f:.91f,{},flash[i]?0:2.6f) && !flash[i]){
                    hits|=1<<i; flash[i]=10;
                    if(island==1 && i==2)event();
                    if(island==2 && i==3 && openVent()){
                        v={ball.x<120?-2.f:2.f,-7.f};event();
                    }
                }
            }
            float speed=v.dot(v);
            if(speed>81) v=v*(9/std::sqrt(speed));
        }
        v=v*.999f;
        if(v.dot(v)<.18f && ball.y<233 && (ball.y<201 || ball.x<66 || ball.x>174)){
            if(++stuck>55){v={ball.x<120?2.7f:-2.7f,-4};stuck=0;}
        } else stuck=0;
    }
};
}
