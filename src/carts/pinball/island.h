#pragma once
#include "../../core/art.h"
#include "physics.h"
#include "wildlife.h"
#include <string>
#include <sstream>
#include <bit>
namespace uri::pin {
using std::string;
using std::to_string;
constexpr Color navy=hex(0x101735),white=hex(0xfff7d7),gold=hex(0xffcb52),mint=hex(0x72f5c7),rose=hex(0xff5975),
    sky=hex(0x65daf9),violet=hex(0xaa91ff),brown=hex(0x993e47),leaf=hex(0x229376);
constexpr Color deep[]={hex(0x164478),hex(0x174958),hex(0x472552)};
constexpr Color sea[]={hex(0x188ec0),hex(0x22886a),hex(0xa23c54)};
constexpr Color shine[]={sky,mint,hex(0xff9656)};
constexpr const char* islands[]={"しおかぜビーチ","こもれびのもり","ほしふるかざん"};
constexpr int sites=12,works=sites*3;
constexpr const char* projects[3][sites]={
    {"とうだい","ふうしゃ","おんせん","さんばし","ふなだいく","さかなや","とけいとう","ほしみだい","しんじゅがい","くじらのいえ","さんごのしろ","みなとまつり"},
    {"とうだい","ふうしゃ","おんせん","つりばし","きこりごや","きのみいちば","はとどけい","ほしのき","はなばたけ","ふくろうのす","せかいじゅ","ほたるまつり"},
    {"とうだい","ふうしゃ","おんせん","えき","かじや","こうせきいちば","からくりどけい","ほしのかま","ほうせきどう","りゅうのす","ようがんじょう","ひまつり"}
};
constexpr int prices[sites][3]={
    {4,30,84},{8,36,90},{12,40,96},{24,55,120},{28,65,130},{32,70,140},
    {44,80,160},{50,95,180},{55,110,200},{65,130,230},{80,160,260},{100,200,360}
};
enum Activity { Hits,Upper,Routes,Meet,Win,Jackpot,Loot,Combo,ActivityCount,Friends,Guardian };
struct Task {Activity key;int need[3];};
constexpr Task tasks[sites]={
    {Hits,{0,25,180}},{Combo,{0,12,95}},{Friends,{0,2,7}},
    {Routes,{1,6,20}},{Upper,{5,30,125}},{Win,{1,6,20}},
    {Meet,{4,12,30}},{Jackpot,{1,4,12}},{Loot,{1,3,8}},
    {Hits,{80,240,550}},{Guardian,{1,1,1}},{Friends,{6,12,18}}
};
constexpr const char* taskNames[]={"まと","うえの まと","のりもの","であい","しょうり","ジャックポット","ごほうび","れんぞくヒット","","なかま","ボスに しょうり"};
constexpr const char* talents[]={"セーブ +2びょう","スコア +20%","ミニゲーム +1びょう"};
constexpr Color fur[]={sky,rose,white,mint,gold,violet,hex(0xff9955),violet,rose};
constexpr auto key="pinball.island.v1";
struct Save {
    int stars=0,built=0,cleared=0,best=0,pal=-1;
    struct History {
        int recent[3]={-1,-1,-1};
        int normal=0,low=0,drought=0;
        unsigned seed=123471;
        bool afterBoss=false,lucky=false;
    } visit[3];
    int level[speciesCount]{};
    bool seen[speciesCount]{};
    int local(int a) const {
        int n=0;
        for(int j=0;j<perIsland;j++)n+=level[idAt(a*perIsland+j)]>0;
        return n;
    }
    int resident(int a,int k) const {
        for(int j=0;j<perIsland;j++){
            int id=idAt(a*perIsland+j);
            if(level[id] && k--==0)return id;
        }
        return -1;
    }
    // Use the same roll for the playfield preview and the ensuing challenge.
    int encounter(int a,bool boosted) const {
        auto& h=visit[a];
        if(h.recent[0]<0 && !local(a))return 3*a;
        unsigned seed=h.seed;
        auto roll=[&](unsigned n){
            seed=seed*1664525u+1013904223u;
            return int((seed>>8)%n);
        };
        bool unlocked=cleared&(1<<a);
        int odds=roll(100);
        int tier=unlocked && (h.drought>=24 || odds<(boosted?8:2)) ? 3 :
                 h.low>=11 || odds<(boosted?30:12) ? 2 :
                 h.normal>=4 || odds<(boosted?65:37) ? 1 : 0;
        // Both legends can be in the last three. Roll a super rare instead.
        int legends=0;
        for(int v:h.recent)if(v>=0 && rarity(v)==3)++legends;
        if(tier==3 && legends==2)tier=2;
        int best=-1,pool[perIsland],n=0;
        for(int j=0;j<perIsland;j++){
            int id=idAt(a*perIsland+j);
            if(rarity(id)!=tier || id==h.recent[0])continue;
            int priority=(!level[id]?2:level[id]<3?1:0)
                        +(id!=h.recent[1] && id!=h.recent[2]?4:0);
            if(priority>best){best=priority;n=0;}
            if(priority==best)pool[n++]=id;
        }
        return pool[roll(n)];
    }
    void record(int a,int id){
        auto& h=visit[a];int r=rarity(id);
        seen[id]=true;
        h.recent[2]=h.recent[1];h.recent[1]=h.recent[0];h.recent[0]=id;
        h.seed=h.seed*1664525u+1013904223u;
        h.normal=r==0?std::min(4,h.normal+1):0;
        h.low=r<2?std::min(11,h.low+1):0;
        h.drought=(cleared&(1<<a)) && r<3?std::min(24,h.drought+1):0;
    }

    int count() const {int n=0;for(int a:level)n+=a>0;return n;}
    struct Town {
        int rank[sites]{},events[ActivityCount]{};
    } town[3];
    void logEvent(int area,Activity e){
        int& n=town[area].events[e];n=std::min(n+1,99999);
    }
    int stage(int area,int j) const {
        if(j<3 && !(site(area)&(1<<j)))return 0;
        return std::max(j<3?1:0,town[area].rank[j]);
    }
    int restored(int a) const {
        int n=0;for(int j=0;j<sites;j++)n+=stage(a,j);
        return n;
    }
    int totalBuilt() const {return restored(0)+restored(1)+restored(2);}
    int metric(int a,int j) const {
        auto e=tasks[j].key;
        if(e==Friends)return local(a);
        if(e==Guardian)return (cleared>>a)&1;
        return town[a].events[e];
    }
    int requiredWorks(int j,int rank) const {
        constexpr int phases[]={0,3,9,18};
        return std::max(phases[j/3],rank==0?0:rank==1?3:12);
    }
    string missing(int a,int j) const {
        int r=stage(a,j);
        if(r==3)return "";
        int need=requiredWorks(j,r);
        if(restored(a)<need)return "しまの ふっこう "+to_string(restored(a))+"/"+to_string(need);
        int goal=tasks[j].need[r];
        if(a==0 && tasks[j].key==Routes)goal=r==2?10:r?4:1;
        if(metric(a,j)<goal){
            auto label=tasks[j].key==Routes?(a==0?"なみの レール":a==1?"つた":"トロッコ"):taskNames[tasks[j].key];
            return string(label)+" "+to_string(metric(a,j))+"/"+to_string(goal);
        }
        return "";
    }
    int cost(int a,int j) const {int r=stage(a,j);return r==3?0:prices[j][r];}
    bool build(int a,int j){
        if(!open(a) || stage(a,j)==3 || !missing(a,j).empty() || stars<cost(a,j))return false;
        stars-=cost(a,j);town[a].rank[j]=stage(a,j)+1;
        if(j<3)built|=1<<(3*a+j);
        return true;
    }

    bool open(int i) const {return !i || (cleared&(1<<(i-1)));}
    int skill(int i) const {return pal>=0 && pal%3==i?level[pal]:0;}
    int site(int i) const {return (built>>(3*i))&7;}
    string pack() const {
        std::ostringstream out;out<<stars<<' '<<built<<' '<<cleared<<' '<<best<<' '<<pal;
        for(int i=0;i<9;i++)out<<' '<<level[i];
        out<<" V2 ";
        for(int i=0;i<speciesCount;i++)out<<char('0'+(level[i]?level[i]:seen[i]?4:0));
        for(auto& h:visit){
            for(int id:h.recent)out<<' '<<id;
            out<<' '<<h.seed<<' '<<h.normal<<' '<<h.low<<' '<<h.drought<<' '<<h.afterBoss<<' '<<h.lucky;
        }
        out<<" T1";
        for(int i=0;i<3;i++){
            out<<' ';
            for(int j=0;j<sites;j++)out<<stage(i,j);
            for(int n:town[i].events)out<<' '<<n;
        }
        return out.str();
    }
    void read(const string& data){
        Save a;std::istringstream in(data);
        if(!(in>>a.stars>>a.built>>a.cleared>>a.best>>a.pal) || a.stars<0 || a.stars>99999 ||
           a.built<0 || a.built>511 || a.cleared<0 || a.cleared>7 || a.best<0 || a.best>9999999 ||
           a.pal< -1 || a.pal>=speciesCount)return;
        for(int i=0;i<9;i++){
            int& l=a.level[i];
            if(!(in>>l)||l<0||l>3)return;
            a.seen[i]=l>0;
        }
        string version,state;
        if(in>>version){
            if(version!="V2" || !(in>>state) || state.size()!=speciesCount)return;
            for(int i=0;i<speciesCount;i++){
                int v=state[i]-'0';
                if(v<0 || v>4)return;
                a.level[i]=v==4?0:v;a.seen[i]=v!=0;
            }
            for(int j=0;j<3;j++){
                auto& h=a.visit[j];
                for(int& id:h.recent)
                    if(!(in>>id) || id< -1 || id>=speciesCount || (id>=0 && numberOf(id)/perIsland!=j))return;
                if(!(in>>h.seed>>h.normal>>h.low>>h.drought>>h.afterBoss>>h.lucky) || h.normal<0 || h.normal>4 ||
                   h.low<0 || h.low>11 || h.drought<0 || h.drought>24)return;
            }
        }
        string tag;
        if(in>>tag){
            if(tag!="T1")return;
            for(int i=0;i<3;i++){
                if(!(in>>state) || state.size()!=sites)return;
                for(int j=0;j<sites;j++){
                    int v=state[j]-'0';
                    if(v<0 || v>3 || (j<3 && bool(a.site(i)&(1<<j))!=(v!=0)))return;
                    a.town[i].rank[j]=v;
                }
                for(int& n:a.town[i].events)if(!(in>>n)||n<0||n>99999)return;
            }
        }
        if(a.pal<0 || a.level[a.pal]) *this=a;
    }
};
inline void disk(Screen& s,int x,int y,int r,Color c){
    for(int i=-r;i<=r;i++){int w=int(std::sqrt(r*r-i*i));s.hline(x-w,y+i,2*w+1,c);}
}
inline void bar(Screen& s,Edge e,int r,Color c){
    V d=e.b-e.a;int n=1+int(std::max(std::abs(d.x),std::abs(d.y)));
    for(int i=0;i<=n;i++){V p=e.a+d*(float(i)/n);disk(s,int(p.x),int(p.y),r,c);}
}
inline void mid(Screen& s,int y,const string& t,Color c=white,int z=1,int x=120){
    s.bigText(x-Screen::textWidth(t)*z/2,y,t,c,navy,z);
}
inline void star(Screen& s,int x,int y,int r,Color c){
    for(int j=-r;j<=r;j++){int w=(r-std::abs(j))*(r-std::abs(j))/r;s.hline(x-w,y+j,2*w+1,c);}
}
inline void pet(Screen& s,int x,int y,int id,int z,int t){
    if(id>=9){wildlife(s,x,y,id,z,t);return;}
    auto box=[&](int a,int b,int w,int h,Color c){s.fillRect(x+a*z,y+b*z,w*z,h*z,c);};
    auto orb=[&](int a,int b,int r,Color c){disk(s,x+a*z,y+b*z,r*z,c);};
    Color f=fur[id];int bob=t/12%2;
    for(int k:{-1,1}){
        if(id==2 || id==4 || id==7){
            int h=id==2?9:5;
            box(k*4-2,-h-4,4,h+3,navy);box(k*4-1,-h-3,2,h+1,id==7?gold:f);
        }
        if(id==1||id==3||id==5||id==8){
            orb(k*7,-2+bob*2,4,navy);orb(k*7,-2+bob*2,3,id==1?rose:white);
            if(id==1)box(k*7-1,-6+bob*2,2,3,navy);
        }
        orb(k*4,5+bob,2,navy);orb(k*4,5+bob,1,id==0?sky:gold);
    }
    if(id==6 || id==3){box(-1,-10,3,6,leaf);box(1,-10,4,3,id==6?rose:mint);}
    orb(0,0,7,navy);orb(0,0,6,f);orb(0,2,4,mix(f,white,10));
    for(int k:{-1,1}){
        if(id==5)orb(3*k,-1,3,white);
        box(3*k-1,-2,2,t%149<5?1:3,navy);box(k*4-1,2,2,1,rose);
    }
    box(-1,1,2,1,id==6||id==5?brown:navy);
    if(id==0)box(-3,-5,4,1,white);
    if(id==8)orb(0,2,2,brown);
}
inline void house(Screen& s,int x,int y,int j,int t){
    s.roundRect(x-8,y-12,17,14,white,navy);
    s.fillRect(x-2,y-6,5,7,brown);
    if(j==0){
        s.fillRect(x-5,y-22,11,15,white);s.fillRect(x-5,y-14,11,4,rose);
        s.fillRect(x-6,y-23,13,6,gold);s.fillRect(x-7,y-25,15,3,rose);
        star(s,x,y-20,4,white);
    }else{
        for(int k=0;k<6;k++)s.hline(x-10+k,y-11-k,21-2*k,j==1?brown:sky);
        if(j==1){
            for(int i=0;i<4;i++){float a=t*.035f+i*1.5708f;
                bar(s,{{float(x),float(y-15)},{x+10*std::cos(a),y-15+10*std::sin(a)}},1,gold);}
            disk(s,x,y-15,2,white);
        }else for(int i=0;i<3;i++)disk(s,x-5+5*i,y-17-(t/6+i*4)%10,1,white);
    }
}
}
