#pragma once
#include "ocean.h"

namespace uri::abyss {
constexpr Color violet=hex(0xcd87ff), rose=hex(0xff729d), fire=hex(0xff9251);
constexpr Color pigments[]={aqua,gold,fire,lilac,ice,rose,aqua,fire,violet,rose,ice,gold};

inline void ring(Screen& s,int x,int y,int radius,Color c) {
    for(int i=0;i<100;++i)
        s.pset(x+int(radius*std::cos(.06283*i)),y+int(radius*std::sin(.06283*i)),c);
}
inline void eye(Screen& s,int x,int y) {
    oval(s,x,y,3,3,ice);
    oval(s,x+1,y,2,2,navy);
    s.pset(x+1,y-1,aqua);
}
inline void animal(Screen& s,int i,int x,int y,int t) {
    Color c=pigments[i],shade=mix(navy,c,7);
    double phase=t*.065;
    int sway=int(3*std::sin(phase));
    y+=sway;
    glow(s,x,y,29,c);
    switch(i) {
    case 0: // sea hare
        for(int side:{-1,1}) for(int j=0;j<20;++j) {
            int u=x+side*(5+j/3)+int(3*std::sin(phase+j*.14));
            s.hline(u-2,y-6-j,5,shade); s.hline(u-1,y-6-j,2,ice);
        }
        oval(s,x,y,16,10,c);
        for(int j=-3;j<=3;++j) oval(s,x+j*5,y+6+(j%2)*2,4,4,ice);
        eye(s,x-6,y); eye(s,x+6,y);
        break;
    case 1:
        for(int j=0;j<22;++j) {
            int h=4+j*(12+sway)/22;
            for(int side:{-1,1}) {
                s.vline(x-12+j,y+(side<0?-h-5:h),5,j%4?shade:c);
                s.pset(x-12+j,y+side*h,ice);
            }
        }
        oval(s,x,y,5,5,ice); oval(s,x+12,y,3,3,c);
        break;
    case 2:
        for(int j=0;j<86;++j) {
            double r=j*.14, a=j*.092;
            oval(s,x+int(r*std::cos(a)),y+10+int(r*std::sin(a)),3,3,j%5?c:gold);
        }
        for(int j=0;j<25;++j) {
            int u=x+int(6*std::sin(.16*j));
            s.hline(u-4,y+17-j,9,c);
            if(j%4==0) s.hline(u-10,y+17-j,7,rose);
        }
        oval(s,x,y-11,8,7,c); s.hline(x,y-9,18,gold); eye(s,x+3,y-13);
        break;
    case 3: case 10:
        for(int side:{-1,1}) for(int j=1;j<=28;++j) {
            int h=int(std::sin(j*.108)*(13+sway)+2);
            int u=x+side*j,v=y-j/3;
            s.vline(u,v-h,h*2,j%5?mix(c,aqua,j/2):ice);
            if(i==10) s.vline(u,v+h,1+j/2,blue);
            s.pset(u,v-h,ice);
        }
        oval(s,x,y,4,12,navy); eye(s,x,y-5);
        break;
    case 4:
        for(int side:{-1,1}) {
            for(int k=0;k<4;++k) for(int j=0;j<14;++j)
                s.hline(x+side*(8+j+k*2),y+k*2+j*j/14+sway*side,2,c);
            int u=x+side*20;
            oval(s,u,y-8+sway,7,8,c);
            oval(s,u+side*3,y-12+sway,4,5,navy);
        }
        oval(s,x,y,15,9,shade); eye(s,x-6,y-5); eye(s,x+6,y-5);
        break;
    case 5: case 9:
        for(int k=0;k<10;++k) for(int j=0;j<23;++j) {
            double a=k*.628+phase*.24+.25*std::sin(phase+j*.18);
            int u=x+int(j*std::cos(a)),v=y+int(j*std::sin(a));
            s.hline(u,v,2,c);
            if(j==22) oval(s,u,v,2,2,gold);
        }
        if(i==9) for(int k=-1;k<=1;++k) s.roundRect(x+k*8-3,y,7,22-4*k,shade,fire);
        else { oval(s,x,y,10,10,c); eye(s,x-4,y); eye(s,x+4,y); }
        break;
    case 6: case 8: case 11: {
        int len=i==11?160:i==8?50:32;
        for(int j=len;j>=0;--j) {
            int u=x-j+(i==11?45:15),v=y+int(std::sin(phase+j*.13)*j*0.22);
            int h=2+(len-j)*(i==11?12:6)/len;
            s.vline(u,v-h,2*h,shade);
            s.vline(u,v-h-2-j%5,3+j%5,i==8?pigments[j/5%10]:c);
            if(j%6==0) s.pset(u,v,ice);
        }
        int u=x+(i==11?45:15);
        if(i==11) {
            for(int side:{-1,1}) for(int j=0;j<47;++j)
                s.vline(u-j,y+side*(12+j/3)+int(5*std::sin(j*.12+phase)),3,gold);
            oval(s,u,y,22,16,shade); glow(s,u+8,y,14,gold);
        } else oval(s,u,y,10,8,c);
        eye(s,u+5,y-2);
        break;
    }
    case 7:
        for(int j=-2;j<=2;++j) {
            int u=x+j*9,h=20+int(7*std::sin(phase+j));
            s.roundRect(u-4,y+12-h,9,h,shade,c);
            oval(s,u,y+12-h,5,2,gold);
            for(int k=0;k<3;++k) s.pset(u+k,y+8-h-(t/4+k*6)%16,ice);
        }
        break;
    }
}
inline void vents(Screen& s,const Dive& d) {
    s.blendRect(0,0,240,288,hex(0x26082e),7);
    int t=d.clock;
    for(int i=0;i<6;++i) {
        int x=60+i*98-d.camera(),y=140+1980+i*77-d.depth;
        if(y<-45 || y>390) continue;
        glow(s,x,y,45,fire);
        for(int j=0;j<52;++j) {
            int w=7+j/4;
            s.hline(x-w,y+j,2*w,navy);
            s.pset(x-w,y+j,rose);
            if(j%7==0) s.hline(x-w,y+j,w,hex(0x642339));
        }
        oval(s,x,y,9,3,fire);
        for(int k=0;k<26;++k) {
            int age=(k*17+t)%92;
            int u=x+int(std::sin(.1*age+k*.4)*(4+age/6));
            s.pset(u,y-age,mix(gold,rose,age/6));
        }
    }
}
inline void tracks(Screen& s,const Dive& d,int limit) {
    if(d.depth>1860) vents(s,d);
    for(int i=0;i<mysteryCount;++i) {
        auto m=mysteries[i];
        if(m.y>limit) continue;
        int x=m.x-d.camera(), y=140+m.y-d.depth, t=d.clock;
        if(x<-72 || x>312 || y<0 || y>285) continue;
        bool active=d.trace.id==i;
        if(active && d.contact()) {
            int u=d.traceX()-d.camera();
            animal(s,i,u,y,t);
            if(d.trace.reveal>555) ring(s,u,y,600-d.trace.reveal,ice);
            if((d.archived|d.rare)&(1<<i)) s.text(u-4,y-34,"★",gold);
            continue;
        }
        for(int j=0;j<12;++j) {
            double a=t*.028+j*.524;
            int r=19+int(6*std::sin(a*3+t*.05));
            int u=x+int(r*std::cos(a)),v=y+int(r*.62*std::sin(a));
            s.fillRect(u,v,2,2,j%2?lilac:ice);
        }
        if(active && m.habit==Trail && d.trace.progress) {
            int u=x+(d.trace.progress==1?-44:44);
            ring(s,u,y,12,gold);
            s.text(u-4,y-4,d.trace.progress==1?"←":"→",ice);
        } else if(d.ping || active) s.text(x-4,y-4,"?",lilac);
    }
}
}
