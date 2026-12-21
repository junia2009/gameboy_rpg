#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "game.h"
#include <cstdio>

namespace uri::gravity {
namespace {
constexpr auto white=hex(0xf8faff), mint=hex(0x54f8e0), ink=hex(0x0a0e24),
               violet=hex(0x514286), pink=hex(0xff6098), dim=hex(0xadaad8);
constexpr Color colors[]={ink,mint,pink,hex(0xffce48),hex(0xab84ff)};
constexpr const char* arrows[]={"↓","←","↑","→"};

void center(Screen& s,int y,std::string_view msg,Color color,int scale=1) {
    s.bigText(120-Screen::textWidth(msg)*scale/2,y,msg,color,ink,scale);
}

void gem(Screen& s,int x,int y,int id) {
    if (!id) return;
    Color c=colors[id];
    s.roundRect(x,y,16,16,mix(c,ink,9),c);
    s.fillRect(x+2,y+2,12,11,c);
    s.hline(x+3,y+1,9,white);
    s.vline(x+1,y+3,5,white);
    constexpr const char* marks[]={"","◆","●","▲","■"};
    s.text(x+4,y+4,marks[id],mix(c,ink,12));
}

class Play final : public Scene {
    Game g{1};
    bool title=true, paused=false;
    int hint=0;
public:
    void update(Console& c) override {
        auto& in=c.input();
        if (title || g.phase==Phase::Over) {
            if (in.pressed(kB)) { c.goToMenu(); return; }
            if (in.pressed(kStart) || in.pressed(kA)) {
                g=Game(c.frame()*2654435761u);
                title=false;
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
        if (hint) --hint;
        if (g.phase==Phase::Falling) {
            if (in.pressed(kL) || in.pressed(kR)) {
                if (g.lock(in.pressed(kR)?1:-1)) c.audio().play(sfx::confirm());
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
        g.tick(in.held(fall[g.gravity]));
        if (old!=g.phase) {
            if (g.phase==Phase::Flash) c.audio().play(sfx::loadDone());
            if (g.phase==Phase::Over) c.audio().play(sfx::buzz());
            if (old==Phase::Falling) c.audio().play(sfx::step());
        }
    }

    void draw(Console& c,Screen& s) override {
        s.gradientV(0,0,240,288,ink,hex(0x25174a));
        for (int i=0;i<86;++i)
            s.pset(i*79%240,(i*i*13+c.frame()/(4+i%6))%288,i%4?white:violet);
        if (title) {
            center(s,20,"*  ORBITAL PUZZLE  *",dim);
            center(s,46,"GRAVITY",white,3);
            center(s,76,"SHIFT",mint,3);
            for (int i=0;i<4;++i) gem(s,84+19*i,114,1+i);
            s.roundRect(12,146,216,78,ink,violet);
            center(s,157,"おなじいろを 4つ つなげよう",white);
            center(s,175,"A/B かいてん   SELECT キープ",dim);
            center(s,192,"L/R じゅうりょくを かえる",mint);
            center(s,207,"いまの 2こも いっしょに おちる",white);
            center(s,241,"A  START",c.frame()%60<45?mint:white,2);
            center(s,271,"B  メニュー",dim);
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
        for (int i=0;i<100;++i) {
            int x=22+i%10*20,y=50+i/10*20;
            s.fillRect(x-1,y-1,18,18,hex(0x191935));
            if (g.phase==Phase::Flash && g.marked[i] && g.clock%8<4)
                s.fillRect(x,y,16,16,white);
            else gem(s,x,y,g.board[i]);
        }
        Point d=dirs[g.gravity];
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
            "00111110000330000002222000",
            "00144110000330000002442000",
            "00111110000330000002222000",
            "00111110333333330002222000",
            "00000000033333300000000000",
            "00000000003333000000000000",
            "00000000000330000000000000",
            "00001111000000002222222200",
            "00001411000000002422242200",
            "11111111111122222222222200",
            "14111411141124222422242200",
            "11111111111122222222222200"
        },{ink,mint,pink,colors[3],white});
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Play>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(20,"gravity",make);
}
}
