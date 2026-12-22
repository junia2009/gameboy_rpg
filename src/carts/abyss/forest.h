#pragma once
#include "laboratory.h"

namespace uri::abyss {
struct Forest {
    int found=0,flightStart=0;
    bool inside=false,book=false,right=true;
    int x=36,y=150,t=0,still=0,scan=0,pulse=0,awake=0,flash=0,entry=0;
    static constexpr int tx[]={160,406,698},ty[]={150,96,180};
    static constexpr int walls[]={282,540},gap[]={96,180};
    static constexpr const char* names[]={"サカサスズ","ガラスアゲハ","シマガメ"};
    static constexpr const char* notes[]={
        "やみが つづくと ひかる たねを おとす。",
        "たねを たべて はねに ひかりを ためる。",
        "こうらの もりに スズの たねが ねづく。"
    };
    void enter() {
        *this=Forest{found};
        inside=true;
    }
    bool near(int i) const { return std::abs(x-tx[i])<52 && std::abs(y-ty[i])<34; }
    bool solid(int u,int v) const {
        for(int i=0;i<2;++i)
            if(std::abs(u-walls[i])<24 && (found<=i || std::abs(v-gap[i])>19)) return true;
        return false;
    }
    bool ready() const {
        return found==0?still>=48:found==1?still>=65:awake>0;
    }
    // 1..3 are new entries, 4 is an echo reply, 5 is a missed call.
    int step(const Input& in,bool light) {
        ++t;
        if(flash) --flash;
        if(awake) --awake;
        if(pulse) --pulse;
        int dx=in.held(kRight)-in.held(kLeft),dy=in.held(kDown)-in.held(kUp);
        if(dx) right=dx>0;
        if(!solid(x+dx*2,y)) x=std::clamp(x+dx*2,20,796);
        if(!solid(x,y+dy*2)) y=std::clamp(y+dy*2,62,212);
        if(found==3 || !near(found)) { scan=still=pulse=0; return 0; }
        if(found<2) {
            still=dx || dy || light?0:still+1;
        } else if(!awake && in.pressed(kL)) {
            if(!pulse) { pulse=120; return 4; }
            if(pulse>70 || pulse<25) { pulse=0; return 5; }
            awake=300;
            pulse=0;
            return 4;
        }
        scan=ready() && in.held(kA)?scan+1:0;
        if(scan<30) return 0;
        scan=still=0;
        flash=105;
        if(found==1) flightStart=t;
        return ++found;
    }
    const char* hint(bool light) const {
        if(flash) return notes[found-1];
        if(found==3 && near(2)) return "L しまがめの せなかへ";
        if(found==3 && x>=750) return "← しまがめの もとへ";
        if(found==3 && x>646) return y<180?"↓ しまがめの もとへ":"↑ しまがめの もとへ";
        for(int i=0;i<found;++i) if(x<walls[i]+24 && x>walls[i]-108) {
            if(std::abs(y-gap[i])>19) return y>gap[i]?"↑ ねの すきまへ":"↓ ねの すきまへ";
            return "→ ねの あいだを ぬけよう";
        }
        if(found==3) return "→ しまがめの もとへ";
        if(!near(found)) {
            if(std::abs(x-tx[found])>=52) return x<tx[found]?"→ ひかりを おって":"← ひかりの もとへ";
            return y<ty[found]?"↓ ちかづこう":"↑ ちかづこう";
        }
        if(ready()) return "★ A ながおしで きろく";
        if(found<2) return light?"B で ライトを けそう":found?"じっと たねを まとう":"うごかず はなを みよう";
        return !pulse?"L で よびかけよう":pulse>70?"みどりの あいずを まつ":pulse>=25?"いまだ！ L で こたえる":"もういちど まとう";
    }
    static void bell(Screen& s,int u,int v,int t,bool open) {
        glow(s,u,v,open?28:13,aqua);
        for(int j=-2;j<=2;++j) {
            int k=u+j*(open?9:4);
            oval(s,k,v-std::abs(j)*3,6,12,j%2?blue:aqua);
            oval(s,k,v-std::abs(j)*3,3,8,navy);
            s.vline(k,v+6,9,gold);
            oval(s,k,v+15,2,2,ice);
        }
        if(open) for(int i=0;i<6;++i) {
            int a=(t+i*12)%72;
            oval(s,u+int(15*std::sin(a*.09+i)),v+16+a,2,2,gold);
        }
    }
    static void moth(Screen& s,int u,int v,int t,bool fed) {
        int w=9+int(7*std::sin(t*.087));
        for(int sign:{-1,1}) {
            for(int i=0;i<2;++i) {
                int a=u+sign*w,b=v+(i?10:-9);
                oval(s,a,b,w,17-i*6,fed?gold:lilac);
                oval(s,a,b,w-1,14-i*6,navy);
                oval(s,a,b,w/3+1,5,fed?ice:aqua);
            }
        }
        oval(s,u,v,3,14,ice);
    }
    static void turtle(Screen& s,int u,int v,int t,bool up) {
        int bob=int(5*std::sin(t*.05));
        for(int sign:{-1,1}) {
            oval(s,u+sign*46,v+23+bob,16,16,blue);
            oval(s,u+sign*48,v+29+bob,8,7,navy);
        }
        oval(s,u-65,v,26,18,blue);
        oval(s,u-74,v-3,6,up?6:1,navy);
        if(up) oval(s,u-76,v-5,2,2,gold);
        oval(s,u,v-5,61,36,aqua);
        oval(s,u,v-7,60,32,navy);
        for(int i=-3;i<=3;++i) {
            int a=u+i*15,b=v-22+i*i*2;
            oval(s,a,b,7,11,up?hex(0x268477):blue);
            if(up) {
                s.vline(a,b-27,21,aqua);
                oval(s,a,b-28,5,8,ice);
                if(i%2) glow(s,a,b-29,13,gold);
            }
        }
    }
    void draw(Screen& s,const Dive& d) const {
        char b[90];
        if(book) {
            sea(s,1700,t);
            center(s,25,"←  FOREST LOG  →",aqua);
            center(s,58,entry<found?names[entry]:"???",gold);
            if(entry>=found) center(s,116,"?",ice,4);
            else if(!entry) bell(s,120,120,t,true);
            else if(entry==1) moth(s,120,135,t,true);
            else turtle(s,130,155,t,true);
            center(s,209,entry<found?notes[entry]:"みかんそく",ice);
            center(s,254,"← → えらぶ    B もどる",aqua);
            return;
        }
        int cam=std::clamp(x-112,0,576);
        s.gradientV(0,0,240,288,hex(0x062e41),hex(0x050824));
        for(int i=0;i<18;++i) {
            int u=i*37-cam/2,h=76+i*47%113;
            for(int j=0;j<h;++j)
                s.hline(u+int(9*std::sin(j*.05+i+t*.01)),j,2+(h-j)/14,hex(0x103c47));
            glow(s,u,h,14,i%2?blue:aqua);
        }
        for(int i=0;i<86;++i)
            s.pset((900+i*73-cam+t/4)%240,42+(i*i*31+t/3)%184,i%3?blue:gold);
        for(int i=0;i<2;++i) {
            int u=walls[i]-cam;
            for(int v=40;v<231;++v) {
                if(found>i && std::abs(v-gap[i])<31) continue;
                int k=int(5*std::sin(v*.07+i));
                s.hline(u+k-9,v,19,navy);
                s.pset(u+k-9,v,aqua);
                s.pset(u+k+8,v,blue);
                if(v%13==0) oval(s,u+k-10,v,6,3,hex(0x269c8a));
            }
            if(found>i) s.text(u-4,gap[i]-4,"→",gold);
        }
        s.fillRect(158-cam,38,5,100,hex(0x368c86));
        bell(s,160-cam,142,t,found || still>=48);
        if(found) {
            int a=std::min(65,found==1?still:65);
            for(int i=0;i<9;++i) {
                int k=(t+i*28)%246;
                oval(s,160+k-cam,150-std::min(54,k/2)+int(6*std::sin(k*.065)),2,2,gold);
            }
            if(found==1) moth(s,406-cam,55+(a*41/65),t,a==65);
            else {
                // Follow the same passage as the sub, from the seed cloud to the shell.
                int flight=(t+480-flightStart)%480;
                int k=std::min(flight,480-flight);
                int u=406+k*6/5-cam,v=96+std::min(k,88)-std::max(0,k-135)*3/4;
                moth(s,u,v,t,flight<240);
                if(flight<240) {
                    glow(s,u,v+15,11,gold);
                    oval(s,u,v+15,3,3,gold);
                }
            }
        }
        if(found>=2) turtle(s,733-cam,165,t,awake || found==3);
        if(found==2 && pulse) {
            s.fillRect(60,57,120,6,navy);
            s.fillRect(110,57,46,6,aqua);
            s.fillRect(179-pulse,55,3,10,ice);
        }
        sub(s,x-cam,y,right,d.light,t);
        if(scan) s.fillRect(x-cam-15,y+13,scan,3,gold);
        s.fillRect(0,0,240,40,navy);
        std::snprintf(b,sizeof b,"さかさのもり   %d/3    SELECT",found);
        center(s,7,b,aqua);
        s.text(10,25,"O2",ice);
        s.fillRect(33,26,190,5,blue);
        s.fillRect(33,26,d.oxygen*190/d.airMax,5,d.oxygen<600?gold:aqua);
        s.fillRect(0,230,240,58,navy);
        center(s,240,d.oxygen<600?"O2！ R で きかん":hint(d.light),gold);
        center(s,265,"B ライト  START ラボ  R きかん",ice);
    }
};
}
