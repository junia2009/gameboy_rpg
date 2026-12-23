#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "court.h"
#include "tour.h"
#include "soundtrack.h"
#include <sstream>

namespace uri::rally {
namespace {
constexpr const char* modes[]={"RALLY","QUICK MATCH","ARCADE","TARGET","TRAINING","CAREER"};
constexpr const char* desc[]={"なんかい つづくかな？","シングルス  1セットマッチ","6にん ぬきに ちょうせん","10きゅうで まとを ねらえ","まんなかに かえってくるよ","せかい 1いを めざせ"};
constexpr const char* shots[]={"TOPSPIN","SLICE","LOB","POWER","SMASH","DROP","VOLLEY"};
constexpr auto key="rally.records";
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
    Motion human,rival;
    Mode mode=Quick;
    int opponent=0,t=0;
    bool title=true,paused=false,help=false,rules=false;
    Records records;
    Tour tour;
    Surface surface=Hard;
    bool lobby=false,withdraw=false;
    int intro=0,rankBefore=100;
    void saveTour(Console& c) { c.saveData(tourKey,tour.encode()); }
    void trophy(Screen& s) const {
        for(int side:{-1,1}) {
            oval(s,120+side*16,47,9,10,peach);
            oval(s,120+side*16,46,6,7,ink);
        }
        for(int j=0;j<26;++j) {
            int w=16-j*j/48;
            s.hline(120-w,35+j,2*w+1,peach);
            s.hline(120-w+2,35+j,w+3,lime);
        }
        s.fillRect(118,59,5,9,lime);
        s.fillRect(110,68,21,4,peach);
        s.fillRect(102,34,37,3,white);
        s.text(116,42,"★",ink);
        if(t%40<24) s.text(141,31,"★",white);
    }
    void drawTour(Screen& s) const {
        const auto& venue=stops[tour.city];
        court(s,t,venue.surface,tour.city==4);
        char b[96];
        center(s,12,"WORLD TOUR",lime,2);
        s.roundRect(9,38,222,26,ink,peach);
        std::snprintf(b,sizeof b,"RANK %03d     %04d PT",tour.rank(),tour.total());
        center(s,47,b,white);
        s.roundRect(8,93,224,187,ink,mint);
        std::snprintf(b,sizeof b,"%s %s %s",tour.stage?"":"←",venue.name,tour.stage?"":"→");
        center(s,105,b,lime,Screen::textWidth(b)>108?1:2);
        std::snprintf(b,sizeof b,"%s   %d PT",courts[venue.surface],venue.prize);
        center(s,132,b,white);
        for(int i=0;i<venues;++i) {
            int x=39+i*35;
            if(i<4) s.hline(x,159,35,sky);
            oval(s,x,159,10,10,i==tour.city?lime:sky);
            oval(s,x,159,8,8,ink);
            s.text(x-4,156,tour.best[i]==2?"★":tour.best[i]?"F":"-",tour.best[i]==2?lime:white);
        }
        std::snprintf(b,sizeof b,"%s  %s  %s",tour.stage==2?"FINAL":"SEMI",team[tour.opponent()].name,tactics[tour.opponent()]);
        center(s,184,b,mint);
        if(tour.locked()) center(s,207,"700 PT で かいほう",peach);
        else if(tour.stage) {
            if(tour.games==6 && tour.theirs==6)
                std::snprintf(b,sizeof b,"TIE BREAK %d-%d",tour.points,tour.cpu);
            else std::snprintf(b,sizeof b,"GAME %d-%d   %s-%s",tour.games,tour.theirs,
                Match::pointsText(tour.points,tour.cpu),Match::pointsText(tour.cpu,tour.points));
            center(s,207,b,white);
        } else center(s,207,tour.best[tour.city]==2?"★ ゆうしょう":tour.best[tour.city]?"じゅんゆうしょう":"2しょうで ゆうしょう",white);
        center(s,232,tour.locked()?"← → たいかいを えらぶ":tour.stage?"A つづきから    L きけん":"A エントリー",lime);
        center(s,257,"B タイトル",sky);
        if(withdraw) {
            s.roundRect(13,126,214,76,ink,pink);
            center(s,144,"この たいかいを やめる？",white);
            center(s,175,"A やめる   B つづける",lime);
        }
    }
    bool musicOn=true;
    const Song* current=nullptr;
    void syncMusic(Console& c) {
        const Song* next=!musicOn?nullptr:title?&sound::title:lobby?&sound::tour:sound::courtMusic(g);
        // Finished result jingles must not restart while awaiting input.
        if(next!=current) {
            current=next;
            c.audio().playMusic(next);
        }
    }
    void enter(Console& c) override {
        tour.load(c.loadData(tourKey));
        records.load(c.loadData(key));
        musicOn=c.loadData("rally.music")!="0";
        syncMusic(c);
    }
    void start(Console& c,int who) {
        title=paused=help=lobby=withdraw=false;
        g=Match{}; human={}; rival={};
        g.mode=mode;
        g.rival=who;
        g.surface=mode==Arcade?Surface(who%3):surface;
        g.finalCourt=mode==Arcade && who==5;
        g.ready();
        if(mode==Career) {
            rankBefore=tour.rank();
            tour.resume(g);
        }
        intro=g.finalCourt?100:0;
        c.audio().play(sfx::confirm());
    }
    void update(Console& c) override {
        advance(c);
        if(!c.transitioning()) syncMusic(c);
    }
    void advance(Console& c) {
        auto& in=c.input();
        if(!paused && !help) t=(t+1)%60000;
        if(help) {
            if(in.pressed(kLeft|kRight)) rules=!rules;
            if(in.pressed(kB|kA|kSelect|kStart)) help=false;
            return;
        }
        if(in.pressed(kSelect)) { help=true; return; }
        if(lobby) {
            if(withdraw) {
                if(in.pressed(kB)) withdraw=false;
                else if(in.pressed(kA)) { tour.stage=0; tour.resetScore(); saveTour(c); withdraw=false; }
                return;
            }
            if(in.pressed(kB)) { lobby=false; title=true; return; }
            if(tour.stage && in.pressed(kL)) { withdraw=true; return; }
            if(!tour.stage && in.pressed(kLeft|kRight)) {
                tour.city=(tour.city+(in.pressed(kLeft)?venues-1:1))%venues;
                c.audio().play(sfx::cursor());
            }
            if(in.pressed(kA|kStart)) {
                if(tour.locked()) { c.audio().play(sfx::buzz()); return; }
                if(!tour.stage) { tour.stage=1; saveTour(c); }
                start(c,tour.opponent());
            }
            return;
        }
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
            if(mode!=Career && mode!=Arcade && in.pressed(kL|kR)) {
                surface=Surface((surface+(in.pressed(kL)?2:1))%3);
                c.audio().play(sfx::cursor());
            }
            if(in.pressed(kA|kStart)) {
                if(mode==Career) { lobby=true; title=false; c.audio().play(sfx::confirm()); }
                else start(c,mode==Quick?opponent:0);
            }
            return;
        }
        if(intro) {
            if(intro==100) c.audio().play({{0,{1,392,392,.16f,.22f,Wave::Pulse25}},
                {8,{1,523,523,.18f,.22f,Wave::Pulse25}},{8,{1,784,784,.38f,.23f,Wave::Pulse25}}});
            if(in.pressed(kA|kStart)) intro=0;
            else --intro;
            return;
        }
        if(g.over && !g.wait) {
            if(mode==Career && in.pressed(kA|kStart|kB)) {
                lobby=true; return;
            }
            if(in.pressed(kA|kStart)) start(c,mode==Arcade && g.win?(g.rival+1)%6:g.rival);
            else if(in.pressed(kB)) { title=true; }
            return;
        }
        if(in.pressed(kStart)) { paused=!paused; c.audio().play(sfx::cursor()); return; }
        if(paused) {
            if(in.pressed(kB)) { paused=false; title=true; }
            else if(in.pressed(kLeft|kRight)) {
                musicOn=!musicOn;
                c.saveData("rally.music",musicOn?"1":"0");
                c.audio().play(sfx::cursor());
            }
            return;
        }
        bool maxBefore=g.powered();
        bool important=g.matchPoint(true) || g.matchPoint(false);
        Player me=g.me,bot=g.bot;
        Event event=g.tick(in);
        if(!g.freeze) {
            human.advance(g.me,g.me.x-me.x,g.me.y-me.y,g.planted || g.wind || (g.toss && g.serving),g.dive);
            bool receiving=!g.serving && !g.incoming() && !g.wait;
            Player pose=g.bot;
            if(receiving && !pose.swing) pose.side=g.ball.x<pose.x?-1:1;
            rival.advance(pose,g.bot.x-bot.x,g.bot.y-bot.y,receiving && g.ball.y<g.bot.y+55,false);
        }
        if(mode==Career && (event==Point || event==Miss || event==Fault || event==Let)) {
            tour.record(g);
            saveTour(c);
        }
        auto& a=c.audio();
        if(event==Perfect || event==Contact) {
            a.play(sound::strike(g,event==Perfect));
            if(g.friendly()) records.save(c,mode,g.longest);
        } else if(event==Fault) {
            a.play({{0,{0,310,170,.105f,.17f,Wave::Pulse25}},
                    {8,{0,230,145,.12f,.16f,Wave::Pulse25}}});
        } else if(event==Let) {
            a.play({{0,{2,1400,240,.12f,.16f,Wave::Noise}},
                    {4,{0,740,740,.16f,.18f,Wave::Triangle}}});
        } else if(event==Bounce) a.play(sound::bounce(g.surface));
        else if(event==Leap) a.play({{0,{2,2550,180,.19f,.17f,Wave::Noise}}});
        else if(event==Point || event==Miss) {
            sound::score(a,g,event==Point,important);
            if(mode==Target) records.save(c,mode,g.score);
            if(mode==Quick) records.save(c,mode,g.games);
            if(mode==Arcade && g.win) records.save(c,mode,g.rival+1);
        }
        if(g.wait || g.freeze) return;
        if(g.serving && g.toss==(g.cpuServe()?27:1))
            a.play({{0,{1,245,540,.17f,.16f,Wave::Triangle}}});
        if(g.loading && g.charge==12)
            a.play({{0,{0,310,620,.22f,.073f,Wave::Pulse12}}});
        if(!maxBefore && g.powered())
            a.play({{0,{0,784,1175,.105f,.15f,Wave::Pulse12}}});
        if(g.miss==22 && event==None)
            a.play({{0,{2,3200,510,.135f,.12f,Wave::Noise}}});
    }
    void draw(Console&,Screen& s) override {
        char b[96];
        if(lobby) drawTour(s);
        else if(title) {
            court(s,t,surface);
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
            if(mode==Arcade || mode==Career) center(s,173,desc[mode],white);
            else {
                std::snprintf(b,sizeof b,"L  %s  R",courts[surface]);
                center(s,173,b,white);
            }
            if(mode==Quick) std::snprintf(b,sizeof b,"↑ ↓  %s  %s",team[opponent].name,tactics[opponent]);
            else if(mode==Career) std::snprintf(b,sizeof b,"WORLD %03d   %d PT",tour.rank(),tour.total());
            else std::snprintf(b,sizeof b,"BEST  %d%s",records.best[mode],mode==Arcade?" / 6":mode==Target?" / 10":"");
            center(s,195,b,mint);
            if(mode==Quick) {
                portrait(s,41,219,hero,t);
                portrait(s,198,219,opponent,t);
            }
            center(s,222,"A PLAY",white,2);
            center(s,254,"SELECT あそびかた   B もどる",sky);
        } else {
            action(s,g,t,human,rival);
            s.fillRect(0,0,240,24,ink);
            if(g.friendly()) std::snprintf(b,sizeof b,"%s  %03d    BEST %03d",modes[mode],g.streak,records.best[mode]);
            else if(mode==Target) std::snprintf(b,sizeof b,"HITS %02d   BALL %02d / 10",g.score,std::min(10,g.round+!g.wait));
            else if(g.tiebreak()) std::snprintf(b,sizeof b,"TIE BREAK  %d - %d",g.points,g.cpuPoints);
            else if(g.points==g.cpuPoints && g.points>=3) std::snprintf(b,sizeof b,"YOU %d  DEUCE  %d %s",g.games,g.theirs,team[g.rival].name);
            else std::snprintf(b,sizeof b,"YOU %d   %s : %s   %d %s",g.games,Match::pointsText(g.points,g.cpuPoints),
                               Match::pointsText(g.cpuPoints,g.points),g.theirs,team[g.rival].name);
            center(s,8,b,white);
            const char* msg="";
            if(g.wait) {
                if(g.gameWon) msg=g.lastWon?"GAME  YOU":"GAME  CPU";
                else if(mode==Target) msg=g.lastWon?"NICE!":"MISS";
                else if(*g.reason) msg=g.reason;
                else msg=g.lastWon?"POINT":"MISS";
            } else if(g.serving) {
                if(g.matchPoint(true) || g.matchPoint(false)) msg="MATCH POINT";
                else msg=mode==Target?"やじるし + A で ねらう":g.friendly()?"A で ラリー かいし":
                    g.cpuServe()?"RECEIVE":g.second?"2ND SERVE":"1ST SERVE";
            } else if(g.incoming() && g.shot.age<18 && g.shot.kind>=Drop) msg=shots[g.shot.kind];
            else if(!g.shot.incoming && g.shot.age<21) msg=g.just?"JUST!":g.service?"SERVE":shots[g.shot.kind];
            else if(g.incoming()) {
                int eta=g.untilHit();
                if(g.loading && eta<=Match::prepare && !g.reachable()) msg="MOVE!";
                else if(eta<=Match::prepare && !g.reachable()) msg=g.contact().x<g.me.x?"← MOVE":"MOVE →";
                else if(g.powered()) msg="POWER";
                else if(eta<=Match::sweet) msg=g.contact().z>28?"SMASH!":"HIT!";
                else if(eta<=Match::prepare) msg=g.buffer?"SET":"READY";
                else if(g.miss) msg="EARLY";
            }
            if(*msg) {
                int scale=Screen::textWidth(msg)<=106?2:1;
                int w=Screen::textWidth(msg)*scale;
                s.roundRect(113-w/2,32,w+14,25,ink,mint);
                center(s,scale==2?37:41,msg,lime,scale);
            }
            s.fillRect(0,260,240,28,ink);
            const char* guide="A スピン B スライス L ダイブ";
            if(mode==Target) guide="← → コース  ↓ みじかく";
            else if(g.wait && g.duel()) guide=std::string_view(g.reason)=="LET"?"サーブ やりなおし":g.second?"セカンド サーブ":g.lastWon?"YOU +1":"CPU +1";
            else if(g.serving && g.duel()) guide=g.cpuServe()?"ワンバウンドで かえそう":"ひかる わくを ねらって A";
            else if(g.serving) guide="A で はじめる";
            else if(g.incoming() && g.service && g.shot.age<=g.shot.duration) guide="ワンバウンドで かえそう";
            else if(g.buffer && g.queued==Lob) guide="ロブ  ← → コース";
            else if(g.buffer && g.queued==Drop) guide="ドロップ  ← → コース";
            else if(g.buffer && g.queued==Slice) guide="スライス  ↑ ロブ  ↓ ドロップ";
            else if(g.incoming() && g.shot.kind==Drop && g.me.y>65) guide="↑ まえへ！ ドロップ";
            else if(g.loading && g.untilHit()<=Match::prepare && !g.reachable()) guide="A を はなして いどう";
            else if(g.planted) guide="← → コース  ↑ ふかく  ↓ みじかく";
            else if(g.buffer) guide="← → ねらう  ↑ ふかく  ↓ みじかく";
            else if(g.incoming()) guide="A ため  ↑B ロブ  ↓B ドロップ";
            center(s,264,guide,mint);
            if(g.matchPoint(true) || g.matchPoint(false)) center(s,277,g.matchPoint(true)?"YOU  MATCH POINT":"CPU  MATCH POINT",lime);
            else {
                std::snprintf(b,sizeof b,"%s  %s  START ポーズ",courts[g.surface],g.finalCourt?"FINAL":g.duel()?tactics[g.rival]:"");
                center(s,277,b,sky);
            }
            if(intro) {
                s.roundRect(9,88,222,101,ink,lime);
                portrait(s,41,149,hero,t);
                portrait(s,198,149,g.rival,t);
                center(s,102,"GRAND FINAL",lime,2);
                center(s,136,mode==Career?stops[tour.city].name:"ARCADE",white);
                std::snprintf(b,sizeof b,"VS %s   %s",team[g.rival].name,courts[g.surface]);
                center(s,162,b,mint);
            }
            if(g.over && g.finalCourt && g.win) for(int j=0;j<64;++j) {
                Color colors[]={lime,pink,white,mint};
                s.fillRect((j*71+t/3)%240,25+(t*(1+j%3)+j*j*7)%230,3,4,colors[j%4]);
            }
            if(paused || (g.over && !g.wait)) {
                s.blendRect(0,24,240,236,ink,9);
                s.roundRect(12,78,216,132,ink,mint);
                if(!paused && g.finalCourt && g.win) trophy(s);
                center(s,90,paused?"PAUSE":g.finalCourt && g.win?"CHAMPION":mode==Target?"RESULT":g.win?"YOU WIN":"YOU LOSE",lime,2);
                std::snprintf(b,sizeof b,"SCORE %d-%d   JUST %d",g.duel()?g.games:g.score,g.duel()?g.theirs:g.against,g.stars);
                center(s,122,b);
                if(mode==Career && !paused) {
                    std::snprintf(b,sizeof b,"RANK %d → %d  %d PT",rankBefore,tour.rank(),tour.total());
                    center(s,151,b,mint);
                    center(s,177,tour.rank()==1?"★ WORLD NO.1  A ツアーへ":"A ツアーへ",lime);
                } else {
                if(paused) center(s,139,musicOn?"← BGM ON →":"← BGM OFF →",lime);
                center(s,paused?159:151,paused?"START つづける":mode==Arcade && g.win && g.rival<5?"A つぎの あいてへ":"A もういちど",mint);
                center(s,177,"B タイトル");
                }
            }
        }
        if(help) {
            s.roundRect(6,22,228,245,ink,lime);
            center(s,36,rules?"← RULES →":"← HOW TO →",lime,2);
            const char* scoring[]={"シングルス 1セットマッチ","サーブは ななめの わくへ","ラインに ふれたら イン","フォルト 2かいで しってん","レシーブは ワンバウンド","そのあとは ボレー OK","2バウンドで しってん","0  15  30  40  ゲーム","40-40 は 2てんさで かち","6-6 は 7てん タイブレーク"};
            const char* labels[]={"サーブは ひかる わくに A","A スピン    B スライス","↑ B ロブ   ↓ B ドロップ","A ながおしで とまって ためる","L  ダイビング","A + ↓ みじかく   A + ↑ ふかく","+ は ちゃくち  わ は だてん","HIT! で おすと ジャスト","ネットで A ボレー  たかいと スマッシュ","1きゅうごとに A か B を おす"};
            for(int j=0;j<10;++j) center(s,68+j*16,rules?scoring[j]:labels[j],j%2?mint:white);
            center(s,241,"← → ページ    B もどる",lime);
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
