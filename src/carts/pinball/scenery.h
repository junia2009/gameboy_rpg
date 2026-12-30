#pragma once
#include "island.h"

namespace uri::pin {
inline void surf(Screen& s,int t,bool dusk,bool open){
    Color water=dusk?hex(0x513d86):hex(0x105582);
    Color foam=dusk?hex(0xff9a76):hex(0x4ed7d7);
    s.gradientV(0,23,240,200,dusk?hex(0xe36674):hex(0x2cbdcf),water);
    disk(s,120,72,34,dusk?hex(0xffab64):hex(0xffda81));
    for(int i=0;i<3;i++){
        int x=(i*107+t/6)%290-25,y=53+i*9;
        disk(s,x,y,5,white);disk(s,x+8,y-2,7,white);s.fillRect(x-8,y,35,5,white);
    }
    s.gradientV(0,83,240,140,water,mix(navy,water,7));
    for(int y=83;y<219;y+=6){
        int x=120+int(13*std::sin(y*1.7f+t*.06f)),w=2+(y%23);
        s.hline(x-w,y,2*w,mix(water,foam,7));
        for(int i=0;i<4;i++)s.hline((i*66+y*13+t/4)%250-7,y,8,mix(water,foam,5));
    }
    for(int k:{-1,1}){
        int x=120+75*k;
        for(int i=0;i<23;i++)s.hline(x-i,69+i,2*i+1,deep[0]);
        s.fillRect(x-5,78,11,15,white);s.fillRect(x-5,84,11,4,rose);
        s.fillRect(x-6,76,13,4,navy);
        if(open){
            for(int j=0;j<50;j++){
                int y=78+j/2;
                s.vline(x-k*(j+2),y-j/9,1+2*(j/9),mix(foam,gold,8));
            }
        }
        if(dusk)star(s,x,78,open?9:6,gold);
    }
    for(int r:{5,3,1})for(int i=0;i<54;i++){
        Edge e{wavePath(0,i),wavePath(0,i+1)};
        bar(s,e,r,r==5?navy:r==3?foam:water);
    }
    for(int i=0;i<54;i+=6){
        V q=wavePath(0,(i+t/6)%54);
        disk(s,q.x,q.y,1,white);
    }
    for(auto pier:piers){
        bar(s,pier,4,navy);bar(s,pier,2,brown);
        for(int i=0;i<=4;i++){
            V p=pier.a+(pier.b-pier.a)*(i*.25f);
            disk(s,p.x,p.y,3,navy);disk(s,p.x,p.y,2,gold);
        }
    }
    for(int k:{30,210}){
        disk(s,k,116,13,navy);disk(s,k,116,10,foam);disk(s,k,116,8,deep[0]);
        mid(s,112,"↑",gold,1,k);
        for(int j=0;j<3;j++)s.hline(k-3,131+5*j-t/6%5,7,foam);
    }
}
inline void grove(Screen& s,int t,bool night){
    Color sun=night?hex(0x453378):hex(0x9fc867);
    Color base=night?hex(0x161e45):hex(0x114138);
    s.gradientV(0,23,240,202,sun,base);
    for(int i=0;i<13;i++){
        int x=i*21-7,h=110+i*71%82;
        Color wood=mix(base,brown,i%4);
        s.fillRect(x,25,5+i%4,h,wood);
        for(int k:{-1,1})bar(s,{{float(x+3),float(h-20)},{float(x+3+k*14),float(h-42)}},2,wood);
        disk(s,x,43+i%3*7,22,base);disk(s,x,40+i%3*7,19,mix(base,sun,5));
    }
    for(int i=0;i<6;i++){
        int x=24+i*37,y=69+i*37%47;
        s.vline(x,38,y-38,base);
        for(int j=48;j<y;j+=10)disk(s,x+(j%20==8?3:-3),j,3,leaf);
    }
    for(int i=0;i<48;i++){
        int x=13+i*67%214+int(4*std::sin(t*.026f+i)),y=65+(i*17+240-t/7%120)%120;
        if(night || i%3==1)star(s,x,y,1+(t/12+i)%3,night?gold:mint);
    }
    s.roundRect(89,145,63,7,base,brown);
    for(int i=0;i<7;i++)s.fillRect(94+8*i,147,3,3,gold);
}
inline void crater(Screen& s,int t,bool erupt){
    s.gradientV(0,23,240,192,erupt?rose:hex(0x85214a),navy);
    for(int k:{-1,1}){
        for(int i=0;i<10;i++){
            int y=76+i*14,w=15+i*19%30;
            int x=k<0?0:240-w;
            s.fillRect(x,y,w,15,hex(0x281c42));s.hline(x,y,w,violet);
        }

        for(int y=48;y<212;y++){
            int w=(y-48)*2/5+int(std::sin(y*.16f+t*.04f)*7);
            int x=120+k*w;
            s.hline(x-9,y,19,brown);s.hline(x-5,y,11,erupt?gold:rose);s.hline(x-2,y,5,erupt?white:hex(0xff8639));
        }
    }
    for(int i=0;i<55;i++){
        int y=198-(i*43+t/(erupt?1:4))%166;
        int x=24+i*83%192;
        s.fillRect(x,y,2,i%3+1,i%2?gold:rose);
    }

}
inline void approach(Screen& s,int area,int t,const Table& tab){
    for(int d:{-1,1}){
        int x=120+d*82;
        if(area==1){
            for(int j=0;j<128;j++){
                int a=120+d*(40+int(55*std::sin((j+24)*.019f)));
                s.hline(a-4,j+24,9,navy);s.hline(a-3,j+24,6,brown);
                s.hline(a,j+24,2,leaf);
                if(j%13==0){
                    disk(s,a+d*3,j+24,4,leaf);
                    s.hline(a+d*3-2,j+22,4,mint);
                }
            }
            for(int j=0;j<23;j++){
                int y=40+(22-j)*j/16,a=120+d*(j*4);
                s.fillRect(a,y,5,8,brown);s.hline(a,y,4,gold);
                if(j%5==0)s.vline(a,y-9,9,navy);
                s.hline(a,y-10,5,navy);
            }
            for(int j=0;j<4;j++){
                int a=120+d*(12+j*12);
                int b=154+int(std::sin(t*.08f+j)*2);
                disk(s,a,b,3,leaf);s.hline(a-2,b,4,mint);
            }
        }else if(area==2){
            for(int j=0;j<18;j++){
                int y=24+j*8;
                s.fillRect(x-9,y,19,4,navy);
                s.hline(x-7,y,15,brown);
            }
            for(int j:{-1,1}){
                s.fillRect(x+j*5-2,24,5,141,navy);
                s.vline(x+j*5,24,141,violet);
            }
            for(int j=0;j<3;j++){
                int b=36+(j*46+t/2)%122;
                for(int k=0;k<5;k++)s.hline(x-k,b+k,2*k+1,tab.cool?brown:gold);
            }
        }else{
            for(int j=0;j<3;j++){
                int a=120+d*(25+((t/4+j*17)%60)),b=35+j*8;
                for(int k=-4;k<=4;k++)s.hline(a+k,b-std::abs(k)*(1+(t/11+j)%2)/3,1,white);
            }
        }
        for(int j=0;j<4;j++){
            int a=120+d*(47+j*10),b=215-j*5;
            s.hline(a-3,b,7,deep[area]);
            s.hline(a-2,b-1,5,(j+t/10)%4?sea[area]:gold);
        }
    }
}
inline void field(Screen& s,int area,int t,const Table& tab,bool change){
    s.clear(navy);
    if(area==0)surf(s,t,change,tab.harbor);
    if(area==1)grove(s,t,change);
    if(area==2)crater(s,t,change || tab.openVent());
    approach(s,area,t,tab);
    if(area==2 && tab.openVent()){
        for(int j=0;j<10;j++){
            int y=127-(t+j*8)%52;
            s.fillRect(115+(j*17)%11,y,2,6,j%2?white:gold);
        }
    }
    for(int i=0;i<tab.fieldData(area).count;i++){
        V pos=tab.fieldData(area).posts[i];
        int x=pos.x,y=pos.y;
        if(!tab.visible(i)){
            if(tab.sparks[i])for(int k:{-1,1})star(s,x+k*(12-tab.sparks[i]),y-tab.sparks[i],3,gold);
            continue;
        }
        if(tab.rock(area,i)){
            s.roundRect(x-11,y-6,23,13,navy,brown);
            s.roundRect(x-9,y-5,19,9,hex(0x554574),violet);
            if(tab.cartRock(i) && !tab.cool && !tab.harbor){
                s.roundRect(x-10,y-6,21,12,brown,gold);
                mid(s,y-4,"↑",white,1,x);
                continue;
            }
            s.hline(x-7,y-3,9,white);s.vline(x+2,y,5,navy);s.vline(x+4,y-5,6,navy);
        }else{
            Color lit=tab.sparks[i]?white:gold;
            if(area==1){
                disk(s,x,y+1,6,navy);
                s.fillRect(x-2,y,5,5,white);
                disk(s,x,y-2,4,lit);
                s.hline(x-5,y,11,brown);
                s.fillRect(x-2,y-4,2,2,white);
            }else{
                s.roundRect(x-5,y-5,11,11,lit,navy);
                s.roundRect(x-3,y-3,7,7,area?rose:brown,navy);
                s.hline(x-2,y,5,lit);
            }
        }
    }
}
inline void targetArt(Screen& s,int area,int i,int x,int y,int t,bool lit){
    int r=i==3?11:15;
    Color face=lit?white:area==0?gold:area==1?rose:hex(0xff843a);
    disk(s,x+1,y+4,r+2,navy);
    disk(s,x,y+2,r+2,brown);
    if(area==1 && i==2){
        for(int j=-16;j<=16;j++){
            int h=int(std::sqrt(256-j*j));
            s.vline(x+j,y-5-h,6,rose);
            if(j%6==0)s.vline(x+j,y-5-h+1,3,white);
        }
    }
    if(area==0){
        for(int j=0;j<8;j++){
            float a=j*.7854f;
            disk(s,x+(r-2)*std::cos(a),y+(r-2)*std::sin(a),3,j%2?white:rose);
        }
    }else if(area==1){
        for(int d:{-1,1})disk(s,x+d*10,y-6,7,leaf);
        s.roundRect(x-6,y+5,13,12,white,brown);
    }else{
        for(int j=0;j<8;j++){
            float a=j*.7854f+t*.02f;
            disk(s,x+r*std::cos(a),y+r*std::sin(a),3,brown);
        }
    }
    disk(s,x,y,r,face);disk(s,x,y,r-3,navy);
    if(i==3)star(s,x,y,7,gold);
    else pet(s,x,y-1-(lit?3:0),area*3+i,1,t+i*47);
    if(lit)for(int k:{-1,1})star(s,x+k*16,y-10,5,white);
}
}
