#pragma once
#include "../../core/screen.h"
#include "game.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace uri::gravity::artwork {
constexpr auto white=hex(0xf8faff), mint=hex(0x54f8e0), ink=hex(0x090c20),
               violet=hex(0x514286), pink=hex(0xff6098), dim=hex(0xadaad8);
constexpr Color colors[]={ink,mint,pink,hex(0xffce48),hex(0xab84ff)};

inline void center(Screen& s,int y,std::string_view msg,Color color,int scale=1) {
    s.bigText(120-Screen::textWidth(msg)*scale/2,y,msg,color,ink,scale);
}

inline void gem(Screen& s,int x,int y,int id,int skin=0) {
    if (!id) return;
    int kind=kindOf(id);
    id=colorOf(id);
    Color c=kind==Metal?dim:kind==Wild?white:colors[id];
    constexpr Color sunset[]={ink,hex(0xff963d),hex(0xfe5b83),hex(0xffe995),hex(0x8ea4ff)};
    constexpr Color aurora[]={ink,hex(0x66ff93),hex(0x72ddff),hex(0xffe751),hex(0xed83ff)};
    if (kind!=Metal && kind!=Wild && skin) c=skin==1?sunset[id]:aurora[id];
    s.roundRect(x,y,16,16,mix(c,ink,11),mix(c,ink,6));
    for (int j=1;j<15;++j) {
        int edge=j==1 || j==14 ? 3 : j==2 || j==13 ? 2 : 1;
        for (int i=edge;i<16-edge;++i) {
            int depth=std::min({i,j,15-i,15-j});
            Color face=depth>=4 ? mix(c,white,5) :
                       j==depth ? mix(c,white,10) :
                       i==depth ? c : mix(c,ink,i+j>19?8:4);
            s.pset(x+i,y+j,face);
        }
    }
    s.hline(x+3,y+1,7,white);
    s.vline(x+2,y+2,3,white);
    s.pset(x+13,y+12,c);
    constexpr const char* marks[]={"","◆","●","▲","■"};
    constexpr const char* icons[]={"","B","!","+","★","X","#"};
    s.text(x+4,y+4,kind?icons[kind]:marks[id],mix(c,ink,13));
    if (kind) s.hline(x+4,y+13,8,white);
}

inline void stars(Screen& s,unsigned t) {
    s.gradientV(0,0,240,288,hex(0x080d26),hex(0x421d66));
    for (unsigned i=1;i<174;++i) {
        int x=(i*177+i*i*13)%241, y=(i*73+t/(4+5*(i%3)))%288;
        int light=std::abs(int((i*7+t/3)%30)-15);
        if (i%19==0 && light>9) {
            s.hline(x-2,y,5,violet);
            s.vline(x,y-2,5,violet);
        }
        s.pset(x,y,mix(violet,white,light));
    }
}

// A tilted ring passes behind the planet on its far side.
inline void orbit(Screen& s,unsigned t) {
    auto ring=[&](int side){
        for (int x=-109;x<=109;++x) {
            int y=82-x/5+side*int(std::sqrt(109*109-x*x)*0.25);
            s.vline(120+x,y,4,violet);
            s.pset(120+x,y+1,mix(mint,white,(x+109)/16));
            s.pset(120+x,y+7,dim);
        }
    };
    ring(-1);
    for (int y=-61;y<=61;++y) {
        int w=int(std::sqrt(61*61-y*y));
        for (int x=-w;x<=w;++x) {
            int r=x*x+y*y;
            int band=(y+x/4+x*x/600+100+int(t/12%64))%16;
            Color c=mix(hex(0x201740),hex(0x9060ec),std::clamp(7-(x+y)/7,0,16));
            if (band<4) c=mix(c,pink,3);
            if (r>3400) c=mix(c,mint,6);
            s.pset(120+x,82+y,r>3570?mint:c);
        }
    }
    ring(1);
}

// Custom slanted 5x7 lettering with a swept metallic highlight.
inline void logo(Screen& s,unsigned t) {
    constexpr int glyph[][7]={
        {15,16,16,23,17,17,15},{30,17,17,30,20,18,17},{14,17,17,31,17,17,17},
        {17,17,17,17,17,10,4},{31,4,4,4,4,4,31},{31,4,4,4,4,4,4},{17,17,10,4,4,4,4},
        {15,16,16,14,1,1,30},{17,17,17,31,17,17,17},{31,16,16,30,16,16,16}
    };
    constexpr int order[]={0,1,2,3,4,5,6,7,8,4,9,5};
    for (int pass=0;pass<2;++pass) for (int i=0;i<12;++i) {
        int scale=i<7?5:6;
        for (int j=0;j<7;++j) for (int k=0;k<5;++k) {
            if (!(glyph[order[i]][j] & (16>>k))) continue;
            int x=(i<7?14:30)+scale*((i<7?i:i-7)*6+k)+6-j;
            int y=(i<7?40:82)+j*scale;
            if (!pass) s.fillRect(x-2,y-2,scale+4,scale+7,ink);
            else {
                Color c=i<7?mix(white,hex(0x769cff),j*2):mix(mint,hex(0x0980bd),j*2);
                if (std::abs(int(t*3%420)-x)<10) c=white;
                s.fillRect(x,y,scale,scale,c);
                if (!j) s.hline(x,y,scale,white);
            }
        }
    }
}

struct Effects {
    int sweep=0, burst=0, clear=0;
    std::array<int,100> debris{};
    void advance() {
        if (sweep) --sweep;
        if (burst) --burst;
        if (clear) --clear;
    }
    void capture(const Game& g) {
        burst=24;
        for (int i=0;i<100;++i) debris[i]=g.marked[i]?g.board[i]:0;
    }
    void draw(Screen& s,const Game& g) const {
        Point d=dirs[g.gravity];
        if (sweep) {
            int z=(24-sweep)*10-105;
            for (int i=-9;i<=9;++i) {
                int b=z-(i*i%5)*5;
                for (int j=0;j<16;++j) {
                    int a=b-j;
                    if (std::abs(a)>98) continue;
                    s.pset(120+d.x*a+d.y*i*10,148+d.y*a+d.x*i*10,mix(mint,violet,j));
                }
            }
        }
        if (burst) {
            int age=24-burst;
            for (int i=0;i<100;++i) if (debris[i]) {
                for (int k=0;k<6;++k) {
                    int a=age*(2+(k+i)%3)/2;
                    int x=30+i%10*20+a*((17*k+i)%7-3)/3+d.x*age*age/28;
                    int y=58+i/10*20+a*((5*k+i)%7-3)/3+d.y*age*age/28;
                    if (y>43 && y<257)
                        s.fillRect(x,y,burst>10?2:1,2,k%3?colors[colorOf(debris[i])]:white);
                }
            }
        }
        if (clear || (g.phase==Phase::Flash && g.chain>1)) {
            char msg[24];
            std::snprintf(msg,sizeof msg,"%d CHAIN",g.chain);
            int y=clear?138:((g.gravity==2)?191:85);
            int w=clear?88:72;
            s.blendRect(120-w,y-8,w*2,32,ink,15);
            s.hline(120-w,y-8,w*2,clear?mint:pink);
            s.hline(120-w,y+23,w*2,clear?mint:pink);
            center(s,y,clear?"ALL CLEAR":msg,clear?mint:white,2);
            if (clear) for (int i=0;i<36;++i) {
                int r=18+(40-clear)*3;
                int x=120+int(r*std::cos(i*0.174533)), yy=146+int(r*std::sin(i*0.174533));
                if (yy>45 && yy<251 && std::abs(yy-146)>17) s.fillRect(x,yy,3,3,colors[i%4+1]);
            }
        }
    }
};
}
