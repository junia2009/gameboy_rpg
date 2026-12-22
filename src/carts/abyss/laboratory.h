#pragma once
#include "ocean.h"
#include "../../core/input.h"
#include <cstdio>

namespace uri::abyss {
inline void hatchling(Screen& s,int x,int y,int t) {
    glow(s,x,y,14,lilac);
    for(int i=15;i>=0;--i) {
        int v=y+int(5*std::sin(i*.39+t*.09));
        oval(s,x-i*2,v,1+(15-i)/5,1+(15-i)/5,i%3?lilac:aqua);
    }
    oval(s,x+2,y,7,6,ice);
    oval(s,x+4,y,5,4,navy);
    s.pset(x+6,y-1,gold);
    s.pset(x+5,y-1,gold);
}

struct Laboratory {
    int stage=0,room=0,x=28,charge=0,code=0,reply=0,child=56;
    bool inside=false,reading=false,tuning=false,right=true,bond=false;
    static constexpr int panel[]={104,138,56};
    static constexpr const char* rooms[]={"でんげんしつ","つうしんしつ","いくせいしつ"};
    static constexpr const char* logs[][3]={
        {"そらへびの うたを かいせき。","おやは たまごの なかの こに","みちを おしえている。"},
        {"ふんかで ラボに ひび。ぜんいん たいひ。","こどもが まよわないように","おやの うたを ながしつづける。"},
        {"こどもが そとへ およぎだした！","うみの むこうから おなじ うた。","おやが むかえに きたんだ。"}
    };
    void enter() {
        inside=true;
        room=std::min(stage,2);
        x=28;
        charge=code=reply=0;
        child=56;
        reading=tuning=bond=false;
        right=true;
    }
    bool near() const { return std::abs(x-panel[room])<=24; }
    void record() {
        ++stage;
        reading=true;
        tuning=false;
    }
    // Return 1 for feedback, 2 for a recovered log, -1 for a broken sequence.
    int step(const Input& in,bool light) {
        if(reading) {
            if(in.pressed(kA|kB)) reading=false;
            return 0;
        }
        if(tuning) {
            if(in.pressed(kB)) { tuning=false; return 0; }
            if(reply) { --reply; return 0; }
            constexpr int keys[]={kUp,kLeft,kRight,kUp};
            if(in.pressed(kUp|kDown|kRight|kLeft)) {
                if((in.held(kUp)+in.held(kDown)+in.held(kLeft)+in.held(kRight))!=1 || !in.held(keys[code])) { code=0; reply=100; return -1; }
                if(++code==4) { record(); return 2; }
                return 1;
            }
            return 0;
        }
        int dx=in.held(kRight)-in.held(kLeft);
        if(dx) right=dx>0;
        x=std::clamp(x+dx*2,18,222);
        if(x==222 && stage>room && room<2) { ++room; x=18; return 1; }
        if(x==18 && room>0 && dx<0 && !bond) { --room; x=220; return 1; }
        if(stage>room) {
            if(near() && in.pressed(kA)) reading=true;
            return 0;
        }
        if(room==0) {
            charge=near() && in.held(kA)?charge+1:0;
            if(charge==40) { record(); return 2; }
        } else if(room==1) {
            if(near() && in.pressed(kA)) { tuning=true; code=0; reply=100; return 1; }
        } else {
            if(light) bond=false;
            if(!light && std::abs(x-child)<=38 && in.pressed(kL)) bond=true;
            if(bond) {
                child+=std::clamp(x-16-child,-1,1);
                if(child>=184 && x>=202) { record(); return 2; }
            } else child+=std::clamp(56-child,-1,1);
        }
        return 0;
    }
    bool hatch() const { return stage==3 && room==2 && !reading && x>=156; }
    const char* hint(bool light) const {
        if(reading) return "A とじる";
        if(tuning) return reply?"ひかる じゅんばんを おぼえよう":"じゅうじキーで くりかえす  B やめる";
        if(hatch()) return "↓ さかさのもりへ もぐる";
        if(stage==3 && room==2 && !near()) return "→ こどもを おって みぎへ";
        if(stage>room) return near()?"A きろくを よむ":room<2?"→ つぎの へやへ":"R きかんして ほぞん";
        if(room==2) return bond?"→ そとまで ゆっくり みちびこう":light?"B で ライトを けそう":
            std::abs(x-child)<=38?"L で よびかける":"← こどもの そばへ";
        if(!near()) return x<panel[room]?"→ たんまつへ":"← たんまつへ";
        return room?"A で うたを さいせい":"A ながおしで でんげんを いれる";
    }
    void draw(Screen& s,const Dive& d,int t) const {
        char b[96];
        Color c=room==0?gold:room==1?aqua:lilac;
        s.fillRect(0,0,240,288,navy);
        s.gradientV(0,44,240,171,hex(0x172841),hex(0x071229));
        for(int x=0;x<240;x+=40) {
            s.rect(x,45,40,164,navy);
            for(int y:{52,199}) s.fillRect(x+4,y,3,3,blue);
        }
        for(int i=0;i<3;++i) {
            int u=44+76*i;
            oval(s,u,105,33,40,blue);
            oval(s,u,105,30,37,navy);
            for(int j=0;j<18;++j) s.pset(u+(j*13)%42-21,128-(t/4+j*j)%47,blue);
            if(stage) glow(s,u,99,27,c);
            s.fillRect(u-20,49,40,4,stage?ice:blue);
            if(stage) glow(s,u,53,18,c);
        }
        // Ruptured observation glass, drifting air and exposed power conduits.
        for(int i=0;i<27;++i) {
            int v=70+i,u=192+i/3+(i/6%2?i%6:6-i%6);
            s.pset(u,v,ice);
            if(i>12) s.pset(200-(i-12)/2,v,blue);
        }
        for(int i=0;i<7;++i) {
            int h=(t/2+i*7)%45;
            oval(s,201+int(3*std::sin(h*.25+i)),96-h,1+i%2,1+i%2,blue);
        }
        for(int i=0;i<3;++i) for(int j=0;j<84;++j) {
            int v=184+i*5+int(std::sin(j*.075+i*.7)*5);
            s.pset(12+j,v,stage?mix(blue,aqua,(j+120-t%40)%40/3):blue);
        }
        if(room==0) {
            for(int i=0;i<3;++i) {
                int u=43+76*i;
                s.roundRect(u-15,81,30,46,navy,blue);
                for(int j=0;j<7;++j)
                    s.fillRect(u-10,118-j*5,20,3,stage || charge>j*6?gold:hex(0x273155));
                if(stage || charge) glow(s,u,102,18,gold);
            }
        }
        if(room==1) for(int i=0;i<130;++i)
            s.vline(55+i,103,1+int(11*std::sin(i*.24+t*.1)+12),aqua);
        if(room==2) {
            s.hline(18,75,75,c);
            s.vline(18,75,119,c);
            s.vline(93,75,bond || stage==3?22:119,c);
            for(int i=0;i<7;++i) {
                int u=108+i*16;
                s.vline(u,171+i%3*4,26-i%3*4,blue);
                oval(s,u,171+i%3*4,4,6,navy);
                s.pset(u,169+i%3*4,c);
            }
            if(stage==3) {
                int u=std::min(194,x+54);
                hatchling(s,u,105+int(74*std::max(0.,std::sin(t*.03)))*(u==194),t);
                s.fillRect(160,198,56,16,navy);
                s.text(183,201,"↓",gold);
            }
            else hatchling(s,child,122+int(4*std::sin(t*.05)),t);
        }
        for(int i=0;i<240;i+=12) s.fillRect(i,208,8,5,blue);
        for(int y:{58,199}) s.hline(0,y,240,blue);
        int u=panel[room];
        s.roundRect(u-21,165,42,34,navy,c);
        for(int j=0;j<4;++j) s.fillRect(u-16+9*j,172,6,9,stage>room || charge>j*10?c:blue);
        s.text(u-8,186,stage>room?"OK":"A",ice);
        if(room==0 && !stage) s.fillRect(u-20,160,charge,3,gold);
        bool open=stage>room || bond;
        s.fillRect(223,68,17,127,open?hex(0x254969):navy);
        for(int i=0;i<10;++i) s.hline(224,70+13*i,16,open?aqua:hex(0xff7864));
        if(open) s.text(226,145,"→",ice);
        sub(s,x,148,right,d.light,t);
        std::snprintf(b,sizeof b,"LAB 0%d   %s   %d/3",room+1,rooms[room],stage);
        center(s,8,b,c);
        s.text(12,27,"O2",ice);
        s.fillRect(35,28,190,5,blue);
        s.fillRect(35,28,d.oxygen*190/d.airMax,5,d.oxygen<600?gold:aqua);
        if(tuning) {
            s.roundRect(20,72,200,59,navy,aqua);
            constexpr const char* arrows[]={"↑","←","→","↑"};
            for(int i=0;i<4;++i) {
                bool pulse=reply && (100-reply)/25==i;
                s.bigText(47+44*i,94,pulse || i<code?arrows[i]:"?",pulse?gold:i<code?aqua:blue,navy,2);
            }
        }
        if(reading) {
            s.roundRect(5,69,230,114,navy,c);
            center(s,82,room<2?"LAB LOG":"SIGNAL RECEIVED",c);
            for(int i=0;i<3;++i) center(s,107+i*20,logs[room][i]);
        }
        center(s,226,hint(d.light),gold);
        center(s,249,d.oxygen<600?"O2！ R で きかん":"START そとへ    R きかん",ice);
        center(s,269,reading || tuning?"O2 PAUSE":"← → いどう   B ライト",blue);
    }
};
}
