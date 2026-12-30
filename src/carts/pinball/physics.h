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
// World coordinates retain the original lower flipper pivots. The seam is y=23.
constexpr int rise=224;
constexpr Edge rails[]={
    {{12,198},{12,23}},{{228,23},{228,198}},
    {{12,198},{60.65f,229.49f}},{{228,198},{179.35f,229.49f}},
    {{37,171},{65,207}},{{203,171},{175,207}}
};
constexpr Edge highWalls[]={
    {{12,23},{12,-149}},{{12,-149},{42,-181}},{{42,-181},{80,-191}},
    {{80,-191},{160,-191}},{{160,-191},{198,-181}},{{198,-181},{228,-149}},
    {{228,-149},{228,23}},{{12,-48},{58.42f,-22.64f}},{{228,-48},{181.58f,-22.64f}}
};
constexpr V jewels[3][3]={
    {{54,-107},{120,-155},{186,-107}},
    {{65,-137},{120,-91},{175,-137}},
    {{60,-89},{120,-160},{180,-89}}
};
inline V blossom(int i){return {i?197.f:43.f,-83};}
inline V ember(int clock,int i){
    float a=clock*.035f+3.14159265f*i;
    return {120+31*std::cos(a),-105+31*std::sin(a)};
}
inline V express(int frame){
    if(frame<=16){
        float a=frame*(1.57079633f/16);
        return {120+98*std::sin(a),216-56*(1-std::cos(a))};
    }
    return {218.f,160.f-8*(frame-16)};
}
struct Layout {
    V targets[4];
    int count;
    V posts[9];
};
// First visit, one rescue, two rescues. After the third, rotate on each mission.
constexpr Layout layouts[3][3]={
    {
        {{{70,94},{170,94},{120,70},{120,121}},2,
         {{74,137},{166,137}}},
        {{{66,110},{166,74},{110,61},{120,121}},3,
         {{83,65},{79,144},{166,131}}},
        {{{72,70},{174,107},{133,61},{120,121}},4,
         {{68,116},{160,143},{91,87},{151,93}}}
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
constexpr Edge piers[]={{{46,112},{57,148}},{{194,112},{183,148}}};
constexpr Edge chutes[]={{{72,-167},{53,-136}},{{168,-167},{187,-136}}};
constexpr int splitFrame=54;
inline int tideStep(int f){return f<=splitFrame ? f/2 : f-27;}
inline V whale(int i){return {i?174.f:66.f,-60};}
constexpr V pearls[]={{37,193},{120,155},{203,193}};
inline V skyway(int side,int frame){
    float u=frame/42.f;
    return {120+(side?-1:1)*(54*u+53*std::sin(3.141593f*u)),44-104*u};
}
struct Table {
    int waiting=0,travel=0,cool=0,signal=0,successFx=0;
    bool perfect=false;
    V startPos{};
    static V switchPos(int island,int i){
        if(island==1)return {i?155.f:85.f,-53};
        return {i?202.f:38.f,-135};
    }
    static int gateIndex(int island){return island==1?2:3;}
    int pressure() const {return std::abs((waiting%64)-32);}
    V route(int island,int lane,float u) const {
        V finish=island==1?blossom(lane):switchPos(2,lane);
        float d=lane?1.f:-1.f;
        if(island==1)return startPos+(finish-startPos)*u+
            V{d*(31*std::sin(u*3.141593f)+13*std::sin(u*6.283185f)),0};
        float lift=std::min(1.f,u*3);
        return {startPos.x+(finish.x-startPos.x)*lift,startPos.y+(finish.y-startPos.y)*u};
    }
    void boardRide(int island){
        startPos=ball;v={};waiting=1;sound=2;
        signal=(lights&1)?1:(lights&4)?0:(clock/47)%2;
        side=island==1?signal:ball.x>120;
    }
    void cashOut(){
        treasure=0;loot=true;crab=true;pearlsOn=0;saveFx=chestFx=90;
        slide=1;slideFrom=ball;side=ball.x>120;v={};
    }
    bool fork=false;
    int lastPad=-1,padRun=0;
    int spin[2]{},chestFx=0,slide=0;
    V slideFrom{};
    V waterfall(float u) const {
        float curve=1-(1-u)*(1-u);
        return {slideFrom.x+((side?211.f:29.f)-slideFrom.x)*curve,
                slideFrom.y+(165-slideFrom.y)*u};
    }
    void lightPearl(int i){
        if(crab || saveFx || (pearlsOn&(1<<i)))return;
        pearlsOn|=1<<i;sound=1;
        if(pearlsOn==7){crab=true;pearlsOn=0;saveFx=90;}
    }
    int bridge=0,mouth=0,spout=0,aim=0,rest=0,pearlsOn=0,saveFx=0,treasure=0;
    bool crab=false,caughtBall=false,loot=false,prevL=false,prevR=false;
    void swallow(int i){
        side=i;mouth=1;ball=whale(side);v={};sound=2;
    }
    int sight() const {
        int seq[]={0,1,2,1};
        return seq[(mouth/30)%4];
    }
    void strike(int i){
        gleam[i]=14;hits|=1<<(4+i);lights|=1<<i;
        if(lights==7){jackpot=true;prize=110;lights=0;}
    }
    bool harbor=false,landed=false;
    int layout=0;
    V rampStart{};
    int ascent=0;
    int launcher=0,warp=0,lights=0,prize=0,jet=0;
    int gleam[3]{};
    bool jackpot=false;
    float camera=0;
    void follow(){
        // Hold steady around each pair of flippers. Look ahead on the way down.
        float target=std::clamp(135-ball.y-std::clamp(v.y*5,-18.f,30.f),0.f,float(rise));
        if(travel)target=rise*travel/66.f;
        else if(slide)target=rise*std::max(0.f,1-slide/54.f);
        else if(mouth || spout)target=rise;
        else if(bridge>0)target=rise*bridge/42.f;
        else if(ride || waiting)target=0;
        else if(!launcher && !ascent)
            target*=std::clamp((88-ball.y-std::min(v.y,0.f)*4)/72,0.f,1.f);
        camera+=std::clamp((target-camera)*.19f,-11.f,11.f);
        camera=std::clamp(camera, std::clamp(36-ball.y,0.f,float(rise)),
                          std::clamp(215-ball.y,0.f,float(rise)));
        if(camera<.5f)camera=0;
    }
    static Edge upperBat(int side,float lift){
        Edge e=bat(side,lift);
        V offset={side?2.f:-2.f,-252};
        return {e.a+offset,e.b+offset};
    }
    V target(int area,int i) const {
        V p=jewels[area][i];
        if(area==0)p.x+=12*std::sin(clock*.031f);
        return p;
    }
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
    bool cartRock(int i) const {return i==2+layout%2 || i==5;}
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
    void upper(int island){
        for(Edge e:highWalls)contact(e,7,.12f);
        if(island)for(int i=0;i<2;i++){
            V p=switchPos(island,i);
            V d=ball-p;
            bool trigger=island==1 ? d.dot(d)<14*14 : contact({p,p},14,.32f,{},spin[i]?0.f:2.7f);
            if(trigger && !spin[i]){
                spin[i]=55;sound=2;lightPearl(i?2:0);
            }
        }
        if(island==0){
            for(int i=0;i<2;i++){
                contact(chutes[i],8,.12f);
                if(!spin[i] && ball.y>=-154 && ball.y<=-144 && (i?ball.x>188:ball.x<52)){
                    spin[i]=65;rest=0;sound=2;
                    for(int j=0;j<3;j++)if(!(pearlsOn&(1<<j))){lightPearl(j);break;}
                }
            }
            if(!rest)for(int i=0;i<2;i++){
                V d=ball-whale(i);
                if(d.dot(d)<13*13){swallow(i);return;}
            }
            // Paddle wheel redirects the ball on alternating sides.
            V p{120,-96};
            if(contact({p,p},22,.3f,{},jet?0.f:2.f) && !jet){
                v.x+=clock%120<60?3.f:-3.f;
                jet=22;sound=2;
                if(treasure){cashOut();return;}
            }
        }else if(island==1 && !warp){
            for(int i=0;i<2;i++){
                V d=ball-blossom(i);
                if(d.dot(d)<14*14){
                    if(treasure){cashOut();return;}
                    lightPearl(1);
                    ball=blossom(1-i);
                    v=harbor?V{i?3.8f:-3.8f,2.5f}:V{i?2.7f:-2.7f,-4.8f};warp=36;sound=2;
                    for(auto& p:trail)p=ball;
                    break;
                }
            }
        }else if(island==2){
            for(int i=0;i<2;i++){
                V p=ember(clock,i);
                if(contact({p,p},13,.32f,{},jet?0.f:3.f) && !jet){if(treasure){cashOut();return;}lightPearl(1);jet=15;sound=2;}
            }
        }
        for(int i=0;i<3;i++){
            V p=target(island,i);
            if(contact({p,p},18,gleam[i]?.12f:.55f,{},gleam[i]?0.f:3.6f) && !gleam[i]){
                strike(i);
            }
        }
    }
    void tick(int island,bool left,bool right){
        advance(island,left,right);
        follow();
    }
    void advance(int island,bool left,bool right) {
        hits=sound=0;bonus=jackpot=landed=caughtBall=loot=false;
        bool prevHeldR=prevR;
        bool press=(left && !prevL)||(right && !prevR);
        prevL=left;prevR=right;
        if(rest)--rest;
        for(int& f:spin)if(f)--f;
        if(chestFx)--chestFx;
        if(saveFx)--saveFx;
        for(int& f:gleam)if(f)--f;
        if(prize)--prize;
        if(jet)--jet;
        if(warp)--warp;
        for(int i=4;i>0;i--)trail[i]=trail[i-1];
        trail[0]=ball;
        clock=(clock+1)%36000;
        if(burst)--burst;
        if(lock)--lock;
        for(int& f:sparks)if(f)--f;
        for(int& f:flash) if(f) --f;
        if(cool)--cool;
        if(successFx)--successFx;
        if(waiting){
            if(press || waiting>=125){
                if(island==1 && press)side=right && !prevHeldR;
                perfect=press && (island==1 ? side==signal : pressure()<=8);
                waiting=0;travel=1;sound=2;
            }else ++waiting;
            return;
        }
        if(travel){
            ball=route(island,side,travel/66.f);
            if(++travel>66){
                travel=0;cool=210;sound=2;
                if(perfect){
                    successFx=75;strike(side?2:0);
                    if(island==2)for(int i=2;i<6;i++)if(visible(i)){
                        broken|=1<<i;sparks[i]=10;
                        if(openVent())event();
                        break;
                    }
                }
                if(island==1){
                    lightPearl(1);warp=36;ball=blossom(1-side);
                    for(auto& p:trail)p=ball;
                    v={side?2.7f:-2.7f,-4.8f};
                }else{
                    lightPearl(side?2:0);spin[side]=56;
                    v={side?-4.3f:4.3f,perfect?-2.f:2.f};
                }
            }
            return;
        }
        if(slide){
            if(chestFx>62)return;
            ball=waterfall(slide/62.f);
            if(++slide>62){slide=0;v={side?-.7f:.7f,2.8f};}
            return;
        }
        if(bridge>0){
            ball=skyway(side,bridge);
            if(++bridge>42){bridge=0;swallow(!side);}
            return;
        }
        if(mouth){
            if(press || mouth>=144){
                aim=sight();mouth=0;spout=1;sound=2;
            }else ++mouth;
            return;
        }
        if(spout){
            float u=spout/24.f;
            V start=whale(side),end=target(0,aim);
            ball=start+(end-start)*u;
            ball.y-=28*std::sin(3.141593f*u);
            if(++spout>24){
                spout=0;rest=100;strike(aim);
                v={aim==1?(side?3.f:-3.f):aim? -2.8f:2.8f,2.7f};
                ball.y+=18;
            }
            return;
        }
        if(ascent){
            float u=ascent/36.f;
            ball={rampStart.x+(120-rampStart.x)*u+42*std::sin(3.141593f*u),
                  rampStart.y-(rampStart.y+62)*u};
            if(++ascent>36){ascent=0;v={-3.5f,-6.f};}
            return;
        }
        if(launcher){
            ball=express(launcher);
            if(++launcher>52){
                launcher=0;
                v={island==0?-2.4f:-4.7f,-4.1f};
            }
            return;
        }
        if(ride){
            if(ride<=splitFrame && press)fork=true;
            if(ride==splitFrame && fork){
                ride=0;fork=false;bridge=1;lock=75;ball=skyway(side,0);event();return;
            }
            ball=wavePath(side,tideStep(ride));
            if(++ride>splitFrame+27){
                ride=0;lock=42;
                v={side?exitSpeed:-exitSpeed,2.1f};
                event();
            }
            return;
        }
        constexpr int steps=6;
        for(int k=0;k<steps;k++){
            v.y+=.105f/steps;
            float oldY=ball.y;
            ball=ball+v*(1.f/steps);
            if(oldY>=23 && ball.y<23 && v.y<0){
                v.y=std::min(v.y,-6.6f);
                sound=2;
            }
            for(int i=0;i<2;i++){
                auto paddle=ball.y<35?upperBat:bat;
                Edge old=paddle(i,lift[i]);
                lift[i]=std::clamp(lift[i]+((i?right:left)?.23f:-.14f)/steps,0.f,1.f);
                Edge now=paddle(i,lift[i]);
                bool rising=now.b.y<old.b.y;
                // Fade the motor in away from the pivot so early taps do not
                // keep pushing a returning ball back into the lane.
                float drive=std::clamp((std::abs(ball.x-now.a.x)-7.f)/12.f,0.f,1.f);
                if(contact(now,10,rising?.48f*drive:.15f,(now.b-old.b)*(steps*drive)) && rising)sound=1;
            }
            if(ball.y<31)upper(island);
            if(mouth || slide)return;
            if(ball.y>15)for(int i=0;i<4;i++)contact(rails[i],7,.12f);
            for(int i=4;i<6;i++)sling(rails[i]);
            {
                if(crab && ball.y>=256 && v.y>0){
                    crab=false;caughtBall=true;saveFx=65;sound=2;
                    ball={120,243};v={side?-1.4f:1.4f,-7.4f};return;
                }
                if(!crab && !saveFx)for(int i=0;i<3;i++){
                    if(island && i==1)continue;
                    V d=ball-pearls[i];
                    if(d.dot(d)<15*15)lightPearl(i);
                }
                if(!island)for(auto pier:piers)contact(pier,8,.12f);
                if(harbor){
                    V d=ball-bumper(island,gateIndex(island));
                    if(d.dot(d)<=23*23){landed=true;return;}
                }
            }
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
                        if(!cool && !harbor && cartRock(i)){boardRide(2);return;}
                    }
                }
            }
            for(int i=0;i<4;i++){
                if(harbor && i==gateIndex(island))continue;
                V p=bumper(island,i);
                // Allow an ejected ball to travel through the open vent.
                if(island==2 && i==3 && openVent() && flash[i])continue;
                if(contact({p,p},i==3?16:20,flash[i]?.12f:.91f,{},flash[i]?0:2.6f) && !flash[i]){
                    hits|=1<<i; flash[i]=10;
                    // A glancing orbit between the ceiling and one volcano pad can repeat indefinitely.
                    if(island==2){
                        padRun=lastPad==i?padRun+1:1;lastPad=i;
                        if(padRun>=4 && i<2 && v.y<0){
                            v={i?-2.3f:2.3f,-4.5f};padRun=0;
                        }
                    }
                    if(island==1 && i==2){event();if(!cool){boardRide(1);return;}}
                    if(island==2 && i==3 && openVent()){
                        v={ball.x<120?-2.f:2.f,-7.f};event();
                    }
                }
            }
            float speed=v.dot(v);
            if(speed>81) v=v*(9/std::sqrt(speed));
        }
        if((hits&8) && !(island==2 && openVent())){
            rampStart=ball;ascent=1;
        }
        v=v*.999f;
        if(v.dot(v)<.18f && ball.y<233 && (ball.y<201 || ball.x<66 || ball.x>174)){
            if(++stuck>55){v={ball.x<120?2.7f:-2.7f,-4};stuck=0;}
        } else stuck=0;
    }
};
}
