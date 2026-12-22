#pragma once
#include "life.h"
#include <cstdio>

namespace uri::abyss {
inline void minnow(Screen& s,int x,int y,int sign,Color tint,int t) {
    oval(s,x,y,4,2,tint);
    int tail=2+(t/6)%2;
    s.vline(x-5*sign,y-tail,2*tail,tint);
    s.pset(x+2*sign,y,navy);
}
inline void shoal(Screen& s,const Dive& d) {
    int n=Cavern::school(d.depth);
    if(n<0) return;
    auto a=caves[n];
    int sign=n==1?-1:1, t=d.clock, y=140+a.y-d.depth, cam=d.camera();
    // Successive bands travel toward the opening. A lit hull splits the school.
    for(int i=0;i<32;++i) {
        int x=a.x-sign*((720+t*2+i*19)%650);
        int scatter=d.light?std::max(0,53-std::abs(x-d.x)):0;
        int v=y+int(7*std::sin(.04*t+i))+(i%5-2)*5+(i%2?1:-1)*scatter/2;
        minnow(s,x-cam,v,sign,i%3?gold:ice,t+i);
    }
    int x=a.x-cam;
    glow(s,x,y,36,gold);
    oval(s,x,y,29,23,hex(0x365077));
    oval(s,x,y+4,24,19,navy);
    for(int j=-5;j<=5;++j) {
        int u=x+4*j,v=y-14+j*j/2;
        s.vline(u,v,4+std::abs(j)%4,gold);
        s.pset(u,v-1,ice);
    }
    if(d.ping) ring(s,x,y,30,gold);
}
inline void behavior(Screen& s,int n,int x,int y,int t,bool active) {
    int wave=int(4*std::sin(t*.07));
    if(n==0 || n==5) {
        if(n==5) {
            for(int i=-35;i<=35;++i) {
                int h=2+int(9*std::sin((35+i)*.044));
                s.vline(x+i,y-h+wave,h*2,i%6?lilac:ice);
            }
        }
        for(int i=0;i<9;++i) {
            int u=x-32+i*8, v=y+16+(i%3)*4;
            if(active) {
                int age=(t+i*23)%112;
                u+=int(8*std::sin(age*.054+i)); v-=age/2;
                if(n==0) minnow(s,u,v,1,aqua,t+i);
                else { glow(s,u,v,7,lilac); oval(s,u,v,2,2,gold); }
            } else oval(s,u,v,3,4,i%2?blue:ice);
        }
    } else if(n==1) {
        int age=t%210;
        for(int i=0;i<23;++i) {
            int spread=active?std::min(37,std::max(0,age-88)):0;
            minnow(s,x-31+i*3+spread/2,y+(i%5-2)*6+(i%2?-1:1)*spread+wave,1,gold,t+i);
        }
        int u=x-210+age*2;
        if(age<65 || age>165) return;
        for(int j=-32;j<32;++j) {
            int h=j<-21?-j-19:2+int(9*std::sin((j+21)*.058));
            s.vline(u+j,y-h,2*h,blue);
            if(j>-12 && j<0) s.vline(u+j,y-12+j,15,blue);
        }
        glow(s,u+19,y-3,6,rose);
        s.pset(u+19,y-3,ice);
    } else if(n==2) {
        for(int sign:{-1,1}) {
            int u=x+sign*(active?16+wave:38);
            animal(s,1,u,y+wave*sign,t+sign*16);
            if(active) ring(s,u,y,(t/2)%32+2,sign>0?rose:aqua);
        }
    } else if(n==3) {
        int u=x+(active?int(23*std::sin(t*.04)):0);
        animal(s,5,u,y,t);
        if(active) for(int i=0;i<5;++i)
            minnow(s,u-22-i*7,y+int(9*std::sin(t*.08-i)),1,rose,t);
    } else {
        for(int j=-2;j<=2;++j) {
            int u=x+j*11,v=y+j*j*3;
            s.roundRect(u-6,v,12,35,navy,rose);
            glow(s,u,v,12,fire);
            if(active) for(int i=0;i<10;++i) {
                int h=(t+i*9)%60;
                s.fillRect(u+int(6*std::sin(i+j+t*.07)),v-h,2,3,i%2?gold:fire);
            }
        }
        if(active) animal(s,9,x,y-13,t);
    }
}
// Far rock columns move at half speed. The foreground belongs to the collision layer.
inline void geology(Screen& s,int id,int cam,int t,Color tint) {
    Color distant=mix(navy,tint,3);
    for(int i=0;i<13;++i) {
        int x=31*i-cam/2,h=25+(i*23)%57;
        for(int j=0;j<h;++j) {
            int r=4+(h-j)/5;
            s.hline(x-r,217-j,2*r,distant);
            if(i%2) s.hline(x-r,46+j/2,r,distant);
        }
    }
    for(int i=0;i<16;++i) {
        int x=18+28*i-cam;
        if(x<-25 || x>265) continue;
        int h=15+i*13%26;
        if(id==0) {
            for(int j=0;j<h;++j) {
                int u=x+int(4*std::sin(.16*j+.033*t+i));
                s.hline(u,220-j,3,mix(blue,aqua,j/3));
                if(j%9==0) {
                    int dir=j%2?1:-1;
                    for(int k=0;k<7;++k) s.hline(u+k*dir,220-j-k,3,rose);
                    oval(s,u+6*dir,214-j,2,2,gold);
                }
            }
        } else if(id==1) {
            for(int j=0;j<h;++j) {
                int w=1+(h-j)/5;
                int u=x+j/4;
                s.hline(u-w,219-j,2*w,mix(blue,lilac,6));
                s.hline(u,219-j,w,mix(navy,lilac,7));
                s.pset(u-w,219-j,ice);
                s.hline(x-w,45+j/2,w+1,mix(navy,lilac,6));
            }
            if((i*19+t)%110<18) glow(s,x+h/4,219-h,7,ice);
        } else {
            for(int j=0;j<h/2;++j) {
                s.hline(x-8+j/4,218-j,16-j/2,navy);
                s.pset(x-8+j/4,218-j,fire);
            }
            glow(s,x,218-h/2,13,fire);
            for(int j=0;j<9;++j) {
                int age=(t+13*j+7*i)%70;
                s.pset(x+int(6*std::sin(.1*age+j)),218-h/2-age,mix(gold,rose,age/5));
            }
        }
    }
}
inline void cavernView(Screen& s,const Dive& d) {
    auto& c=d.cave;
    int cam=c.camera(),t=c.time,px=c.x-cam;
    Color tint=c.id==0?aqua:c.id==1?lilac:fire;
    s.gradientV(0,0,240,288,mix(navy,tint,d.light?5:2),hex(0x030619));
    geology(s,c.id,cam,t,tint);
    for(int j=0;j<90;++j)
        s.pset((900+j*71-cam/2)%250,50+(j*j*7+t/4)%172,j%4?blue:tint);
    for(int i=0;i<240;++i) {
        int u=i+cam, a=44+int(6*std::sin(u*.12)+3*std::sin(u*.31)), b=218+int(6*std::sin(u*.07)+2*std::sin(u*.27));
        if(std::abs(u-230)<14) {
            a=caves[c.id].gap-31+u%4;
            b=caves[c.id].gap+31-u%5;
        }
        s.vline(i,0,a,navy); s.vline(i,b,288-b,navy);
        int band=3+int(2*std::sin(u*.29));
        s.vline(i,a-band,band,mix(navy,tint,6));
        s.vline(i,b,band,mix(navy,tint,6));
        s.pset(i,a,tint); s.pset(i,b,tint);
        if(u%17==0) s.vline(i,a,6,tint);
    }
    for(int j=0;j<2;++j) {
        int u=128+240*j-cam;
        if(u<-85 || u>325) continue;
        bool here=c.subject()%2==j && c.close();
        behavior(s,c.id*2+j,u,142,t,here && c.live());
        s.text(u-4,80,d.notes&(1<<(c.id*2+j))?"★":"◆",tint);
    }
    sub(s,px,c.y,c.right,d.light,t);
    if(c.close() && !(d.notes&(1<<c.subject()))) {
        int u=c.anchor()-cam;
        if(c.live()) {
            s.hline(u-22,92,44,tint);
            s.text(u-15,96,"REC!",gold,navy);
        } else if(c.subject()==0 && c.still) {
            s.hline(u-15,92,30,blue);
            s.hline(u-15,92,c.still/2,aqua);
        }
    }
    if(c.focus) {
        s.fillRect(px-14,c.y+12,28,5,navy);
        s.fillRect(px-13,c.y+13,c.focus,3,ice);
    }
    s.fillRect(0,0,240,31,navy);
    center(s,4,caves[c.id].name,tint);
    char b[64];
    std::snprintf(b,sizeof b,"O2 %02d%%  BAT %02d%%   %d/2",100*d.oxygen/d.airMax,
        100*d.battery/d.powerMax,std::popcount(unsigned((d.notes>>(2*c.id))&3)));
    center(s,18,b);
    s.fillRect(0,233,240,55,navy);
    int n=c.subject();
    const char* tip="→ おくへ すすむ";
    if(d.oxygen<600) tip="O2！ R で きかん";
    else if(c.flash) tip=scenes[c.recorded].name;
    else if(c.close() && !(d.notes&(1<<n)))
        tip=c.live()?"いまだ！ A ながおし":n==3 && !d.battery?"でんちぎれ R で きかん":scenes[n].action;
    else if(((d.notes>>(2*c.id))&3)==3) tip="R で きかんして ほぞん";
    else if(std::abs(c.x-230)<52 && std::abs(c.y-caves[c.id].gap)>23)
        tip=c.y>caves[c.id].gap?"↑ すきまを とおろう":"↓ すきまを とおろう";
    else if((d.notes&(1<<(2*c.id+1))) || (c.x>c.anchor()+57 && !(d.notes&(1<<n)))) tip="← ひだりへ";
    else if(std::abs(c.x-c.anchor())<=57 && std::abs(c.y-142)>52) tip=c.y>142?"↑ ちかづこう":"↓ ちかづこう";
    center(s,240,tip,gold);
    center(s,257,d.light?"B けす    L おと":"B つける    L おと",ice);
    center(s,273,"START そとへ   R きかん",tint);
}
}
