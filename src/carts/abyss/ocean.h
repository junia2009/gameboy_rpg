#pragma once
#include "../../core/screen.h"
#include "dive.h"

namespace uri::abyss {
constexpr Color navy=hex(0x041128), aqua=hex(0x54ffe1), ice=hex(0xe0fbff),
                gold=hex(0xffc85a), lilac=hex(0xc99aff), blue=hex(0x558bbe);
inline void center(Screen& s,int y,std::string_view msg,Color c=ice,int scale=1) {
    s.bigText(120-Screen::textWidth(msg)*scale/2,y,msg,c,navy,scale);
}
inline void oval(Screen& s,int x,int y,int w,int h,Color c) {
    for (int i=-h;i<=h;++i) {
        int r=int(w*std::sqrt(1.-double(i*i)/(h*h)));
        s.hline(x-r,y+i,2*r+1,c);
    }
}
inline void glow(Screen& s,int x,int y,int radius,Color c) {
    for (int j=-radius;j<=radius;j+=2) for (int i=-radius;i<=radius;i+=2) {
        int f=radius*radius-i*i-j*j;
        if (f>0) s.blendRect(x+i,y+j,2,2,c,1+6*f/(radius*radius));
    }
}
inline void sea(Screen& s,int depth,int t,int cam=0,int phase=1) {
    int k=std::min(16,depth/90);
    s.gradientV(0,0,240,288,mix(hex(0x167bad),hex(0x16173f),k),mix(hex(0x062650),hex(0x020416),k));
    for (int i=0;i<7;++i) {
        int x=-30-cam/7+i*47+int(7*std::sin(i+t*.012));
        for (int y=0;y<246;y+=3)
            s.blendRect(x-y/3,y,8+(i*7)%25+y/15,3,aqua,(16-k)*(246-y)/1150);
    }
    constexpr Color sky[]={hex(0x267faf),hex(0x553473),hex(0x080c38),hex(0x361453)};
    constexpr Color horizon[]={hex(0xffefbf),hex(0xff935b),hex(0x445bab),hex(0xb75192)};
    if(depth<690) s.blendRect(0,0,240,288,sky[phase],(690-depth)/(phase>=2?60:150));
    if (depth<130) {
        int y=125-depth;
        s.gradientV(0,0,240,y,sky[phase],horizon[phase]);
        if(phase>=2) for(int i=1;i<45;++i)
            s.pset((i*97)%240,y-10-i*i%119,(t/18+i)%4?ice:lilac);
        glow(s,163,y-26,26,horizon[phase]);
        oval(s,163,y-26,16,16,phase>=2?ice:hex(0xffefa5));
        if(phase>=2) oval(s,phase==2?170:163,y-29,15,15,sky[phase]);
        for(int i=0;i<60;++i)
            s.hline((i*71+t/6)%240,y-1-i%9,12+i%23,mix(blue,navy,i%11));
        for(int i=0;i<26;++i)
            s.hline((i*39+t/4)%240,y+i%14,4+i%16,ice);
    }
    for (int side:{0,1}) if (side?cam==width-240:cam==0) for(int y=std::max(0,140-depth);y<288;++y) {
        int z=y+depth+side*231;
        int w=13+int(9*std::sin(z*.044)+4*std::sin(z*.13));
        s.hline(side?240-w-6:0,y,w+6,hex(0x12365b));
        s.hline(side?240-w:0,y,w,navy);
        if (z%31==0) s.hline(side?236-w:w-3,y,6,aqua);
    }
    for(int i=0;i<118;++i) {
        int x=(960-cam/2+i*73+t/(9+i%5))%240;
        int y=(99999+i*i*41-depth/(i%3+1)-t/(3+i%7))%300;
        if (y>126-depth) s.pset(x,y,i%5?blue:ice);
    }
}
inline void whale(Screen& s,int x,int y,int t,Color c) {
    // Head faces right. Vertical displacement travels from the back to the flukes.
    for(int i=-102;i<=81;++i) {
        int bend=int(std::sin(t*.046+i*.036)*std::max(0,-i)*.15);
        int h=i<-14?6+(i+102)*23/88:int(29*std::sqrt(1.-std::pow((i+14)/96.,2)));
        if (i<-81) h+=(-81-i)*2;
        int gap=i<-88?(-88-i)*2:0;
        int top=y+bend-h;
        s.vline(x+i,top,h-gap+1,navy);
        s.vline(x+i,y+bend+gap,h-gap+1,navy);
        s.pset(x+i,top,c);
        if (i>-30) s.vline(x+i,y+bend+h*2/3,h/4,mix(navy,c,4));
        if (i%7==0) s.pset(x+i,top+5,c);
    }
    for (int i=0;i<38;++i) s.vline(x+12-i,y+10+i,19-i/2,navy);
    for (int i=0;i<33;++i) s.pset(x+32-i*3,y-8+(i*17)%14,i%3?blue:c);
    glow(s,x+52,y-2,10,c);
    oval(s,x+52,y-2,3,2,c);
    s.pset(x+53,y-3,ice);
}
inline void sub(Screen& s,int x,int y,bool right,bool light,int t) {
    static const Sprite ship=Sprite::fromArt({
        "...........00000.............",
        "...........01100.............",
        "..........0222220............",
        "0.....00000000000000000......",
        "10..002222222222200000000....",
        "10002211122222200444444020...",
        "033022222222220045554444020..",
        "0330333303303300455444440660.",
        "0330333303303300444447770660.",
        "100033333333330047777777020..",
        "10..0033333333300777777000...",
        "0.....00000000000000000......",
        "........00.........00........",
        "......00000000000000000......"
    },{navy,ice,gold,hex(0xe17231),hex(0x18c7dc),ice,gold,hex(0x126899)});
    int sign=right?1:-1;
    if (light) for (int i=0;i<88;++i) {
        int h=1+i/3;
        s.blendRect(x+sign*(13+i),y-h,1,2*h+1,ice,6-i/15);
    }
    s.blit(ship,x-14,y-7,{.flipX=!right});
    for (int i=0;i<5;++i) {
        int a=(i*9+t/2)%45;
        s.pset(x-sign*(14+a/2),y-a/2+i%3,ice);
    }
}
}
