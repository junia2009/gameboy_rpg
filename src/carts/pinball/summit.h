#pragma once
#include "island.h"

namespace uri::pin {
inline void drawPaddle(Screen& s,Edge e,int side,int offset){
    e.a.y+=offset;e.b.y+=offset;
    bar(s,e,7,navy);bar(s,e,5,side?gold:rose);bar(s,e,2,white);
    disk(s,e.a.x,e.a.y,3,navy);
}
inline void sail(Screen& s,int y,int t){
    s.gradientV(0,y-202,240,225,hex(0x292d69),hex(0x1db9cb));
    disk(s,185,y-148,27,hex(0xffbf58));
    for(int i=0;i<38;i++)star(s,(i*57)%240,y-198+(i*31)%88,1+t/16%2,sky);
    int x=120+int(12*std::sin(t*.031f));
    for(int i:{-1,1}){
        s.fillRect(x+i*38-2,y-162,5,80,brown);
        for(int j=0;j<47;j++){
            int w=3+j/2;
            s.hline(x+i*38-w,y-158+j,2*w,j%12<3?gold:white);
        }
    }
    s.fillRect(x-3,y-186,6,112,brown);
    for(int j=0;j<16;j++)s.hline(x+3,y-185+j,27-j,rose);
    for(int j=0;j<28;j++)s.hline(x-74+j,y-109+j,148-2*j,j%9<2?gold:brown);
    for(int k=-2;k<=2;k++)disk(s,x+k*20,y-96,5,navy);
    s.gradientV(0,y-80,240,103,deep[0],hex(0x2cbdcf));
    for(int i=0;i<46;i++)s.hline((i*29+t/3)%250-10,y-78+i*13%100,10,sky);
    for(int i=0;i<8;i++){
        float a=t*.06f+i*.785398f;
        bar(s,{{120.f,float(y-96)},{120+20*std::cos(a),y-96+20*std::sin(a)}},2,gold);
    }
    disk(s,120,y-96,16,navy);disk(s,120,y-96,13,brown);
    star(s,120,y-96,9,gold);
}
inline void canopy(Screen& s,int y,int t,int warp){
    s.gradientV(0,y-202,240,225,hex(0x212044),hex(0x26866c));
    for(int k:{-1,1}){
        for(int j=0;j<207;j++){
            int x=120+k*(93-j/7+int(std::sin(j*.055f)*7));
            s.hline(x-14,y-200+j,28,hex(0x4a2544));s.hline(x-7,y-200+j,5,brown);
        }
        for(int i=0;i<5;i++){
            int x=120+k*(25+22*i);
            disk(s,x,y-190+i*8,36,leaf);disk(s,x,y-199+i*8,30,hex(0x66bc63));
            s.vline(x,y-180,33+i*7,mint);
        }
    }
    for(int i=0;i<40;i++)star(s,12+i*73%214,y-164+(i*41+t/4)%176,(i+t/10)%3+1,gold);
    for(int k=0;k<2;k++){
        V p=blossom(k);
        for(int j=0;j<7;j++){
            float a=j*.8976f+t*.027f;
            disk(s,p.x+13*std::cos(a),y+p.y+13*std::sin(a),7,k?rose:violet);
        }
        disk(s,p.x,y+p.y,12,warp?white:navy);
        mid(s,y+p.y-4,k?"←":"→",gold,1,p.x);
    }
}
inline void forge(Screen& s,int y,int t){
    s.gradientV(0,y-202,240,225,hex(0x501745),hex(0xb53638));
    for(int k:{-1,1})for(int j=0;j<8;j++){
        int x=120+k*(78+j*31%40);
        s.fillRect(x-21,y-191+j*27,42,26,deep[2]);
        s.hline(x-18,y-190+j*27,36,rose);
    }
    for(int i=0;i<54;i++)s.fillRect(17+(i*43)%208,y+18-(i*51+t)%206,2,4,i%3?gold:rose);
    for(int r=54;r>=20;r-=6)disk(s,120,y-105,r,r%12?hex(0x70223e):deep[2]);
    for(int i=0;i<2;i++){
        V p=ember(t,i);
        bar(s,{{120,float(y-105)},{p.x,p.y+y}},2,rose);
        disk(s,p.x,p.y+y,10,rose);disk(s,p.x,p.y+y,8,gold);disk(s,p.x,p.y+y,5,white);
    }
    disk(s,120,y-105,8,navy);disk(s,120,y-105,4,rose);
}
// The tide rails cross above the flippers. Draw the ball last on either level.
inline void tideRails(Screen& s,const Table& tab,int y){
    for(int i=0;i<2;i++){
        bool active=(tab.fork || tab.bridge) && tab.side==i;
        for(int r:{4,2,1})for(int k=0;k<42;k+=2){
            Edge e{skyway(i,k),skyway(i,k+2)};
            e.a.y+=y;e.b.y+=y;
            if(e.b.y>263 || e.a.y<23)continue;
            bar(s,e,r,r==4?navy:r==2?(active?gold:sea[0]):deep[0]);
        }
        for(int k=tab.clock/3%7;k<42;k+=7){
            V p=skyway(i,k);
            disk(s,p.x,y+p.y,active?2:1,active?white:sky);
        }
    }
    if(y+44>273)return;
    disk(s,120,y+44,10,navy);
    disk(s,120,y+44,8,tab.fork?mint:gold);
    if(tab.fork)mid(s,y+40,"↑",navy,1,120);
    else for(int j=-4;j<=4;j++)s.vline(120+j,y+44-std::abs(j),2,navy);
}
inline void deck(Screen& s,const Table& tab,int y){
    for(int i=0;i<2;i++){
        Edge guide=chutes[i];guide.a.y+=y;guide.b.y+=y;
        bar(s,guide,5,navy);bar(s,guide,3,brown);bar(s,guide,1,gold);
        for(auto q:{guide.a,guide.b}){disk(s,q.x,q.y,5,navy);disk(s,q.x,q.y,3,white);}
        int hub=i?201:39;
        disk(s,hub,y-149,14,navy);
        for(int j=0;j<4;j++){
            float a=j*1.5707963f+tab.clock*.014f+tab.spin[i]*.28f;
            V p{float(hub),float(y-149)},q=p+V{std::cos(a),std::sin(a)}*9;
            bar(s,{p,q},3,j%2?rose:mint);
            disk(s,q.x,q.y,2,tab.spin[i]?gold:white);
        }
        disk(s,hub,y-149,3,gold);
        int x=whale(i).x,b=y-60,d=i?1:-1;
        bool ready=!tab.rest,loaded=tab.mouth && tab.side==i;
        Color body=loaded?mint:ready?sky:sea[0];
        for(int j:{-1,1}){
            disk(s,x+d*21,b+j*5,6,navy);
            disk(s,x+d*21,b+j*5,4,body);
        }
        disk(s,x,b-2,15,navy);
        disk(s,x,b-2,14,body);
        s.roundRect(x-17,b-8,35,21,navy,navy);
        s.roundRect(x-15,b-7,31,18,body,body);
        s.roundRect(x-13,b+3,27,8,white,white);
        s.hline(x-10,b-6,4,white);
        s.hline(x-11,b+4,22,navy);
        for(int j:{-1,1}){
            disk(s,x+9*j,b-1,3,navy);s.pset(x+9*j,b-2,white);
            s.hline(x+10*j-2,b+3,4,rose);
        }
        disk(s,x,b-13,4,navy);disk(s,x,b-13,2,loaded?gold:deep[0]);
        if(ready)for(int j=-1;j<=1;j++){
            int k=(tab.clock/3+j*3+10)%10;
            disk(s,x+j*(k/2+2),b-15-k,1,white);
        }
    }
    if(tab.treasure || tab.chestFx>62){
        int b=y-96;
        s.roundRect(104,b-13,33,26,navy,gold);
        s.roundRect(107,b-10,27,20,brown,gold);
        s.fillRect(108,b-3,25,4,gold);
        disk(s,120,b,6,navy);star(s,120,b,5,white);
        if(tab.chestFx>62){
            s.roundRect(105,b-21,31,11,brown,gold);
            for(int j=0;j<7;j++)star(s,99+7*j,b-(90-tab.chestFx)*(1+j%2),4,gold);
        }
        for(int d:{-1,1})star(s,120+d*21,b-10,3+tab.clock/12%3,gold);
    }
    if(tab.mouth || tab.spout){
        V from=whale(tab.side),to=tab.target(0,tab.mouth?tab.sight():tab.aim);
        for(int i=2;i<19;i++){
            float u=i*.05f;
            V p=from+(to-from)*u;
            disk(s,p.x,y+p.y-28*std::sin(u*3.141593f),tab.spout?2:1,i%2?white:mint);
        }
        for(int d:{-1,1})for(int k:{-1,1}){
            int x=to.x+d*16,b=y+to.y+k*16;
            s.fillRect(x-(d>0?6:0),b,8,2,mint);
            s.fillRect(x,b-(k>0?6:0),2,8,mint);
        }
    }
}
inline void rescueLamps(Screen& s,const Table& tab){
    for(int i=0;i<3;i++){
        int x=pearls[i].x,b=pearls[i].y;
        bool on=tab.crab || (tab.pearlsOn&(1<<i));
        disk(s,x,b,9,navy);disk(s,x,b,7,on?mint:violet);disk(s,x,b,6,deep[0]);
        for(int d=-1;d<=1;d++)disk(s,x+d*3,b-2+std::abs(d),2,on?gold:violet);
        s.fillRect(x-3,b,7,3,on?gold:violet);disk(s,x,b,2,on?white:navy);
    }
    if(tab.crab || tab.saveFx){
        int b=255-(tab.crab?0:tab.saveFx/6);
        for(int i=-22;i<=22;i++)s.vline(120+i,b-i*i/90,3,mint);
        pet(s,120,b-2,1,1,tab.clock);
        if(tab.chestFx>62){
            s.roundRect(105,b-21,31,11,brown,gold);
            for(int j=0;j<7;j++)star(s,99+7*j,b-(90-tab.chestFx)*(1+j%2),4,gold);
        }
        for(int d:{-1,1})star(s,120+d*21,b-8,3+tab.clock/8%2,gold);
    }
}
inline void upperField(Screen& s,const Table& tab,int area,int y){
    // Scroll the rendered lower board in place, then fill the exposed rows.
    for(int row=263;row>=23+y;--row)
        for(int x=0;x<240;x++)s.pset(x,row,s.get(x,row-y));
    if(area==0)sail(s,y,tab.clock);
    if(area==1)canopy(s,y,tab.clock,tab.warp);
    if(area==2)forge(s,y,tab.clock);
    for(auto e:highWalls){
        e.a.y+=y;e.b.y+=y;
        bar(s,e,5,navy);bar(s,e,3,sea[area]);bar(s,e,1,shine[area]);
    }
    for(int i=0;i<3;i++){
        V p=tab.target(area,i);
        int x=p.x,cy=y+p.y;
        bool on=tab.lights&(1<<i);
        disk(s,x,cy,15,navy);disk(s,x,cy,13,on?gold:shine[area]);
        disk(s,x,cy,10,tab.gleam[i]?white:navy);
        if(on)star(s,x,cy,8,gold);
        else mid(s,cy-4,to_string(i+1),white,1,x);
    }
    for(int i=0;i<2;i++)drawPaddle(s,Table::upperBat(i,tab.lift[i]),i,y);
    for(int i:{-1,1})mid(s,y+10,"↑",gold,1,120+60*i);
}
}
