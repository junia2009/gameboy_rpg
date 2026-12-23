#pragma once
#include "../../core/screen.h"
#include "match.h"

namespace uri::rally {
struct Kit { Color hair,gloss,shirt,trim,skin; };
constexpr Kit kits[]={
    {hex(0x6c3436),hex(0xc35c40),hex(0xf8415c),hex(0xffcb49),hex(0xffd29a)},
    {hex(0x30243e),hex(0x684066),hex(0xff772a),hex(0xffda55),hex(0xe89b69)},
    {hex(0x295086),hex(0x489ccc),hex(0x48aeff),hex(0xffb8db),hex(0xffdbb1)},
    {hex(0xb55c2f),hex(0xffc34b),hex(0x8b63eb),hex(0xfff169),hex(0xffc089)},
    {hex(0x822f62),hex(0xee6592),hex(0xff6bb2),hex(0x9d83ff),hex(0xffcfac)},
    {hex(0x556590),hex(0xcad9ff),hex(0x383262),hex(0x6deaff),hex(0xffd6bd)},
    {hex(0x50305a),hex(0x945081),hex(0x3aebbb),hex(0xff7399),hex(0xffd6aa)}
};
constexpr int hero=6;
// Transparent pixel shapes shared by the match and the larger menu portraits.
inline void head(Screen& s,int x,int y,int id,int t,int scale,bool back,int mood,int sway) {
    const auto& k=kits[id];
    constexpr auto dark=hex(0x171630), light=hex(0xfffcf1);
    auto rect=[&](int a,int b,int w,int h,Color c) {
        s.fillRect(x+a*scale,y+b*scale,w*scale,h*scale,c);
    };
    auto disk=[&](int a,int b,int w,int h,Color c) {
        for(int j=-h;j<=h;j++) {
            int r=int(std::sqrt(1.f-float(j*j)/((h+.35f)*(h+.35f)))*w+.45f);
            rect(a-r,b+j,2*r+1,1,c);
        }
    };
    if(id==2 || id==4 || (id==hero && !back)) for(int d:{-1,1}) {
        if(id==hero && d<0) continue;
        int a=d*(id==hero?9:8)+sway,b=id==4?-6:id==hero?-3:3;
        disk(a,b,4,4,dark); disk(a,b,3,3,k.hair);
        rect(a-2,b-2,3,1,k.gloss);
        if(id!=4) {rect(a,b+3,3,2,dark);rect(a,b+3,2,1,k.hair);}
        rect(d*7-1,b-2,3,2,k.trim);
    }
    if(id==0 || id==1 || id==3 || id==5) for(int i=-2;i<=2;i++) {
        int a=i*3,b=-8+std::abs(i);
        int h=id==1?4:2;
        rect(a,b-h,2,h+2,dark); rect(a-1,b-h+1,2,h+2,k.hair);
    }
    disk(0,0,9,8,dark); disk(0,0,8,7,k.hair);
    disk(-1,-3,6,4,k.gloss); disk(0,-2,7,3,k.hair);
    rect(-5,-5,3,1,light); rect(-1,-6,2,1,k.gloss);
    if(back) {
        rect(-9,-2,19,3,k.shirt); rect(-8,-2,17,1,light);
        rect(-7,2,3,1,k.gloss); rect(-5,3,2,1,k.gloss);
        for(int j=-1;j<=1;j++) rect(j*3-1,5,2,2,dark);
        int tail=6+sway;
        disk(tail,4,5,5,dark); disk(tail,4,4,4,k.hair);
        rect(tail+2,6,4,2,dark);rect(tail+2,6,3,1,k.gloss);
        rect(tail-2,2,5,1,k.gloss); rect(tail+2,3,1,2,k.gloss);
        rect(tail-2,1,4,1,k.gloss);
        rect(0,-1,3,4,k.trim); rect(5,-2,3,5,k.trim);
        rect(3,0,2,2,light);
        return;
    }
    disk(0,3,8,6,dark); disk(0,3,7,5,k.skin);
    for(int d:{-1,1}) {
        rect(8*d,2,1,3,k.skin);
        rect(5*d-1,5,3,1,hex(0xff8c82));
        int a=4*d-1;
        if(mood>0) {
            rect(a,3,3,1,dark);rect(a+1,2,1,1,dark);
        } else if((t+id*37)%173<6 || mood<0) rect(a,4,3,1,dark);
        else {
            rect(a,2,3,3,dark); rect(a,2,1,1,light);
            rect(a+1,4,1,1,k.hair);
        }
        if(id==1 || id==5) rect(a+(d<0?1:0),1,2,1,dark);
    }
    rect(-1,6,3,1,dark);
    if(mood>=0) rect(0,7,1,1,mood?dark:hex(0xd05a59));
    else rect(0,5,1,1,dark);
    if(id==1 || id==0 || id==hero) {
        rect(-9,-3,19,3,k.shirt); rect(-8,-3,17,1,light);
        rect(-7,0,15,1,k.hair);
        if(id!=1) {rect(-8,-1,15,2,dark);rect(-7,-1,13,1,light);}
        rect(4,-2,2,2,k.trim);
        if(id==hero) {rect(7,-5,4,3,k.trim);rect(9,-6,2,2,light);}
    } else {
        for(int j=-7;j<=7;j++) {
            int len=id==5?6-(j+7)%6:3+(j*j+id)%3;
            rect(j,-4,1,len,k.hair);
            if(j%3==0) rect(j,-4,1,2,k.gloss);
        }
        rect(-8,-1,2,5,k.hair);rect(7,-1,2,5,k.hair);
        if(id==2 || id==4) {rect(-7,-3,4,2,k.trim);rect(-6,-4,2,4,light);}
        if(id==3) rect(4,-4,3,2,light);
    }
}
inline void portrait(Screen& s,int x,int y,int id,int t) {
    auto& k=kits[id];
    int bob=int(std::round(std::sin(.075f*t)));
    for(int i=0;i<12;i++) {
        int w=std::min(17,9+i);
        s.hline(x-w,y+13+i,2*w+1,i<3?k.trim:i==11?hex(0x091431):k.shirt);
    }
    s.fillRect(x-2,y+17,6,5,hex(0xfffcf1));
    head(s,x,y+bob,id,t,2,false,0,bob);
}
struct Motion {
    float gait=0,run=0,lean=0,ready=0,reach=0,turn=1;
    float direction=1;
    void advance(const Player& p,float dx,float dy,bool set,bool dive) {
        float d=std::hypot(dx,dy);
        if(dive) direction=p.vx>0?1.f:-1.f;
        if(d>10) { *this={}; return; }
        gait=std::fmod(gait+d*.145f,6.283185f);
        run+=(std::min(1.f,d*.52f)-run)*.35f;
        lean+=(std::clamp(dx,-3.f,3.f)-lean)*.38f;
        ready+=(float(set)-ready)*.4f;
        reach+=(float(dive)-reach)*(dive?.46f:.29f);
        turn+=(p.side-turn)*.36f;
    }
};
}
