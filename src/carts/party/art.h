#pragma once
#include "games.h"
#include "../../core/screen.h"
#include <string>

namespace uri::party {
constexpr Color ink=hex(0x271d42),white=hex(0xfff9df),gold=hex(0xffdb49),red=hex(0xf44560),
    pink=hex(0xff9299),mint=hex(0x55f2bd),blue=hex(0x3186e5),wood=hex(0xae5536);
constexpr Color hues[]={gold,pink,mint,hex(0xa59bff)};
inline void mid(Screen& s,int y,const std::string& str,Color col=white,int scale=1,int x=120) {
    s.bigText(x-Screen::textWidth(str)*scale/2,y,str,col,ink,scale);
}
inline void disc(Screen& s,int x,int y,int r,Color c,int ry=0) {
    if(!ry) ry=r;
    for(int j=-ry;j<=ry;j++) {
        int dx=int(r*std::sqrt(1.f-float(j*j)/(ry*ry)));
        s.hline(x-dx,y+j,dx*2+1,c);
    }
}
inline void star(Screen& s,int x,int y,Color c) {
    s.hline(x-3,y,7,c); s.vline(x,y-4,9,c);s.fillRect(x-1,y-1,3,3,c);
}
inline Sprite pig(int i) {
    Color body[]={hex(0xe78237),hex(0xe65578),hex(0x32bfa6),hex(0x8961d5)};
    return Sprite::fromArt({
        "...000.......000...",
        "..011100000001110..",
        "..015111222111510..",
        "..011221121122110..",
        "..012211111112210..",
        ".01111111111111110.",
        ".01111111111111110.",
        "0111100111110011110",
        "0111130111113011110",
        "0111100444440011110",
        "0155544444444455510",
        "0111444044404441110",
        ".01124404440442110.",
        ".01222444444422210.",
        "..012222222222210..",
        "...0666666666660...",
        "...0000000000000...",
        "....00.......00...."
    },{ink,body[i],i?hues[i]:hex(0xffcd78),white,hex(0xffb690),pink,hues[i]});
}
inline void boar(Screen& s,int x,int y,int i,int scale=1) {
    static const Sprite sprites[]={pig(0),pig(1),pig(2),pig(3)};
    s.blit(sprites[i],x-9*scale,y-9*scale,{false,scale});
}
// Inverse-project the visible hemisphere into the pig's local coordinates.
// The coat, cheeks and eyes turn together. Light stays fixed above the arena.
inline void orb(Screen& s,int x,int y,int id,const Roll& q) {
    static const Sprite skin[]={pig(0),pig(1),pig(2),pig(3)};
    const auto& face=skin[id];
    constexpr int r=Roll::radius;
    float xx=1-2*(q.y*q.y+q.z*q.z),xy=2*(q.x*q.y-q.w*q.z),xz=2*(q.x*q.z+q.w*q.y);
    float yx=2*(q.x*q.y+q.w*q.z),yy=1-2*(q.x*q.x+q.z*q.z),yz=2*(q.y*q.z-q.w*q.x);
    float zx=2*(q.x*q.z-q.w*q.y),zy=2*(q.y*q.z+q.w*q.x),zz=1-2*(q.x*q.x+q.y*q.y);
    Color coat=face.at(8,6),stripe=face.at(9,3);
    for(int j=-r;j<=r;++j) for(int i=-r;i<=r;++i) {
        int rr=r*r-i*i-j*j;
        if(rr<0) continue;
        if(rr<42) {s.pset(x+i,y+j,ink);continue;}
        float z=std::sqrt(float(rr));
        float u=xx*i+yx*j+zx*z,v=xy*i+yy*j+zy*z,w=xz*i+yz*j+zz*z;
        Color c=coat;
        float side=std::abs(u);
        if(v< -7 && (side<2 || (side>5 && side<9))) c=stripe;
        if(v>10) c=stripe;
        if(side>13 && v>5 && v<8) c=hues[id];
        if(w<0) {
            // Three tapered dorsal stripes and a little curled tail.
            if((side<2.2f || (side>5 && side<9.5f)) && v<5-side*.28f) c=stripe;
            if(side>12 && v<0 && v>-11) c=mix(coat,stripe,9);
            float tail=u*u+(v-8)*(v-8);
            if(tail<16) c=ink;
            if(tail<9) c=pink;
            if(tail<2 || (u>0 && u<4 && v>8 && v<10)) c=wood;
        } else {
            int col=int(9.5f+u*.51f),row=int(8.5f+v*.51f);
            if(col>=1 && col<=17 && row>=4 && row<=14) {
                auto tex=face.at(col,row);
                if(tex!=kClear && (tex!=ink || (col>=4 && col<=14))) c=tex;
            }
        }
        float light=.78f*z-.38f*i-.48f*j;
        if(c!=ink && c!=white) {
            if(light<2) c=mix(c,ink,6);
            else if(light<8) c=mix(c,ink,3);
            else if(light>15) c=mix(c,white,3);
        }
        s.pset(x+i,y+j,c);
    }
    for(int sign:{-1,1}) {
        float a=sign*10.f,b=-11.f,c=10.f;
        float depth=zx*a+zy*b+zz*c;
        if(depth< -4) continue;
        int ex=x+int(xx*a+xy*b+xz*c),ey=y+int(yx*a+yy*b+yz*c);
        int ear=depth<4?3:4;
        disc(s,ex,ey,ear,ink);disc(s,ex,ey,ear-1,coat);disc(s,ex,ey,ear-2,pink);
    }
}
inline void sea(Screen& s,int t,bool ice=false) {
    s.gradientV(0,0,240,288,ice?hex(0x5447a8):hex(0x12509c),ice?blue:hex(0x1acfc8));
    for(int i=0;i<65;i++) {
        int x=(i*97+t/(4+i%5))%270-15,y=(i*47)%288;
        s.hline(x,y,6+i%15,hex(0x69deed));
        if(i%5==0) star(s,x,y,white);
    }
}
// Precompute polar coordinates once. Physics and pixels use the same wedges.
struct ShoreMap {
    static constexpr int r=Island::outer;
    struct Pixel {unsigned char sector=0,distance=0;};
    Pixel pixels[2*r+1][2*r+1]{};
    ShoreMap() {
        for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) {
            auto& p=pixels[j+r][i+r];
            p.sector=Island::sector(i,j);
            p.distance=static_cast<unsigned char>(std::ceil(std::sqrt(float(i*i+j*j))));
        }
    }
};
inline void brokenIsland(Screen& s,const Round& g) {
    static const ShoreMap map;
    constexpr int r=Island::outer;
    int edge[Island::sides],left[Island::sides];
    for(int k=0;k<Island::sides;k++) {
        edge[k]=g.island.edge(k,g.frame);
        left[k]=edge[k]==Island::core?999:g.island.falls[k][edge[k]==Island::middle]-g.frame;
    }
    auto solid=[&](int i,int j) {
        if(i<0 || j<0 || i>2*r || j>2*r) return false;
        const auto& p=map.pixels[j][i];
        return p.distance<=edge[p.sector];
    };
    for(int j=0;j<=2*r;j++) for(int i=0;i<=2*r;i++) {
        if(!solid(i,j)) continue;
        auto p=map.pixels[j][i];
        int d=p.distance,k=p.sector,x=120+i-r,y=139+j-r;
        int depth=edge[k]-d;
        bool rim=!solid(i+1,j)||!solid(i-1,j)||!solid(i,j-1)||!solid(i,j+1);
        int base=edge[k]==r?Island::middle:Island::core;
        bool danger=left[k]<=Island::warning && d>base;
        bool seam=d==Island::core || d==Island::middle ||
             (d>Island::core && (map.pixels[j][i?i-1:0].sector!=k ||
                                  map.pixels[j?j-1:0][i].sector!=k));
        Color c=d%14<2?hex(0xf7b665):hex(0xffcd81);
        if(seam) c=hex(0xe29854);
        if(depth<4) c=wood;
        if(danger) c=depth<4 || seam?red:left[k]<21 && g.frame/5%2?hex(0xff7461):hex(0xff9844);
        if(rim) c=danger?gold:g.frame<120?mint:white;
        if(!solid(i,j+1)) {
            s.vline(x,y+1,6,wood);s.vline(x,y+6,2,ink);
        }
        s.pset(x,y,c);
    }
    for(int k=0;k<Island::sides;k++) {
        float angle=(k+.5f)*Island::angle;
        if(left[k]<=Island::warning) {
            int base=edge[k]==r?Island::middle:Island::core;
            int span=edge[k]-base;
            for(int j=0;j<span;j++) {
                float offset=((j/5)%2?5-j%5:j%5)-2.f;
                V p=radial(angle,base+j)+radial(angle+1.5708f,offset);
                s.fillRect(119+int(p.x),138+int(p.y),3,3,ink);
            }
            V p=radial(angle,base+span/2);
            disc(s,120+int(p.x),139+int(p.y),8,ink);
            mid(s,132+int(p.y),"!",gold,2,120+int(p.x));
        }
        for(int layer=0;layer<2;layer++) {
            int age=g.frame-g.island.falls[k][layer];
            if(age<0 || age>=24) continue;
            for(int n=-3;n<=3;n++) {
                V p=radial(angle+n*.064f,(layer?52:83)+age*.6f+(n*n)%7);
                int x=120+int(p.x),y=139+int(p.y)-age*(19-age)/8;
                if(n%2) disc(s,x,y,4-age/6,white);
                else s.fillRect(x,y,6-age/5,5-age/6,wood);
            }
        }
    }
}
inline void arena(Screen& s,const Round& g,int t) {
    bool ice=g.game==Goal;
    sea(s,t,ice);
    if(g.game==Rolling) brokenIsland(s,g);
    else {
        int r=int(g.radius);
        disc(s,120,148,r+4,ink);
        disc(s,120,146,r+3,ice?blue:wood);
        disc(s,120,139,r+3,ink);
        disc(s,120,139,r+1,white);
        disc(s,120,139,r,ice?blue:hex(0xcd6340));
        disc(s,120,139,r-5,ice?hex(0xadf4ff):hex(0xffcb78));
        for(int j=12;j<r-8;j+=14) {
            disc(s,120,139,r-j,ice?hex(0x8fe5ff):hex(0xf7b665));
            disc(s,120,139,r-j-2,ice?hex(0xadf4ff):hex(0xffcb78));
        }
        for(int i=0;i<32;i++) {
            V p=radial(i*.19635f,r-2);
            disc(s,120+int(p.x),139+int(p.y),1,white);
        }
    }
    if(ice) {
        s.vline(120,47,184,blue);
        s.fillRect(212,107,10,65,red);
        for(int j=0;j<64;j+=12) s.fillRect(212,107+j,10,5,white);
        mid(s,135,">>",gold,1,201);
    }
    if(g.game==King) {
        disc(s,120,139,32,wood);disc(s,120,139,30,g.b[0].p.len()<30?mint:gold);
        mid(s,135,"★",white);
    }
    if(g.game==Harvest) {
        int x=120+int(g.nut.x),y=139+int(g.nut.y);
        disc(s,x,y,9,ink);disc(s,x,y,7,gold);s.fillRect(x-8,y-6,17,5,wood);
        s.fillRect(x-1,y-11,3,6,ink);star(s,x+7,y-8,white);
    }
    for(auto h:g.rain) if(h.timer) {
        int x=120+int(h.p.x),y=139+int(h.p.y);
        disc(s,x,y,30,red);disc(s,x,y,28,hex(0xff997c));
        disc(s,x,y,h.timer*26/52+1,red);
        mid(s,y-6,"!",white,2,x);
        y-=h.timer*2;
        for(int k=0;k<8;k++) {
            V p=radial(k*.785f+t*.06f,11);
            disc(s,x+int(p.x),y+int(p.y),3,ink);
        }
        disc(s,x,y,11,ink);disc(s,x,y,9,wood);star(s,x-3,y-3,gold);
    }
    for(int i=g.count-1;i>=0;i--) {
        auto a=g.b[i];
        if(a.out) continue;
        int x=120+int(a.p.x),y=139+int(a.p.y);
        if(a.dash) for(int k=1;k<=4;k++) disc(s,x-int(a.v.x*k),y-int(a.v.y*k),10-2*k,i?white:gold);
        disc(s,x,y+8,12,ice?blue:wood,5);
        if(i && g.game==Smash) {
            s.roundRect(x-10,y-10,21,21,wood,ink);
            for(int j=-6;j<10;j+=6) s.vline(x+j,y-9,19,hex(0xe59449));
            for(int j:{-7,5}) s.fillRect(x-10,y+j,21,3,ink);
            disc(s,x,y-9,10,ink,4);disc(s,x,y-9,8,hex(0xe59449),3);
        } else if(i && ice) {
            disc(s,x,y,12,ink);disc(s,x,y,10,white);disc(s,x,y,5,blue);
        } else {
            disc(s,x,y+13,16,ice?blue:wood,6);
            if(!i && g.guard) {
                disc(s,x,y,21,white);disc(s,x,y,20,mint);
            }
            orb(s,x,y,i,a.roll);
            if(!i || a.warn) {
                V p=(i?a.face:g.aim(a.face))*22;
                disc(s,x+int(p.x),y+int(p.y),3,ink);
                disc(s,x+int(p.x),y+int(p.y),2,i?red:gold);
            }
            if(a.warn) mid(s,y-34,"!",red,2,x);
            else if(a.stun) star(s,x,y-19,white);
            else if(!i) {
                int label=y<64?y+24:y-33;
                s.roundRect(x-13,label-1,27,11,ink,gold);
                mid(s,label+1,"YOU",gold,1,x);
            }
        }
    }
    for(int i=0;i<g.count;i++) if(g.foam[i]) {
        int age=26-g.foam[i];
        int x=120+int(g.splashes[i].x),y=139+int(g.splashes[i].y);
        for(int j=-3;j<=3;j++) {
            int h=age*(24-age-std::abs(j)*2)/5;
            disc(s,x+j*age/3,y-h,1+g.foam[i]/8,j%2?white:mint);
        }
    }
    if(g.impact) for(int i=0;i<12;i++) {
        V p=g.contact+radial(i*.524f,34-g.impact);
        star(s,120+int(p.x),139+int(p.y),i%2?white:gold);
    }
    if(g.flash) for(int i=0;i<9;i++) {
        V p=g.spark+radial(i*.698f,32-2*g.flash);
        star(s,120+int(p.x),139+int(p.y),i%2?gold:white);
    }
}
}
