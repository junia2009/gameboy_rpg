#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "visuals.h"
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
public:
    void update(Console& c) override {
        if (!paused) ++time;
        auto& in=c.input();
        if (title || g.phase==Phase::Over) {
            if (in.pressed(kB)) { c.goToMenu(); return; }
            if (in.pressed(kStart) || in.pressed(kA)) {
                g=Game(c.frame()*2654435761u);
                title=false;
                fx={};
                hint=0;
                c.audio().play(sfx::confirm());
            }
            return;
        }
        if (in.pressed(kStart)) { paused=!paused; return; }
        if (paused) {
            if (in.pressed(kB)) { title=true; paused=false; }
            return;
        }
        fx.advance();
        if (hint) --hint;
        if (g.phase==Phase::Falling) {
            if (in.pressed(kL) || in.pressed(kR)) {
                if (g.lock(in.pressed(kR)?1:-1)) {
                    fx.sweep=24;
                    fx.clear=0;
                    c.audio().play(sfx::confirm());
                }
                else { hint=36; c.audio().play(sfx::buzz()); }
            } else if (in.pressed(kSelect)) {
                c.audio().play(g.reserve()?sfx::cursor():sfx::buzz());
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
            if (g.phase==Phase::Flash) c.audio().play(sfx::loadDone());
            if (old==Phase::Flash && std::none_of(g.board.begin(),g.board.end(),[](int n){return n!=0;}))
                fx.clear=40;
            if (g.phase==Phase::Settling && old==Phase::Falling) fx.clear=0;
            if (g.phase==Phase::Over) c.audio().play(sfx::buzz());
            if (old==Phase::Falling) c.audio().play(sfx::step());
        }
    }

    void draw(Console&,Screen& s) override {
        stars(s,time);
        if (title) {
            orbit(s,time);
            logo(s,time);
            for (int i=0;i<4;++i) gem(s,79+22*i,129+int(2*std::sin(time*0.07+i)),1+i);
            s.roundRect(12,154,216,76,ink,violet);
            center(s,164,"おなじいろを 4つ つなげよう",white);
            center(s,180,"A/B かいてん   SELECT キープ",dim);
            center(s,197,"L/R じゅうりょくを かえる",mint);
            center(s,212,"いまの 2こも いっしょに おちる",white);
            s.roundRect(44,237,152,28,ink,mint);
            center(s,243,"A  START",time%60<45?mint:white,2);
            center(s,273,"B  メニュー",white);
            return;
        }
        char buf[32];
        s.fillRect(0,0,240,42,ink);
        s.text(10,5,"HOLD",g.held?violet:dim);
        s.text(198,5,"NEXT",dim);
        gem(s,9,18,g.hold.a); gem(s,27,18,g.hold.b);
        gem(s,197,18,g.next.a); gem(s,215,18,g.next.b);
        center(s,5,"SCORE",mint);
        std::snprintf(buf,sizeof buf,"%07d",g.score);
        center(s,18,buf,white,2);
        s.fillRect(20,48,200,200,ink);
        s.rect(18,46,204,204,violet);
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
            else gem(s,x,y,g.board[i]);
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
                gem(s,x,y,id);
                s.rect(x-1,y-1,18,18,white);
            };
            active(g.pivot,g.piece.a);
            active(g.pivot+g.arm,g.piece.b);
        }
        fx.draw(s,g);
        s.fillRect(0,263,240,25,ink);
        s.text(8,271,"L/R",mint);
        for (int i=0;i<12;++i)
            s.fillRect(38+i*5+i/4*4,270,4,10,i<g.energy?mint:violet);
        if (hint) s.text(130,271,"NO CHARGE",pink);
        else if (g.chain) {
            std::snprintf(buf,sizeof buf,"%d CHAIN",g.chain);
            s.text(130,271,buf,white);
        } else {
            s.text(130,271,arrows[g.gravity],mint);
            s.text(146,271,"はやおとし",white);
        }
        if (paused || g.phase==Phase::Over) {
            s.blendRect(0,44,240,216,ink,10);
            s.roundRect(26,107,188,82,ink,mint);
            center(s,121,paused?"PAUSE":"GAME OVER",paused?mint:pink,2);
            center(s,151,paused?"START つづける":"A もういちど",white);
            center(s,169,paused?"B タイトル":"B メニュー",dim);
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
