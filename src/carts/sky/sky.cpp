#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "art.h"
#include "story.h"
#include <sstream>
namespace uri::sky {
namespace {
const Song track{156,true,{
    "@1 v5 q5 o5 l8 e g b r e g a b | >c4 <b a g e d4 | a c e g a4 g e | d b a g f+ d b4",
    "@5 v8 q6 o2 l8 [e e b e]2 [c c g c]2 [a a e a]2 [b b f+ b]2",
    "v5 l8 [k h s h k k s h]4"}};
const Song memory{94,true,{
    "@2 v5 q7 o5 l8 e4 g a b4 r4 | g4 e d e2 | a4 b >c <b4 g4 | e4 d c d2",
    "@5 v6 q6 o3 l4 c g c g | a e a e | f c f c | g d g d"}};
constexpr auto cartTitle="SKY BREAKER";
constexpr auto key="sky.best";
class Play final:public Scene {
    Flight g,checkpoint;
    bool resume=false;
    Story story;
    int checkpointLogs=0;
    void mode(Console& c,bool enabled) {
        story={}; story.enabled=enabled;
        resume=story.load(c.loadData(enabled?storyKey:checkpointKey),checkpoint);
        checkpointLogs=story.saved;
    }
    void briefing(Console& c,int chapter) {
        story.begin(chapter);
        c.audio().playMusic(&memory);
    }
    void saveNext(Console& c,int remove) {
        checkpoint=g;
        checkpoint.next(remove);
        if(story.enabled) {
            checkpointLogs=story.logs;
            c.saveData(storyKey,std::to_string(checkpointLogs)+" "+encode(checkpoint));
        } else c.saveData(checkpointKey,encode(checkpoint));
        resume=true;
    }
    bool title=true,paused=false;
    int t=0,best=0,wait=0;
    int release=0;
    bool guide=false, enemies=false;
    void drawGuide(Screen& s) {
        s.roundRect(4,7,232,274,ink,blue);
        if(enemies) {
            mid(s,17,"RAID FILES",gold,2);
            const char* desc[]={"ねらいを さだめて とつげき","よこぎりながら ましたに うつ",
                "あかくなると たまが とびちる","ゲージも +30  ボスに そなえよう"};
            for(int i=0;i<4;i++) {
                int y=49+i*51;
                specialArt(s,{29.f,float(y+16),24.f,Dive+i,4,50});
                s.text(53,y,raidNames[i],gold);
                s.text(53,y+13,tips[i],white);
                s.text(53,y+26,desc[i],ice);
            }
            mid(s,260,"← → ブレイク   B もどる",white);
            return;
        }
        mid(s,18,"BREAK LAB",gold,2);
        legend(s,43);
        mid(s,58,"3つ そろえて B で はつどう",white);
        for(int i=1;i<=10;i++) {
            auto& b=bursts[i];
            int y=76+(i-1)*15;
            for(int j=0;j<3;j++) {
                int id=b.code[j]=='W'?Wide:b.code[j]=='C'?Cannon:Hull;
                s.text(10+j*8,y,codes[id],colors[id]);
            }
            s.text(42,y,b.name,white);
            s.text(102,y,b.effect,ice);
        }
        mid(s,231,"あかい せんから にげよう",gold);
        mid(s,245,"レーザーちゅう B で はんげき",white);
        mid(s,264,"← → てきずかん   B もどる",ice);
    }
    void launch(Console& c) {
        g={}; release=0;
        auto now=c.localTime();
        g.rng=(now.tm_hour*3600+now.tm_min*60+now.tm_sec)*2654435761u
            +c.frame()*2246822519u;
    }
    void enter(Console& c) override {
        mode(c,false);
        std::istringstream file(c.loadData(key));
        if(!(file>>best) || best<0) best=0;
        c.audio().playMusic(&track);
    }
    void update(Console& c) override {
        auto& in=c.input(); auto& a=c.audio();
        if(guide) {
            if(in.pressed(kLeft|kRight)) { enemies=!enemies; a.play(sfx::cursor()); }
            if(in.pressed(kB|kSelect)) guide=false;
            return;
        }
        if(!paused) ++t;
        if((title && in.pressed(kB)) ||
           (!title && (story.page>=0 || paused || (g.phase!=Flying && !wait)) && in.pressed(kSelect))) {
            const auto& carts=c.cartridges();
            auto pos=std::find_if(carts.begin(),carts.end(),[](const auto& cart){
                return cart->title()==cartTitle;
            });
            c.goToMenu(pos==carts.end()?0:static_cast<int>(pos-carts.begin()));
            return;
        }
        if(story.page>=0) {
            if(in.pressed(kB)) {
                if(story.page) --story.page;
                else { story.page=-1; title=true; a.playMusic(&track); }
            } else if(in.pressed(kStart) || (in.pressed(kA) && ++story.page==3)) {
                story.page=-1;
                if(g.phase==Flying) a.playMusic(&track);
                else a.stopMusic();
            }
            return;
        }
        if(title) {
            if(in.pressed(kUp|kDown)) { mode(c,!story.enabled); a.play(sfx::cursor()); return; }
            if(in.pressed(kSelect)) { guide=true; enemies=false; a.play(sfx::cursor()); return; }
            if(checkpoint.stage && in.pressed(kLeft|kRight)) {
                resume=!resume; a.play(sfx::cursor());
            }
            if(in.pressed(kA|kStart)) {
                title=false;
                if(resume) g=checkpoint; else launch(c);
                release=0; a.play(sfx::confirm());
                if(story.enabled) {
                    story.logs=story.saved=resume?checkpointLogs:0;
                    briefing(c,g.stage);
                }
            }
            return;
        }
        if(g.phase!=Flying) {
            if(wait) {
                --wait;
                if(!wait && story.enabled && g.phase==Complete) briefing(c,story.ending());
                for(auto& p:g.sparks) { p.x+=p.u; p.y+=p.v; --p.life; }
                std::erase_if(g.sparks,[](auto& p){return !p.life;});
                return;
            }
            if(g.phase==Victory && in.pressed(kRight|kLeft)) {
                release=(release+(in.held(kRight)?1:g.used))%(g.used+1);
                a.play(sfx::cursor());
            }
            if(in.pressed(kA|kStart)) {
                bool replay=g.phase==Lost;
                if(g.phase==Victory) {
                    if(release) saveNext(c,release-1);
                    g=checkpoint; release=0;
                }
                else if(g.phase==Lost && g.stage>0) g=checkpoint;
                else launch(c);
                if(story.enabled) {
                    story.logs=story.saved=g.stage?checkpointLogs:0;
                    story.found=0;
                }
                if(story.enabled && !replay) briefing(c,g.stage);
                else a.playMusic(&track);
            } else if(in.pressed(kB)) { title=true; a.playMusic(&track); }
            return;
        }
        if(in.pressed(kStart)) {
            paused=!paused;
            if(paused) a.stopMusic(); else a.playMusic(&track);
            return;
        }
        if(paused) {
            if(in.pressed(kB)) { paused=false; title=true; a.playMusic(&track); }
            return;
        }
        g.step(in);
        if(story.update(g)) a.play({{0,{1,659,659,.16f,.25f}},{7,{1,784,784,.14f,.25f}},{7,{1,988,988,.26f,.25f}}});
        if(g.laser==Flight::warn+Flight::beam)
            a.play({{0,{1,430,640,.22f,.22f}},{23,{1,550,910,.22f,.22f}}});
        if(g.laser==Flight::beam) a.play({{0,{1,1060,80,.36f,.24f,Wave::Pulse25}}});
        if(g.counter==48) a.play({{0,{1,523,1046,.18f,.32f}},{8,{1,1046,1568,.22f,.32f}}});
        if(g.aceBonus==80) a.play({{0,{1,660,880,.11f,.22f}},{6,{1,1046,1320,.23f,.24f}}});
        if(g.fired) a.play({{0,{0,890,235,.055f,.075f,Wave::Pulse12}}});
        if(g.destroyed || g.hit || g.blast==34)
            a.play({{0,{2,2500,88,g.hit||g.blast==34?.45f:.16f,.34f,Wave::Noise}}});
        if(g.near) a.play({{0,{1,870,1550,.08f,.19f,Wave::Pulse25}}});
        if(g.picked) a.play({{0,{1,523,660,.08f,.26f}},{4,{1,784,988,.08f,.26f}},
                             {4,{1,1046,1318,.16f,.24f}}});
        if(g.tick==Flight::alarm) a.play({{0,{1,230,660,.5f,.25f}},{33,{1,230,660,.5f,.25f}}});
        if(g.phase!=Flying) {
            wait=40; a.stopMusic();
            if(g.phase==Victory) saveNext(c,-1);
            if(g.phase==Complete) {
                checkpoint={}; resume=false;
                c.saveData(story.enabled?storyKey:checkpointKey,"");
            }
            if(g.phase==Lost) a.play(sfx::buzz());
            else a.play({{0,{1,523}},{6,{1,659}},{6,{1,784}},{6,{1,1046,0,.45f}}});
            if(g.score>best) { best=g.score; c.saveData(key,std::to_string(best)); }
        }
    }
    void draw(Console&,Screen& s) override {
        skyfield(s,t,title?2:g.stage);
        if(story.page>=0) { comms(s,story,t); return; }
        if(title) {
            if(guide) { drawGuide(s); return; }
            mid(s,21,"SELECT  ブレイク・てきずかん",ice);
            mid(s,44,"SKY",white,4);
            mid(s,80,"BREAKER",gold,3);
            fighter(s,120,134+int(4*std::sin(t*.08f)),t,4);
            for(int d:{-1,1}) {
                fighter(s,120+d*75,153,t,2);
                s.vline(120+d*75,95+t%15,30,ice);
            }
            mid(s,189,story.enabled?"↑ STORY  かえりみちの うた ↓":"↑ ARCADE    ↓ STORY",gold);
            s.roundRect(13,202,214,76,ink,blue);
            if(checkpoint.stage) {
                mid(s,209,resume?"←  A つづきから  →":"←  A はじめから  →",gold);
                mid(s,223,resume?sectors[checkpoint.stage].name:"1めんクリアで うわがき",white);
            } else mid(s,211,"A  スタート",t%64<48?gold:white,2);
            mid(s,236,story.enabled?"LOG を ひろおう  6こで ぶんき":"オートれんしゃ  A ながおし しゅうちゅう",white);
            mid(s,249,"B  ブレイク   かすめてチャージ",ice);
            s.text(24,263,"BEST "+std::to_string(best),gold);
            s.text(150,263,"B ホームへ",white);
            return;
        }
        if(story.enabled && g.phase==Flying) story.overlay(s,g);
        render(s,g,t);
        if(story.enabled && paused) mid(s,79,"LOG "+std::to_string(story.logs)+" / 10",gold);
        if(paused || (g.phase!=Flying && wait<23)) {
            s.roundRect(17,94,206,100,ink,ice);
            mid(s,106,paused?"PAUSE":g.phase==Lost?"GAME OVER":g.phase==Complete?"ALL CLEAR":"STAGE CLEAR",gold,2);
            if(g.phase==Victory) {
                if(!release) mid(s,135,"←  そのまま  →",white);
                else mid(s,135,"← "+std::to_string(release)+" "+names[g.slots[release-1]]+" はずす →",gold);
            } else mid(s,136,"SCORE  "+std::to_string(g.score),white);
            if(paused || g.phase==Victory) {
                s.roundRect(5,205,230,63,ink,blue);
                legend(s,214);
                if(paused && g.used<3)
                    mid(s,250,"つぎの アイテム あと "+std::to_string(Flight::offers-g.rolled)+" こ",gold);
                else if(g.phase==Victory) mid(s,250,"← → えらぶ    A けってい",gold);
                else mid(s,250,g.burst().effect,gold);
                mid(s,234,paused?(g.used==3?g.burst().name:"3わく  ほしいものだけ とろう"):"1つ はずして つぎへも OK",white);
            }
            if(story.enabled && g.phase==Victory)
                mid(s,68,"LOG "+std::to_string(story.logs)+" / 10",gold);
            if(g.phase==Victory) mid(s,84,"SAVE  "+std::string(sectors[checkpoint.stage].name),gold);
            if(g.phase==Complete) {
                mid(s,57,"SOLAR CROWN",gold,2);
                mid(s,209,"10 / 10   SKY DEFENDED",ice);
                for(int j=0;j<30;j++) s.text((j*83)%230,(t*(1+j%2)+j*61)%71+217,"★",j%2?white:gold);
            }
            if(!wait) mid(s,157,paused?"START つづける":g.phase==Victory?"A つぎへ":g.phase==Lost && g.stage?"A このめんから":"A リトライ",ice);
            if(!wait) mid(s,174,"B タイトル  SELECT ホームへ",white);
        }
    }
};
class Cart final:public Cartridge {
    std::string_view title() const override { return cartTitle; }
    std::string_view description() const override { return "たてシューティング\nA:きどう"; }
    const Sprite& label() const override {
        static const Sprite art=[]{
            Sprite img{26,13,std::vector<Color>(26*13,ink)};
            for(int y=0;y<13;y++) for(int x=0;x<26;x++) {
                auto c=x>=3&&x<24?jet.at(x-3,y+1):kClear;
                img.px[y*26+x]=c!=kClear?c:(x+2*y)%13==0?gold:y>9?purple:ink;
            }
            return img;
        }();
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Play>(); }
};
std::unique_ptr<Cartridge> make(){return std::make_unique<Cart>();}
URI_REGISTER_CARTRIDGE(50,"sky",make);
}
}
