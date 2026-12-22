#pragma once
#include "../../core/screen.h"
#include "match.h"
#include <cstdio>

namespace uri::rally {
constexpr Color ink=hex(0x091431),white=hex(0xfffced),lime=hex(0xdfff42),mint=hex(0x49fada),
               peach=hex(0xff9762),pink=hex(0xff4167),sky=hex(0x83c8ff),violet=hex(0x553698);
inline void center(Screen& s,int y,std::string_view text,Color c=white,int n=1) {
    s.bigText(120-Screen::textWidth(text)*n/2,y,text,c,ink,n);
}
inline void oval(Screen& s,int x,int y,int w,int h,Color c) {
    for(int j=-h;j<=h;++j) {
        int a=int(w*std::sqrt(1.f-float(j*j)/(h*h)));
        s.hline(x-a,y+j,2*a+1,c);
    }
}
inline void line(Screen& s,int x,int y,int a,int b,Color c,int w=1) {
    int n=std::max({1,std::abs(a-x),std::abs(b-y)});
    for(int i=0;i<=n;++i) s.fillRect(x+(a-x)*i/n,y+(b-y)*i/n,w,w,c);
}
inline int X(float x,float y) { return 120+int(x*(.92f+.00275f*y)); }
inline int Y(float y) { return int(146+y*(.746f+.00142f*y)); }
inline int height(Ball p) { return Y(p.y)-int(p.z*(.86f+.0018f*p.y)); }
inline void stripe(Screen& s,int y,int half,Color c) {
    s.hline(X(-half,y),Y(y),X(half,y)-X(-half,y)+1,c);
}
inline void court(Screen& s,int t,int style,bool final=false,bool cheering=false) {
    s.gradientV(0,0,240,84,final?ink:violet,final?violet:hex(0xff8b69));
    oval(s,175,48,final?12:24,final?12:24,final?white:hex(0xffcd77));
    if(!final) for(int i=0;i<6;++i) s.hline(149,49+i*4,54,hex(0xfa8974));
    for(int i=0;i<34;++i) {
        int x=i*8,h=5+i*71%29;
        s.fillRect(x,69-h,8,h,hex(0x49397a));
        if(i%3==1) s.vline(x+3,63-h,8,ink);
        for(int j=1;j<h-3;j+=6) s.hline(x+2,70-h+j,3,j%3?peach:violet);
    }
    for(int x:{14,226}) {
        s.fillRect(x-2,28,4,47,ink);
        s.fillRect(x-12,27,25,13,ink);
        for(int j=0;j<2;++j) for(int i=0;i<4;++i)
            s.fillRect(x-10+i*6,29+j*5,4,3,white);
    }
    s.fillRect(0,64,240,22,ink);
    for(int j=0;j<3;++j) for(int i=0;i<48;++i) {
        int v=(i*13+j*31)%17;
        Color fans[]={peach,mint,violet,pink,sky};
        s.fillRect(i*5+j%2,65+j*5-(cheering?(t/3+v)%5:((t/9+v)%23==0)),3,3,fans[v%5]);
    }
    s.fillRect(0,78,240,10,hex(0x18224b));
    for(int i:{0,3}) s.text(i*60+8,79,final?"FINAL":"RUSH",final?peach:i%2?lime:mint);
    s.gradientV(0,88,240,200,hex(0x185480),hex(0x092457));
    Color surface[]={hex(0x146dc6),hex(0x118c86),hex(0xc06047)};
    for(int y=-110;y<=110;++y) {
        Color col=mix(surface[style%3],ink,(y+110)/45);
        if(style==Grass && (y+110)/18%2) col=mix(col,white,1);
        int w=X(88,y)-120;
        s.fillRect(120-w,Y(y),2*w+1,Y(y+1)-Y(y)+1,col);
    }
    if(style==Clay) for(int i=0;i<150;++i) {
        int v=i*53%210-105;
        s.pset(X(i*37%165-82,v),Y(v),hex(0xd67c56));
    }
    for(int y=-110;y<110;++y) for(int x:{-88,-76,76,88})
        line(s,X(x,y),Y(y),X(x,y+1),Y(y+1),white,y>30?2:1);
    for(int y:{-110,-Match::serviceLine,Match::serviceLine,110}) stripe(s,y,std::abs(y)==Match::serviceLine?76:88,white);
    s.vline(120,Y(-59),Y(59)-Y(-59),white);
    for(int y:{-110,110}) s.vline(120,Y(y)-2,5,white);
    for(int i=0;i<3;++i) {
        int a=17+i*11;
        line(s,0,124+a,26,116+a,mint,2);
        line(s,213,116+a,239,124+a,mint,2);
    }
}
inline void net(Screen& s) {
    s.blendRect(35,131,171,16,ink,9);
    for(int i=35;i<207;i+=4) s.vline(i,131,16,ink);
    for(int i=0;i<5;++i) s.hline(35,131+i*4,171,ink);
    s.fillRect(35,129,171,3,white);
    for(int x:{32,205}) { s.fillRect(x,124,4,24,ink); s.fillRect(x,124,4,3,lime); }
}
inline void athlete(Screen& s,Player p,bool cpu,int t,int dive,Color jersey,bool set=false,int lift=0) {
    int x=X(p.x,p.y),y=Y(p.y),u=cpu?3:4;
    int step=std::abs(p.vx)>.3f?(t/5%3-1)*u:0;
    int lean=dive?(p.vx>0?11:-11):int(p.vx);
    int crouch=lift*4/Match::full;
    int base=y-2*u+(dive?4:crouch),head=base-4*u+(dive?6:0);
    if(set && !dive) lean-=p.side*crouch;
    oval(s,x,y,3*u,3,hex(0x123363));
    for(int sign:{-1,1}) {
        int foot=x+sign*(u+2+crouch)+step,fy=y-2-std::max(0,step*sign);
        line(s,x+sign*3,base,foot,fy,ink,4);
        line(s,x+sign*3,base,foot,fy,peach,2);
        s.fillRect(foot-2,fy,7,3,white);
    }
    x+=lean;
    s.fillRect(x-2*u,base-2*u,4*u,2*u+3,ink);
    s.fillRect(x-2*u+1,base-2*u+1,4*u-2,2*u-1,jersey);
    s.hline(x-u,base-3,2*u,white);
    if(!cpu) {
        s.fillRect(x-2,base-7,4,4,ink);
        s.hline(x-1,base-6,2,white);
    }
    int sign=p.side;
    int rx=x+sign*(set?24:4*u),ry=base-u-(set?14:3);
    if(lift) {
        rx+=sign*crouch;
        ry-=2*crouch;
        if(lift>=Match::full) {
            for(int i=0;i<7;++i) {
                double angle=i*.898+t*.12;
                s.fillRect(rx+int(11*std::cos(angle)),ry+int(12*std::sin(angle)),2,2,i%2?lime:white);
            }
        }
    }
    if(dive) { rx=x+(lean>0?25:-25); ry=base; }
    if(p.swing) {
        // The racket passes through the actual ball position, then follows through.
        float f=std::min(1.f,(19-p.swing)/13.f);
        int startX=X(p.impact.x,p.impact.y),startY=height(p.impact);
        rx=int(startX*(1-f)+(x-sign*15)*f+sign*7*std::sin(f*3.14f));
        ry=int(startY*(1-f)+(base-17)*f-15*std::sin(f*3.14f));
        if(p.swing>7) line(s,rx+sign*5,ry+4,rx+sign*10,ry+10,white);
    }
    line(s,x+sign*u,base-u,rx,ry,ink,3);
    line(s,x+sign*u,base-u,rx,ry,white,1);
    oval(s,rx,ry,u+1,u+3,ink);
    oval(s,rx,ry,u,u+2,lime);
    oval(s,rx,ry,u-1,u+1,ink);
    for(int i=-1;i<=1;++i) s.hline(rx-u+2,ry+i*2,2*u-3,sky);
    s.fillRect(x-2*u,head-2,4*u,2*u+4,ink);
    s.fillRect(x-2*u+1,head,4*u-2,2*u,cpu?peach:hex(0x43234c));
    if(cpu) for(int k:{-1,1}) s.fillRect(x+k*3-1,head+2,2,2,ink);
    s.fillRect(x-2*u,head-2,4*u,3,jersey);
    s.fillRect(x-2*u-1,head+1,4*u+2,2,white);
}
inline void action(Screen& s,const Match& g,int t) {
    court(s,t,g.surface,g.finalCourt,g.wait && (g.gameWon || g.lastWon));
    int x=X(g.me.x,g.me.y),y=Y(g.me.y);
    if(g.mode==Target && !g.over) {
        int a=X(g.targetX(),g.targetY()),b=Y(g.targetY());
        oval(s,a,b,14,8,pink); oval(s,a,b,10,6,white); oval(s,a,b,6,4,pink);
    }
    if(g.planted && !g.wait) {
        int a=X(g.lane(g.aim,g.powered()),g.length()),b=Y(g.length());
        Color zone=g.powered()?lime:white;
        for(int side:{-1,1}) {
            s.hline(a+side*8-2,b-4,5,zone);
            s.hline(a+side*8-2,b+4,5,zone);
            s.vline(a+side*10,b-4,9,zone);
        }
        s.hline(a-2,b,5,zone);
    }
    if(g.mode!=Target) athlete(s,g.bot,true,t,0,g.rival%2?peach:pink);
    if(g.serving && g.duel()) {
        bool cpu=g.cpuServe();
        int side=(cpu?1:-1)*g.serverSide();
        for(int i=1;i<Match::serviceLine;++i) {
            int f=cpu?i:-i;
            int a=X(side*75,f);
            s.blendRect(std::min(121,a),Y(f),std::abs(a-120)-1,1,lime,4);
        }
        if(!cpu) {
            int a=X(g.serveX,-g.serveY),b=Y(-g.serveY);
            bool ok=Match::inBox(g.serveX,-g.serveY,g.serverSide(),false);
            oval(s,a,b,8,4,ok?lime:pink); oval(s,a,b,5,2,ink);
            s.hline(a-2,b,5,white);
        }
    }
    net(s);
    if(g.ring) {
        int a=X(g.shot.tx,g.shot.ty),b=Y(g.shot.ty),w=18-g.ring;
        for(int i=0;i<24;++i)
            s.pset(a+int(w*std::cos(i*.262)),b+int(w*.44*std::sin(i*.262)),white);
    }
    if(g.incoming() && g.shot.age<g.shot.duration) {
        int a=X(g.shot.tx,g.shot.ty),b=Y(g.shot.ty);
        oval(s,a,b,9,3,ink);
        s.hline(a-5,b,11,mint);
        s.vline(a,b-3,7,mint);
    }
    if(g.dive) for(int i=0;i<5;++i) s.hline(x-(g.me.vx>0?36:0),y-4*i,38,mint);
    Player player=g.me;
    int eta=g.untilHit();
    if(eta<=Match::prepare) player.side=g.contact().x<g.me.x?-1:1;
    athlete(s,player,false,t,g.dive,mint,g.planted || g.wind || (g.toss && g.serving),g.charge);
    if(eta<=Match::prepare) {
        Ball q=g.contact();
        int a=X(q.x,q.y),b=height(q);
        int radius=7+eta*2/3;
        Color cue=!g.reachable()?pink:eta<=Match::sweet?lime:mint;
        for(int i=0;i<32;++i) {
            int u=a+int(radius*std::cos(i*.19635)),v=b+int(radius*std::sin(i*.19635));
            s.fillRect(u,v,2,2,cue);
        }
        if(!g.reachable()) s.text(x-4,y-38,q.x<g.me.x?"←":"→",pink,ink);
    }
    if(g.charge && !g.wait) {
        int left=std::clamp(x-21,2,196);
        s.roundRect(left,y+4,42,8,ink,g.powered()?lime:mint);
        s.fillRect(left+2,y+6,38*g.charge/Match::full,4,g.powered()?lime:peach);
        if(g.powered()) s.text(std::clamp(x-12,2,214),y-40,"MAX",lime,ink);
    }
    Ball p=g.ball;
    int a=X(p.x,p.y),b=height(p);
    int floor=Y(p.y);
    if(g.incoming() && p.z>6)
        for(int row=b+6;row<floor;row+=4) s.hline(a,row,2,sky);
    oval(s,a,floor,p.z>22?4:6,2,ink);
    Color c=g.shot.kind==Drop?hex(0xf0abff):g.powerHit?peach:g.just?lime:g.shot.kind==Slice?pink:g.shot.kind==Lob?white:mint;
    if(!g.serving) for(int i=g.just || g.powerHit?6:3;i>=0;--i) {
        auto q=g.trail[i];
        oval(s,X(q.x,q.y),height(q),i<3?3:2,i<3?3:2,mix(ink,c,15-i*2));
    }
    if((g.just || g.powerHit) && g.freeze) s.blendRect(0,24,240,236,white,2);
    if(g.burst && !g.serving) for(int i=0;i<12;++i) {
        double angle=i*3.14159/6;
        int h=6+(11-g.burst)*(g.just || g.powerHit?3:1),ox=X(g.shot.from.x,g.shot.from.y),oy=height(g.shot.from);
        line(s,ox+int(h*std::cos(angle)),oy+int(h*std::sin(angle)),
             ox+int((h+g.burst)*std::cos(angle)),oy+int((h+g.burst)*std::sin(angle)),i%2?white:c,2);
    }
    int r=p.y<0?3:4;
    oval(s,a,b,r+1,r+1,ink); oval(s,a,b,r,r,lime); s.hline(a-2,b-1,4,white);
}
}
