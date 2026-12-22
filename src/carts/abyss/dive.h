#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <sstream>

namespace uri::abyss {
struct Entry {
    int x, depth;
    bool dark;
    const char* name;
    const char* note;
};
inline constexpr Entry sites[]={
    {324,90,false,"アサギトビウオ","あさひに むかい みずを ける。"},
    {136,234,true,"ホシクラゲ","くらやみで ほしの もようが でる。"},
    {468,380,false,"フネノコシカケ","しずんだ ふねに さんごが さく。"},
    {282,540,true,"アオホタルイカ","あおい ひかりで なかまを よぶ。"},
    {102,704,false,"カナリアエイ","ひれの うらが きんいろに かがやく。"},
    {414,864,true,"ツキクラゲ","かさの なかに つきが うかぶ。"},
    {522,1030,false,"うしなわれた もん","いしに くじらの えが きざまれる。"},
    {230,1180,true,"ランタンアンコウ","ひかりは えものを よぶ しるし。"},
    {80,1340,true,"ユメミイカ","にじの しずくを おとして およぐ。"},
    {342,1490,false,"しんかいの せきひ","うみの そこに うたを とどけよ。"},
    {502,1650,true,"シンジュエイ","せなかに ぎんがを まとっている。"},
    {266,1830,true,"ホシクジラ","その うたが うみに ひかりを ともす。"}
};
constexpr int count=sizeof(sites)/sizeof(Entry);
constexpr int all=(1<<count)-1;
constexpr auto key="abyss.log.v1";
struct Rock { int x,y,w; };
inline constexpr Rock reefs[]={
    {300,158,76},{118,305,64},{466,458,86},{300,620,94},
    {84,785,67},{411,946,88},{520,1110,79},{244,1260,81},
    {74,1418,72},{314,1574,105},{505,1732,83}
};
inline constexpr int reefCount=sizeof(reefs)/sizeof(Rock);
inline constexpr int relics=(1<<2)|(1<<6)|(1<<9);
inline constexpr int patrols[]={314,785,1110,1418,1732};
constexpr int width=600;
struct Log {
    int found=0, deepest=0, pearls=0, gear=0;
    int size() const { return std::popcount(unsigned(found)); }
    int limit() const { return size()<3?600:size()<7?1220:1860; }
    int cash() const { return std::popcount(unsigned(pearls))-std::popcount(unsigned(gear)); }
    bool buy(int slot) {
        if (slot<0 || slot>2 || !cash() || (gear&(1<<slot))) return false;
        gear|=1<<slot;
        return true;
    }
    void read(const std::string& data) {
        int bits,d,p,g;
        std::istringstream in(data);
        if (in>>bits>>d && bits>=0 && bits<=all && d>=0 && d<=1860) {
            found=bits;
            deepest=d;
            if (in>>p>>g && p>=0 && p<(1<<reefCount) && g>=0 && g<8 &&
                std::popcount(unsigned(p))>=std::popcount(unsigned(g))) {
                pearls=p;
                gear=g;
            }
        }
    }
    std::string encode() const {
        return std::to_string(found)+" "+std::to_string(deepest)+" "+
               std::to_string(pearls)+" "+std::to_string(gear);
    }
};
struct Dive {
    int x=300, depth=0, deepest=0, scans=0, loot=0;
    bool light=true, returning=false, right=true;
    int airMax=4200, powerMax=2400, oxygen=airMax, battery=powerMax;
    int clock=0, ping=0, focus=0, hurt=0, warning=0, shine=0, song=0;
    int gear=0, known=0, collected=0;
    bool blocked=false;
    void launch(const Log& log) {
        *this=Dive{};
        known=log.found;
        collected=log.pearls;
        gear=log.gear;
        oxygen=airMax=gear&1?6600:4200;
        battery=powerMax=gear&2?4200:2400;
    }
    int camera() const { return std::clamp(x-120,0,width-240); }
    int targetX(int i) const {
        if (relics&(1<<i)) return sites[i].x;
        // Startle light-sensitive animals. They return when the lamp goes dark.
        int diff=sites[i].x-x;
        int flee=light && sites[i].dark && std::abs(diff)<75 && i!=11 ?
                 (diff<0?-1:1)*(75-std::abs(diff))/2:0;
        return sites[i].x+int(16*std::sin(clock*.024+i))+flee;
    }
    int near() const {
        for(int i=0;i<count;++i)
            if (std::abs(depth-sites[i].depth)<=68 && std::abs(targetX(i)-x)<104) return i;
        return -1;
    }
    bool close(int i) const {
        int dx=targetX(i)-x, dy=depth-sites[i].depth;
        int radius=gear&4?68:48;
        return dx*dx+dy*dy<=radius*radius;
    }
    bool hasSong() const { return ((known|scans)&relics)==relics; }
    bool visible(int i) const { return light!=sites[i].dark && (i!=11 || song); }
    bool ready(int i) const { return close(i) && visible(i); }
    int observe(bool held) {
        int i=near();
        if (!held || (i==11 && song>450) || i<0 || !ready(i) || returning || (scans&(1<<i))) {
            focus=0; return -1;
        }
        if (++focus<30) return -1;
        scans|=1<<i;
        focus=0;
        return i;
    }
    bool sonar() {
        if (returning || ping>85) return false;
        ping=120;
        if (!song && depth>=1740 && hasSong() && !light) song=540;
        return true;
    }
    static bool solid(int u,int v) {
        for (auto a:reefs)
            if (std::abs(v-a.y)<=21 && std::abs(u-a.x)<=a.w+12) return true;
        return false;
    }
    static int pearlX(int i) { return reefs[i].x+(i%2?-1:1)*reefs[i].w/2; }
    int shark(int y) const { return 30+std::abs((clock*2+y*3)%1080-540); }
    bool threat(int y) const {
        return std::abs(shark(y)-x)<88 && std::abs(y-depth)<58;
    }
    bool tick(int horizontal,int vertical,int limit) {
        ++clock;
        if (returning) {
            depth=std::max(0,depth-5);
            return depth==0;
        }
        for (int* n:{&ping,&hurt,&shine,&song}) if (*n) --*n;
        if (horizontal) right=horizontal>0;
        int nx=std::clamp(x+2*horizontal,22,width-22);
        int ny=std::clamp(depth+2*vertical,0,limit);
        if (!solid(nx,depth)) x=nx;
        blocked=vertical && solid(x,ny);
        if (!blocked) depth=ny;
        deepest=std::max(deepest,depth);
        if (depth==0 && deepest>0) return true;
        if (!depth) return false;
        if (light && --battery<=0) light=false;
        bool danger=false;
        for (int y:patrols) if (light && !hurt && threat(y)) danger=true;
        warning=danger?warning+1:0;
        if (warning>=36) {
            hurt=140; warning=0;
            oxygen-=480;
            light=false;
        }
        for (int i=0;i<reefCount;++i) {
            auto a=reefs[i];
            if (!((collected|loot)&(1<<i)) && std::abs(x-pearlX(i))<20 && std::abs(depth-a.y+40)<18) {
                loot|=1<<i;
                shine=75;
            }
        }
        oxygen=std::max(0,oxygen-1);
        return oxygen==0;
    }
};
}
