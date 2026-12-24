#pragma once
#include "art.h"
#include "sumo.h"

namespace uri::party {
constexpr Color brown=hex(0x6b3438),sand=hex(0xf1b963),cream=hex(0xffdf9a);
constexpr Color belts[]={hex(0x147ad6),hex(0xcd2044),hex(0x0c9183),hex(0x7541ac)};
inline Sprite head(int id,bool angry) {
    Color coat[]={hex(0xe57b30),hex(0xe86166),hex(0x40ada1),hex(0x8661ba)};
    Color shade[]={hex(0xb54c2b),hex(0xb62b4d),hex(0x147078),hex(0x57306a)};
    auto h=Sprite::fromArt({
        "......0000...........",
        ".....088880..........",
        "......0000...........",
        "..000.0660.000.......",
        ".01110000001110......",
        ".01511111111510......",
        ".01112211221110......",
        "..01112211221110.....",
        "..03111111111110.....",
        ".0331111111111110....",
        ".0311221110031110....",
        ".031111111040111000..",
        ".0311111110001205550.",
        ".0311155511222050550.",
        ".0331555511222050550.",
        "..033111122222055550.",
        "..03332222222220000..",
        "...0333222202220.....",
        "....00332222200......",
        "......0000000........"
    },{ink,coat[id],cream,shade[id],white,hex(0xff9890),gold,red,hex(0x443553)});
    if(angry) for(int i=8;i<14;i++) h.px[(8+(i-8)/3)*h.w+i]=ink;
    return h;
}
inline void wrestler(Screen& s,const Rikishi& a,int id,int t,int lift,bool crouch,bool down) {
    static const Sprite faces[]={head(0,0),head(1,0),head(2,0),head(3,0),
                                 head(0,1),head(1,1),head(2,1),head(3,1)};
    int d=a.face,x=int(a.x),y=195-lift;
    bool palm=a.move==Palm,drive=a.move==Drive || a.move==Charge;
    bool lean=crouch || a.move==Brace || drive;
    bool hurt=a.move==Recoil || down;
    int stride=(a.step/5)%2?3:-3;
    if(!a.step || lean) stride=0;
    int h=y-23+(lean?7:0)+(down?12:0)+int(std::sin(t*.14)*1.6);
    int tilt=(lean?6:hurt?-7:palm?4:0)*d;
    Color coat=faces[id].at(8,9),belt=belts[id];
    auto limb=[&](int u,int v,int rx,int ry,Color c){
        disc(s,u,v,rx+2,ink,ry+2);disc(s,u,v,rx,c,ry);
    };
    disc(s,x,197,25,brown,5);
    for(int q:{-1,1}) {
        int foot=x+d*q*(lean?17:12)+stride;
        limb(foot,y-6,7,6,coat);
        limb(foot+d*2,y-1,8,3,brown);
    }
    limb(x,h,18,16,coat);
    disc(s,x+d*5,h-1,11,cream,12);
    s.roundRect(x-19,h+3,39,10,belt,ink);
    s.hline(x-16,h+5,33,hues[id]);
    s.roundRect(x+d*9-5,h+6,11,11,belt,ink);
    s.hline(x+d*9-3,h+10,7,gold);
    s.roundRect(x-d*19-4,h+3,9,8,belt,ink);
    int hx=x+tilt,hy=h-18+(lean?2:0);
    int reach=palm?32:drive?25:lean?19:15;
    int handY=h-(a.move==Throw?34:palm?13:drive?5:1);
    limb(x+d*reach,handY,6,7,coat);
    s.blit(faces[id+(lean||palm?4:0)],hx-20,hy-22,{d<0,2});
    int arm=x+d*(reach-7);
    limb((arm+x)/2,handY+3,palm?12:9,6,coat);
    limb(arm,handY,6,7,cream);
    s.vline(arm+d*3,handY-4,7,brown);
    if(hurt) {
        star(s,hx-16,hy-21,white);star(s,hx+8,hy-25,gold);
    }
}
inline void stadium(Screen& s,int t) {
    s.gradientV(0,0,240,288,hex(0x41193f),hex(0xff8955));
    for(int i=0;i<12;i++) {
        int x=i*20;
        s.fillRect(x,40,18,36,i%2?hex(0x982755):hex(0xa43444));
        disc(s,x+8,64,9,i%2?hex(0x982755):hex(0xa43444));
        disc(s,x+8,55,5,cream);disc(s,x+8,55,3,red);
    }
    for(int j=0;j<2;j++) {
        int y=85+j*21;
        for(int i=0;i<13;i++) {
            int x=i*21-5-(j?9:0);
            boar(s,x,y-((t+i*7)/9%3),(i+j)%4);
        }
        s.fillRect(0,y+7,240,6,brown);s.hline(0,y+7,240,gold);
    }
    for(int x:{12,227}) {
        s.vline(x,38,27,ink);disc(s,x,65,10,ink,15);disc(s,x,65,8,red,13);
        for(int j=-8;j<10;j+=5) s.hline(x-6,65+j,13,pink);
        s.fillRect(x-4,79,9,4,gold);
    }
    s.fillRect(0,138,240,100,brown);
    disc(s,120,181,144,wood,61);
    disc(s,120,175,143,sand,59);
    for(int i=0;i<116;i++) s.hline((i*97)%240,144+(i*29)%73,2,i%2?cream:wood);
    disc(s,120,177,101,brown,44);disc(s,120,177,98,cream,41);
    disc(s,120,177,92,sand,35);
    for(int i=0;i<48;i++) {
        auto v=radial(i*.1309f,1);
        disc(s,120+int(v.x*96),177+int(v.y*39),2,wood,1);
    }
    for(int j=0;j<26;j++) for(int sign:{-1,1})
        s.hline(120+sign*(19+j/6),165+j,4,white);
    for(int x:{24,216}) s.fillRect(x-3,171,6,13,white);
}
inline void sumoDraw(Screen& s,const Bout& m,int t,bool ready) {
    stadium(s,t);
    for(int i=0;i<3;i++) disc(s,109+i*11,51,3,i<m.wins?gold:ink);
    s.fillRect(0,0,240,40,ink);
    mid(s,6,"うりぼう",gold,1,48);mid(s,6,foes[m.round],white,1,191);
    for(int i=0;i<2;i++){
        int x=i?143:5,amount=int((i?m.cpu:m.me).energy*.91f);
        s.roundRect(x,19,93,10,brown,white);
        if(amount>0) s.fillRect(x+1+(i?91-amount:0),21,amount,6,amount<24?red:i?pink:mint);
    }
    mid(s,10,std::to_string((Bout::length-m.clock+59)/60),white,2);
    mid(s,30,std::to_string(m.round+1)+"/3",gold);
    int lift=m.throwTime?int(53*std::sin(m.throwTime*.1309f)):0;
    bool low=ready || m.clock<12;
    if(lift>0) {
        // Rotate a locally drawn wrestler around the hip during the throw.
        static Screen pose;
        pose.clear(kClear);
        Rikishi a=m.cpu;a.x=120;
        wrestler(pose,a,m.round+1,t,0,false,false);
        float angle=-m.me.face*(24-m.throwTime)*.261799f;
        float co=std::cos(angle),si=std::sin(angle);
        disc(s,int(m.cpu.x),197,21,wood,4);
        for(int y=-43;y<=43;y++) for(int x=-43;x<=43;x++) {
            int u=120+int(std::round(x*co+y*si)),v=164+int(std::round(y*co-x*si));
            if(v>=195 || pose.get(u,v)==kClear) continue;
            s.pset(int(m.cpu.x)+x,164-lift+y,pose.get(u,v));
        }
    } else wrestler(s,m.cpu,m.round+1,t,0,low || m.windup,m.breakTime && m.won);
    wrestler(s,m.me,0,t,0,low,m.breakTime && !m.won);
    if(m.dust) for(int i=-3;i<=3;i++)
        disc(s,int(m.dustX)+i*(20-m.dust)/2,196-(i*i+m.dust)%9,m.dust/4+1,white);
    if(m.hit && !m.throwTime) for(int i=0;i<11;i++){
        V v=radial(i*.571f,33-m.hit);
        star(s,int((m.me.x+m.cpu.x)*.5f+v.x),162+int(v.y),i%2?white:gold);
    }
    if(m.breakTime) {
        s.roundRect(39,70,162,47,ink,gold);
        mid(s,77,m.won?"かち！":"まけ",m.won?gold:pink,2);
        mid(s,100,m.clock>=Bout::length?"はんてい":m.last==Rest?"おしだし":moves[m.last]);
    } else if(ready || m.clock<20) {
        s.roundRect(63,73,114,30,ink,cream);
        mid(s,80,ready?"みあって":"はっけよい！",gold,2);
    }
    else if(m.windup) {
        int x=std::clamp(int(m.cpu.x),43,197);
        s.roundRect(x-42,79,85,28,ink,red);
        mid(s,83,moves[m.intent],white,1,x);
        mid(s,95,m.intent==Palm?"B ガード":m.canThrow()?"B なげ！":"かまえ",m.canThrow()?gold:white,1,x);
    } else if(m.hit || m.throwTime || m.tied()) {
        s.roundRect(61,56,118,24,ink,cream);
        if(m.hit || m.throwTime) mid(s,60,moves[m.last],m.attacker?pink:gold,2);
        else mid(s,64,"くみあい",white);
    }
    s.fillRect(0,237,240,51,ink);
    mid(s,244,"← → すりあし    A はりて",white);
    mid(s,258,"A ながおし より   B まもる",cream);
    mid(s,273,m.me.energy<15?"ボタンを はなして かいふく":"あいての つっこみに B で なげ",gold);
}
}
