#include "../../platform/native/cart_test.h"
#include "games.h"

namespace uri::party {
namespace {
void run(test::Context& ctx) {
    Random r;
    Input in;
    Round g;
    auto check=[&](bool v,const char* why){if(!v)ctx.fail(why);};
    for(int i=0;i<100;i++) {
        int order[Count];
        r.draw(order);
        check(order[0]!=order[1] && order[1]!=order[2] && order[0]!=order[2],"distinct games");
        g.begin(Game(i%Count),r);
        for(int j=0;j<=g.limit()+300 && !g.done;j++) {
            in.latch((j%53==0?kA:0)|(1<<r.pick(4)));
            g.tick(in,r);
        }
        check(g.done && g.score>=0 && g.score<=100,"bounded play");
    }
    g.begin(Sumo,r);
    in.reset();
    in.latch(kA);
    g.tick(in,r);
    check(g.b[0].v.y<-5 && g.b[0].cool,"dash");
    g.b[0].p={0,0};g.b[0].v={6,0};g.b[1].p={23,0};g.collide(0,1);
    check(g.b[1].v.x>6 && g.b[1].stun,"impact");
    g.begin(Sumo,r);g.frame=179;g.b[0].p=g.nut;in.reset();g.tick(in,r);
    check(g.boost==0,"star pickup");
    in.latch(kA);g.tick(in,r);check(g.boost==-2,"star spent");
    g.begin(Goal,r);
    in.reset();
    for(int n=0;n<3;n++) {
        g.b[1].out=0;g.b[1].p={99,0};
        g.tick(in,r);
    }
    check(g.done && g.score==100,"three goals");
    g.begin(Smash,r);
    for(int i=1;i<6;i++) g.b[i].p=radial(i*1.25f,103);
    g.tick(in,r);
    check(g.score==100 && g.done,"barrels");
    if(!ctx.bootCart("うりぼうパーティ"))return;
    ctx.shot("title");
    for(const char* name:{"sumo","harvest","smash","storm","king","goal"}) {
        ctx.play({{kA,1,1,nullptr},{kA,1,70,name},{kStart,1,3,"pause"},
                  {kB,1,1,nullptr},{kRight,1,1,nullptr}});
    }
    ctx.play({{kDown,1,2,"cup"},{kA,1,1,"guide"}});
    for(int i=0;i<3;i++) {
        ctx.play({{kA,1,1920,"result"}});
        if(i<2) ctx.play({{kA,1,1,nullptr}});
    }
    check(ctx.storage.count("party.records.v1"),"records");
    ctx.play({{kB,1,1,nullptr},{kB,1,100,"home"}});
}
URI_CART_TEST("party",run);
}
}
