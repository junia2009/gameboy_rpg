#include "match.h"
#include "../../platform/native/cart_test.h"
namespace uri::rally {
namespace {
void run(test::Context& ctx) {
    Input in;
    Match g;
    auto step=[&](int k=0) { in.latch(k); return g.tick(in); };
    auto fresh=[&](Mode mode) { in.reset(); g={}; g.mode=mode; g.ready(); };
    auto check=[&](bool ok,const char* what){ if(!ok) ctx.fail(what); };
    auto settle=[&]() { for(int t=0;t<150 && g.wait;++t) step(); };
    for(int side:{-1,1}) for(bool cpu:{true,false}) {
        int d=cpu?1:-1;
        check(Match::inBox(0,d*59,side,cpu) && Match::inBox(d*side*76,d*59,side,cpu),"lines count");
        check(!Match::inBox(-d*side,d*40,side,cpu) && !Match::inBox(0,d*60,side,cpu)
              && !Match::inBox(77*d*side,d*40,side,cpu),"wrong side, long, wide");
    }
    fresh(Quick);
    for(int i=0;i<26;++i) step(kRight);
    step(kA);
    for(int i=0;i<120 && !g.wait;++i) step();
    check(g.second && !g.round && g.wait,"first fault");
    settle();
    for(int i=0;i<15;++i) step(kUp);
    step(kA);
    for(int i=0;i<120 && !g.wait;++i) step();
    check(g.cpuPoints==1 && g.round==1 && !g.second && g.serverSide()==-1,"double fault");
    settle();
    step(kA);
    for(int i=0;i<130 && !g.incoming() && !g.wait;++i) step();
    check(g.incoming() && g.bot.impact.z>0,"legal second diagonal serve returned after bounce");
    fresh(Quick);
    g.fire(-35,-48,52,Spin,false);
    g.shot.lift=0;
    for(int i=0;i<60 && !g.wait;++i) step();
    check(g.second && !g.round,"net serve");
    fresh(Quick);
    g.second=true;
    g.fire(-35,-48,52,Spin,false);
    g.shot.lift=13;
    for(int i=0;i<60 && !g.wait;++i) step();
    check(g.tape && g.wait && g.second && !g.round,"second serve let");
    fresh(Quick);
    g.games=1; g.ready(); g.me.y=46; g.me.x=26;
    g.ball.z=52; g.fire(32,50,52,Spin,true);
    for(int i=0;i<52;++i) step(kA);
    check(g.incoming() && !g.streak,"serve cannot be volleyed");
    step(kA);
    check(g.streak==1 && g.bounceAge>0,"return after serve bounce");
    auto feed=[&](float y, Stroke type=Spin) {
        fresh(Rally);
        g.serving=false; g.ball={0,-96,16}; g.me.y=y;
        g.fire(0,66,72,type,true);
    };
    for(int after:{5,16,25,36}) {
        feed(110);
        for(int i=0;i<72+after;++i) step();
        check(g.incoming() && g.ball.z>0,"live after first bounce");
        step(kA);
        for(int i=0;i<24 && !g.streak;++i) step();
        check(g.streak==1 && g.bounceAge>=after && g.shot.from.z>0,"playable rising and falling bounce");
    }
    feed(42);
    for(int i=0;i<70 && !g.streak;++i) step(i==51?kB:0);
    check(g.streak==1 && g.bounceAge<0 && g.shot.kind==Slice,"slice volley");
    feed(50,Lob);
    for(int i=0;i<80 && !g.streak;++i) step(i==52?kA:0);
    check(g.shot.kind==Smash,"overhead");
    feed(103);
    for(int i=0;i<123;++i) step();
    check(!g.wait && !g.against,"no early second bounce");
    check(step()==Miss && g.against==1,"second bounce");
    feed(102);
    for(int i=0;i<90;++i) step();
    step(kA|kB|kLeft);
    for(int i=0;i<20 && !g.streak;++i) step();
    check(g.shot.kind==Lob && g.shot.tx<0,"buffered direction and lob");
    feed(102); step(kL|kRight);
    check(g.dive && g.cool && g.me.x>4,"dive");
    for(int i=0;i<13;++i) step();
    step(kL); check(!g.dive,"cooldown");
    fresh(Quick);
    for(int i=0;i<3;++i) { g.result(true); g.result(false); }
    check(g.points==3 && g.cpuPoints==3 && !g.games,"deuce");
    g.result(true);
    check(!g.gameWon && g.points==4,"advantage");
    g.result(false); g.result(false); g.result(false);
    check(g.theirs==1 && g.cpuServe() && g.serverSide()==1,"game service change");
    g.games=g.theirs=6;
    check(g.tiebreak() && !g.cpuServe(),"tiebreak start");
    g.result(true); check(g.cpuServe(),"tiebreak one");
    g.result(false); check(g.cpuServe(),"tiebreak two");
    g.result(true); check(!g.cpuServe(),"tiebreak three");
    g.points=g.cpuPoints=6; g.result(false); check(!g.over,"tiebreak margin");
    g.result(false); check(g.over && !g.win && g.theirs==7,"tiebreak end");
    for(int i=0;i<6;++i) {
        fresh(Arcade); g.rival=i;
        for(int t=0;t<60000 && !g.over;++t) {
            float dx=g.incoming()?g.contact().x-g.me.x:-g.me.x;
            int k=dx>14?kRight:dx<-14?kLeft:0;
            if(g.incoming() && g.untilHit()<=7 && g.reachable()) k=kA|(g.bot.x>0?kLeft:kRight);
            if(g.incoming() && g.shot.age>9 && g.streak%3==1) k|=kR;
            if(g.serving) k=g.cpuServe() || g.toss?0:kA;
            step(k);
        }
        check(g.win && g.stars,"complete arcade set");
    }
    fresh(Target);
    for(int t=0;t<2400 && !g.over;++t) {
        int direction=g.targetX()<0?kLeft:g.targetX()>0?kRight:0;
        step(g.serving?kA|direction|(g.targetY()==-45?kDown:0):0);
    }
    check(g.score==10 && g.win,"target sequence");
    if(!ctx.bootCart("RALLY RUSH")) return;
    ctx.shot("title");
    ctx.play({{kSelect,1,3,"guide"},{kB,1,2,nullptr},{kA,1,4,"serve"},
              {kRight,26,1,"wrong"},{kA,1,80,"fault"},{0,1,70,"second"},
              {kA,1,95,"receive"},{kStart,1,3,"pause"},{kB,1,3,nullptr},
              {kLeft,1,1,nullptr},{kA,1,2,nullptr},{kA,1,158,"rising"},
              {kA,1,23,"rally"}});
    check(ctx.storage.count("rally.records"),"rally save");
}
URI_CART_TEST("rally",run);
}
}
