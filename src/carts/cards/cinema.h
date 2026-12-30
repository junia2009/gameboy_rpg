#pragma once
#include "script.h"
#include "table.h"
#include "../../core/audio.h"
#include <cmath>

namespace uri::cards::film {
constexpr auto night=hex(0x12142b), wine=hex(0x552637), plum=hex(0x331e37),
    brass=hex(0xbe6940), lamp=hex(0xffe59b), sea=hex(0x244466);
inline int wave(float a,int n) {return int(std::sin(a)*n);}
inline int ease(int t,int n,int distance) {
    float a=std::clamp(float(t)/n,0.f,1.f);
    return int(distance*a*a*(3-2*a));
}
inline void oval(Screen& s,int x,int y,int a,int b,Color color) {
    for(int i=-b;i<=b;++i) {
        int w=int(a*std::sqrt(std::max(0.f,1.f-float(i*i)/(b*b))));
        s.hline(x-w,y+i,w*2+1,color);
    }
}
inline void beam(Screen& s,int x,int y,int xx,int yy,int width,Color c) {
    int n=std::max({1,std::abs(xx-x),std::abs(yy-y)});
    for(int i=0;i<=n;i++) s.fillRect(x+(xx-x)*i/n,y+(yy-y)*i/n,width,width,c);
}
inline void spark(Screen& s,int x,int y,int r) {
    s.hline(x-r,y,2*r+1,gold); s.vline(x,y-r,2*r+1,paper);
}
inline constexpr int coats[]={0,0x288589,0xa73e53,0x387771,0x4851a3,0x944135,0x333950,0x288589};
inline constexpr int fur[]={0,0xc47142,0xd99158,0x98735a,0xdb5930,0x8d4830,0xc5a170,0xdd8a47};
// Actors are drawn around the foot pivot; ears, scarf, eyes and paws move independently.
inline void actor(Screen& s,Cast id,int x,int y,int z,int face,int t,bool talk=false,bool walk=false,int hand=0,bool playing=false) {
    if(id==None) return;
    Color skin=hex(fur[id]), light=mix(skin,paper,6), coat=hex(coats[id]);
    auto box=[&](int a,int b,int w,int h,Color c) {
        s.fillRect(x+z*(face>0?a:-a-w+1),y+z*b,z*w,z*h,c);
    };
    auto disc=[&](int a,int b,int w,int h,Color c) {
        oval(s,x+a*z*face,y+b*z,w*z,h*z,c);
    };
    int stride=walk?wave(t*.21f,4):0;
    box(-8+stride,-5,7,5,night); box(2-stride,-5,7,5,night);
    y-=z*(walk?std::abs(stride)/2:wave(t*.044f+int(id),1+int(talk)));
    disc(0,-11,12,10,night); disc(0,-12,11,9,coat);
    box(-7,-6,15,1,mix(coat,gold,6)); box(3,-15,1,10,night);
    for(int i=0;i<3;i++) box(4,-14+i*3,1,1,gold);
    int scarf=wave(t*.085f,2);
    box(-15,-16+scarf,9,3,id==Mio?mint:gold);
    box(-19,-16+2*scarf,6,2,id==Mio?mint:gold);
    int body=y;
    if(talk) y+=z*wave(t*.12f,2);
    for(int d:{-1,1}) {
        int ex=d*10,ey=-34+(t%183<8?1:0);
        if(id==Rin || id==Hou) {
            for(int j=0;j<11;j++) box(ex-j/2,ey-8+j,1+j,1,j<4?night:skin);
        } else {
            disc(ex,ey,5,6,night); disc(ex,ey,4,5,skin); disc(ex,ey,2,3,wine);
        }
    }
    disc(0,-26,16,13,night); disc(0,-26,15,12,skin);
    disc(0,-30,13,7,light); disc(1,-22,14,8,skin);
    if(id==Mio || id==Uri || id==Kid) {
        for(int a=-9;a<=1;a+=5) {box(a,-36,3,4,brass);box(a+1,-32,2,2,brass);}
    }
    for(int d:{-1,1}) {
        int ex=4+d*7;
        if(id==Pon) disc(ex,-27,6,5,plum);
        if(id==Hou) {disc(ex,-27,7,7,night);disc(ex,-27,6,6,lamp);}
        if(id==Rin) disc(ex,-23,5,4,paper);
        if((t+id*21)%157<8 || (id==Mio && hand==7)) box(ex-2,-27,4,1,night);
        else {
            box(ex-1,-29,3,5,night); box(ex,-29,1,1,paper);
            if(id==Mio || id==Rin) box(ex-2,-30,5,1,plum);
        }
        if(id==Gou) box(ex-2,-32,6,2,night);
    }
    disc(5,-19,7,4,light);
    if(id==Uri || id==Mio || id==Kid) {
        disc(6,-22,6,4,wine);disc(6,-22,5,3,pink);
        box(3,-23,2,2,wine);box(8,-23,2,2,wine);
    } else disc(5,-22,3,2,id==Hou?brass:ink);
    box(3,-18,5,talk && t%14<7?3:1,wine);
    if(id==Mio || id==Rin) {
        disc(-11,-34,4,3,coat);disc(-6,-37,3,4,coat);disc(-8,-35,2,2,gold);
    }
    if(id==Hou || id==Pon) {
        box(-12,-40,24,5,night);box(-9,-42,18,6,id==Hou?paper:jade);
        box(-6,-36,21,2,night);box(2,-40,3,3,gold);
    }
    y=body;
    box(-10,-17,20,3,id==Mio?mint:gold);
    if(playing) return; // The piano pass draws both sleeves and paws over the keys.
    int reach=hand+(walk?stride:0);
    disc(-7+reach,-10-reach/2,5,5,night);disc(-7+reach,-10-reach/2,4,4,light);
    disc(10+hand/2,-11-hand,4,4,night);disc(10+hand/2,-11-hand,3,3,skin);
}
inline void harbor(Screen& s,int t,bool day,int offset) {
    Color sky=day?hex(0xfca36e):hex(0x985061);
    s.gradientV(0,0,240,143,day?hex(0x8268a1):night,sky);
    int mx=176-offset/10;
    for(int r=48;r>=19;r-=6) oval(s,mx,61,r,r,mix(sky,lamp,(48-r)/5));
    oval(s,mx,61,18,18,lamp);
    for(int i=0;i<55;i++) {
        int x=(i*193+480-offset/7)%240,y=21+(i*i*29)%82;
        if(!day && i%3) {
            if((t+i*37)%130<14) spark(s,x,y,1);
            else s.pset(x,y,paper);
        } else s.hline((x+t/8)%280-30,y,14+i%39,mix(sky,paper,4));
    }
    for(int k=0;k<2;k++) for(int i=0;i<36;i++) {
        int x=(i*13+468-offset/(4-k*2))%468-18,h=10+(i*71+i*i*3+17*k)%47-k*10;
        if(h<4) continue;
        Color c=k?night:mix(sea,sky,5);
        s.fillRect(x,141-h,16,h+2,c); s.fillRect(x+4,135-h,4,7,c);
        for(int j=0;j<h-6;j+=7) if((i+j)%4) s.fillRect(x+3,137-j,3,3,k?gold:brass);
    }
    s.gradientV(0,142,240,100,day?hex(0xc67575):sea,night);
    for(int i=1;i<93;i++) {
        int u=wave(t*.045f+i*3,8+i/6);
        s.hline(mx+u-i/6,141+i,2+i/3,i%2?gold:brass);
        for(int k=0;k<3;k++) s.hline((i*73+k*53+u+512-offset)%256-12,141+i,4+i%17,i%5?sea:brass);
    }
    for(int i=0;i<4;i++) {
        int x=260-(t/2+i*17)%300,y=53+i*6+wave(t*.02f,5);
        for(int d:{-1,1}) beam(s,x,y,x+d*4,y+wave(t*.17f+i,3),1,night);
    }
}
inline void ferry(Screen& s,int x,int y,int t) {
    for(int i=0;i<13;i++) {
        int a=(t/3+9*i)%100;
        oval(s,x-29-a/2,y-52-a/4,3+a/10,3+a/16,mix(plum,sea,i%9));
    }
    s.fillRect(x-37,y-56,17,32,night);s.fillRect(x-36,y-50,15,7,red);
    s.fillRect(x+26,y-65,2,62,ink);spark(s,x+27,y-65,2);
    for(int i=0;i<3;i++) {
        int w=78-i*18,top=y-i*13-13;
        s.fillRect(x-w,top,2*w,14,plum); s.hline(x-w-3,top,2*w+6,gold);
        for(int j=-w+5;j<w-6;j+=10) s.fillRect(x+j,top+3,6,7,(j+i)%5?lamp:brass);
    }
    for(int i=-82;i<83;i+=6) {
        int h=(i-26)*(i-26)/340;
        s.fillRect(x+i,y-60+std::min(47,h+std::abs(i-26)/6),2,2,i%4?mint:gold);
    }
    for(int j=0;j<21;j++) s.hline(x-88+j/2,y+j,189-j*2,j<3?gold:j<17?night:red);
    for(int i=-72;i<70;i+=14) oval(s,x+i,y+10,2,2,gold);
    for(int i=0;i<40;i++) s.hline(x-108+(i*43+t/2)%202,y+20+i%6,9,i%4?sea:paper);
}
inline void deck(Screen& s,int t,int scroll) {
    for(int i=0;i<8;i++) {
        s.fillRect(0,170+i*9,240,8,i%2?wine:plum);
        s.hline(0,170+i*9,240,brass);
        for(int j=0;j<4;j++) s.vline((j*81+324+i*39-scroll)%324,170+i*9,8,ink);
    }
    for(int i=0;i<6;i++) {
        int x=(i*58+696-scroll)%348-35;
        s.fillRect(x,142,8,33,night);s.fillRect(x,142,8,2,brass);
        for(int j=0;j<58;j++) s.pset(x+j,149+j*(58-j)/100,night);
    }
    for(int i=0;i<32;i++) {
        int x=(i*61+t/2)%250,y=(i*97+t*2)%215;
        beam(s,x,y,x-2,y+5,1,mix(sea,paper,5));
    }
}
inline void interior(Screen& s,Shot shot,int t,int pan) {
    bool hot=shot==Engine;
    bool blue=shot==Bridge || shot==Passage;
    s.gradientV(0,0,240,220,night,hot?brass:blue?sea:wine);
    for(int i=0;i<6;i++) {
        int x=i*80-pan%80-32;
        s.fillRect(x,29,5,178,plum);s.vline(x+1,29,178,brass);
        if(hot) {
            s.fillRect(x+7,25,11,169,wine);s.vline(x+9,25,169,gold);
            oval(s,x+46,95,23,23,night);oval(s,x+46,95,20,20,brass);
            oval(s,x+46,95,18,18,paper);
            beam(s,x+46,94,x+wave(t*.03f,13)+46,81,2,red);
            for(int j=0;j<8;j++) s.fillRect(x+20+j*6,150+wave(t*.2f+j,9),4,51,j%2?gold:red);
        } else {
            int u=x+42;
            oval(s,u,90,33,41,night);oval(s,u,90,30,38,brass);oval(s,u,90,27,35,sea);
            for(int j=0;j<28;j++) s.hline(u-21,101+j,42-j,night);
            for(int j=0;j<6;j++) s.hline(u-17+(t/4+j*17)%25,103+4*j,8,j%2?gold:sea);
            s.fillRect(u-2,55,4,70,night);s.hline(u-26,89,52,night);
            if(!blue) for(int j=0;j<25;j++) s.hline(x+3,28+j,78-(j*j)/9,j%4?wine:red);
        }
        s.fillRect(x-2,124,10,3,brass);
    }
    s.fillRect(0,181,240,50,plum);
    for(int i=0;i<12;i++) beam(s,120,136,i*45-125,230,1,wine);
    for(int i=0;i<4;i++) s.hline(0,184+i*i*4,240,wine);
    int lx=119+wave(t*.028f,7)-pan%30;
    beam(s,114,0,lx,50,2,brass);
    oval(s,lx,54,10,9,gold);oval(s,lx,55,8,7,paper);
    s.fillRect(lx-10,45,21,5,night);
    for(int j=0;j<25;j++) s.pset((j*37+t/5)%240,30+(j*73+t/4)%155,gold);
}
// The same gesture drives the sleeve, paw and white key throughout a strike.
struct Stroke { int key, slide, height, depth; };
inline Stroke stroke(int t,int arm) {
    // 96 BPM at 60 fps, alternating hands on the eighth-note pulse.
    int phase=t*4+75*(arm%2)+12*(arm/2);
    int clock=phase%150,beat=phase/150;
    constexpr int offsets[]={0,1,0,-1};
    int from=offsets[(beat+arm)%4],to=offsets[(beat+arm+1)%4];
    int key=4+arm*5+arm/2+from;
    int depth=clock<48?std::min({4,clock/3,(48-clock)/3}):0;
    int lift=clock<48?0:std::min(8,std::min(clock-48,150-clock)/3);
    return {key,ease(clock-60,75,10*(to-from)),lift,depth};
}
inline void playPiano(Screen& s,const Stroke (&hands)[4],int left,int right) {
    for(int arm=0;arm<4;arm++) {
        auto p=hands[arm];
        int x=p.key*10+4+p.slide,y=192+p.depth-p.height;
        int shoulder=(arm<2?left:right)+(arm%2?21:-21);
        Cast player=arm<2?Mio:Rin;
        Color coat=hex(coats[player]),skin=hex(fur[player]);
        for(int r:{9,7}) {
            Color color=r==9?night:coat;
            for(int i=0;i<=24;i++)
                oval(s,shoulder+(x-shoulder)*i/24,166+(y-6-166)*i/24,r,r,color);
        }
        s.fillRect(x-7,y-12,15,3,arm<2?mint:gold);
        oval(s,x,y,10,9,night);
        oval(s,x,y,8,7,skin);
        oval(s,x-2,y-3,4,2,mix(skin,paper,5));
        for(int k:{-3,3}) s.vline(x+k,y+4,3,wine);
    }
}
inline void piano(Screen& s,int t,int knocks,int chapter) {
    s.gradientV(0,0,240,239,plum,brass);
    s.fillRect(0,52,240,77,night);s.hline(0,114,240,brass);
    for(int i=0;i<16;i++) {
        int x=i*16-7;
        int push=(i==5 && knocks>0);
        s.fillRect(x,122,15,67,brass);
        s.fillRect(x,122,15,60+push*5,paper);
        if(i%7!=2 && i%7!=6) s.fillRect(x+10,120,9,37,night);
    }
    s.fillRect(0,190,240,42,night);
    for(int i=0;i<2;i++) {
        // Rin demonstrates the tune alone. The other flashbacks show the siblings.
        Cast player=chapter==2?Rin:i?Mio:chapter==0?Kid:Uri;
        int x=76+i*111+wave(t*.035f+i,6);
        int y=148+(i==0?knocks:0)+wave(t*.038f+i,6);
        s.roundRect(x-15,32,31,y-44,hex(coats[player]),night);
        s.fillRect(x-16,y-26,33,7,player==Mio?mint:gold);
        oval(s,x,y-9,20,17,night);oval(s,x,y-10,18,15,hex(fur[player]));
        for(int k=-1;k<2;k++) oval(s,x+k*11,y+2,5,7,plum);
    }
}
inline void paperShot(Screen& s,int chapter,int t) {
    s.gradientV(0,0,240,230,wine,night);
    int x=35+wave(t*.024f,4),y=135-ease(t,85,58)+wave(t*.04f,3);
    s.roundRect(x+3,y+5,170,90,night,night);
    s.roundRect(x,y,170,90,paper,brass);
    s.rect(x+4,y+4,162,82,brass);
    if(chapter==3) {
        for(int j=0;j<7;j++) s.hline(x+9,y+15+j*10,150,brass);
        s.text(x+14,y+28,"21:56  -  MIO",ink);s.text(x+14,y+48,"21:57  -  BELL",red);
        oval(s,x+134,y+49,10,8,wine);
    } else if(chapter==5) {
        for(int j=0;j<3;j++) s.hline(x+13,y+25+j*19,140,brass);
        int end=std::min(119,t/2);
        for(int i=0;i<end;i++) s.vline(x+19+i,y+37+wave(i*.61f,3),i%7+1,ink);
        beam(s,x+19+end,y+40+wave(end*.61f,3),x+70+end,y-29,5,gold);
    } else {
        s.text(x+12,y+11,"MOONLIGHT  /  06",wine);
        s.bigText(x+13,y+32,"MIO",ink,kClear,2);
        s.text(x+29,y+62,"22:00   ONE WAY",brass);
        for(int j=8;j<85;j+=4) s.vline(x+137,y+j,2,wine);
        oval(s,x+150,y+44,7,7,night);
        if(chapter==1 && t>100) spark(s,x+155,y+40,2+wave(t*.095f,2));
    }
    for(int i:{0,1}) {
        int u=x+9+i*152;
        oval(s,u,y+75,17,14,night);oval(s,u,y+74,15,12,brass);
    }
}
// A wide view of the floor beside the piano, shared across the cut to the pier.
inline void fitting(Screen& s,int t,bool exit,bool talking) {
    interior(s,Memory,t,0);
    for(int y=181;y<219;y+=9) {
        s.fillRect(0,y,240,8,hex(0x834743));
        s.hline(0,y,240,brass);
        for(int x=(y%2)*34;x<240;x+=78) s.vline(x,y,8,plum);
    }
    constexpr int feet=204, start=177;
    int run=exit?ease(t-34,91,130):0;
    int lift=exit && t<42?wave(t*.075f,7):0;
    oval(s,60,feet,38,5,plum);
    oval(s,start+run,feet,37,5,plum);
    actor(s,Rin,60,feet,3,1,t,talking);
    actor(s,Mio,start+run,feet-lift,3,run?1:-1,t+38,false,run>0 && run<130);
    for(int x:{start-15,start+15}) {
        int y=feet+1;
        oval(s,x,y,14,3,plum);
        oval(s,x-2,y-5,13,6,night);
        s.fillRect(x-7,y-13,18,12,night);
        oval(s,x-2,y-6,12,5,red);
        s.fillRect(x-6,y-12,16,10,red);
        if(exit && t>12) oval(s,x+2,y-12,8,3,wine);
        s.hline(x-6,y-10,16,gold);
        s.fillRect(x-10,y-8,5,2,pink);
    }
    s.blendRect(0,0,240,222,gold,3);
}
inline void scene(Screen& s,int chapter,const Beat& b,int elapsed,int t,int knock) {
    Shot shot=b.shot;
    int pan=ease(t,900,44);
    if(shot==Sea || shot==End) {
        harbor(s,t,shot==End,pan);
        ferry(s,chapter==3?105+ease(t,400,251):shot==End?60+t/4:-94+ease(t,410,208)+t/25,139+wave(t*.045f,2),t);
        if(shot==End || (chapter==0 && t<300)) {
            s.blendRect(0,46,240,49,night,11);
            center(s,55,"6ばん さんばし",lamp,2);
            center(s,79,shot==End?"F I N":"THE LAST CROSSING",paper);
        }
        return;
    }
    if(shot==Ticket) {paperShot(s,chapter,t);return;}
    bool seating=shot==Keys && chapter==5;
    if(shot==Keys && !seating) {piano(s,t,knock,chapter);return;}
    bool talking=elapsed<210 && b.actor!=None && b.a[0];
    if(shot==Pier || shot==Dawn) {
        bool morning=shot==Dawn, past=chapter==2 || chapter==3;
        harbor(s,t,morning,pan);
        if(!morning) ferry(s,155+(past?ease(t-240,400,215):0)-pan,135+wave(t*.05f,2),t);
        if(morning) {
            for(int i=0;i<6;i++) s.hline(0,180+i*9,240,brass);
            s.fillRect(0,151,240,5,night);s.hline(0,151,240,gold);
            for(int i=0;i<10;i++) s.fillRect(i*27,155,4,36,night);
        } else deck(s,t,pan);
        if(chapter==3 && b.cue==Chime) {
            // Cut to the release cord. The hand closes, pulls, then lets go.
            s.blendRect(0,17,240,202,night,8);
            int drop=ease(elapsed,22,43)-ease(elapsed-79,18,43);
            int tilt=wave(elapsed*.13f,18)*(160-std::min(160,elapsed))/160;
            int x=120+tilt;
            for(int i=0;i<65;i++) {
                int r=18+i*i/120;
                s.hline(120+tilt*i/64-r,23+i,2*r,brass);
                s.hline(120+tilt*i/64-r+4,23+i,r, gold);
            }
            s.roundRect(x-57,85,114,9,lamp,brass);
            oval(s,x,96,10,9,brass);
            beam(s,x,99,117,140+drop,4,lamp);
            oval(s,119,142+drop,9,9,brass);
            int u=110-ease(elapsed-79,55,151);
            beam(s,0,206,u,121+drop,32,jade);
            oval(s,u,135+drop,26,21,night);
            oval(s,u,135+drop,24,19,brass);
            for(int j=0;j<3;j++) oval(s,u+10,124+drop+j*10,17,5,plum);
            return;
        }
        if(!morning) {
            s.fillRect(184-pan,62,7,133,night);
            s.roundRect(168-pan,77,39,35,ink,gold);
            center(s,86,"06",paper,2,188-pan);
            beam(s,190-pan,65,164-pan,65,3,brass);
            int u=165-pan+wave(t*.09f,4);
            beam(s,166-pan,66,u,89,1,ink);
            oval(s,u,96,9,9,gold);oval(s,u,97,7,6,lamp);
            int pull=chapter==3 && b.cue==Chime?ease(elapsed,30,18):0;
            s.vline(u,104,43+pull,lamp); oval(s,u,147+pull,3,4,brass);
        }
        int walk=morning?0:ease(t,past?110:230,past?155:126);
        actor(s,past?Kid:Uri,morning?65:walk-26,212,past?1:2,1,t,talking && b.actor!=Mio,!morning && t<(past?110:230),
              chapter==3 && b.cue==Chime?12:knock);
        if(morning) actor(s,Mio,176,208,2,-1,t+14,talking && b.actor==Mio,false,knock);
        return;
    }
    if(shot==TryOn || shot==RunOut) return fitting(s,t,shot==RunOut,talking);
    bool walking=shot==Passage;
    if(walking && chapter==5) {
        // Stop the tracking shot before the conversation; posts stay behind both faces.
        int travel=ease(t,230,114);
        interior(s,shot,t,travel);
        for(int i=0;i<3;i++) s.fillRect(350-i*180-travel,0,15,221,night);
        actor(s,Uri,32+ease(t,230,30),211,3,1,t,talking && b.actor==Uri,t<230);
        actor(s,Rin,306-ease(t-94,136,128),211,3,-1,t+38,talking && b.actor==Rin,t<230);
        return;
    }
    interior(s,shot,t,walking?t/2:pan);
    if(walking) {
        actor(s,Uri,45+ease(t,420,105),211,3,1,t,talking && b.actor==Uri,true);
        for(int i=0;i<3;i++) s.fillRect(350-i*180-(t/2)%180,0,15,221,night);
        return;
    }
    bool memory=shot==Memory,concert=shot==Concert || seating;
    Cast right=shot==Engine?Gou:shot==Cabin?Pon:shot==Bridge?Hou:
        concert || (shot==Salon && chapter<=2)?Rin:Mio;
    Cast left=concert?Mio:memory?Kid:Uri;
    bool close=t/410%2 && !concert && !memory;
    int z=close?4:3;
    int focus=close?(t/820%2?-36:36):wave(t*.012f,5);
    int a=60+focus, d=181+focus;
    if(seating) {
        // Mio asks for room; Rin moves over, then Mio makes room in return.
        a=69-ease(t-323,48,9);
        d=170+ease(t-96,48,11);
    }
    actor(s,left,a,207,left==Kid?2:z,1,t,talking && b.actor==left,false,knock,concert);
    actor(s,right,d,205,z,-1,t+38,
          talking && b.actor==right,false,talking?4:0,concert);
    s.fillRect(0,188,240,45,night);s.hline(0,189,240,brass);
    if(concert || memory) {
        int depth[24]={};
        Stroke hands[4]={};
        if(concert) for(int arm=0;arm<4;arm++) {
            auto& p=hands[arm];
            p=stroke(seating?0:t,arm);
            if(seating) {
                p.slide=arm<2?a-60:d-181;
                p.depth=arm==2?knock/2:0;
                p.height=p.depth?0:4+wave(t*.045f+arm,2);
                if(p.depth) p.slide=0;
            }
            depth[p.key]=p.depth;
        }
        for(int i=0;i<24;i++)
            s.fillRect(i*10,190,9,17+depth[i],paper);
        for(int i=0;i<24;i++)
            if(i%7!=2 && i%7!=6) s.fillRect(i*10+7,189,5,10,ink);
        if(concert) playPiano(s,hands,a,d);
        if(shot==Concert) for(int j=0;j<10;j++) {
            int k=(t+j*36)%290;
            int x=20+j*21+wave(k*.04f,8);
            if(x<16 || (x>108 && x<132) || x>224 || k>244)
                s.text(x,177-k/2,"♪",j%2?gold:mint);
        }
    } else {
        s.fillRect(0,192,240,25,shot==Engine?wine:jade);
        for(int i=0;i<3;i++) {
            int x=108+i*13+ease(elapsed,48,b.cue==Rustle?-47:0);
            s.roundRect(x,192+i%2*3,12,18,paper,gold); symbol(s,x+2,197+i%2*3,i,1);
        }
    }
    if(memory) s.blendRect(0,0,240,222,gold,3);
}
// Original score in the cartridge's native three-channel sequencer.
inline const Song tide{78,true,{
    "o4 @1 v5 q6 l8 [r4 e g b4 a8 g | d4. e8 g2 | r4 c e a4 g8 e | d2 r2]2",
    "o2 v6 q7 l4 [c g >e< g | b f+ >d< f+ | a >e c< e | g d a d]2"}};
inline const Song duo{96,true,{
    "o4 @2 v7 q7 l8 [e g >c4 <b g e4 | a g e d c4 r4 | d e g b a4 e g | d2 r8 c d g]2",
    "o3 v8 l8 q6 [c g e g c g e g | f a >c< a f a >c< a | d a f a d a f a | g4 d4 g4 b4]2"}};
inline const Song tension{98,true,{
    "o3 @1 v4 q5 l8 [e r b r >d< b r g | f+ r a r b4 r4 | d r a r >c< a r f+ | e2 r2]2",
    "o2 v6 l4 [e b g b | d a d a | c g e g | b2 r2]2"}};
inline const Song* music(int chapter,const Beat& b) {
    if(b.cue==Silence || b.cue==Three || b.cue==Two) return nullptr;
    if(b.shot==Concert || b.shot==End) return &duo;
    return chapter==3 || b.shot==Engine?&tension:&tide;
}
inline int taps(Cue q) {return q==Three?3:q==Two?2:0;}
inline void sound(Audio& a,int chapter,const Beat& b,int t) {
    if(!t) {
        a.playMusic(music(chapter,b));
        switch(b.cue) {
        case Horn: a.play({{0,{0,147,143,1.8f,.24f}},{2,{1,220,215,1.7f,.14f}}});break;
        case Chime:a.play({{0,{1,880,860,.7f,.19f}},{2,{0,1320,1290,.6f,.09f}}});break;
        case Rustle: case Steam:a.play({{0,{2,4100,320,b.cue==Steam?1.3f:.14f,.2f,Wave::Noise}}});break;
        default:break;
        }
    }
    if(t/24<taps(b.cue) && t%24==0)
        a.play({{0,{0,b.cue==Two?330.f:430.f,94,.12f,.45f,Wave::Triangle}},
                {0,{2,1400,270,.04f,.14f,Wave::Noise}}});
    if(b.cue==Steps && t<160 && t%22==0) a.play({{0,{2,510,120,.11f,.15f,Wave::Noise}}});
    if((b.shot==Sea || b.shot==Dawn || b.shot==Pier) && t%103==0)
        a.play({{0,{2,1500,275,1.5f,.065f,Wave::Noise}}});
}
struct Movie {
    int chapter=0,line=0,tick=0,shotTime=0;
    const Beat& beat() const { return reels[chapter].lines[line]; }
    bool advance() {
        ++shotTime;
        if(++tick<beat().seconds*60) return false;
        tick=0;
        if(line+1==reels[chapter].count) return true;
        if(beat().shot!=reels[chapter].lines[line+1].shot) shotTime=0;
        ++line;
        return false;
    }
    bool flashback() const {
        auto shot=beat().shot;
        return shot==Memory || shot==TryOn || shot==RunOut || (chapter==0 && shot==Keys) ||
               ((chapter==2 || chapter==3) && shot==Pier) ||
               (chapter==3 && shot==Sea);
    }
    void previous() {
        if(line>0) --line;
        tick=shotTime=0;
        for(int i=line-1;i>=0 && reels[chapter].lines[i].shot==beat().shot;--i)
            shotTime+=60*reels[chapter].lines[i].seconds;
    }
    void draw(Screen& s) const {
        auto& b=beat();
        int knock=tick/24<taps(b.cue)?std::max(0,9-tick%24):0;
        s.clear(night);
        scene(s,chapter,b,tick,shotTime,knock);
        s.fillRect(0,0,240,17,ink);
        s.fillRect(0,219,240,69,ink);
        s.hline(0,219,240,brass);
        // The close-up of the ticket stays in the same time period as the deck.
        bool morning=false;
        if(chapter==5) for(int i=0;i<=line;i++) morning|=reels[chapter].lines[i].shot==Dawn;
        s.text(8,5,flashback()?"8年まえ":morning?"つぎの あさ":"こんや",flashback()?gold:mint);
        s.text(102,5,"← もどる  START II",paper);
        if(b.actor!=None) s.text(12,228,flashback() && b.actor==Uri?"いまの ウリ":who[b.actor],b.actor==Uri?mint:gold);
        else if(*b.a) s.text(12,228,b.shot==Ticket && chapter==3?"ふねの きろく":"ウリの かたり",mint);
        if(*b.a) {
            s.text(12,245,b.a,paper);s.text(12,260,b.b,paper);
        } else if(taps(b.cue)) {
            for(int i=0;i<taps(b.cue) && i*24<=tick;i++) spark(s,120+(2*i-taps(b.cue)+1)*11,249,4);
        }
        s.hline(0,286,240*(line*100+tick*100/(60*b.seconds))/(100*reels[chapter].count),gold);
        int fade=std::min(shotTime,line+1==reels[chapter].count?b.seconds*60-tick:60);
        if(fade<24) s.blendRect(0,17,240,202,night,16-fade*16/24);
    }
};
}
