#pragma once
#include "habitat.h"

namespace uri::abyss {
struct Forecast {
    int x,y;
    const char *time,*name,*hint,*record;
    Color color;
};
inline constexpr Forecast tides[]={
    {145,80,"あさ","タイヨウエイ","にしの ながれを おう","つばさの かげで こどもが ねむる。",gold},
    {300,405,"ゆう","かいていかざん","ふんかを まつ","ようがんに たまごが ただよう。",hex(0xff9062)},
    {245,225,"よる","ウミノホタル","B で ライトを けす","あかりを けすと ほしが うまれる。",aqua},
    {100,540,"にっしょく","かいていラボ","ラボの そばで L","ラボの よびごえに ソラヘビが こたえた。",lilac}
};
struct Survey {
    int phase=0, progress=0, call=0, flash=0;
    bool done=false;
    const Forecast& event() const { return tides[phase]; }
    int x(int t) const { return event().x+(phase==0?int(68*std::sin(t*.012)):0); }
    bool close(const Dive& d) const {
        return std::abs(x(d.clock)-d.x)<=54 && std::abs(event().y-d.depth)<=38;
    }
    bool ready(const Dive& d) const {
        return phase==0 || (phase==1?d.clock%210>=102:phase==2?!d.light:call>0 && call<=300);
    }
    bool step(const Dive& d,bool scan,bool ping) {
        if(flash) --flash;
        if(call) --call;
        if(phase==3 && close(d) && ping) call=360;
        if(done || d.returning || !scan || !close(d) || !ready(d)) progress=0;
        else if(++progress==30) {
            progress=0;
            done=true;
            flash=150;
            return true;
        }
        return false;
    }
    void paint(Screen& s,int x,int y,int t,bool dark,int signal) const {
        Color c=event().color;
        if(phase==0) {
            for(int i=-68;i<=68;++i) {
                int h=2+(68-std::abs(i))*(68-std::abs(i))/220;
                int v=y+int(std::abs(i)*.33*std::sin(t*.065-std::abs(i)*.036));
                s.vline(x+i,v-h,2*h,navy);
                s.vline(x+i,v-h,2,c);
                if(i%6==0) s.pset(x+i,v-h/2,ice);
            }
            for(int j:{-1,1}) {
                oval(s,x+j*8,y-7,3,2,ice);
                minnow(s,x+j*17,y+26+int(3*std::sin(t*.05+j)),j,gold,t);
            }
        } else if(phase==1) {
            int f=t%210;
            for(int i=0;i<38;++i) {
                s.hline(x-13-i,y+12+i,27+i*2,navy);
                s.pset(x+int(4*std::sin(i*.45)),y+12+i,c);
            }
            glow(s,x,y+10,f>=102?39:12+f/7,c);
            oval(s,x,y+11,14,3,gold);
            for(int i=0;i<38;++i) {
                int a=(t+i*19)%60;
                int u=x+int((5+a*.48)*std::sin(i*7.+t*.018));
                if(f>=102) oval(s,u,y+9-a,2,2,i%3?c:gold);
                else s.pset(u,y+8-a,ice);
            }
        } else if(phase==2) {
            for(int i=0;i<(dark?86:12);++i) {
                double a=i*2.4+t*.024;
                int u=x+int((10+i*.83)*std::cos(a));
                int v=y+int((7+i*.45)*std::sin(a*2));
                if(dark) glow(s,u,v,6+i%5,i%3?aqua:lilac);
                s.pset(u,v,ice);
            }
        } else {
            s.fillRect(x-42,y+5,84,34,navy);
            oval(s,x,y+5,33,18,blue);
            oval(s,x,y+5,30,16,navy);
            for(int i=-3;i<=3;++i) s.fillRect(x+11*i-3,y+17,7,7,signal?aqua:blue);
            s.vline(x-36,y-28,33,ice);
            glow(s,x-36,y-28,10,c);
            s.text(x-12,y,"LAB",ice);
            if(signal) {
                int head=x+48+std::max(0,signal-300)*3;
                for(int i=48;i>=0;--i) {
                    int u=head-i*3,v=y-32+int(13*std::sin(i*.24+t*.06));
                    int r=i?7-i/8:11;
                    oval(s,u,v,r,r,c);
                    oval(s,u,v+1,r-1,r,navy);
                    s.pset(u,v,i%3?blue:ice);
                    if(!i) oval(s,u+4,v-3,2,2,gold);
                }
            }
        }
    }
};
}
