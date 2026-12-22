#include "../../platform/native/cart_test.h"
#include "flight.h"
namespace uri::sky {
namespace {
void run(test::Context& ctx) {
    Flight g;
    Input in;
    if(g.charge || g.power!=1) ctx.fail("start unarmed break and single gun");
    for(int level=1;level<=4;level++) {
        g.shots.clear(); g.cooldown=0;
        if(level>1) g.items.push_back({g.x,g.y});
        in.latch(kB); g.step(in);
        if(g.blast || g.power!=level || int(g.shots.size())!=level) ctx.fail("power progression");
    }
    g.inv=0; g.damage();
    g.next();
    if(g.power!=4) ctx.fail("keep upgrades between stages");
    g={}; in.reset();
    g.items.push_back({30,289}); g.step(in);
    if(!g.items.empty() || g.power!=1) ctx.fail("missed pickup");
    g={};
    g.bullets.push_back({130,232,0,0});
    in.latch(0); g.step(in); g.step(in);
    if(g.hp!=5 || g.charge!=6) ctx.fail("graze once per bullet");
    g.bullets.push_back({120,232,0,0});
    g.step(in);
    if(g.hp!=4 || !g.inv) ctx.fail("hull damage");
    g.charge=100;
    in.latch(kB); g.step(in);
    if(!g.bullets.empty() || g.charge || !g.blast) ctx.fail("break");
    g={}; in.reset();
    for(int i=0;i<10000 && g.phase==Flying;i++) {
        int keys=0;
        if(!g.foes.empty()) {
            auto& e=g.foes.front();
            float d=e.x-g.x;
            if(std::abs(d)>3) keys|=d>0?kRight:kLeft;
            if(e.type==3) keys|=kA;
        }
        if(!g.items.empty()) {
            auto item=g.items.front();
            float d=item.x-g.x;
            if(item.y>g.y-75 && item.y<g.y+12)
                keys=std::abs(d)>3?(d>0?kRight:kLeft):0;
        }
        if(g.charge==100 && (g.tick>2250 || g.bullets.size()>=3)) keys|=kB;
        if(g.tick==Flight::alarm && g.power!=4) ctx.fail("reach max before boss");
        in.latch(keys); g.step(in);
        if(g.phase==Victory) g.next();
    }
    if(g.phase!=Complete) ctx.fail("three stage route");
    if(!ctx.bootCart("SKY BREAKER")) return;
    ctx.shot("01_title");
    ctx.play({{kA,2,250,"02_reef"},{kStart,2,12,"03_pause"},{kStart,2,2,nullptr},
        {kB,2,111,"04_twin"},{0,1,1800,"05_loss"}});
    if(ctx.console.loadData("sky.best").empty()) ctx.fail("score not saved");
    ctx.play({{kB,2,5,"06_best"}});
}
URI_CART_TEST("sky",run);
}
}
