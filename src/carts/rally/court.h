#pragma once
#include "../../core/screen.h"
#include "players.h"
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
inline void athlete(Screen& s,const Player& p,const Motion& m,int id,int t,int lift,int mood,int eta=100,Ball target={}) {
    const auto& kit=kits[id];
    bool cpu=id!=hero;
    int x=X(p.x,p.y),y=Y(p.y);
    auto px=[](float f) { return int(std::lround(f)); };
    float step=std::sin(m.gait)*m.run;
    float bob=m.run*std::abs(std::sin(m.gait))+(1-m.run)*.57f*std::sin(t*.083f);
    float load=float(lift)/Match::full;
    int sign=p.side;
    float swing=p.swing && !mood?(19-p.swing)/18.f:0.f;
    float arc=std::sin(swing*3.141593f);
    int jump=mood>0?px(std::max(0.f,std::sin(t*.22f))*5):0;
    int bend=px(2*m.ready+load+4*m.reach-bob-arc*2)-jump;
    int hip=y-(cpu?8:10)+bend;
    int drift=px(m.lean*.75f + 7*m.reach*m.direction);
    int body=x+drift-px(2*m.ready*m.turn)+px(arc*sign*2);
    int neck=hip-(cpu?6:8)+px(4*m.reach);
    int hx=body+px(m.lean*.55f+5*m.reach*m.direction);
    int hy=neck-7+(mood<0?2:0);
    oval(s,x,y,cpu?11:13,2,hex(0x123363));
    // Bent knees and opposing foot plants, including runs toward the net.
    for(int d:{-1,1}) {
        int ankle=x+d*(5+px(2*m.ready))+px(d*step*4);
        int sole=y-2-px(std::max(0.f,d*std::cos(m.gait))*m.run*5)-jump;
        int knee=(ankle+x+drift)/2+d*2,ky=(hip+sole)/2;
        for(int w:{5,3}) {
            Color c=w==5?ink:kit.skin;
            line(s,x+drift/2+d*3-w/2,hip-w/2,knee-w/2,ky-w/2,c,w);
            line(s,knee-w/2,ky-w/2,ankle-w/2,sole-w/2,c,w);
        }
        oval(s,ankle,sole,4,2,ink);
        s.fillRect(ankle-3,sole-1,7,2,white);
        s.hline(ankle-2,sole+1,5,kit.trim);
    }
    float side=m.turn;
    int rx=body+px(side*((cpu?14:18)+6*m.ready+3*load));
    int ry=neck-1-px((9*m.ready+4*load)*std::abs(side)+step*2)+px((1-std::abs(side))*7);
    if(m.reach>.01f) {
        rx+=px((x+m.direction*37-rx)*m.reach);
        ry+=px((y-6-ry)*m.reach);
    }
    if(eta<7 && !p.swing) {
        float q=(7-eta)/7.f;
        float f=q*q;
        rx+=px((X(target.x,target.y)-rx)*f);
        ry+=px((height(target)-ry)*f-4*std::sin(q*3.141593f));
    }
    if(p.swing && !mood) {
        // Start at the exact contact. Lift across the shoulder, then recover.
        float f=std::min(1.f,swing*1.54f);
        float u=f*f*(3-2*f),v=std::max(0.f,(swing-.65f)/.35f);
        v=v*v*(3-2*v);
        int startX=X(p.impact.x,p.impact.y),startY=height(p.impact);
        float ax=startX+(body-sign*16-startX)*u+sign*7*std::sin(f*3.141593f);
        float ay=startY+(neck-7-startY)*u-16*std::sin(f*3.141593f);
        rx=px(ax+(rx-ax)*v); ry=px(ay+(ry-ay)*v-6*std::sin(v*3.141593f));
    }
    auto arm=[&](int d,int a,int b) {
        int sx=body+d*5,sy=neck+3;
        int elbow=(sx+a)/2+2*d,ey=(sy+b)/2+2;
        for(int w:{5,3}) {
            Color c=w==5?ink:kit.skin;
            line(s,sx-w/2,sy-w/2,elbow-w/2,ey-w/2,c,w);
            line(s,elbow-w/2,ey-w/2,a-w/2,b-w/2,c,w);
        }
        oval(s,a,b,2,2,white);
    };
    arm(-sign,body-sign*(9+px(m.ready*3)),neck+(mood>0?-9:6+px(step*3-arc*5)));
    int gripX=px(body*.48f+rx*.52f),gripY=px(neck*.54f+ry*.46f+3);
    arm(sign,gripX,gripY);
    oval(s,x+drift/2,hip,7,3,ink);
    s.hline(x+drift/2-5,hip+1,11,kit.trim);
    oval(s,body,neck+4,7,5,ink);
    oval(s,body,neck+4,6,4,kit.shirt);
    s.hline(body-5,neck+7,11,white);
    s.hline(body-4,neck+8,9,mix(kit.shirt,ink,6));
    s.fillRect(body-2,neck+2,5,3,cpu?white:ink);
    s.vline(body,neck+2,3,cpu?kit.shirt:white);
    auto drawHead=[&] { head(s,hx,hy,id,t,1,!cpu && !mood,mood,px(-m.lean*.43f+step)); };
    bool behind=!cpu && (swing>.55f || (!p.swing && eta>=7));
    if(!behind) drawHead();
    if(mood>0) {
        int a=hx-sign*13,b=hy-7-jump;
        s.vline(a,b-3,7,lime); s.hline(a-2,b,5,white);
    } else if(mood<0) {
        oval(s,hx-sign*10,hy-5+(t/5)%6,1,2,sky);
    }
    line(s,gripX-1,gripY-1,rx-1,ry-1,ink,3);
    line(s,gripX,gripY,rx,ry,white);
    int r=cpu?4:5;
    oval(s,rx,ry,r+1,r+3,ink);
    oval(s,rx,ry,r,r+2,lift>=Match::full?lime:cpu?kit.trim:mint);
    oval(s,rx,ry,r-1,r+1,ink);
    for(int j=-2;j<=2;j+=2) {
        s.vline(rx+j,ry-r+1,2*r-1,hex(0x59789f));
        s.hline(rx-r+2,ry+j,2*r-3,sky);
    }
    if(behind) drawHead();
    if(lift>=Match::full) for(int i=0;i<7;i++) {
        float a=i*.898f+t*.12f;
        s.fillRect(rx+px(10*std::cos(a)),ry+px(12*std::sin(a)),2,2,i%2?lime:white);
    }
}
inline void action(Screen& s,const Match& g,int t,const Motion& human,const Motion& rival) {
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
    int mood=g.duel() && g.wait && !g.second && std::string_view(g.reason)!="LET" ? (g.lastWon?1:-1):0;
    if(g.mode!=Target) {
        int eta=100;
        Ball q{};
        if(!g.serving && !g.wait && !g.incoming()) for(int i=1;i<7;i++) {
            int age=g.shot.age+i;
            if(age>=g.shot.duration+g.shot.air) break;
            if((g.service || g.friendly()) && age<=g.shot.duration+3) continue;
            q=g.shot.sample(age);
            if(q.y<=g.bot.y+6 && std::abs(q.y-g.bot.y)<14 && q.z<=38 && std::abs(q.x-g.bot.x)<26) {
                eta=i; break;
            }
        }
        if(g.serving && g.cpuServe() && g.toss>=54) {
            eta=60-g.toss; q=g.ball; q.z=52;
        }
        athlete(s,g.bot,rival,g.rival,t,0,-mood,eta,q);
    }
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
    int eta=g.untilHit();
    bool windup=g.buffer && eta<7 && g.reachable();
    Ball target=windup?g.contact():Ball{};
    int prep=windup?eta:100;
    if(g.serving && !g.cpuServe() && g.toss>=20) {
        prep=26-g.toss; target=g.ball; target.z=51;
    }
    athlete(s,g.me,human,hero,t,g.charge,mood,prep,target);
    if(eta<=Match::prepare) {
        Ball q=g.contact();
        int a=X(q.x,q.y),b=height(q);
        int radius=7+eta*2/3;
        Color cue=!g.reachable()?pink:eta<=Match::sweet?lime:mint;
        for(int i=0;i<32;++i) {
            int u=a+int(radius*std::cos(i*.19635)),v=b+int(radius*std::sin(i*.19635));
            s.fillRect(u,v,2,2,cue);
        }
        if(!g.reachable()) s.text(x-4,y-44,q.x<g.me.x?"←":"→",pink,ink);
    }
    if(g.charge && !g.wait) {
        int left=std::clamp(x-21,2,196);
        s.roundRect(left,y+4,42,8,ink,g.powered()?lime:mint);
        s.fillRect(left+2,y+6,38*g.charge/Match::full,4,g.powered()?lime:peach);
        if(g.powered()) s.text(std::clamp(x-12,2,214),y-45,"MAX",lime,ink);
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
