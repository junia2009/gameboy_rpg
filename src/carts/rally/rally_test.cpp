#include "match.h"
#include "../../platform/native/cart_test.h"
namespace uri::rally {
namespace {
void run(test::Context& ctx) {
    Input in;
    Match g;
    auto step=[&](int k) { in.latch(k); return g.tick(in); };
    for(int i=0;i<520;++i) step(kA);
    if(g.longest<3) ctx.fail("held rally");
    for(int i=0;i<6;++i) {
        g={}; g.mode=Arcade; g.rival=i;
        for(int t=0;t<7000 && !g.over;++t) {
            int dx=int(g.incoming()?g.shot.tx-g.me.x:-g.me.x);
            int k=dx<-6?kLeft:dx>6?kRight:0;
            if(g.incoming() && g.ball.y>g.me.y-17) k=kA|(g.bot.x>0?kLeft:kRight);
            if(g.incoming() && g.shot.age>9) k|=kR;
            if(g.serving) k=kA|kRight;
            step(k);
        }
        if(!g.win || !g.stars) ctx.fail("unreachable opponent "+std::to_string(i));
    }
    g={}; g.mode=Quick;
    for(int t=0;t<2500 && !g.over;++t) step(g.serving?kA:0);
    if(!g.over || g.win || g.against!=5) ctx.fail("miss scoring");
    g={}; step(0); step(kB|kLeft);
    if(g.shot.kind!=Slice || g.shot.tx>=0) ctx.fail("slice");
    g={}; step(0); step(kA|kB);
    if(g.shot.kind!=Lob || g.shot.sample(g.shot.duration/2).z<80) ctx.fail("lob");
    g={}; g.ball={0,-84,15}; g.fire(0,88,70,Lob,true);
    g.me.y=50;
    for(int i=0;i<70 && g.incoming();++i) step(g.ball.y>40?kA:0);
    if(g.shot.kind!=Smash) ctx.fail("smash");
    g={}; g.ball={0,-84,15}; g.fire(0,88,60,Spin,true);
    step(0); step(kL|kRight);
    if(!g.dive || !g.cool || g.me.x<5) ctx.fail("dive");
    for(int i=0;i<13;++i) step(0);
    step(kL);
    if(g.dive) ctx.fail("dive cooldown");
    g={}; g.mode=Target;
    for(int t=0;t<2000 && !g.over;++t) {
        int direction=g.targetX()<0?kLeft:g.targetX()>0?kRight:0;
        step(g.serving?kA|direction|(g.targetY()==-45?kDown:0):0);
    }
    if(g.score!=10 || !g.win) ctx.fail("target sequence");
    if(!ctx.bootCart("RALLY RUSH")) return;
    ctx.shot("title");
    ctx.play({{kSelect,1,3,"guide"},{kB,1,2,nullptr},{kA,1,4,"serve"},
              {kA,280,1,"rally"},{kStart,1,3,"pause"},{kB,1,3,nullptr},
              {kRight,1,1,"quick"},{kDown,1,1,nullptr},{kA,1,3,"court"},
              {kA,1,58,"return"},{kStart,1,1,nullptr},{kB,1,1,nullptr},
              {kRight,1,1,nullptr},{kRight,1,1,nullptr},{kA,1,1,"target"}});
    if(!ctx.storage.count("rally.records")) ctx.fail("rally save");
}
URI_CART_TEST("rally",run);
}
}
