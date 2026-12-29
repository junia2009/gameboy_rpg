#pragma once
#include "../../core/art.h"
#include "rules.h"
#include <string>

namespace uri::cards {
using std::string;
using std::to_string;
constexpr Color ink=hex(0x111932), paper=hex(0xfff5db), gold=hex(0xffca65),
    mint=hex(0x8bf5c7), red=hex(0xc82849), jade=hex(0x116357), pink=hex(0xff94a2);
inline void center(Screen& s,int y,std::string_view msg,Color c=paper,int size=1,int x=120) {
    s.bigText(x-Screen::textWidth(msg)*size/2,y,msg,c,ink,size);
}
inline void mascot(Screen& s,int x,int y,int frame,int style,int z=1) {
    s.blit(art::uribo(frame),x,y,{.scale=z});
    if(style&4) {
        s.fillRect(x+6*z,y-4*z,8*z,6*z,ink);
        s.fillRect(x+6*z,y,8*z,z,red);
        s.fillRect(x+4*z,y+z,12*z,z,gold);
        s.fillRect(x+7*z,y-3*z,z,3*z,paper);
        s.fillRect(x+12*z,y+8*z,4*z,2*z,red);
        s.fillRect(x+13*z,y+8*z,z,z,gold);
    }
}
inline void felt(Screen& s,int style) {
    s.clear(ink);
    s.roundRect(3,3,234,282,hex(0x633647),gold);
    s.roundRect(7,7,226,274,jade,gold);
    s.gradientV(9,9,222,270,style&2?hex(0x241639):hex(0x0a373d),style&2?hex(0x683277):jade);
    for(int y=12;y<278;y+=4) for(int x=12+y%8;x<230;x+=8)
        s.pset(x,y,mix(s.get(x,y),mint,1));
    for(int x=15;x<230;x+=14) {
        s.fillRect(x,4,3,2,paper);
        s.fillRect(x,282,3,2,paper);
    }
}
inline void symbol(Screen& s,int x,int y,int type,int z) {
    constexpr int mask[4][7]={
        {8,28,62,127,107,8,28},{54,127,127,62,28,8,0},
        {8,28,62,127,62,28,8},{28,28,8,119,119,8,28}};
    for(int j=0;j<7;j++) for(int i=0;i<7;i++)
        if(mask[type][j]&(1<<i)) s.fillRect(x+i*z,y+j*z,z,z,type==1||type==2?red:ink);
}
inline void card(Screen& s,int x,int y,int id,bool chosen=false,int style=0) {
    if(chosen) s.roundRect(x-2,y-2,43,60,gold,gold);
    s.roundRect(x+1,y+3,39,56,ink,ink);
    s.roundRect(x,y,39,56,paper,ink);
    if(id<0) {
        Color line=style&1?hex(0x338ad0):red;
        s.rect(x+2,y+2,35,52,line);
        s.fillRect(x+4,y+4,31,48,style&1?hex(0x132660):hex(0x732342));
        for(int i=0;i<5;i++) for(int j=0;j<8;j++) {
            int u=x+7+i*6,v=y+7+j*6;
            s.hline(u-2,v,5,line); s.vline(u,v-2,5,line); s.pset(u,v,gold);
        }
        s.roundRect(x+7,y+18,25,20,ink,gold);
        mascot(s,x+9,y+22,0,style);
        return;
    }
    int r=rank(id),t=suit(id);
    const char* names[]={"2","3","4","5","6","7","8","9","10","J","Q","K","A"};
    Color c=t==1||t==2?red:ink;
    s.text(x+3,y+3,names[r-2],c);
    s.text(x+(r==10?20:28),y+45,names[r-2],c);
    symbol(s,x+28,y+3,t,1);
    symbol(s,x+4,y+45,t,1);
    if(r==14) symbol(s,x+9,y+18,t,3);
    else if(r>10) {
        s.roundRect(x+5,y+13,29,30,hex(0xf3ce83),c);
        mascot(s,x+9,y+22,r%2,style);
        if(!(style&4)) for(int i=0;i<3;i++) s.fillRect(x+14+i*5,y+17,3,5,c);
        s.hline(x+14,y+21,13,c);
        symbol(s,x+16,y+35,t,1);
    } else {
        int rows=r>=8?4:r>=6?3:r>=4?2:1;
        if(r<4) { symbol(s,x+16,y+13,t,1); symbol(s,x+16,y+36,t,1); }
        else for(int i=0;i<rows;i++) for(int dx:{6,26})
            symbol(s,x+dx,y+13+i*23/(rows-1),t,1);
        if(r%2) symbol(s,x+16,y+24,t,1);
        if(r==10) for(int dy:{17,32}) symbol(s,x+16,y+dy,t,1);
    }
}
inline void panel(Screen& s,int y,std::string_view str,bool selected) {
    s.roundRect(20,y,200,23,selected?gold:ink,selected?paper:jade);
    s.text(120-Screen::textWidth(str)/2,y+7,str,selected?ink:paper);
    if(selected) art::drawArrow(s,29,y+8,0,ink);
}
}
