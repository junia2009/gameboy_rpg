#pragma once
#include "../../core/console.h"
#include "../../core/art.h"
#include <algorithm>
#include <array>
#include <sstream>
#include <cmath>
namespace uri::lost {
using std::string;
using std::to_string;
constexpr auto title="うりぼう ロストワールド",key="lost.expedition.v1";
constexpr const char* sites[]={"こはくの おか","しおさいの がけ","こおりの たに","ほしの いせき"};
constexpr const char* names[]={"コハクレックス","モミジサウルス","ツノリーフ","キノコドン",
 "アオバネ","サンゴネック","シオカゼラプトル","タイドシェル",
 "ユキキバ","コオリトプス","フブキモス","ツララザウルス",
 "ヨゾラプテル","ヒカリノツノ","ホシクジラ","ウリノカミ"};
constexpr const char* facts[]={"こはくを あつめて すをつくる","せなかの はで きせつをしらせる","つので きのみを おとす","あめのひに かさが ひらく",
 "うみのうえで ねむれる","くびの サンゴに さかながすむ","しっぽで かぜを よむ","こうらに なみの おとをためる",
 "こおりを きばで けずる","つので ゆきに みちをつくる","ながいはなで ゆきをとばす","ひれで オーロラを よぶ",
 "つきのない よるに ひかる","つのが ほしの ほうをさす","そらの うみを およぐ","さいしょの たねを まいた"};
enum Page {Story,Camp,Map,Dig,Fit,Hatch,Park,Run,Hall,Shop,Light,Ending};
struct Game final:Scene {
    Page page=Story;
    int t=0,line=0,menu=0,site=0,id=0,tool=0,cell=0,pick=-1,slot=0,active=0;
    int damage=0,moves=0,bursts=0,flash=0,age=0,coins=0,upgrade=0,pet=0;
    int jump=0,hits=0,food=0;
    unsigned seed=7123;
    int light=0,moon[16]{};
    int level[16]{},quality[16]{},visits[16]{};
    int rock[48]{},hidden[48]{},piece[6]{};
    string msg;
    int random(int n){seed=1664525u*seed+1013904223u;return (seed>>8)%n;}
    int count(int a=0,int n=16) const{
        int v=0;for(int i=a;i<a+n;i++)v+=level[i]>0;return v;
    }
    int found() const{
        int n=0;for(int i=0;i<48;i++)n+=hidden[i]&&!rock[i];return n;
    }
    int near(int i,int j) const{return std::abs(i%8-j%8)+std::abs(i/8-j/8);}
    int signal(int i) const{
        int n=0;for(int j=0;j<48;j++)if(hidden[j]&&rock[j]&&near(i,j)<=1)n++;return n;
    }
    int intact() const{return std::max(10,100-10*damage);}
    int cost() const{return 60+upgrade*90;}
    int admission() const{
        int n=0;for(int i=0;i<16;i++)if(level[i])n+=1+2*moon[i]+level[i]/3+(quality[i]==100);
        return n;
    }
    int reward() const{return intact()/5+site*4+std::max(0,16-moves/3)+admission();}
    bool solved() const{
        for(int i=0;i<6;i++)if(piece[i]!=i)return false;
        return true;
    }
    void say(string s){msg=s;flash=106;}
    void save(Console& c) const{
        std::ostringstream o;
        o<<seed<<' '<<coins<<' '<<upgrade<<' '<<active<<' '<<id<<' '<<damage<<' '<<moves<<' '<<bursts;
        auto put=[&](auto& arr){for(int x:arr)o<<' '<<x;};
        put(moon);put(level);put(quality);put(visits);put(rock);put(hidden);put(piece);
        c.saveData(key,o.str());
    }
    void enter(Console& c) override{
        std::istringstream in(c.loadData(key));
        Game v;
        if(!(in>>v.seed>>v.coins>>v.upgrade>>v.active>>v.id>>v.damage>>v.moves>>v.bursts))return;
        if(v.id<0||v.id>15||v.active<0||v.active>2||v.upgrade<0||v.upgrade>3||
           v.damage<0||v.damage>99||v.moves<0||v.moves>9999||v.bursts<0||v.bursts>6||v.coins<0||v.coins>999999)return;
        auto get=[&](auto& arr,int hi){for(int& x:arr)if(!(in>>x)||x<0||x>hi)return false;return true;};
        if(!get(v.moon,1)||!get(v.level,6)||!get(v.quality,100)||!get(v.visits,9999)||!get(v.rock,5)||!get(v.hidden,1)||!get(v.piece,5))return;
        if(v.active){
            int n=0,mask=0;for(int h:v.hidden)n+=h;for(int j:v.piece)mask|=1<<j;
            if(n!=6||mask!=63||(v.found()==6)!=(v.active==2))return;
        }
        v.page=Camp;v.site=v.id/4;*this=v;
    }
    void expedition(){
        int start=count()?random(4):0;
        for(int j=0;j<4;j++){
            id=4*site+(start+j)%4;
            if(!level[id])break;
        }
        damage=moves=tool=0;bursts=3+upgrade;cell=19;
        for(int i=0;i<48;i++){rock[i]=2+random(2+site/2)+site/3;hidden[i]=0;}
        for(int j=0;j<6;j++){
            int i=j?random(48):cell;
            while(hidden[i])i=random(48);
            hidden[i]=1;piece[j]=j;
        }
        rock[cell]=1;
        for(int j=5;j>0;j--)std::swap(piece[j],piece[random(j)]);
        if(solved())std::swap(piece[0],piece[5]);
        active=1;
    }
    void excavate(Console& c){
        if(tool==2&&!bursts){say("ドリルは から！ Bで もちかえ");return;}
        int before=damage,n=found();
        bool touched=false;
        for(int i=0;i<48;i++){
            int power=tool==0?(i==cell):tool==1?(near(i,cell)<=1?1+(i==cell):0):2*(i/8==cell/8);
            if(!power||!rock[i])continue;
            touched=true;
            if(hidden[i]&&rock[i]==1&&tool)damage++;
            rock[i]=std::max(0,rock[i]-power);
        }
        if(!touched){say("ほかの ばしょを ほろう");return;}
        if(tool==2)--bursts;
        ++moves;
        if(damage!=before){say("ヒビが はいった！ ★は ブラシで");c.audio().play(sfx::buzz());}
        else if(found()>n){say("かせき はっけん！");c.audio().play(sfx::loadDone());}
        else c.audio().play(sfx::step());
        if(found()==6){page=Fit;active=2;slot=0;pick=-1;flash=0;}
        save(c);
    }
    void revive(Console& c){
        int prize=reward();
        coins=std::min(999999,coins+prize);
        quality[id]=std::max(quality[id],intact());
        moon[id]=light;level[id]=std::min(6,level[id]+(light?1:2));visits[id]=std::min(9999,visits[id]+1);
        active=0;age=0;page=Hatch;pet=id;flash=0;
        msg="+"+to_string(prize)+" G";save(c);c.audio().play(sfx::bootChime());
    }
    int hurdle() const{return 54+(68-age%88)*(3+(age/88)%2);}
    int height() const{return jump*(42-jump)/8;}
    int favorite() const{return (pet+level[pet])%3;}
    void update(Console& c) override{
        t=(t+1)%36000;if(flash)--flash;
        auto& in=c.input();
        int x=in.repeat(kRight)-in.repeat(kLeft),y=in.repeat(kDown)-in.repeat(kUp);
        bool a=in.pressed(kA),b=in.pressed(kB),st=in.pressed(kStart);
        if(page==Story){
            if(st||(a&&++line==3)){page=Camp;save(c);}
            return;
        }
        if(page==Light){
            if(x||y)light=1-light;
            if(a)revive(c);
            return;
        }
        if(page==Ending){
            if(a||b)page=Camp;
            return;
        }
        if(page==Hatch){
            if(++age==70)c.audio().play(sfx::uriboCry());
            if((a||b)&&age>85){page=count()==16&&visits[id]==1?Ending:b?Camp:Park;food=0;}
            return;
        }
        if(page==Run){
            if(b){page=Park;return;}
            if(jump)--jump;
            if(a&&!jump)jump=42;
            if(age%88==68){
                if(height()>=26){hits++;c.audio().play(sfx::confirm());}else c.audio().play(sfx::buzz());
            }
            if(++age==440){
                page=Park;
                if(hits>=3){level[pet]=std::min(6,level[pet]+1);coins=std::min(999999,coins+hits*2);save(c);say("せいこう！ +"+to_string(hits*2)+" G");}
                else say("もういちど！ 3かい とぼう");
            }
            return;
        }
        if(page==Camp){
            if(b){
                int i=0;for(auto& cart:c.cartridges()){if(cart->title()==title)break;i++;}
                c.goToMenu(i);return;
            }
            menu=(menu+y+4)%4;
            if(a){
                flash=0;c.audio().play(sfx::confirm());
                if(menu==0){page=active==2?(solved()?Light:Fit):active?Dig:Map;pick=-1;}
                if(menu==1)page=Hall;
                if(menu==2){
                    if(!count()){say("まずは かせきを ほりに いこう");return;}
                    while(!level[pet])pet=(pet+1)%16;
                    food=0;page=Park;
                }
                if(menu==3)page=Shop;
            }
            return;
        }
        if(page==Dig){
            if(st){page=Camp;flash=0;return;}
            cell=((cell/8+y+6)%6)*8+(cell%8+x+8)%8;
            if(b){tool=(tool+1)%3;flash=0;}
            if(a)excavate(c);
            return;
        }
        if(page==Fit){
            if(st){page=Camp;return;}
            if(b){pick=-1;return;}
            slot=((slot/3+y+2)%2)*3+(slot%3+x+3)%3;
            if(a){
                if(pick<0)pick=slot;
                else{
                    std::swap(piece[pick],piece[slot]);pick=-1;
                    if(solved()){page=Light;light=0;c.audio().play(sfx::loadDone());}
                    else {save(c);c.audio().play(sfx::confirm());}
                }
            }
            return;
        }
        if(b){page=Camp;flash=0;return;}
        if(page==Map){
            site=(site+x+4)%4;
            if(a){
                if(count()<site*3){say("あと "+to_string(site*3-count())+"しゅるい ふくげんしよう");return;}
                seed+=t;expedition();page=Dig;flash=0;save(c);
            }
        }else if(page==Hall){
            pet=(pet+x+y*4+16)%16;
            if(a&&level[pet]){page=Park;food=0;}
        }else if(page==Shop&&a&&upgrade<3){
            if(coins<cost()){say("あと "+to_string(cost()-coins)+" G");return;}
            coins-=cost();upgrade++;save(c);say("つぎの はっくつから ドリル +1");c.audio().play(sfx::loadDone());
        }else if(page==Park){
            if(x){do pet=(pet+x+16)%16;while(!level[pet]);flash=0;}
            food=(food+y+3)%3;
            if(st){age=hits=jump=0;page=Run;flash=0;}
            else if(a){
                if(level[pet]>=6)say("おとなだよ！ STARTで さんぽ");
                else if(food!=favorite())say("それは にがて みたい…");
                else if(coins<6)say("さんぽで おかねを あつめよう");
                else {coins-=6;level[pet]++;save(c);say("おいしい！ Lv."+to_string(level[pet]));c.audio().play(sfx::uriboCry());}
            }
        }
    }
    void draw(Console&,Screen&) override;
};
}
