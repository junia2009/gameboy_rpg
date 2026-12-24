#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "dohyo.h"
#include <sstream>

namespace uri::party {
namespace {
using std::to_string;
constexpr auto title="うりぼうパーティ";
constexpr auto key="party.records.v1";
enum Page {Menu,Guide,Play,Pause,Finish,Result};
struct Party final:Scene {
    Round g;
    Random rng;
    Page page=Menu;
    int selected=River,t=0,stage=0,total=0,order[Count]{},best[Count+1]{},timer=0;
    // Append new slots after the eight original records.
    // Only update active slots, leaving retired records untouched.
    static constexpr int slot[Count+1]={8,9,10,11,12,7,0,4,6};
    int saved[13]{};
    bool cup=false,record=false;
    void enter(Console& c) override {
        std::istringstream data(c.loadData(key));
        for(int i=0;i<13;i++) {
            int n;
            if(!(data>>n) || n<0 || n>(i==6?300:100)) break;
            saved[i]=n;
        }
        for(int i=0;i<=Count;i++) best[i]=saved[slot[i]];
    }
    void begin() {
        g.begin(Game(cup?order[stage]:selected),rng);
        page=Guide;
    }
    void start() {
        stage=total=0;
        if(cup) rng.draw(order);
        begin();
    }
    void finish(Console& c) {
        page=Finish;timer=40;
        total+=g.score;
        record=g.score>best[g.game];
        best[g.game]=std::max(best[g.game],g.score);
        if(cup && stage==2) {
            record=total>best[Count];
            best[Count]=std::max(best[Count],total);
        }
        std::string data;
        for(int i=0;i<=Count;i++) saved[slot[i]]=best[i];
        for(int n:saved) data+=to_string(n)+" ";
        c.saveData(key,data);
        c.audio().play(record?sfx::loadDone():sfx::confirm());
    }
    void update(Console& c) override {
        auto& in=c.input();
        auto& a=c.audio();
        if(page!=Pause) t=(t+1)%60000;
        bool ok=in.pressed(kA)||in.pressed(kStart);
        if(page==Menu) {
            rng.pick(2);
            if(in.pressed(kB)) {c.goToMenu();return;}
            if(in.pressed(kUp|kDown) || in.pressed(kSelect)) {
                cup=!cup;a.play(sfx::cursor());
            }
            if(!cup && in.repeat(kLeft|kRight)) {
                selected=(selected+(in.held(kLeft)?Count-1:1))%Count;
                a.play(sfx::cursor());
            }
            if(ok) {start();a.play(sfx::confirm());}
        } else if(page==Guide) {
            if(in.pressed(kB)) page=Menu;
            else if(ok) {page=Play;timer=36;a.play(sfx::confirm());}
        } else if(page==Pause) {
            if(in.pressed(kB)) page=Menu;
            else if(ok) page=Play;
        } else if(page==Play) {
            if(in.pressed(kStart)) {page=Pause;return;}
            if(timer) {
                if(!--timer) a.play(sfx::confirm());
                return;
            }
            g.tick(in);
            switch(g.effect) {
                case Hit:a.play(g.game==Sumo || g.impact==14?sfx::uriboCry():sfx::step());break;
                case Rush:a.play(sfx::cursor());break;
                case Collect:a.play(sfx::confirm());break;
                case Splash:a.play(sfx::uriboCry());break;
                case Warning:a.play(sfx::cancel());break;
                default:break;
            }
            if(g.done) finish(c);
        } else if(page==Finish) {
            g.animate();
            if(!--timer) page=Result;
        } else if(in.pressed(kB)) page=Menu;
        else if(ok) {
            if(cup && stage<2) {++stage;begin();}
            else start();
            a.play(sfx::confirm());
        }
    }
    void menu(Screen& s) const {
        sea(s,t);
        for(int i=0;i<12;i++) {
            int x=i*21,y=7+int(10*std::sin(i*.29));
            for(int h=0;h<14;h++) s.hline(x+h/2,y+h,16-h,hues[i%4]);
            s.hline(x-3,y,21,white);
        }
        mid(s,37,"うりぼう",white,3);
        mid(s,66,"パーティ",gold,3);
        disc(s,120,148,99,ink,22);disc(s,120,144,97,wood,22);
        disc(s,120,138,98,white,22);disc(s,120,138,94,hex(0xffba59),19);
        for(int i:{1,2,0}) {
            int x=i==1?59:i==2?179:120;
            disc(s,x,144,i?20:26,wood,5);
            boar(s,x,i?124:118,i,i?2:3);
        }
        for(int i=0;i<7;i++) star(s,18+34*i,94+(i*23+t/2)%62,hues[i%4]);
        s.roundRect(9,170,222,91,ink,white);
        mid(s,178,cup?"↑  チャレンジ  ↓":"↑  フリー  ↓",mint);
        if(cup) mid(s,199,"3しゅ たいかい",gold,2);
        else {
            mid(s,199,names[selected],white,2);
            mid(s,200,"<",gold,2,26);mid(s,200,">",gold,2,214);
        }
        mid(s,224,"BEST  "+to_string(best[cup?Count:selected])+(cup?" / 300":" / 100"),gold);
        if(!cup) for(int i=0;i<Count;i++) disc(s,120+(2*i-Count+1)*9,246,i==selected?5:3,i==selected?gold:best[i]==100?mint:blue);
        else mid(s,242,"8しゅから ランダムに 3つ！");
        mid(s,270,"A あそぶ    B ホーム");
    }
    void draw(Console&,Screen& s) override {
        if(page==Menu) {menu(s);return;}
        bool sumo=g.game==Sumo;
        if(sumo) {
            sumoDraw(s,g.bout,t,timer && page==Play);
            if(page==Play || page==Finish) return;
        } else {
        arena(s,g,t);
        s.fillRect(0,0,240,26,ink);
        mid(s,9,to_string((g.limit()-g.frame+59)/60)+"s",white,1,23);
        mid(s,9,names[g.game],gold);
        mid(s,9,to_string(g.score)+" PT",mint,1,209);
        s.fillRect(0,26,240*(g.limit()-g.frame)/g.limit(),3,gold);
        s.fillRect(0,251,240,37,ink);
        mid(s,257,g.battle()?"A とっしん   B はじく":"A ダッシュ   B ブレーキ",white);
        if(g.battle() && !g.b[0].out) {
            mid(s,273,g.b[0].cool?"A ...":"A OK",gold,1,74);
            mid(s,273,g.guardWait?"B ...":"B OK",mint,1,166);
        } else mid(s,273,g.b[0].out?"おちた！":g.b[0].cool?"チャージ...":"ダッシュ OK!",mint);
        if(page==Play) {

            if(g.b[0].cool) s.fillRect(75,285,3*(Round::recovery-g.b[0].cool),2,gold);
            if(timer) mid(s,108,"READY",gold,3);
            else if(g.frame<18) mid(s,52,"GO!",gold,2);
            return;
        }
        if(page==Finish) {mid(s,105,survival(g.game)?g.outcome():g.score==100?"PERFECT!":"FINISH!",gold,3);return;}
        }
        s.blendRect(0,0,240,288,ink,7);
        s.roundRect(7,61,226,165,ink,white);
        if(page==Guide) {
            mid(s,74,cup?"ROUND  "+to_string(stage+1)+" / 3":"FREE PLAY",mint);
            mid(s,95,names[g.game],gold,2);
            mid(s,125,tips[g.game]);
            mid(s,142,hints[g.game]);
            if(survival(g.game)) mid(s,154,"ぜんいん おとすか さいごまで のこれ",gold);
            mid(s,168,sumo?"← → すりあし   A はりて":"じゅうじキー で うごく",mint);
            mid(s,179,sumo?"A ながおし より   B ガード・なげ":g.battle()?"A とっしん   B はじく":"A ダッシュ   B ブレーキ",mint);
            mid(s,205,"A スタート   B もどる",gold);
        } else if(page==Pause) {
            mid(s,89,"PAUSE",gold,2);
            mid(s,131,tips[g.game]);
            mid(s,165,"START つづける");
            mid(s,192,"B メニューへ",mint);
        } else {
            bool last=cup && stage==2;
            mid(s,75,record?"★ NEW BEST ★":names[g.game],gold);
            mid(s,98,to_string(last?total:g.score)+" PT",white,3);
            int n=last?total/3:g.score;
            for(int i=0;i<3;i++) mid(s,134,"★",n>=(i+1)*30?gold:blue,2,95+i*25);
            if(survival(g.game)) mid(s,86,g.outcome(),g.b[0].out?pink:mint);
            if(cup) mid(s,161,"ROUND "+to_string(stage+1)+"  +"+to_string(g.score)+"    TOTAL "+to_string(total),mint);
            else mid(s,161,"BEST  "+to_string(best[g.game]),mint);
            mid(s,184,cup && !last?"A つぎの しゅもく":"A もういちど",gold);
            mid(s,204,"B メニューへ");
        }
    }
};
struct Cart final:Cartridge {
    std::string_view title() const override {return party::title;}
    std::string_view description() const override {return "ひとりで 8しゅもく！\nA:きどう";}
    const Sprite& label() const override {
        static const Sprite art=[]{
            Sprite img{26,13,std::vector<Color>(338,blue)};
            auto p=pig(0);
            for(int y=0;y<13;y++) for(int x=0;x<26;x++) {
                Color c=x>=4&&x<23?p.at(x-4,y+1):kClear;
                img.px[y*26+x]=c!=kClear?c:(x+y)%6==0?gold:blue;
            }
            return img;
        }();
        return art;
    }
    std::unique_ptr<Scene> boot() override {return std::make_unique<Party>();}
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(70,"party",make);
}
}
