#pragma once
#include "ocean.h"

namespace uri::abyss {
constexpr Color red=hex(0xff685d);
inline void reef(Screen& s,int x,int y,int w,int i,int t) {
    Color edge=i%2?hex(0x527396):hex(0x308a98);
    for(int k=-w;k<=w;++k) {
        int h=6+(w-std::abs(k))/7+int(3*std::sin(.23*k));
        s.vline(x+k,y-10,h+11,navy);
        s.vline(x+k,y-12,3+(k+90)%7,edge);
        if ((k+100)%9<3) s.vline(x+k,y-3,h/2,mix(navy,edge,5));
    }
    for(int j=0;j<11;++j) {
        int a=x-w+8+j*(2*w-16)/10;
        Color c=(i+j)%3?hex(0xf18486):hex(0x7afbb4);
        int h=8+(j*17+i*7)%18;
        for(int k=0;k<h;++k) {
            int b=a+int(2*std::sin(k*.23+t*.04+j));
            s.hline(b,y-12-k,2,mix(edge,c,k*16/h));
            if (k%6==1) s.hline(b-(k%4?3:0),y-12-k,5,c);
        }
    }
}
inline void waters(Screen& s,const Dive& d,int phase) {
    int t=d.clock,cam=d.camera(),px=d.x-cam;
    sea(s,d.depth,t,cam,phase);
    for (int j=0;j<4;++j) {
        int y=(2137+j*129-d.depth/2)%410-45;
        int x=(j*223+915-cam/3)%390-65;
        Color c=mix(navy,blue,3);
        for(int k=-48;k<=48;++k) {
            int h=std::max(1,12+int(3*std::sin(k*.17))-std::abs(k)/4);
            s.vline(x+k,y-h,h*2,c);
        }
        for (int k=0;k<7;++k) {
            int top=y-16-(k*13+j*17)%24;
            s.vline(x-30+k*8,top,y-top,c);
            s.hline(x-32+k*8,top,5,c);
        }
    }
    if (!d.light) {
        s.blendRect(0,0,240,288,navy,9);
        for(int i=0;i<65;++i) {
            int x=(777+i*83+t/3-cam)%257;
            int y=(9903+i*i*7-d.depth+t/5)%280;
            int f=int(8+7*std::sin(i*5+t*.05));
            if (f>12) glow(s,x,y,5,aqua);
            s.pset(x,y,mix(blue,aqua,f));
        }
    }
    // The school scatters around the lit sub and reforms behind it.
    for(int i=0;i<20;++i) {
        int x=(t+1680+i*47-cam)%830-80;
        int y=140+(i*31%45)+int(11*std::sin(t*.05+i))-d.depth%205;
        int dist=std::abs(px-x)+std::abs(y-140);
        if (d.light && dist<80) y+=(i%2?1:-1)*(80-dist)/2;
        Color c=d.light?hex(0x6da0b7):aqua;
        s.hline(x,y,5,c); s.pset(x-1,y-1,c); s.pset(x-1,y+1,c);
    }
    for(int i=0;i<reefCount;++i) {
        auto a=reefs[i];
        int y=140+a.y-d.depth;
        if(y<0 || y>330) continue;
        reef(s,a.x-cam,y,a.w,i,t);
        if (!((d.loot|d.collected)&(1<<i))) {
            int x=d.pearlX(i)-cam;
            glow(s,x,y-40,14,gold);
            oval(s,x,y-40,5,5,gold);
            oval(s,x-1,y-42,2,2,ice);
            s.hline(x-8,y-40,17,ice);
        }
    }
    for (int z:patrols) {
        int x=d.shark(z)-cam,y=140+z-d.depth;
        if (y<0 || y>290 || x<-80 || x>320) continue;
        int sign=(t*2+z*3)%1080<540?-1:1;
        for(int i=-46;i<=40;++i) {
            int h=i<-28?3+(-28-i):int(2+12*std::sin((i+28)*.046));
            int a=x+i*sign;
            s.vline(a,y-h,2*h,navy);
            s.vline(a,y+h-3,3,blue);
            if (i>=-12 && i<6) s.vline(a,y-29+(i+12),17,navy);
        }
        glow(s,x+sign*24,y-3,9,red);
        s.hline(x+sign*24-2,y-3,5,red);
    }
    if (d.ping) {
        int r=(120-d.ping)*3;
        for(int j=0;j<270;++j)
            s.pset(px+int(r*std::sin(j*.024)),140+int(r*std::cos(j*.024)),aqua);
    }
}
inline void chart(Screen& s,const Dive& d,int limit,int left,int top,int zoom) {
    if(limit>1860) zoom=13;
    int w=width/zoom,h=limit/zoom;
    s.roundRect(left-3,top-3,w+7,h+7,navy,aqua);
    for(auto a:reefs) if (a.y<limit)
        s.hline(left+(a.x-a.w)/zoom,top+a.y/zoom,2*a.w/zoom,blue);
    for(int i=0;i<count;++i) {
        auto e=sites[i];
        if (e.depth>limit) continue;
        int x=left+e.x/zoom,y=top+e.depth/zoom;
        if ((d.scans|d.known)&(1<<i)) s.pset(x,y,blue);
        else s.fillRect(x-1,y-1,3,3,e.dark?aqua:gold);
    }
    for(int i=0;i<mysteryCount;++i) {
        auto m=mysteries[i];
        if(m.y>limit || ((d.rare|d.archived)&(1<<i))) continue;
        int u=left+m.x/zoom,v=top+m.y/zoom;
        s.rect(u-2,v-2,5,5,lilac);
    }
    int x=left+d.x/zoom,y=top+d.depth/zoom;
    s.rect(x-3,y-3,7,7,ice);
    s.pset(x,y,ice);
}
inline void equipment(Screen& s,const Log& log,int slot) {
    center(s,24,"DRY DOCK",gold,2);
    char b[48];
    std::snprintf(b,sizeof b,"PEARL  %d",log.cash());
    center(s,55,b);
    const char* names[]={"O2   さんそタンク","BAT  バッテリー","EYE  ぼうえんレンズ"};
    const char* desc[]={"もぐれる じかんが のびる","ライトが ながもち","とおくから かんそくできる"};
    for(int i=0;i<3;++i) {
        int y=83+44*i;
        s.roundRect(8,y,224,36,navy,i==slot?gold:blue);
        s.text(16,y+6,names[i],ice);
        s.text(184,y+6,log.gear&(1<<i)?"OK":"1 P",gold);
        s.text(16,y+21,desc[i],aqua);
    }
    center(s,232,"きんの しんじゅを ひろって きかん");
    center(s,260,"↑↓ えらぶ  A こうかん  B もどる",gold);
}
}
