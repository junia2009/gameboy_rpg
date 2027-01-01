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
enum Page {Story,Camp,Map,Dig,Fit,Hatch,Park,Run,Hall,Shop,Light,Ending,Guide,Dusk,Unearthed,Letter};
struct Game final:Scene {
    // Run the opening as an isolated session; the live dig stays in memory.
    std::shared_ptr<Game> preview;
    bool practice=false;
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
    int sun=0,day=1,pings=2,reveal=0,impact=0,strike=0,lastTool=0,lesson=0,book=0;
    int daylight() const{return 20-id/4;}
    int missing(int axis,int n) const{
        int v=0;
        for(int i=0;i<48;i++)if(hidden[i]&&rock[i]&&(axis?i/8:i%8)==n)++v;
        return v;
    }
    int left(int group) const{
        int n=0;
        for(int i=0;i<48;i++)if(hidden[i]==group&&rock[i])++n;
        return n;
    }
    int found() const{
        int n=0;for(int j=1;j<=6;j++)n+=!left(j);return n;
    }
    int near(int i,int j) const{return std::abs(i%8-j%8)+std::abs(i/8-j/8);}
    bool covers(int i,int center,int mode) const{
        if(mode==0)return i==center||(hidden[center]&&rock[center]==1&&hidden[i]==hidden[center]&&rock[i]==1);
        if(mode==1)return near(i,center)<=1;
        return i/8==center/8;
    }
    // Mark two exposed mineral seams per site. Mined seams stay empty in the save.
    bool seam(int i) const{
        if(!count()||hidden[i]||!rock[i])return false;
        int n=0;
        for(int k=0;k<i;k++)n+=!hidden[k];
        return n==5+id%6||n==24+id%5;
    }
    const char* mineral() const{
        constexpr const char* labels[]={"こはく  +8 G","かい  たんち +1","こおり  ドリル +1","ほし  ひる +4"};
        return labels[id/4];
    }
    int risk() const{
        int n=0;for(int i=0;i<48;i++)if(tool&&hidden[i]&&rock[i]==1&&covers(i,cell,tool))++n;
        return n;
    }
    int bonus() const{return day==1?15+sun:0;}
    int intact() const{return std::max(10,100-10*damage);}
    int cost() const{return 60+upgrade*90;}
    int admission() const{
        int n=0;for(int i=0;i<16;i++)if(level[i])n+=1+2*moon[i]+level[i]/3+(quality[i]==100);
        return n;
    }
    int reward() const{return intact()/5+site*4+bonus()+admission();}
    bool solved() const{
        for(int i=0;i<6;i++)if(piece[i]!=i)return false;
        return true;
    }
    void say(string s){msg=s;flash=106;}
    void save(Console& c) const{
        if(practice)return;
        std::ostringstream o;
        o<<seed<<' '<<coins<<' '<<upgrade<<' '<<active<<' '<<id<<' '<<damage<<' '<<moves<<' '<<bursts;
        auto put=[&](auto& arr){for(int x:arr)o<<' '<<x;};
        put(moon);put(level);put(quality);put(visits);put(rock);put(hidden);put(piece);
        o<<" DIG2 "<<day<<' '<<sun<<' '<<pings<<' '<<cell<<' '<<tool<<' '<<lesson;
        c.saveData(key,o.str());
    }
    void enter(Console& c) override{
        std::istringstream in(c.loadData(key));
        Game v;
        if(!(in>>v.seed>>v.coins>>v.upgrade>>v.active>>v.id>>v.damage>>v.moves>>v.bursts))return;
        if(v.id<0||v.id>15||v.active<0||v.active>2||v.upgrade<0||v.upgrade>3||
           v.damage<0||v.damage>99||v.moves<0||v.moves>9999||v.bursts<0||v.bursts>8||v.coins<0||v.coins>999999)return;
        auto get=[&](auto& arr,int hi){for(int& x:arr)if(!(in>>x)||x<0||x>hi)return false;return true;};
        if(!get(v.moon,1)||!get(v.level,6)||!get(v.quality,100)||!get(v.visits,9999)||!get(v.rock,5)||!get(v.hidden,6)||!get(v.piece,5))return;
        string tag;
        if(in>>tag){
            if(tag!="DIG2"||!(in>>v.day>>v.sun>>v.pings>>v.cell>>v.tool>>v.lesson)||
              v.day<1||v.day>9999||v.sun<0||v.sun>20||v.pings<0||v.pings>4||
              v.cell<0||v.cell>=48||v.tool<0||v.tool>2||v.lesson<0||v.lesson>3)return;
        }else{
            int n=0;for(int& h:v.hidden)if(h)h=++n;
            v.sun=v.daylight();v.tool=1;
        }
        if(v.lesson&&(v.rock[19]!=(v.lesson==1?2:v.lesson==2?1:0)||v.cell!=19))v.lesson=0;
        if(v.active){
            int n=0,mask=0;for(int h:v.hidden)if(h)n|=1<<h;for(int j:v.piece)mask|=1<<j;
            if(n!=126||mask!=63||(v.found()==6)!=(v.active==2))return;
        }
        v.page=Camp;v.site=v.id/4;*this=v;
    }
    void expedition(){
        int start=count()?random(4):0;
        for(int j=0;j<4;j++){
            id=4*site+(start+j)%4;
            if(!level[id])break;
        }
        bool first=!count();
        damage=moves=0;bursts=3+upgrade;cell=19;tool=1;
        day=1;sun=daylight();pings=2;lesson=first?1:0;reveal=impact=0;
        for(int i=0;i<48;i++){
            rock[i]=2+random(2+site/2);
            hidden[i]=0;
        }
        // Each fragment spans adjacent cells. The first pair teaches the two actions.
        hidden[19]=hidden[20]=1;rock[19]=rock[20]=2;
        if(!first)hidden[19]=hidden[20]=0;
        for(int j=first?2:1;j<=6;j++){
            int startAt=random(48),step=random(4);
            bool placed=false;
            for(int n=0;n<48&&!placed;n++){
                int i=(startAt+n)%48;
                if(hidden[i]||(first&&near(i,19)<=1))continue;
                constexpr int dir[]={1,-1,8,-8};
                for(int k=0;k<4;k++){
                    int u=i+dir[(step+k)%4];
                    if(u<0||u>=48||near(i,u)!=1||hidden[u]||(first&&near(u,19)<=1))continue;
                    hidden[i]=hidden[u]=j;placed=true;
                    if(site>=1&&j<=site+1)for(int d:dir){
                        int q=u+d;
                        if(q>=0&&q<48&&!hidden[q]&&near(u,q)==1){hidden[q]=j;break;}
                    }
                    break;
                }
            }
        }
        for(int j=0;j<6;j++)piece[j]=j;
        for(int j=5;j>0;j--)std::swap(piece[j],piece[random(j)]);
        if(solved())std::swap(piece[0],piece[5]);
        active=1;
    }
    void excavate(Console& c){
        if(tool&&!sun){page=Dusk;return;}
        if(tool==2&&!bursts){say("ドリルは から！ Bで もちかえ");return;}
        if(!tool&&rock[cell]>1){say("かたい！ Bで ハンマーに かえよう");return;}
        int before=damage,n=found(),gems=0;
        bool touched=false;
        // Use the original layer depths throughout a single swing.
        bool hit[48]{};
        for(int i=0;i<48;i++)hit[i]=rock[i]&&covers(i,cell,tool);
        for(int i=0;i<48;i++)if(hit[i]){
            touched=true;
            if(hidden[i]&&rock[i]==1&&tool)damage++;
            if(rock[i]==1&&seam(i))++gems;
            --rock[i];
        }
        if(!touched){say("ほかの ばしょを ほろう");return;}
        if(tool==2)--bursts;
        if(tool)--sun;
        if(gems){
            switch(id/4){
            case 0:coins=std::min(999999,coins+8*gems);break;
            case 1:pings+=gems;break;
            case 2:bursts+=gems;break;
            case 3:sun=std::min(daylight(),sun+4*gems);break;
            }
        }
        strike=cell;lastTool=tool;impact=13;
        ++moves;
        if(lesson==1){lesson=2;tool=0;}
        else if(lesson==2){lesson=3;tool=1;}
        if(damage!=before){say("ヒビが はいった！ ★は ブラシで");c.audio().play(sfx::buzz());}
        else if(gems){say(mineral());c.audio().play(sfx::loadDone());}
        else if(found()>n){
            say("ほねを とりだした！  "+to_string(found())+" / 6");
            c.audio().play(sfx::loadDone());
        }else c.audio().play(sfx::step());
        if(found()==6){page=Unearthed;active=2;slot=0;pick=-1;flash=0;}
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
        if(page==Dig){if(impact)--impact;if(reveal)--reveal;}
        auto& in=c.input();
        int x=in.repeat(kRight)-in.repeat(kLeft),y=in.repeat(kDown)-in.repeat(kUp);
        bool a=in.pressed(kA),b=in.pressed(kB),st=in.pressed(kStart);
        if(preview){
            if(st||(preview->page==Letter&&(a||b)))preview.reset();
            else preview->update(c);
            return;
        }
        if(page==Story){
            if(st){page=Camp;save(c);}
            else if(a&&++line==4){expedition();page=Dig;save(c);}
            return;
        }
        if(page==Guide){
            if(b||in.pressed(kSelect))page=Dig;
            else if(a||x){book=(book+(x<0?2:1))%3;if(a&&!book)page=Dig;}
            return;
        }
        if(page==Dusk){
            if(b)page=Dig;
            else if(a){day++;sun=daylight();bursts=3+upgrade;pings=2;page=Dig;save(c);}
            return;
        }
        if(page==Unearthed){if(a)page=Fit;return;}
        if(page==Letter){if(a||b){page=b?Camp:Park;if(count()%3==0)site=count()/3;}return;}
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
            if((a||b)&&age>85){int n=count();
                page=visits[id]==1&&n==16?Ending:visits[id]==1&&(n==1||n==3||n==6||n==9)?Letter:b?Camp:Park;
                food=0;}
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
            if(in.pressed(kSelect)&&!practice){
                preview=std::make_shared<Game>();preview->practice=true;flash=0;return;
            }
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
            if(st){page=Camp;flash=0;save(c);return;}
            if(in.pressed(kSelect)){page=Guide;book=0;return;}
            if(lesson==3){
                if(a||b){lesson=0;flash=0;save(c);}
                return;
            }
            if(lesson){if(a)excavate(c);return;}
            if(in.pressed(kL)||in.pressed(kR)){
                if(pings&&!reveal){--pings;reveal=155;save(c);c.audio().play(sfx::confirm());}
                else if(!reveal)say("きょうの たんちは おわり");
                return;
            }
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
