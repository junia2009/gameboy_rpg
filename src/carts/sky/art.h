#pragma once
#include "../../core/screen.h"
#include "flight.h"
#include <cstdio>
namespace uri::sky {
constexpr Color ink=hex(0x080f29),ice=hex(0x56faff),white=hex(0xfffaff),blue=hex(0x3370eb),
    gold=hex(0xffdb56),pink=hex(0xff3660),purple=hex(0x69459e),steel=hex(0x617fa8);
inline const Sprite jet=Sprite::fromArt({
"..........1..........",
"..........2..........",
".........121.........",
".........121.........",
"........11211........",
".....1..13231..1.....",
".....2.1322231.2.....",
"..1.12.1322231.21.1..",
"..2.1311333331131.2..",
".1211122144412211121.",
"112233211444112332211",
"123331211111112133321",
"23..3221344431223..32",
"3...22.3333333.22...3",
"....3..4..3..4..3...."
},{ink,white,ice,blue,pink});
inline const Sprite drone=Sprite::fromArt({
"3....33333....3",
"23..3221223..32",
"223322111223322",
".1223344433221.",
".3224411144223.",
"..33322122333..",
"..3..32123..3..",
"......323......",
".......3......."
},{ink,gold,pink,purple,white});
inline void mid(Screen& s,int y,std::string_view msg,Color c,int scale=1) {
    s.bigText(120-s.textWidth(msg)*scale/2,y,msg,c,ink,scale);
}
inline void skyfield(Screen& s,int t,int stage) {
    constexpr Color top[]={hex(0x132967),hex(0x3c1a57),hex(0x080e29)};
    constexpr Color bottom[]={hex(0x2377a0),hex(0x99435a),hex(0x27205a)};
    s.gradientV(0,0,240,288,top[stage],bottom[stage]);
    for(int i=0;i<103;i++) {
        int x=i*i*43%239,y=(i*53+t*(1+i%4)/3)%288;
        s.vline(x,y,i%5?1:4,i%7?steel:white);
    }
    // Distant islands, industrial decks and orbital rings.
    for(int i=0;i<8;i++) {
        int x=i%2?222-(i*23)%55:(i*17)%55,y=(i*137+t/2)%480-94;
        Color shade=mix(top[stage],steel,5);
        if(stage==0) {
            for(int j=0;j<6;j++) {
                int w=11+j*3, a=x+(j*37)%67-33,b=y+j*7;
                s.fillRect(a-w+5,b-3,w*2-10,3,steel);
                s.fillRect(a-w,b,w*2,9,shade);
            }
        } else if(stage==1) {
            s.fillRect(x-23,y,46,91,ink);
            for(int a=-20;a<20;a+=10) {
                s.fillRect(x+a,y+4,8,78,shade);
                for(int j=9;j<79;j+=9) s.hline(x+a+2,y+j,4,j%2?ink:purple);
            }
            s.vline(x,y+2,85,pink);
        } else for(int j=0;j<360;j++) {
            int a=x+int(70*std::cos(j*.017453f)),b=y+int(70*std::sin(j*.017453f));
            s.fillRect(a,b,6,6,shade);
            if(j%15==0) s.fillRect(a,b,3,3,steel);
        }
    }
}
inline void fighter(Screen& s,int x,int y,int t,int z=1) {
    for(int d:{-3,3}) {
        s.fillRect(x+(d-1)*z,y+6*z,3*z,(6+t%4)*z,blue);
        s.fillRect(x+d*z,y+6*z,z,(4+t%3)*z,ice);
    }
    s.blit(jet,x-10*z-z/2,y-7*z,{false,z});
}
inline void enemy(Screen& s,const Enemy& e,int stage) {
    int x=e.x,y=e.y;
    Color flash=e.flash?white:kClear;
    if(e.type==3) {
        Color armor[]={blue,pink,purple};
        if(stage==1) for(int d:{-1,1}) {
            s.roundRect(x+d*29-5,y-23,11,49,ink,gold);
            s.fillRect(x+d*29-2,y-19,5,41,pink);
        }
        if(stage==2) for(int j=0;j<12;j++) {
            float a=j*.523599f+e.age*.026f;
            s.roundRect(x+int(39*std::cos(a))-3,y+int(27*std::sin(a))-3,7,7,purple,ice);
        }
        for(int d:{-1,1}) for(int i=0;i<37;i++) {
            int a=x+d*i,b=y-18+i/3;
            int h=i<12?35-i/2:i<24?22:31-(i-24)*2;
            s.vline(a,b,h,ink);
            s.vline(a,b+1,h-5,e.flash?white:armor[stage]);
            s.vline(a,b+2,3,steel);
            if(i%12<3) s.vline(a,b+6,h-11,ink);
            if(i>=24 && i<29) s.vline(a,b+h-6,5,gold);
        }
        s.blit(drone,x-15,y-7,{false,2,flash});
        s.roundRect(x-7,y-5,15,12,ink,white);
        s.fillRect(x-4,y-3,9,8,e.flash?white:pink);
        s.hline(x-2,y,5,gold);
    } else {
        int z=e.type==2?2:1;
        if(e.type==1) for(int d:{-1,1}) s.vline(x+d*7,y-6,14,gold);
        s.blit(drone,x-7*z,y-4*z,{false,z,flash});
    }
}
inline void render(Screen& s,const Flight& g,int t) {
    int dx=g.shake?t%5-2:0;
    for(auto& p:g.shots) {
        s.fillRect(p.x-1,p.y,3,10,g.focus?blue:ice);
        s.vline(p.x,p.y,8,white);
    }
    for(auto& e:g.foes) enemy(s,e,g.stage);
    for(auto& p:g.sparks) s.fillRect(p.x+dx,p.y,2,2,p.life<6?pink:p.life<12?gold:white);
    if(g.blast) for(int i=0;i<200;i++) {
        float r=(35-g.blast)*9;
        s.fillRect(g.x+std::cos(i*.031416f)*r,g.y+std::sin(i*.031416f)*r,5,5,ice);
    }
    for(auto& item:g.items) {
        int a=item.x,b=item.y;
        s.roundRect(a-9,b-9,19,19,ink,t%24<12?white:ice);
        s.rect(a-7,b-7,15,15,ice);
        s.text(a-3,b-4,"P",gold);
    }
    int x=g.x,y=g.y;
    if(!g.inv || t%6<4) fighter(s,x,y,t);
    if(g.notice) {
        const char* label=g.power==2?"TWIN":g.power==3?"3 WAY":"MAX";
        s.text(std::clamp(x-16,3,196),y-26,label,gold,ink);
    }
    s.fillRect(x-2,y-2,5,5,ink);
    s.fillRect(x-1,y-1,3,3,g.focus?gold:ice);
    for(auto& p:g.bullets) {
        int a=p.x,b=p.y;
        s.roundRect(a-4,b-4,9,9,pink,ink);
        s.fillRect(a-2,b-2,5,5,gold);
        s.fillRect(a-1,b-1,3,3,white);
    }
    char str[80];
    s.fillRect(0,0,240,16,ink);
    std::snprintf(str,sizeof str,"%07d  x%02d ST%d LV%d",g.score,g.combo,g.stage+1,g.power);
    s.text(5,4,str,white);
    for(int j=0;j<5;j++) s.fillRect(177+j*12,4,10,8,g.hp>j?pink:purple);
    s.fillRect(0,273,240,15,ink);
    s.text(5,277,"B  BREAK",ice);
    s.fillRect(77,277,100,6,purple);
    s.fillRect(77,277,g.charge,6,g.charge==100?gold:ice);
    if(g.charge==100) s.text(187,277,"READY",gold);
    if(g.tick<85) mid(s,59,g.stage==0?"01  BLUE REEF":g.stage==1?"02  IRON DUSK":"03  ZERO ORBIT",white);
    if(g.tick>=Flight::alarm && g.tick<Flight::arrival && t%32<24) mid(s,92,"WARNING",gold,2);
    for(auto& e:g.foes) if(e.type==3) {
        s.fillRect(10,19,220,5,ink);
        s.fillRect(10,20,220*e.hp/g.armor(),3,pink);
    }
}
}
