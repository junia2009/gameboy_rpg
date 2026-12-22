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
    {135,90,false,"アサギトビウオ","あさひに むかい みずを ける。"},
    {65,234,true,"ホシクラゲ","くらやみで ほしの もようが でる。"},
    {171,380,false,"フネノコシカケ","しずんだ ふねに さんごが さく。"},
    {91,540,true,"アオホタルイカ","あおい ひかりで なかまを よぶ。"},
    {175,704,false,"カナリアエイ","ひれの うらが きんいろに かがやく。"},
    {59,864,true,"ツキクラゲ","かさの なかに つきが うかぶ。"},
    {126,1030,false,"うしなわれた もん","いしに くじらの えが きざまれる。"},
    {172,1180,true,"ランタンアンコウ","ひかりは えものを よぶ しるし。"},
    {58,1340,true,"ユメミイカ","にじの しずくを おとして およぐ。"},
    {143,1490,false,"しんかいの せきひ","うみの そこに うたを とどけよ。"},
    {78,1650,true,"シンジュエイ","せなかに ぎんがを まとっている。"},
    {126,1830,true,"ホシクジラ","その うたが うみに ひかりを ともす。"}
};
constexpr int count=sizeof(sites)/sizeof(Entry);
constexpr int all=(1<<count)-1;
constexpr auto key="abyss.log.v1";
struct Log {
    int found=0, deepest=0;
    int size() const { return std::popcount(unsigned(found)); }
    int limit() const { return size()<3?600:size()<7?1220:1860; }
    void read(const std::string& data) {
        int bits,d;
        std::istringstream in(data);
        if (in>>bits>>d && bits>=0 && bits<=all && d>=0 && d<=1860) {
            found=bits;
            deepest=d;
        }
    }
    std::string encode() const { return std::to_string(found)+" "+std::to_string(deepest); }
};
struct Dive {
    int x=120, depth=0, deepest=0, oxygen=3600, battery=2100, scans=0;
    bool light=true, returning=false, right=true;
    int near() const {
        for (int i=0;i<count;++i)
            if (std::abs(depth-sites[i].depth)<=54) return i;
        return -1;
    }
    int dx(int i) const { return sites[i].x-x; }
    bool close(int i) const {
        int dy=depth-sites[i].depth;
        return dx(i)*dx(i)+dy*dy<=54*54;
    }
    bool ready(int i) const { return close(i) && light!=sites[i].dark; }
    bool scan(int i) {
        if (i<0 || i>=count || !ready(i) || returning || (scans&(1<<i))) return false;
        scans|=1<<i;
        return true;
    }
    bool tick(int horizontal,int vertical,int limit) {
        if (returning) {
            depth=std::max(0,depth-5);
            return depth==0;
        }
        if (horizontal) right=horizontal>0;
        x=std::clamp(x+2*horizontal,32,208);
        depth=std::clamp(depth+2*vertical,0,limit);
        deepest=std::max(deepest,depth);
        if (depth==0 && deepest>0) return true;
        if (depth>0) {
            if (light && --battery<=0) light=false;
            if (--oxygen<=0) return true;
        }
        return false;
    }
};
}
