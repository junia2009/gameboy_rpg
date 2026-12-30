#pragma once
#include "cinema.h"
#include <sstream>

namespace uri::cards {
constexpr auto voyageKey="cards.voyage.v1";
constexpr const char* acts[]={"ねえちゃんに あやまりたい","ふたりの ピアノ","ふねを おりた わけ","3分 はやい ベル","8年ぶりの さいかい","あさの いちばんせん"};
constexpr film::Cast rivals[]={film::Pon,film::Rin,film::Gou,film::Hou,film::Mio};
constexpr const char* tells[]={"よわい てでも ベットしてくる","17いじょうで とまる","3かい あてよう。ミスで おわり","やくが なければ おりやすい","こちらの こうかんまいすうを よむ"};
enum Gift { Shield, Lead, Bonus, Draw, Replace, Look, Chase, Count };
constexpr const char* gifts[]={"ながぐつ","かいそくけん","おうごんの ベル","ふたつの くつ","かぜの きっぷ","せんりきょう","おいかぜ"};
constexpr const char* effects[]={"さいしょの まけを 1かい ふせぐ","1てん もって スタート","さいしょの かちに +1てん","ひきわけを かちに かえる","L で くばりなおす 1かい","R で うらを みる 1かい","まけているとき かつと +1てん"};
struct Voyage {
    int stage=0,bag=0,seen=0,offer=0,clears=0;
    int unlocked() const { return clears ? int(std::size(film::reels)) : seen; }
    int archiveRows() const { return unlocked() + (clears>0); }
    bool canReplay(int chapter,bool marathon) const {
        return chapter>=0 && chapter<unlocked() && (!marathon || clears>0);
    }
    bool has(Gift g) const {return bag&(1<<g);}
    static int count(int v) {int n=0;for(;v;v>>=1)n+=v&1;return n;}
    void load(const std::string& raw) {
        Voyage v;
        std::istringstream in(raw);
        if(in>>v.stage>>v.bag>>v.seen>>v.offer>>v.clears &&
           v.stage>=0 && v.stage<=5 && v.bag>=0 && v.bag<128 && v.seen>=v.stage &&
           v.seen<=v.stage+1 && v.clears>=0 && v.clears<=9999 &&
           v.offer>=0 && v.offer<128 && !(v.offer&v.bag) &&
           (!v.offer || count(v.offer)==3) && count(v.bag)>=v.stage &&
           count(v.bag)<=std::min(5,v.stage+1) && (!v.offer || count(v.bag)==v.stage))
            *this=v;
    }
    std::string pack() const {
        std::ostringstream out;
        out<<stage<<' '<<bag<<' '<<seen<<' '<<offer<<' '<<clears;
        return out.str();
    }
    void draft(std::mt19937& rng) {
        if(offer || stage==5 || count(bag)>stage) return;
        while(count(offer)<3) {
            int bit=1<<(rng()%Count);
            if(!(bag&bit)) offer|=bit;
        }
    }
    int option(int index) const {
        for(int i=0;i<Count;i++) if((offer&(1<<i)) && index--==0) return i;
        return 0;
    }
};
inline void cover(Screen& s,int time,int pos,const Voyage& v) {
    film::harbor(s,time,false,0);
    film::ferry(s,115+film::wave(time*.01f,9),141+film::wave(time*.05f,2),time);
    s.blendRect(0,12,240,62,ink,11);
    center(s,21,"URIBOU CASINO",gold);
    center(s,37,"6ばん さんばし",paper,2);
    center(s,60,"THE LAST CROSSING",mint);
    s.gradientV(0,158,240,130,film::night,ink);
    panel(s,162,v.seen==6?"ものがたり  もういちど":v.stage||v.seen?"ものがたり  つづき":"ものがたり",pos==0);
    panel(s,187,"フリーカジノ",pos==1);
    panel(s,212,"カードきょうしつ",pos==2);
    panel(s,237,"シアター",pos==3);
    center(s,268,pos==0?acts[v.stage]:pos==1?"3しゅもく と ショップ":pos==2?"コインなしで れんしゅう":v.clears?"ぜんぺん 10:20 ／ チャプター":"かいほうずみ  "+to_string(v.unlocked())+" / 6",mint);
}
}
