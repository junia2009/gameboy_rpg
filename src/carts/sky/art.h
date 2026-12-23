#pragma once
#include "../../core/screen.h"
#include "flight.h"
#include <cstdio>
#include <string>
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
    constexpr Color top[]={hex(0x132967),hex(0x3c1a57),hex(0x080e29),hex(0x082449),hex(0x310f26),hex(0x08242f),hex(0x160f3d),hex(0x160b28),hex(0x050e21),hex(0x270e31)};
    constexpr Color bottom[]={hex(0x2377a0),hex(0x99435a),hex(0x27205a),hex(0x327da1),hex(0x923327),hex(0x19685c),hex(0x4a3d8f),hex(0x592453),hex(0x16426a),hex(0x914023)};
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
        } else if(stage==3) {
            for(int j=-47;j<=47;j++) {
                int w=(47-std::abs(j))/2;
                s.hline(x-w,y+j,w,shade); s.hline(x,y+j,w,top[stage]);
                s.pset(x-w,y+j,steel);
            }
        } else if(stage==4) {
            for(int j=0;j<95;j++) {
                int edge=(i%2?203:0)+int(8*std::sin(.13f*j));
                s.hline(edge,y+j,38,ink);
                s.hline(edge+12+j%17,y+j,4,hex(0xae422e));
            }
        } else if(stage==5) {
            for(int j=0;j<4;j++) {
                int w=31-j*6;
                s.fillRect(x-w,y-w,2*w,2*w,shade);
                s.rect(x-w,y-w,2*w,2*w,ink);
            }
            s.rect(x-7,y-7,14,14,hex(0x309a79));
        } else if(stage==6) {
            for(int j=0;j<136;j++) {
                int a=x+(j%35)/2+(j/35)*5;
                s.hline(a,y+j,10,shade);
                s.pset(a+3,y+j,steel);
            }
        } else if(stage==7) {
            for(int j=0;j<4;j++) s.rect(x-42+j*11,y-40+j*11,84-22*j,80-22*j,hex(0x883770));
            s.vline(x,y+40,69,purple);
        } else if(stage==8) {
            for(int j=0;j<140;j++) {
                int a=x+int(15*std::sin(.07f*j+i));
                s.hline(a,y+j,15,shade);
                s.pset(a+6,y+j,steel);
            }
        } else if(stage==9) {
            for(int j=-40;j<=40;j++) {
                int w=int(std::sqrt(1600-j*j));
                s.hline(x-w,y+j,2*w,hex(0xaa5228));
                if(w>4) s.hline(x-w+4,y+j,2*w-8,top[stage]);
            }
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
constexpr const char* raidNames[]={"DIVE","CROSS","MINE","ACE"};
constexpr const char* tips[]={"よこへ にげろ","さゆう から くる","はじけるまえに うて","げきはで +3000"};
inline void specialArt(Screen& s,const Enemy& e) {
    int x=e.x,y=e.y,n=e.age;
    Color c=e.flash?white:gold;
    if(e.type==Dive) {
        if(n>=80 && n<=112) {
            for(int j=y+17;j<273;j+=10) s.vline(x,j,4,n%8<4?pink:gold);
            s.text(x-4,y+12,"!",gold,ink);
        }
        for(int d:{-1,1}) for(int i=0;i<10;i++) {
            s.vline(x+i*d,y-8,18-2*i,ink);
            s.vline(x+i*d,y-7,16-2*i,i<4?c:pink);
        }
        s.fillRect(x-2,y-6,5,7,white);
        if(n>112) s.fillRect(x-1,y-20,3,13,gold);
    } else if(e.type==Cross) {
        int d=e.home<120?1:-1;
        for(int i=0;i<10;i++) {
            int a=x+(i-4)*d;
            s.vline(a,y-9+i,19-i*2,ink);
            s.vline(a,y-8+i,17-i*2,e.flash?white:purple);
        }
        s.fillRect(x-8,y-2,17,5,c);
        s.fillRect(x-3,y-3,7,7,pink);
        if((n>26 && n<43)||(n>64 && n<81)) s.vline(x,y+8,11,gold);
    } else if(e.type==Mine) {
        s.roundRect(x-7,y-7,15,15,purple,ink);
        for(int j=0;j<8;j++) {
            float a=n*.045f+j*.785398f;
            int r=n>100?12:9;
            s.fillRect(x-1+int(r*std::cos(a)),y-1+int(r*std::sin(a)),3,3,c);
        }
        int r=2+std::min(4,n/24);
        s.fillRect(x-r,y-r,2*r+1,2*r+1,n>95 && n%10<5?white:pink);
        s.fillRect(x-1,y-1,3,3,gold);
    } else {
        for(int d:{-1,1}) for(int j=0;j<=15;j++) {
            int a=x+d*j,b=y-8+int(4*std::sin(j*.32f));
            s.vline(a,b,14-j/2,ink);
            s.vline(a,b+1,11-j/2,c);
            s.vline(a,b+3,3,pink);
        }
        s.roundRect(x-5,y-6,11,16,ink,white);
        s.fillRect(x-2,y-3,5,8,c);
        s.text(x-4,y-19,"★",gold,ink);
    }
}
inline void flagship(Screen& s,const Enemy& e,int stage) {
    int x=e.x,y=e.y,w=sectors[stage].width;
    bool hot=e.hp<sectors[stage].armor/2;
    constexpr Color plating[]={ice,hex(0xff6836),hex(0x4ef0a8),hex(0xc9b0ff),pink,blue,gold};
    Color shell=e.flash?white:plating[stage-3];
    // The crown opens around the core during the second phase.
    if(stage==finale || stage==5) for(int j=0;j<16;j++) {
        float a=j*.392699f+e.age*.018f;
        int r=hot?35:28;
        int u=x+int(r*std::cos(a)),v=y+int(r*.85f*std::sin(a));
        s.roundRect(u-4,v-4,9,9,ink,shell);
        s.fillRect(u-1,v-1,3,3,hot?pink:white);
    }
    for(int d:{-1,1}) {
        for(int j=0;j<=w;j++) {
            int a=x+j*d,b=y,h=12;
            switch(stage) {
                case 3: b+=j/3; h=j>28?18:12-j/4; break;
                case 4: h=j>22?18:9; b+=j>22?4:-4; break;
                case 5: b-=j/3; h=3+std::abs(j-18)/2; break;
                case 6: b+=j%16-10; h=13-j/4; break;
                case 7: h=20-(j/10)*3; break;
                case 8: b-=j/4; h=14-j/4; break;
                case finale: b-=j/5; h=5+(j%12); break;
            }
            s.vline(a,b-h,h*2+1,ink);
            s.vline(a,b-h+2,h*2-3,j%13<3?purple:steel);
            s.vline(a,b-h+1,3,shell);
            s.vline(a,b+h-4,2,shell);
            if(j%7<4) s.vline(a,b,3,ink);
        }
        if(stage==8) for(int k=0;k<3;k++) for(int j=0;j<9;j++) {
            int a=x+d*(13+k*12+int(6*std::sin(.07f*e.age+j*.51f+k)));
            s.roundRect(a-3,y+6+j*4,7,6,purple,j==8?pink:shell);
        }
        if(stage==4 || stage==7) for(int k:{17,32}) {
            int a=x+d*k;
            s.roundRect(a-5,y-6,11,29,ink,shell);
            s.fillRect(a-2,y+7,5,12,hot?pink:gold);
        }
    }
    for(int j=-15;j<=15;j++) {
        int r=15-std::abs(j)/2;
        s.hline(x-r,y+j,2*r+1,ink);
        s.hline(x-r+2,y+j,2*r-3,shell);
    }
    s.roundRect(x-9,y-10,19,21,ink,white);
    int r=5+int(2*std::sin(e.age*.12f));
    s.roundRect(x-r,y-r,2*r+1,2*r+1,hot?pink:purple,gold);
    s.fillRect(x-2,y-2,5,5,white);
}
inline void enemy(Screen& s,const Enemy& e,int stage) {
    int x=e.x,y=e.y;
    if(e.type>=Dive) { specialArt(s,e); return; }
    Color flash=e.flash?white:kClear;
    if(e.type==3) {
        if(stage>=3) { flagship(s,e,stage); return; }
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
constexpr const char* codes[]={"W","C","H"};
constexpr const char* names[]={"WIDE","CANNON","HULL"};
constexpr Color colors[]={ice,gold,hex(0x76ff92)};
inline void legend(Screen& s,int y) {
    s.text(18,y,"W かくさん",ice);
    s.text(94,y,"C きょうだん",gold);
    s.text(177,y,"H たいりょく",colors[Hull]);
}
inline void render(Screen& s,const Flight& g,int t) {
    int dx=g.shake?t%5-2:0;
    if(g.laser) {
        int a=g.lockX,r=Flight::laserRadius-1;
        if(g.lasing()) {
            s.fillRect(a-r,26,2*r+1,247,pink);
            s.fillRect(a-4,26,9,247,gold);
            s.fillRect(a-2,26,5,247,white);
        } else {
            int left=g.laser-Flight::beam;
            for(int d:{-r,r}) for(int j=26;j<273;j+=8)
                s.vline(a+d,j,5,t%10<5?gold:pink);
            s.fillRect(a-2,26,5,247*(Flight::warn-left)/Flight::warn,pink);
            s.text(a-4,30,"!",white,ink);
        }
    }
    for(auto& p:g.shots) {
        int r=1+p.damage/2;
        s.fillRect(p.x-r,p.y,2*r+1,10,p.damage>1?gold:g.focus?blue:ice);
        s.vline(p.x,p.y,8,white);
    }
    for(auto& e:g.foes) enemy(s,e,g.stage);
    for(auto& p:g.sparks) s.fillRect(p.x+dx,p.y,2,2,p.life<6?pink:p.life<12?gold:white);
    if(g.sweep) for(int i=0;i<240;i+=9) s.vline(i,(t*6+i*11)%269,15,ice);
    if(g.inv>62) s.roundRect(int(g.x)-4,int(g.y)+14,9,4,ice,white);
    if(g.blast) for(int i=0;i<200;i++) {
        float r=(35-g.blast)*9;
        s.fillRect(g.x+std::cos(i*.031416f)*r,g.y+std::sin(i*.031416f)*r,5,5,ice);
    }
    for(auto& item:g.items) {
        int a=item.x,b=item.y;
        s.roundRect(a-9,b-9,19,19,ink,t%24<12?white:colors[item.kind]);
        s.rect(a-7,b-7,15,15,colors[item.kind]);
        s.text(a-3,b-4,codes[item.kind],colors[item.kind]);
    }
    int x=g.x,y=g.y;
    if(!g.inv || t%6<4) fighter(s,x,y,t);
    for(int i=0;i<g.count(Hull);i++) for(int d:{-1,1})
        s.vline(x+d*(11+i*2),y-3,8,colors[Hull]);
    if(g.notice) {
        Mod last=g.slots[g.used-1];
        s.text(std::clamp(x-16,3,188),y-26,names[last],colors[last],ink);
    }
    s.fillRect(x-2,y-2,5,5,ink);
    s.fillRect(x-1,y-1,3,3,g.focus?gold:ice);
    for(auto& p:g.bullets) {
        int a=p.x,b=p.y;
        s.roundRect(a-3,b-3,7,7,pink,ink);
        s.fillRect(a-2,b-2,5,5,gold);
        s.fillRect(a-1,b-1,3,3,white);
    }
    char str[80];
    s.fillRect(0,0,240,16,ink);
    std::snprintf(str,sizeof str,"%07d x%02dS%d",g.score,g.combo,g.stage+1);
    s.text(5,4,str,white);
    for(int i=0;i<3;i++) {
        int a=123+i*14;
        s.rect(a,2,13,12,i<g.used?colors[g.slots[i]]:steel);
        if(i<g.used) s.text(a+3,4,codes[g.slots[i]],colors[g.slots[i]]);
    }
    int w=66/g.maxHp();
    for(int j=0;j<g.maxHp();j++) s.fillRect(170+j*w,4,w-1,8,g.hp>j?(j>=5?colors[Hull]:pink):purple);
    s.fillRect(0,273,240,15,ink);
    s.text(5,277,std::string("B ")+g.burst().name,ice);
    int active=std::max({g.sweep,g.rapid,g.wing,g.mainBoost});
    if(active) s.hline(77,285,active*100/120,ice);
    s.fillRect(77,277,100,6,purple);
    s.fillRect(77,277,g.charge,6,g.charge==100?gold:ice);
    if(g.charge==100) s.text(187,277,"READY",gold);
    if(!g.items.empty()) {
        Mod m=g.items.front().kind;
        const char* info[]={"W かくさん","C きょうだん","H HP+2"};
        s.fillRect(0,273,76,15,ink);
        s.text(3,277,info[m],colors[m]);
    }
    if(g.used==2 && !g.items.empty()) {
        auto m=g.items.front().kind;
        auto& b=g.burst(m);
        s.fillRect(0,19,240,12,ink);
        mid(s,21,std::string(codes[m])+" > "+b.name+"  "+b.effect,colors[m]);
    }
    if(int raid=g.upcoming()) {
        s.fillRect(0,32,240,13,ink);
        mid(s,35,std::string(raidNames[raid-Dive])+"   "+tips[raid-Dive],gold);
    } else if(g.aceBonus) mid(s,37,"ACE +3000",gold);
    else if(g.counter) mid(s,37,"COUNTER +2000",gold);
    else if(g.used==3 && (g.notice || g.blast)) mid(s,37,g.burst().effect,ice);
    if(g.used<3 && g.tick<Flight::alarm) {
        for(int i=0;i<Flight::offers;i++) {
            Color mark=i>=g.rolled?white:steel;
            if(!g.items.empty() && i==g.rolled-1) mark=colors[g.items.front().kind];
            s.fillRect(124+i*8,15,6,3,mark);
        }
    }
    if(g.tick<85) mid(s,59,sectors[g.stage].name,white);
    if(g.repaired && g.tick<Flight::arrival) mid(s,141,"REPAIR  HP +"+std::to_string(g.repaired),ice);
    if(g.tick>=Flight::alarm && g.tick<Flight::arrival) mid(s,119,sectors[g.stage].boss,white);
    if(g.tick>=Flight::alarm && g.tick<Flight::arrival && t%32<24) mid(s,92,"WARNING",gold,2);
    for(auto& e:g.foes) if(e.type==Ace && e.y>40) {
        s.fillRect(int(e.x)-15,int(e.y)+12,30,4,ink);
        s.hline(int(e.x)-14,int(e.y)+13,28*e.hp/g.aceHp(),gold);
    }
    for(auto& e:g.foes) if(e.type==3) {
        s.fillRect(10,19,220,5,ink);
        s.fillRect(10,20,220*e.hp/g.armor(),3,pink);
    }
}
}
