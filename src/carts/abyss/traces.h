#pragma once
#include <cmath>

namespace uri::abyss {
enum Habit { Drift, Echo, Beacon, Trail, Crown };
struct Mystery {
    int x,y;
    Habit habit;
    const char* name;
    const char* clue;
    const char* note;
};
inline constexpr Mystery mysteries[]={
    {456,94,Drift,"ヒカリウミウサギ","あさい うみの ひがしに あわの わ","みみの ひかりで むれを みちびく。"},
    {372,244,Echo,"フタツボシガイ","くらげの ひがしで ふたつの おと","ふたつの たまは べつべつの いのち。"},
    {182,396,Beacon,"ホムラタツ","しずんだ ふねの にしで あかい ひ","からだを まるめて ひを まもる。"},
    {486,532,Trail,"ナナイロノハネ","さいしょの いかの ひがしに りんぷん","うろこが ひかりを なないろに わける。"},
    {354,694,Drift,"ユウレイカニ","きいろい エイの ひがしで あしあと","すきとおる はさみで ほしを つかむ。"},
    {154,866,Trail,"ハナビダコ","つきの くらげの にしに ちる ひかり","おどろくと うでの さきが ひらく。"},
    {260,1040,Echo,"コダマウツボ","もんの にしで こえが かえる","こえを まねして ともだちを よぶ。"},
    {472,1190,Beacon,"アカツキボヤ","アンコウの ひがしに あさやけ","ひかりを ためて あさを つくる。"},
    {388,1360,Trail,"オーロラリュウ","ゆめの いかの ひがしで ゆれる おび","ながい ひれは ほしの かわ に にる。"},
    {110,1970,Echo,"チムニーゴカイ","かいこうの にしの くろい けむり","あつい いきで つつを そだてる。"},
    {490,2160,Drift,"カガミミズハ","かいこうの ひがしで こおる みず","のぞくと まだみぬ そらが うつる。"},
    {300,2350,Crown,"トコヨノヌシ","11しゅを きろくし かいこうの そこへ","うみの そこから うたを かえしていた。"}
};
constexpr int mysteryCount=sizeof(mysteries)/sizeof(Mystery);
constexpr int unknownMask=(1<<mysteryCount)-1;
constexpr int trench=2400;
struct Trace {
    int id=-1, progress=0, window=0, reveal=0, focus=0;
    int offset(int t) const { return int(14*std::sin(t*.031+id)); }
    int find(int x,int y) const {
        for(int i=0;i<mysteryCount;++i)
            if(std::abs(mysteries[i].x-x)<=94 && std::abs(mysteries[i].y-y)<=67) return i;
        return -1;
    }
    // Edges are actual lamp changes and accepted sonar pings, never held buttons.
    bool step(int x,int y,bool moving,bool light,bool flip,bool pulse,int known) {
        int next=find(x,y);
        if(next!=id) { *this={}; id=next; }
        if(id<0) return false;
        if(reveal>0) { --reveal; return false; }
        if(window && !--window) progress=0;
        int dx=x-mysteries[id].x,dy=y-mysteries[id].y;
        bool done=false;
        switch(mysteries[id].habit) {
        case Drift:
            progress=(!light && !moving && !pulse)?progress+1:0;
            done=progress>=75;
            break;
        case Echo:
            if(pulse) { ++progress; window=180; }
            done=progress>=2;
            break;
        case Beacon:
            if(flip) { progress=light?progress+1:1; window=210; }
            done=progress>=2 && light;
            break;
        case Trail:
            if(pulse) { progress=1; window=270; }
            if(progress==1 && dx<=-32 && std::abs(dy)<30) progress=2;
            done=progress==2 && dx>=32 && std::abs(dy)<30;
            break;
        case Crown:
            if ((known&(unknownMask>>1))!=(unknownMask>>1)) return false;
            if(light) progress=0;
            else if(!progress && pulse) { progress=1; window=300; }
            else if(progress && !moving && !pulse) ++progress;
            else progress=0;
            done=progress>=100;
            break;
        }
        if(done) { reveal=600; progress=window=0; return true; }
        return false;
    }
    const char* hint(int known,bool light,bool canPing) const {
        switch(mysteries[id].habit) {
        case Drift: return light?"B で けして しずかに...":"うごかず まってみよう";
        case Echo: return !progress?"L で おとを かえそう":canPing?"もういちど L！":"ひびきを きこう...";
        case Beacon: return light?"B で いちど けしてみよう":progress?"B で もういちど てんとう":"B で てんめつさせよう";
        case Trail: return progress?"ひかる わに はいろう":"L で ひかりの みちを さがす";
        case Crown:
            if ((known&(unknownMask>>1))!=(unknownMask>>1)) return "ほかの 11しゅを きろくしよう";
            return light?"B で くらやみに...":progress?"うごかず うたを きこう":"L で うたを とどける";
        }
        return "";
    }
};
}
