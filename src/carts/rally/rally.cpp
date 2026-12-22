#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "court.h"
#include <sstream>

namespace uri::rally {
namespace {
constexpr const char* modes[]={"RALLY","QUICK MATCH","ARCADE","TARGET","TRAINING"};
constexpr const char* desc[]={"なんかい つづくかな？","すきな あいてと 5てん せんしゅ","6にん ぬきに ちょうせん","10きゅうで まとを ねらえ","まんなかに かえってくるよ"};
constexpr const char* shots[]={"TOPSPIN","SLICE","LOB","POWER","SMASH"};
constexpr auto key="rally.records";
const Song theme{142,true,{
    "@1 v6 q5 o5 l8 e r g a b4 a g | e g r b >d4 <b4 | a r e g a4 b g | d e g e d4 r4",
    "@5 v8 q6 o2 l8 e e r b e4 g a | c c r g c4 d e | a a r e a4 e g | d4 a4 b4 g4"}};
struct Records {
    int best[Modes]{};
    void load(const std::string& data) {
        std::istringstream s(data);
        for(int& n:best) { int value; if(!(s>>value) || value<0 || value>999999) break; n=value; }
    }
    void save(Console& c,Mode m,int value) {
        if(value<=best[m]) return;
        best[m]=value;
        std::string out;
        for(int n:best) out+=std::to_string(n)+" ";
        c.saveData(key,out);
    }
};
class Play final : public Scene {
public:
    Match g;
    Mode mode=Rally;
    int opponent=0,t=0;
    bool title=true,paused=false,help=false;
    Records records;
    void enter(Console& c) override {
        records.load(c.loadData(key));
        c.audio().playMusic(&theme);
    }
    void start(Console& c,int who) {
        title=paused=help=false;
        g=Match{};
        g.mode=mode;
        g.rival=who;
        c.audio().stopMusic();
        c.audio().play(sfx::confirm());
    }
    void update(Console& c) override {
        auto& in=c.input();
        if(!paused && !help) t=(t+1)%60000;
        if(help) {
            if(in.pressed(kB|kA|kSelect|kStart)) help=false;
            return;
        }
        if(in.pressed(kSelect)) { help=true; return; }
        if(title) {
            if(in.pressed(kB)) { c.goToMenu(); return; }
            if(in.pressed(kLeft|kRight)) {
                mode=Mode((mode+(in.pressed(kLeft)?Modes-1:1))%Modes);
                c.audio().play(sfx::cursor());
            }
            if(mode==Quick && in.pressed(kUp|kDown)) {
                opponent=(opponent+(in.pressed(kUp)?5:1))%6;
                c.audio().play(sfx::cursor());
            }
            if(in.pressed(kA|kStart)) start(c,mode==Quick?opponent:0);
            return;
        }
        if(g.over && !g.wait) {
            if(in.pressed(kA|kStart)) start(c,mode==Arcade && g.win?(g.rival+1)%6:g.rival);
            else if(in.pressed(kB)) { title=true; c.audio().playMusic(&theme); }
            return;
        }
        if(in.pressed(kStart)) { paused=!paused; return; }
        if(paused) {
            if(in.pressed(kB)) { paused=false; title=true; c.audio().playMusic(&theme); }
            return;
        }
        Event event=g.tick(in);
        auto& sound=c.audio();
        if(event==Perfect || event==Contact) {
            bool clean=event==Perfect;
            float freq=clean?890.f:g.shot.kind==Slice?340.f:g.shot.incoming?440.f:620.f;
            sound.play({{0,{0,freq,110,.085f,.37f,Wave::Pulse25}},
                        {0,{2,1800,180,.06f,.15f,Wave::Noise}}});
            if(clean) sound.play({{2,{1,1070,1770,.13f,.22f,Wave::Pulse12}}});
            if(g.friendly()) records.save(c,mode,g.longest);
        } else if(event==Bounce) sound.play({{0,{1,270,110,.065f,.23f,Wave::Triangle}}});
        else if(event==Leap) sound.play({{0,{2,1000,150,.16f,.1f,Wave::Noise}}});
        else if(event==Point || event==Miss) {
            sound.play(event==Point?sfx::loadDone():sfx::buzz());
            if(mode==Target || mode==Quick) records.save(c,mode,g.score);
            if(mode==Arcade && g.win) records.save(c,mode,g.rival+1);
        }
    }
    void draw(Console&,Screen& s) override {
        char b[96];
        if(title) {
            court(s,t,mode);
            s.blendRect(0,0,240,288,ink,8);
            for(int j=0;j<4;++j)
                line(s,8,110+j*5,171,102+j*5,j%2?mint:lime,2);
            center(s,22,"RALLY",white,4);
            center(s,57,"RUSH",lime,5);
            int h=106+int(5*std::sin(t*.068));
            line(s,123,h+19,192,h,mint,5);
            line(s,142,h+15,192,h,white,3);
            oval(s,194,h,21,21,ink); oval(s,194,h,18,18,lime);
            for(int j=-15;j<=15;++j) {
                int u=194+int(6*std::sin(j*.15+t*.08));
                s.hline(u,j+h,3,white);
            }
            s.roundRect(9,133,222,144,ink,mint);
            std::snprintf(b,sizeof b,"← %s →",modes[mode]);
            center(s,146,b,lime,Screen::textWidth(b)>106?1:2);
            center(s,173,desc[mode],white);
            if(mode==Quick) std::snprintf(b,sizeof b,"↑ ↓ CPU  %s   BEST %d",team[opponent].name,records.best[mode]);
            else std::snprintf(b,sizeof b,"BEST  %d%s",records.best[mode],mode==Arcade?" / 6":mode==Target?" / 10":"");
            center(s,195,b,mint);
            center(s,222,"A  PLAY",white,2);
            center(s,254,"SELECT あそびかた   B もどる",sky);
        } else {
            action(s,g,t);
            s.fillRect(0,0,240,24,ink);
            if(g.friendly()) std::snprintf(b,sizeof b,"%s  %03d    BEST %03d",modes[mode],g.streak,records.best[mode]);
            else if(mode==Target) std::snprintf(b,sizeof b,"HITS %02d   BALL %02d / 10",g.score,std::min(10,g.round+!g.wait));
            else std::snprintf(b,sizeof b,"YOU  %d   -   %d  %s  %d/6",g.score,g.against,team[g.rival].name,g.rival+1);
            center(s,8,b,white);
            if(g.serving) s.roundRect(25,37,190,21,ink,lime);
            if(g.serving) center(s,44,mode==Target?"やじるし + A で ねらう":"A / B で サーブ",lime);
            else if(g.wait) center(s,43,g.friendly()?"RALLY END":g.lastWon?"NICE!":"MISS",g.lastWon?lime:white,2);
            else if(!g.shot.incoming && g.shot.age<21) center(s,40,g.just?"JUST!":shots[g.shot.kind],g.just?lime:white,2);
            else if(g.incoming()) {
                float gap=g.me.y-g.ball.y;
                if(gap<30 && gap>=-18) center(s,41,g.ball.z>28?"SMASH!":"HIT!",lime,2);
                else if(gap>30 && gap<63) center(s,41,"READY",white);
                if(gap<63 && gap>=-18) {
                    int x=X(g.me.x,g.me.y),y=Y(g.me.y);
                    Color c=std::abs(g.ball.x-g.me.x)<27?lime:pink;
                    int w=std::max(5,int(gap*.55f));
                    s.hline(x-w-6,y+2,6,c);
                    s.hline(x+w,y+2,6,c);
                }
            }
            s.fillRect(0,260,240,28,ink);
            center(s,264,mode==Target?"← → コース  ↓ みじかく":g.serving?"A ながおしで かんたん ラリー":g.charge>=22?"POWER READY":g.cool?"L かいふくちゅう":"A スピン B スライス L ダイブ",mint);
            center(s,277,"START ポーズ   SELECT ヘルプ",sky);
            if(paused || (g.over && !g.wait)) {
                s.blendRect(0,24,240,236,ink,9);
                s.roundRect(12,78,216,132,ink,mint);
                center(s,90,paused?"PAUSE":mode==Arcade && g.rival==5 && g.win?"CHAMPION":mode==Target?"RESULT":g.win?"YOU WIN":"YOU LOSE",lime,2);
                std::snprintf(b,sizeof b,"SCORE %d-%d   JUST %d",g.score,g.against,g.stars);
                center(s,122,b);
                center(s,151,paused?"START つづける":mode==Arcade && g.win && g.rival<5?"A つぎの あいてへ":"A もういちど",mint);
                center(s,177,"B タイトル");
            }
        }
        if(help) {
            s.roundRect(6,22,228,245,ink,lime);
            center(s,36,"HOW TO",lime,2);
            const char* labels[]={"じゅうじキー  いどう / コース","A スピン    B スライス","A + B   ロブ","R ためて A で きょうだ","L  ダイビング","↓ みじかく   ↑ ふかく","あおい わ は バウンドの ばしょ","HIT! で おすと ジャスト","たかい たまは スマッシュ","まずは A を おしたまま！"};
            for(int j=0;j<10;++j) center(s,68+j*16,labels[j],j%2?mint:white);
            center(s,241,"B もどる",lime);
        }
    }
};
class Cart final : public Cartridge {
    std::string_view title() const override { return "RALLY RUSH"; }
    std::string_view description() const override { return "テニスで しょうぶ！\nA:きどう"; }
    const Sprite& label() const override {
        static const Sprite art=Sprite::fromArt({
            "00000000000000000000000000",
            "00000000000000003333300000",
            "00000000000000333322333000",
            "00000000000003333332233300",
            "00000000011113333333233300",
            "00000111111133233333233330",
            "00111111111133233333233330",
            "00000002222233223332233330",
            "00022222222223322222333300",
            "00000000111113333333333300",
            "00001111111000333333333000",
            "00000000000000003333300000",
            "00000000000000000000000000"
        },{ink,mint,white,lime});
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Play>(); }
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(40,"rally",make);
}
}
