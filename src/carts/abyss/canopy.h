#pragma once
#include "forest.h"

namespace uri::abyss {
// Coordinates on the shell, from the leading edge to the tail.
struct Canopy {
    int roots=0;
    bool inside=false,carrying=false,right=true,visited=false;
    bool book=false;
    int entry=0;
    int x=36,y=144,t=0,hold=0,bloom=0;
    static constexpr int seedX[]={96,320,560},seedY[]={144,88,122};
    static constexpr int nestX[]={228,460,710},nestY[]={180,148,182};
    static constexpr Color hue[]={aqua,gold,lilac};
    static constexpr const char* host[]={"コケガニ","スズハチ","ホシノコ"};
    static constexpr const char* detail[]={
        "コケガニが たねの ねを まもる。",
        "スズハチが はなから はなへ とぶ。",
        "ホシノコの ひかりが うみを てらす。"
    };
    void enter() {
        *this=Canopy{roots};
        inside=visited=true;
        if(roots) x=nestX[roots-1]-34;
    }
    int targetX() const { return carrying?nestX[roots]:seedX[roots]; }
    int targetY() const { return carrying?nestY[roots]:seedY[roots]; }
    bool close() const {
        return roots<3 && std::abs(x-targetX())<=32 && std::abs(y-targetY())<=24;
    }
    static int floorAt(int u) {
        return 179+(u-400)*(u-400)/2900+int(5*std::sin(u*.055));
    }
    int step(const Input& in,bool light) {
        ++t;
        if(bloom) --bloom;
        int dx=in.held(kRight)-in.held(kLeft);
        if(dx) right=dx>0;
        x=std::clamp(x+2*dx,20,780);
        y=std::clamp(y+2*(in.held(kDown)-in.held(kUp)),55,floorAt(x)-9);
        if(!close()) { hold=0; return 0; }
        if(!carrying) {
            hold=!light && in.held(kA)?hold+1:0;
            if(hold==30) { hold=0; carrying=true; return 1; }
        } else if(in.pressed(kL)) {
            carrying=false;
            bloom=115;
            ++roots;
            return 2;
        }
        return 0;
    }
    const char* hint(bool light) const {
        if(bloom) return detail[roots-1];
        if(roots==3) return "R きかんして もりの よあけへ";
        if(close()) return carrying?"L で たねを ねづかせよう":light?"B で ライトを けそう":"A ながおしで たねを うけとる";
        if(std::abs(x-targetX())<=32) return y<targetY()?"↓ すこし したへ":"↑ すこし うえへ";
        if(carrying) return x<targetX()?"→ こうらの くぼみへ":"← こうらの くぼみへ";
        return x<targetX()?"→ アゲハから たねを もらおう":"← アゲハを おって";
    }
    static void tree(Screen& s,int u,int base,int i,int t,int growth) {
        Color c=hue[i];
        int height=(77+i*13)*growth/60;
        for(int j=0;j<height;++j) {
            int bend=int(5*std::sin(j*.067+i+t*.024));
            s.hline(u+bend-4,base-j,9,hex(0x125466));
            s.pset(u+bend-4,base-j,c);
            if(j>14 && j%12==0) {
                int side=j%24?1:-1;
                oval(s,u+bend+side*9,base-j,11,4,mix(navy,c,9));
            }
        }
        int top=base-height;
        for(int j=-2;j<=2;++j) {
            int a=u+j*14,b=top+j*j*4+int(3*std::sin(j+t*.05));
            glow(s,a,b,18,c);
            oval(s,a,b,12,12,mix(navy,c,8));
            oval(s,a,b-4,8,6,c);
            s.pset(a-2,b-7,ice);
        }
    }
    static void animal(Screen& s,int i,int u,int v,int t) {
        if(i==0) {
            u+=int(19*std::sin(t*.038));
            for(int side:{-1,1}) {
                for(int j=0;j<3;++j) s.vline(u+side*(6+4*j),v+1,6+(t/8+j)%3,ice);
                oval(s,u+side*15,v-7,5,5,aqua);
                oval(s,u+side*15,v-10,2,3,navy);
            }
            oval(s,u,v,12,7,hex(0x45ca99));
            for(int side:{-1,1}) oval(s,u+side*4,v-3,2,2,navy);
        } else if(i==1) {
            u+=int(32*std::sin(t*.045));
            v+=int(10*std::cos(t*.09));
            for(int side:{-1,1}) oval(s,u+side*5,v-7,4,3+(t/3)%5,ice);
            oval(s,u,v,11,6,gold);
            for(int j:{-4,1,6}) s.fillRect(u+j,v-4,2,9,navy);
        } else {
            v+=int(6*std::sin(t*.055));
            for(int k=0;k<5;++k) {
                double a=k*1.25664+t*.018;
                oval(s,u+int(10*std::sin(a)),v+int(10*std::cos(a)),6,6,lilac);
            }
            glow(s,u,v,25,lilac);
            oval(s,u,v,9,9,ice);
            for(int side:{-1,1}) oval(s,u+side*3,v,1,2,navy);
        }
    }
    void draw(Screen& s,const Dive& d) const {
        if(book) {
            sea(s,980,t,120,0);
            center(s,22,"←  ISLAND LOG  →",aqua);
            center(s,55,entry<roots?host[entry]:"???",gold);
            if(entry<roots) {
                tree(s,92,195,entry,t,60);
                animal(s,entry,152,140,t);
            } else center(s,117,"?",ice,4);
            center(s,216,entry<roots?detail[entry]:"まだ ねづいていない",ice);
            center(s,254,"← → えらぶ    B もどる",aqua);
            return;
        }
        int cam=std::clamp(x-102,0,560);
        s.gradientV(0,0,240,288,hex(0x247b8b),hex(0x060d30));
        for(int j=0;j<13;++j) {
            int u=41*j-cam/2;
            int base=212+int(8*std::sin(j));
            int h=55+j*37%97;
            for(int k=0;k<h;++k)
                s.hline(u+int(9*std::sin(k*.05+t*.019+j)),base-k,6,hex(0x103953));
            glow(s,u,base-h,17,aqua);
        }
        for(int k=0;k<85;++k) s.pset((900+k*79-cam+t/6)%240,228-(k*k*13+t/3)%190,k%4?blue:ice);
        for(int a=0;a<240;++a) {
            int u=a+cam,v=floorAt(u);
            s.vline(a,v,240-v,navy);
            s.vline(a,v,6,hex(0x368e76));
            s.vline(a,v+9,11+std::abs(u%46-23)/2,hex(0x144656));
            if(u%5==0) s.vline(a,v-3-u%7,4+u%7,aqua);
        }
        for(int i=0;i<3;++i) {
            int u=nestX[i]-cam,v=floorAt(nestX[i]);
            if(i<roots) {
                tree(s,u,v,i,t,i==roots-1?std::min(60,115-bloom):60);
                animal(s,i,u+23,v-(i==0?14:i==1?94:64),t);
                s.text(u-4,v+9,"★",gold);
            } else {
                oval(s,u,v-3,21,7,hue[i]);
                oval(s,u,v-5,17,5,navy);
                if(i==roots && carrying) {
                    glow(s,u,v-7,20,hue[i]);
                    s.text(u-4,v-21,"↓",ice);
                }
            }
        }
        if(roots<3) {
            int u=seedX[roots]-cam,v=seedY[roots];
            if(!carrying) {
                Forest::moth(s,u,v-23+int(4*std::sin(t*.05)),t,true);
                glow(s,u,v,16,gold);
                oval(s,u,v,4,4,gold);
            } else {
                int a=x-cam+(right?-21:21);
                glow(s,a,y,12,hue[roots]);
                oval(s,a,y,4,4,gold);
                for(int j=0;j<9;++j) {
                    int k=(t+j*19)%171;
                    s.pset(u+(nestX[roots]-seedX[roots])*k/171,v+(nestY[roots]-v)*k/171,gold);
                }
            }
        }
        sub(s,x-cam,y,right,d.light,t);
        if(hold) s.fillRect(x-cam-15,y+14,hold,3,gold);
        s.fillRect(0,0,240,38,navy);
        char b[80];
        std::snprintf(b,sizeof b,"しまがめの もり %d/3 %s SELECT",roots,carrying?"★":roots==3?"★":"");
        center(s,6,b,gold);
        s.text(9,23,"O2",ice);
        s.fillRect(31,24,196,5,blue);
        s.fillRect(31,24,d.oxygen*196/d.airMax,5,d.oxygen<600?gold:aqua);
        s.fillRect(0,240,240,48,navy);
        center(s,248,d.oxygen<600?"O2！ R で きかん":hint(d.light),gold);
        center(s,268,"B ライト  START もどる  R きかん",ice);
    }
    static void dawn(Screen& s,int frame) {
        int depth=std::max(0,330-frame*2);
        sea(s,depth,frame,125,0);
        int v=178+int(4*std::sin(frame*.038));
        Forest::turtle(s,128,v,frame,true);
        int childX=126+int(88*std::sin(frame*.022));
        int childY=std::max(144-depth,v-78)+int(5*std::sin(frame*.065));
        hatchling(s,childX,childY,frame);
        for(int j=0;j<30;++j) {
            int a=(frame+j*19)%138;
            int u=117+int(65*std::sin(j+a*.022));
            if(frame>100 && a<100) {
                glow(s,u,v-43-a,6,hue[j%3]);
                s.pset(u,v-43-a,ice);
            }
        }
        center(s,17,frame<165?"HOMEWARD":"ABYSS",ice,2);
        s.roundRect(5,211,230,71,navy,aqua);
        center(s,221,frame<165?"しまがめが ひかりを おって":frame<340?"あさの うみに たねが ひろがる。":"きみが そだてた もりは",ice);
        center(s,240,frame<165?"うみを のぼっていく。":frame<340?"つぎの もりが うまれる。":"きょうも うみを たびしている。",gold);
        if(frame>=340) center(s,262,"FIN    A きろくへ",aqua);
    }
};
}
