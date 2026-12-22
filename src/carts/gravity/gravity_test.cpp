#include "../../platform/native/cart_test.h"
#include "visuals.h"

namespace uri::gravity {
namespace {
void run(test::Context& ctx) {
    auto check=[&](bool ok,const char* why){ if (!ok) ctx.fail(why); };
    for (int i=0;i<4;++i) {
        Game g(123);
        g.gravity=i;
        g.spawn({1,2});
        check(g.rotate(-1) && g.rotate(1),"wall kick");
        for (int t=0;t<60 && !g.placed;++t) g.tick(true);
        for (int t=0;t<36;++t) g.tick();
        check(g.phase==Phase::Falling && g.placed==1,"respawn");
        int n=0;
        for (int j=0;j<100;++j) if (g.board[j]) {
            ++n;
            check(!(Point{j%10,j/10}+dirs[i]).inside(),"wrong floor");
        }
        check(n==2,"lost block");
        g.board[g.pivot.index()]=1;
        g.spawn({1,2});
        check(g.phase==Phase::Over,"blocked spawn");
    }
    Game g(42);
    auto first=g.piece;
    check(g.reserve() && !g.reserve() && g.hold.a==first.a,"hold limit");
    check(g.lock(1) && g.gravity==1 && g.energy==4,"clockwise");
    for (int i=0;i<40;++i) g.tick();
    check(g.board[0]!=0 && g.board[1]!=0,"shift left");
    check(g.lock(-1) && !g.gravity && !g.energy,"counterclockwise");
    for (int i=0;i<55;++i) g.tick();
    g.energy=0;
    check(g.phase==Phase::Falling && !g.lock(1) && !g.gravity,"no charge");
    Game h(7);
    for (int i:{0,11,22,33}) h.board[i]=1;
    check(h.groups()==0,"diagonals");
    h.board.fill(0);
    for (int i:{0,1,2,3,95,96,97,98}) h.board[i]=i<4?1:2;
    check(h.groups()==8,"simultaneous clears");
    Game cascade(9);
    cascade.phase=Phase::Settling;
    cascade.energy=0;
    for (int i:{90,91,92,82}) cascade.board[i]=1;
    for (int i:{80,81,72,93}) cascade.board[i]=2;
    artwork::Effects fx;
    for (int i=0;i<60;++i) {
        fx.advance();
        if (cascade.phase==Phase::Flash && cascade.clock==Game::kFlashFrames-1) {
            fx.capture(cascade);
            check(std::count(fx.debris.begin(),fx.debris.end(),cascade.chain)==4,"particle colors");
        }
        cascade.tick();
    }
    check(fx.burst>0,"missing chain burst");
    for (int i=0;i<24;++i) fx.advance();
    check(fx.burst==0,"particle lifetime");
    check(cascade.score==200 && cascade.chain==2 && cascade.energy==10,"two chains");
    for (int cell:cascade.board) check(!cell,"all clear");

    if (!ctx.bootCart("GRAVITY SHIFT")) return;
    ctx.shot("01_title");
    ctx.play({{kA,2,8,nullptr},{kSelect,2,5,nullptr},{kRight,2,4,nullptr},
              {kA,2,3,nullptr},{kDown,10,2,"02_play"},{kR,2,10,"03_sweep"},{0,0,26,"03_left"},
              {kStart,2,30,"04_pause"},{kStart,2,3,nullptr},{kL,2,40,"05_down"}});
}
URI_CART_TEST("gravity",run);
}
}
