#pragma once
#include "species.h"
#include "../../core/screen.h"
#include <algorithm>
#include <cmath>
namespace uri::pin {
// A 29-dot local canvas keeps the same silhouette at table and portrait scale.
inline void wildlife(Screen& s,int x,int y,int id,int z,int t,int reveal=29){
    const auto& spec=species(id);
    using B=Body;using M=Mark;
    auto b=spec.body;auto m=spec.mark;
    constexpr unsigned colors[]={0x42cced,0xff636e,0xfff5ce,0xacccdf,0xffcf49,0xc17b50,0x63bd76,0x496cce,0x82a8ff,
        0xff9138,0xc497fa,0x8561bc,0xcc5255,0xff9ec0,0x4ee0b7,0xb4e965,0x54516d,0x998995};
    Color ink=hex(0x15132e),cream=hex(0xfff4d7),pink=hex(0xff6982),yellow=hex(0xffcc44),green=hex(0x4eb670);
    Color f=hex(colors[spec.color]),shade=mix(f,ink,5),light=mix(f,cream,9);
    Color trim=spec.color==4?pink:yellow;
    Color p[29][29]{};
    int beat=(t/14+id)%2, flap=(t/8+id)%2;
    auto dot=[&](int a,int h,Color c){if(std::abs(a)<=13 && std::abs(h)<=13)p[h+14][a+14]=c;};
    auto box=[&](int a,int h,int w,int v,Color c){
        for(int j=0;j<v;j++)for(int i=0;i<w;i++)dot(a+i,h+j,c);
    };
    auto oval=[&](int a,int h,int w,int v,Color c){
        for(int j=-v;j<=v;j++)for(int i=-w;i<=w;i++)
            if(i*i*v*v+j*j*w*w<=w*w*v*v)dot(a+i,h+j,c);
    };
    auto orb=[&](int a,int h,int r,Color c){oval(a,h,r,r,c);};
    auto gem=[&](int a,int h,Color c){
        for(int i=-3;i<=3;i++)box(a-3+std::abs(i),h+i,7-2*std::abs(i),1,c);
        dot(a-1,h,cream);dot(a,h-1,cream);
    };
    auto tip=[&](int a,int h,int r,int d,Color c){
        for(int j=0;j<r;j++)box(a-j/2+d*(r-j)/3,h+j,j+1,1,c);
    };
    int w=7,h=6;
    bool wings=b==B::phoenix||b==B::gull||b==B::bird||b==B::glider||b==B::divine;
    bool fish=b==B::fish||b==B::shark||b==B::whale||b==B::leviathan;
    bool cat=b==B::fox||b==B::wolf||b==B::cat||b==B::tiger||b==B::imp;
    bool dragon=b==B::dragon||b==B::leviathan||b==B::ancient;
    if(fish||b==B::frog||b==B::seal||b==B::boar||b==B::crab){w=9;h=5;}
    if(b==B::squid||b==B::spirit||b==B::snake||b==B::bee||b==B::stump){w=6;h=8;}
    if(b==B::golem||b==B::titan||b==B::turtle||b==B::panda||b==B::sheep)w=h=8;
    if(b==B::clam||b==B::ray){w=8;h=4;}
    if(b==B::star)for(int i=0;i<5;i++){
        float a=i*1.256637f;
        for(int j=0;j<12;j++)orb(int(j*std::sin(a)),int(-j*std::cos(a)),(12-j)/3+1,f);
    }
    if(b==B::snail||b==B::squirrel||b==B::scorpion||b==B::snake||b==B::shrimp){
        int cy=b==B::scorpion?-5:0;
        for(int j=0;j<33;j++){
            float a=j*.25f;int r=6-j/6;
            orb(7+int(r*std::cos(a)),cy+int(r*std::sin(a)),2,j<24?shade:trim);
        }
        if(b==B::scorpion)gem(7,-9,pink);
        w=6;
    }
    if(b==B::puffer||b==B::hedgehog||b==B::sheep||b==B::clam||b==B::ancient){
        for(int i=-5;i<=5;i++){
            float a=i*.37f;
            int r=b==B::clam?8:9;
            orb(int(9*std::sin(a)),int(-r*std::cos(a)),b==B::sheep?4:3,b==B::ancient?green:i%2?shade:f);
            if(b==B::puffer||b==B::hedgehog)orb(int(12*std::sin(a)),int(-12*std::cos(a)),1,trim);
        }
    }
    for(int d:{-1,1}){
        if(wings||b==B::bat||b==B::ray||b==B::moth||b==B::bee||dragon){
            int dy=-3+flap*2;
            if(b==B::moth||b==B::bee){
                oval(d*9,dy,4,6,light);orb(d*10,dy,2,trim);
                orb(d*8,5,4,shade);orb(d*9,5,2,light);
            }else for(int j=5;j<=13;j++){
                int top=b==B::ray?-3:dy-(j-5)*(b==B::bat||b==B::phoenix?1:0);
                int len=b==B::ray?14-j:15-j+(j%3==0?2:0);
                box(d*j,top,1,len,b==B::bat?shade:dragon?trim:light);
                if(b==B::phoenix||dragon||b==B::bat)box(d*j,top,1,3,b==B::bat?f:yellow);
            }
        }
        if(cat||b==B::bat||dragon)tip(d*5,-10,8,d,b==B::imp?trim:f);
        if(cat)tip(d*6,-8,5,d,pink);
        if(b==B::hare){oval(d*4,-8,2,5,f);oval(d*4,-9,1,3,pink);}
        if(b==B::mouse||b==B::panda||b==B::monkey||b==B::bear||b==B::raccoon||b==B::otter||b==B::deer){
            orb(d*6,-5,b==B::mouse?5:4,b==B::panda?ink:shade);orb(d*7,-6,2,b==B::deer?cream:pink);
        }
        if(b==B::deer||b==B::ancient||m==M::antler||m==M::coral){
            Color c=m==M::coral?pink:yellow;
            box(d*6-1,-12,3,8,c);box(d*8-1,-10,3,2,c);box(d*10-1,-12,2,4,c);
        }
        if(b==B::crab||b==B::scorpion||b==B::shrimp){
            orb(d*10,-3+beat,3,f);box(d*10,-6+beat,1,3,ink);
        }
        if(b==B::golem||b==B::titan){
            box(d*11-2,-4+beat,5,11,shade);box(d*11-2,-3+beat,5,4,trim);
            box(d*11-2,5+beat,5,4,f);
        }
        if(b==B::beetle||b==B::bug||b==B::crab||b==B::shrimp)
            for(int j=0;j<3;j++)box(d*(8+j%2)-2,j*3-1+beat,5,2,shade);
        if(b==B::octo||b==B::squid||b==B::jelly){
            for(int j=0;j<2;j++){int a=d*(2+j*4);box(a-1,4,3,6+(beat^j),f);orb(a+d,9+(beat^j),1,light);}
        }else if(!fish && b!=B::ray && b!=B::star && b!=B::snake && b!=B::spirit)
            oval(d*4,h+beat,2,2,wings?trim:shade);
    }
    if(fish){
        for(int j=0;j<7;j++)box(7+j,-1-j,1,3+2*j,shade);
        tip(-1,-9,6,1,f);
        if(m==M::horn)box(-13,-1,7,2,trim);
    }
    if(b==B::lizard||b==B::fox||b==B::wolf||b==B::tiger||b==B::seal||b==B::cat){
        for(int j=0;j<8;j++)orb(6+j,6-j*j/7+beat,2,j>=5?cream:shade);
    }
    if(b==B::stump||b==B::golem||b==B::titan||b==B::bug){
        box(-w,-h+2,2*w+1,h*2-3,shade);box(-w+1,-h+1,2*w-1,h*2-3,f);
        for(int j=-w+2;j<w;j+=4)box(j,-h+1,1,3,light);
    }else{
        oval(0,1,w,h,shade);oval(0,0,w,h,f);
    }
    if(b==B::squid)tip(0,-12,10,0,f);
    if(b==B::bee||b==B::tiger||b==B::fish||b==B::lizard)
        for(int i=-1;i<=1;i++)box(i*3-1,-h+1,2,3-std::abs(i),shade);
    if(b==B::bee)box(-5,4,11,2,ink);
    else oval(0,h/2,w-2,std::max(2,h/2),b==B::panda||b==B::fox?cream:light);
    if(b==B::stump)oval(0,-6,6,2,trim);
    if(b==B::raccoon||b==B::wolf)box(-6,-2,13,4,shade);
    for(int d:{-1,1}){
        int a=d*(w>=8?4:3),v=b==B::frog?-5:0;
        if(b==B::panda||b==B::owl||b==B::frog||b==B::monkey){
            orb(a,v,4,b==B::panda?ink:b==B::frog?f:trim);orb(a,v,3,cream);
        }
        box(a-1,v-1,2,(t+id*5)%143<6?1:3,ink);
        if(b==B::imp||dragon||b==B::titan||b==B::wolf)box(a-1,-2,3,1,ink);
        box(a-1,2,2,1,pink);
        if(b==B::boar||b==B::shark)tip(d*4,1,4,0,cream);
        if(b==B::mole||b==B::otter||b==B::seal)box(d*6-1,1,3,1,ink);
    }
    if(wings||b==B::duck||b==B::owl)oval(0,2,b==B::duck?4:2,1,hex(0xff973a));
    else if(b==B::boar||b==B::mole){oval(0,2,3,2,pink);dot(-1,2,ink);dot(1,2,ink);}
    else if(b==B::octo||b==B::puffer){orb(0,2,2,pink);orb(0,2,1,ink);}
    else box(-1,2,3,1,ink);
    switch(m){
    case M::cap:case M::acorn:case M::shell:
        oval(0,-7,8,4,m==M::cap?pink:m==M::shell?light:shade);
        box(-9,-6,19,2,m==M::acorn?trim:cream);
        if(m==M::cap)for(int i=-1;i<=1;i++)orb(i*4,-9+std::abs(i),1,cream);
        else box(0,-12,2,3,green);
        break;
    case M::berry:case M::flower:case M::bud:
        for(int j=0;j<6;j++)orb(3+int(3*std::cos(j*1.05f)),-8+int(3*std::sin(j*1.05f)),2,m==M::berry?green:pink);
        orb(3,-8,2,m==M::berry?pink:yellow);break;
    case M::leaf:case M::sprout:case M::kelp:
        box(-1,-10,2,6,green);oval(3,-10,4,2,green);oval(-3,-8,3,2,hex(0xb4ea61));break;
    case M::sun:case M::gem:case M::spark:case M::bell:case M::glow:
        if(m==M::sun||m==M::spark){box(-5,-9,11,1,trim);box(0,-13,1,10,trim);}
        gem(0,-8,m==M::gem?pink:trim);break;
    case M::moon:orb(0,-9,4,yellow);orb(2,-10,3,shade);break;
    case M::smoke:case M::fluff:case M::bubble:
        for(int i=-1;i<=1;i++)orb(i*4,-10+std::abs(i)*2+beat,3,m==M::smoke?hex(0xaaa9b8):cream);
        break;
    case M::horn:case M::tool:case M::spike:case M::crest:case M::fin:
        tip(0,-12,8,0,m==M::horn?trim:shade);
        if(m==M::tool)box(-4,-12,9,4,light);
        if(m==M::spike||m==M::crest)for(int d:{-1,1})tip(d*4,-10,6,d,trim);
        break;
    case M::feeler:case M::lure:
        for(int d:{-1,1}){box(d*4,-10,1,5,shade);orb(d*4,-11,2,trim);if(m==M::lure)break;}break;
    case M::curl:orb(1,-8,4,shade);orb(1,-8,2,light);dot(1,-8,ink);break;
    case M::flame:
        for(int i=-1;i<=1;i++)tip(i*3,-13+std::abs(i)*3+flap,8,i,pink);
        tip(0,-10+flap,7,0,yellow);break;
    case M::bolt:case M::lamp:case M::sailor:
        box(-6,-8,13,4,m==M::sailor?cream:shade);orb(0,-6,3,trim);orb(0,-6,1,cream);break;
    case M::rock:box(-5,-10,10,5,shade);box(-2,-12,6,3,light);break;
    case M::crown:
        box(-6,-9,13,5,yellow);for(int i=-1;i<=1;i++)box(i*5-1,-12,3,4,yellow);
        gem(0,-7,pink);break;
    default:break;
    }
    if(rarity(id)==3){
        for(int d:{-1,1}){
            gem(d*10,7+beat,trim);
            box(d*9,-10,1,5,cream);box(d*9-2,-8,5,1,cream);
        }
    }
    for(int j=0;j<29;j++)for(int i=0;i<29;i++){
        Color c=p[j][i];
        if(!c){
            if(!((j && p[j-1][i])||(i && p[j][i-1])||(j<28 && p[j+1][i])||(i<28 && p[j][i+1])))continue;
            if(!reveal && z==2){s.fillRect(x+(i-14)*z,y+(j-14)*z,z,z,yellow);continue;}
            c=ink;
        }
        s.fillRect(x+(i-14)*z,y+(j-14)*z,z,z,j<reveal?c:ink);
    }
}
}
