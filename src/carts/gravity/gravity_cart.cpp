#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "menus.h"
#include "sound.h"
#include <cstdio>

namespace uri::gravity {
namespace {
using namespace artwork;
constexpr const char* arrows[]={"↓","←","↑","→"};

class Play final : public Scene {
    Game g{1};
    bool title=true, paused=false;
    int hint=0;
    Effects fx;
    unsigned time=0;
    Mode mode=Endless;
    int level=0, panel=0, page=0, notice=0;
    Journal records, prior;
    bool newBest=false, showRoute=false;
    void start(Console& c) {
        g=Game(c.frame()*2654435761u,mode,level);
        prior={};
        title=paused=newBest=showRoute=false;
        hint=notice=0;
        fx={};
        c.audio().play(sfx::confirm());
        c.audio().playMusic(&sound::flight);
    }
public:
    void enter(Console& c) override {
        records.load(c);
        c.audio().playMusic(&sound::orbit);
    }
    void update(Console& c) override {
        if (!paused) ++time;
        auto& in=c.input();
        int lr=int(in.pressed(kRight))-int(in.pressed(kLeft));
        int ud=int(in.pressed(kDown))-int(in.pressed(kUp));
        if (title) {
            c.audio().playMusic(&sound::orbit);
            if (panel) {
                if (in.pressed(kB) || in.pressed(kSelect)) { panel=panel==3?2:0; return; }
                if (panel==2 && in.pressed(kA)) { panel=3; page=0; return; }
                if (panel==3) page=(page+ud+10)%10;
                if (panel==1) page=(page+lr+4)%4;
                if (panel==2 && lr) {
                    int n=1+(records.badges()>=2)+(records.badges()>=5);
                    records.skin=(records.skin+lr+n)%n;
                    records.save(c);
                }
                return;
            }
            if (in.pressed(kSelect)) { panel=1; page=0; return; }
            if (in.pressed(kR)) { panel=2; return; }
            if (lr) {
                mode=Mode((mode+lr+ModeCount)%ModeCount);
                level=0;
                if (mode==Puzzle && records.puzzleTotal()<puzzleCount)
                    while (level<puzzleCount-1 && records.solved(level)) ++level;
                c.audio().play(sfx::cursor());
            }
            if (mode==Puzzle || mode==Mission) {
                int count=stageCount(mode);
                int step=int(in.repeat(kDown))-int(in.repeat(kUp));
                if (mode==Puzzle && in.pressed(kL)) step=chapterSize;
                level=(level+step+count)%count;
            }
            if (in.pressed(kB)) { c.goToMenu(); return; }
            if (in.pressed(kStart) || in.pressed(kA)) start(c);
            return;
        }
        if (g.phase==Phase::Over) {
            if (in.pressed(kB)) { title=true; return; }
            if (in.pressed(kStart) || in.pressed(kA)) {
                if (g.won && level+1<stageCount(mode)) ++level;
                start(c);
            }
            return;
        }
        if (in.pressed(kStart)) {
            paused=!paused;
            if (paused) c.audio().stopMusic();
            return;
        }
        if (paused) {
            if (in.pressed(kB)) { title=true; paused=false; }
            return;
        }
        if (notice) --notice;
        int previous=g.gravity, badges=records.badges(), before=g.fevers;
        fx.advance();
        if (hint) --hint;
        if (g.phase==Phase::Falling) {
            if (mode==Puzzle && in.pressed(kUp)) {
                g.spawn(g.piece);
                c.audio().play(sfx::cursor());
                return;
            }
            if (in.pressed(kL) || in.pressed(kR)) {
                if (g.lock(in.pressed(kR)?1:-1)) {
                    fx.sweep=24;
                    fx.clear=0;
                    sound::shift(c.audio(),in.pressed(kR));
                }
                else { hint=36; c.audio().play(sfx::buzz()); }
            } else if (in.pressed(kSelect)) {
                if (mode==Puzzle) {
                    showRoute=!showRoute;
                    c.audio().play(sfx::cursor());
                } else c.audio().play(g.reserve()?sfx::cursor():sfx::buzz());
            } else {
                if (in.pressed(kA) || in.pressed(kB))
                    c.audio().play(g.rotate(in.pressed(kA)?1:-1)?sfx::cursor():sfx::buzz());
                constexpr Button keys[]={kDown,kLeft,kUp,kRight};
                for (int i=0;i<4;++i)
                    if (i%2!=g.gravity%2 && in.repeat(keys[i])) g.move(dirs[i]);
            }
        }
        auto old=g.phase;
        constexpr Button fall[]={kDown,kLeft,kUp,kRight};
        if (old==Phase::Flash && g.clock==Game::kFlashFrames-1) fx.capture(g);
        g.tick(in.held(fall[g.gravity]));
        if (old!=g.phase) {
            if (g.phase==Phase::Flash) sound::sparkle(c.audio(),g.chain);
            if (old==Phase::Flash && std::none_of(g.board.begin(),g.board.end(),[](int n){return n!=0;}))
                { fx.clear=40; sound::fanfare(c.audio()); }
            if (g.phase==Phase::Settling && old==Phase::Falling) fx.clear=0;

            if (old==Phase::Falling && g.autoShift) {
                fx.sweep=24;
                sound::shift(c.audio(),true);
            } else if (old==Phase::Falling) c.audio().play(sfx::step());
        }
        if (old!=g.phase || previous!=g.gravity || g.phase==Phase::Over) {
            if (g.score>records.best[mode]) newBest=true;
            records.update(c,g,prior);
            if (badges<records.badges()) notice=85;
        }
        if (g.phase==Phase::Over) {
            if (!g.won && !newBest) c.audio().play(sfx::buzz());
            c.audio().playMusic(g.won || newBest?&sound::finish:nullptr);
        } else {
            if (before!=g.fevers) sound::fanfare(c.audio());
            c.audio().playMusic(g.fever?&sound::rush:g.danger()?&sound::danger:&sound::flight);
        }
    }

    void draw(Console&,Screen& s) override {
        stars(s,time);
        if (title) {
            if (panel==1) menus::guide(s,page);
            else if (panel==2) menus::records(s,records);
            else if (panel==3) menus::achievements(s,records,page);
            else menus::title(s,time,mode,level,records);
            return;
        }
        char buf[32];
        s.fillRect(0,0,240,42,ink);
        if (mode==Puzzle) {
            std::snprintf(buf,sizeof buf,"PUZZLE  %02d / %d",level+1,puzzleCount);
            center(s,5,buf,mint);
            if (showRoute && g.phase==Phase::Falling)
                center(s,23,"さいしょから / きいろは ながおし",colors[3]);
            else if (g.chain) {
                std::snprintf(buf,sizeof buf,"%d CHAIN   %d PTS",g.chain,g.score);
                center(s,23,buf,white);
            } else center(s,23,"1てで ぜんぶ けそう",white);
        } else {
            s.text(10,5,"HOLD",g.held?violet:dim);
            s.text(198,5,"NEXT",dim);
            gem(s,9,18,g.hold.a,records.skin); gem(s,27,18,g.hold.b,records.skin);
            gem(s,197,18,g.next.a,records.skin); gem(s,215,18,g.next.b,records.skin);
            if (mode==Timed) std::snprintf(buf,sizeof buf,"TIME  %03d",int(std::ceil(g.remaining/Console::kFps)));
            else if (mode==Mission) std::snprintf(buf,sizeof buf,"%s",menus::goals[level]);
            else if (mode==Extreme) std::snprintf(buf,sizeof buf,"AUTO R  %d",4-g.placed%4);
            else std::snprintf(buf,sizeof buf,"%s",menus::names[mode]);
            center(s,5,buf,mode==Timed && g.remaining<600?pink:mint);
            std::snprintf(buf,sizeof buf,"%07d",g.score);
            center(s,18,buf,white,2);
        }
        s.fillRect(20,48,200,200,ink);
        Color rim=g.fever?colors[1+time/5%4]:g.danger()?pink:violet;
        s.rect(18,46,204,204,rim);
        if (g.fever) {
            s.rect(16,44,208,208,rim);
            s.blendRect(20,48,200,200,rim,4);
        }
        s.rect(19,47,202,202,hex(0x374068));
        for (int x:{18,221}) for (int y:{46,249}) {
            s.hline(x==18?x:x-9,y,10,dim);
            s.vline(x,y==46?y:y-9,10,dim);
        }
        for (int i=0;i<100;++i) {
            int x=22+i%10*20,y=50+i/10*20;
            s.fillRect(x-1,y-1,18,18,hex(0x191935));
            if (g.phase==Phase::Flash && g.marked[i] && g.clock%8<3)
                s.fillRect(x,y,16,16,white);
            else gem(s,x,y,g.board[i],records.skin);
        }
        Point d=dirs[g.gravity];
        int edgeX=120+d.x*102, edgeY=148+d.y*102;
        for (int i=-98;i<=98;++i)
            s.pset(edgeX+d.y*i,edgeY+d.x*i,mix(mint,white,(i+100+time/2)%16));
        for (int i=-4;i<=4;i+=2)
            s.text(116+109*d.x+i*20*d.y,144+109*d.y+i*20*d.x,arrows[g.gravity],mint);
        if (g.phase==Phase::Falling) {
            Point p=g.pivot;
            while (g.fits(p+d,g.arm)) p=p+d;
            for (auto q:{p,p+g.arm}) {
                // 横並びの組は接地後に分かれて落下する。
                if (g.arm.x*d.x+g.arm.y*d.y==0)
                    while (g.empty(q+d)) q=q+d;
                s.rect(22+20*q.x,50+20*q.y,16,16,dim);
            }
            auto active=[&](Point q,int id){
                int x=22+20*q.x,y=50+20*q.y;
                gem(s,x,y,id,records.skin);
                s.rect(x-1,y-1,18,18,white);
            };
            active(g.pivot,g.piece.a);
            active(g.pivot+g.arm,g.piece.b);
        }
        fx.draw(s,g);
        s.fillRect(0,263,240,25,ink);
        if (mode==Puzzle) {
            if (g.phase==Phase::Falling) menus::puzzleControls(s,level,showRoute);
            else {
                std::snprintf(buf,sizeof buf,"CLEAR  %d / %d",records.puzzleTotal(),puzzleCount);
                center(s,271,buf,mint);
            }
        } else {
            s.text(8,271,"L/R",mint);
            for (int i=0;i<12;++i)
                s.fillRect(38+i*5+i/4*4,270,4,10,i<g.energy?mint:violet);
            s.hline(8,265,224,violet);
            int fill=g.fever?224*g.fever/Game::kRush:224*g.meter/Game::kMeter;
            if (fill) s.hline(8,265,fill,g.fever?pink:colors[3]);
            if (g.fever) {
                std::snprintf(buf,sizeof buf,"FEVER x3 %02d",int(std::ceil(g.fever/Console::kFps)));
                s.text(128,271,buf,colors[3]);
            }
            else if (notice) s.text(130,271,"BADGE +",mint);
            else if (hint) s.text(130,271,"NO CHARGE",pink);
            else if (g.chain) {
                std::snprintf(buf,sizeof buf,"%d CHAIN",g.chain);
                s.text(130,271,buf,white);
            } else {
                s.text(130,271,arrows[g.gravity],mint);
                s.text(146,271,"はやおとし",white);
            }
        }
        if (paused || g.phase==Phase::Over) {
            s.blendRect(0,44,240,216,ink,10);
            s.roundRect(18,89,204,119,ink,mint);
            const char* result=g.won && mode==Puzzle && records.puzzleTotal()==puzzleCount?"ALL CLEAR!":g.won?"CLEAR!":mode==Timed && !g.remaining?"TIME UP":mode==Puzzle?"TRY AGAIN":"GAME OVER";
            center(s,102,paused?"PAUSE":result,paused || g.won?mint:pink,2);
            std::snprintf(buf,sizeof buf,"%s %07d",newBest?"NEW BEST":"BEST",records.best[mode]);
            center(s,131,buf,newBest?colors[3]:white);
            std::snprintf(buf,sizeof buf,"%d BLOCKS  %d CHAIN",g.cleared,g.bestChain);
            center(s,148,buf,dim);
            center(s,170,paused?"START つづける":g.won && level+1<stageCount(mode)?"A つぎへ":"A もういちど",white);
            center(s,187,"B タイトル",dim);
        }
    }
};

class Cart final : public Cartridge {
    std::string_view title() const override { return "GRAVITY SHIFT"; }
    std::string_view description() const override { return "じゅうりょく パズル\nA:きどう"; }
    const Sprite& label() const override {
        static const Sprite art=Sprite::fromArt({
            "00000000000000000000000000",
            "00000400001111110000004000",
            "00000000112222221100000000",
            "00000001222222222210000111",
            "00400012244444442211111000",
            "00000012244000011112200000",
            "00000012244444442221000000",
            "00000011100004442221000000",
            "00011112244444442210000400",
            "11100001222222222100000000",
            "00000000112222211000000000",
            "00040000001111100000400000",
            "00000000000000000000000000",
        },{ink,mint,violet,colors[3],white});
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Play>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(20,"gravity",make);
}
}
