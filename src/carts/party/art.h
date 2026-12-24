#pragma once
#include "games.h"
#include "../../core/screen.h"
#include <string>

namespace uri::party {
constexpr Color ink=hex(0x271d42),white=hex(0xfff9df),gold=hex(0xffdb49),red=hex(0xf44560),
    pink=hex(0xff9299),mint=hex(0x55f2bd),blue=hex(0x3186e5),wood=hex(0xae5536);
constexpr Color hues[]={gold,pink,mint,hex(0xa59bff)};
inline void mid(Screen& s,int y,const std::string& str,Color col=white,int scale=1,int x=120) {
    s.bigText(x-Screen::textWidth(str)*scale/2,y,str,col,ink,scale);
}
inline void disc(Screen& s,int x,int y,int r,Color c,int ry=0) {
    if(!ry) ry=r;
    for(int j=-ry;j<=ry;j++) {
        int dx=int(r*std::sqrt(1.f-float(j*j)/(ry*ry)));
        s.hline(x-dx,y+j,dx*2+1,c);
    }
}
inline void star(Screen& s,int x,int y,Color c) {
    s.hline(x-3,y,7,c); s.vline(x,y-4,9,c);s.fillRect(x-1,y-1,3,3,c);
}
inline Sprite pig(int i) {
    Color body[]={hex(0xe78237),hex(0xe65578),hex(0x32bfa6),hex(0x8961d5)};
    return Sprite::fromArt({
        "...000.......000...",
        "..011100000001110..",
        "..015111222111510..",
        "..011221121122110..",
        "..012211111112210..",
        ".01111111111111110.",
        ".01111111111111110.",
        "0111100111110011110",
        "0111130111113011110",
        "0111100444440011110",
        "0155544444444455510",
        "0111444044404441110",
        ".01124404440442110.",
        ".01222444444422210.",
        "..012222222222210..",
        "...0666666666660...",
        "...0000000000000...",
        "....00.......00...."
    },{ink,body[i],i?hues[i]:hex(0xffcd78),white,hex(0xffb690),pink,hues[i]});
}
inline void boar(Screen& s,int x,int y,int i,int scale=1) {
    static const Sprite sprites[]={pig(0),pig(1),pig(2),pig(3)};
    s.blit(sprites[i],x-9*scale,y-9*scale,{false,scale});
}
inline void sea(Screen& s,int t,bool ice=false) {
    s.gradientV(0,0,240,288,ice?hex(0x5447a8):hex(0x12509c),ice?blue:hex(0x1acfc8));
    for(int i=0;i<65;i++) {
        int x=(i*97+t/(4+i%5))%270-15,y=(i*47)%288;
        s.hline(x,y,6+i%15,hex(0x69deed));
        if(i%5==0) star(s,x,y,white);
    }
}
inline void arena(Screen& s,const Round& g,int t) {
    bool ice=g.game==Goal;
    sea(s,t,ice);
    int r=int(g.radius);
    disc(s,120,148,r+4,ink);
    disc(s,120,146,r+3,ice?blue:wood);
    disc(s,120,139,r+3,ink);
    disc(s,120,139,r+1,g.game==Sumo && g.frame<175?mint:white);
    disc(s,120,139,r,ice?blue:hex(0xcd6340));
    disc(s,120,139,r-5,ice?hex(0xadf4ff):hex(0xffcb78));
    for(int j=12;j<r-8;j+=14) {
        disc(s,120,139,r-j,ice?hex(0x8fe5ff):hex(0xf7b665));
        disc(s,120,139,r-j-2,ice?hex(0xadf4ff):hex(0xffcb78));
    }
    for(int i=0;i<32;i++) {
        V p=radial(i*.19635f,r-2);
        disc(s,120+int(p.x),139+int(p.y),1,white);
    }
    if(ice) {
        s.vline(120,47,184,blue);
        s.fillRect(212,107,10,65,red);
        for(int j=0;j<64;j+=12) s.fillRect(212,107+j,10,5,white);
        mid(s,135,">>",gold,1,201);
    }
    if(g.game==King) {
        disc(s,120,139,32,wood);disc(s,120,139,30,g.b[0].p.len()<30?mint:gold);
        mid(s,135,"★",white);
    }
    if(g.starReady()) {
        int x=120+int(g.nut.x),y=139+int(g.nut.y);
        disc(s,x,y,11+t/10%2,ink);
        mid(s,y-8,"★",gold,2,x);
    }
    if(g.game==Harvest) {
        int x=120+int(g.nut.x),y=139+int(g.nut.y);
        disc(s,x,y,9,ink);disc(s,x,y,7,gold);s.fillRect(x-8,y-6,17,5,wood);
        s.fillRect(x-1,y-11,3,6,ink);star(s,x+7,y-8,white);
    }
    for(auto h:g.rain) if(h.timer) {
        int x=120+int(h.p.x),y=139+int(h.p.y);
        disc(s,x,y,30,red);disc(s,x,y,28,hex(0xff997c));
        disc(s,x,y,h.timer*26/52+1,red);
        mid(s,y-6,"!",white,2,x);
        y-=h.timer*2;
        for(int k=0;k<8;k++) {
            V p=radial(k*.785f+t*.06f,11);
            disc(s,x+int(p.x),y+int(p.y),3,ink);
        }
        disc(s,x,y,11,ink);disc(s,x,y,9,wood);star(s,x-3,y-3,gold);
    }
    for(int i=g.count-1;i>=0;i--) {
        auto a=g.b[i];
        if(a.out) continue;
        int x=120+int(a.p.x),y=139+int(a.p.y);
        if(a.dash) for(int k=1;k<=4;k++) disc(s,x-int(a.v.x*k),y-int(a.v.y*k),10-2*k,i?white:gold);
        disc(s,x,y+8,12,ice?blue:wood,5);
        if(i && g.game==Smash) {
            s.roundRect(x-10,y-10,21,21,wood,ink);
            for(int j=-6;j<10;j+=6) s.vline(x+j,y-9,19,hex(0xe59449));
            for(int j:{-7,5}) s.fillRect(x-10,y+j,21,3,ink);
            disc(s,x,y-9,10,ink,4);disc(s,x,y-9,8,hex(0xe59449),3);
        } else if(i && ice) {
            disc(s,x,y,12,ink);disc(s,x,y,10,white);disc(s,x,y,5,blue);
        } else {
            if(!i || a.warn) {
                V p=a.face*16;
                disc(s,x+int(p.x),y+int(p.y),4,ink);
                disc(s,x+int(p.x),y+int(p.y),3,i?red:gold);
            }
            if(!i) {disc(s,x,y,12,ink);disc(s,x,y,11,gold);}
            boar(s,x,y-(a.v.len()>.8f?(t/5)%2:0),i);
            if(g.boost==i) {
                star(s,x-12,y-8,gold);star(s,x+12,y-8,white);
                mid(s,y-17,"★",gold,1,x);
            }
            if(a.warn) mid(s,y-24,"!",red,2,x);
            else if(a.stun) star(s,x,y-13,white);
            else if(!i) mid(s,y-27,"YOU",gold,1,x);
        }
    }
    for(int i=0;i<g.count;i++) if(g.foam[i]) {
        int age=26-g.foam[i];
        int x=120+int(g.splashes[i].x),y=139+int(g.splashes[i].y);
        for(int j=-3;j<=3;j++) {
            int h=age*(24-age-std::abs(j)*2)/5;
            disc(s,x+j*age/3,y-h,1+g.foam[i]/8,j%2?white:mint);
        }
    }
    if(g.flash) for(int i=0;i<9;i++) {
        V p=g.spark+radial(i*.698f,32-2*g.flash);
        star(s,120+int(p.x),139+int(p.y),i%2?gold:white);
    }
}
}
