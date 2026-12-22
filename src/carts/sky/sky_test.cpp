#include "../../platform/native/cart_test.h"
#include "flight.h"
namespace uri::sky {
namespace {
void run(test::Context& ctx) {
    Flight g;
    Input in;
    Flight other;
    other.rng=246913578u;
    bool different=false;
    for(int i=0;i<5;i++) if(g.roll()!=other.roll()) different=true;
    if(!different) ctx.fail("seed changes gear");
    g={};
    if(g.charge || g.used) ctx.fail("start without gear");
    for(auto kind:{Wide,Cannon,Hull}) {
        g={};
        for(int i=1;i<=3;i++) {
            g.items.push_back({g.x,g.y,kind});
            g.shots.clear(); g.cooldown=0; g.volleys=0;
            g.step(in);
            if(g.used!=i || g.count(kind)!=i) ctx.fail("stack gear");
            if(kind==Wide && int(g.shots.size())!=1+i*2) ctx.fail("spread");
            if(kind==Cannon && g.shots.front().damage!=1+i*2) ctx.fail("heavy round");
            if(kind==Hull && (g.hp!=5+i*2 || g.hp!=g.maxHp())) ctx.fail("hull");
        }
        g.items.push_back({g.x,g.y,Hull});
        g.step(in);
        if(g.used!=3 || g.picked) ctx.fail("full slots");
    }
    g={};
    for(auto kind:{Wide,Hull,Cannon}) {
        g.items.push_back({g.x,g.y,kind}); g.step(in);
    }
    g.inv=0; g.damage();
    g.next(1);
    if(g.used!=2 || g.slots[0]!=Wide || g.slots[1]!=Cannon || g.hp!=5)
        ctx.fail("remove only selected gear");
    g.next();
    if(g.used!=2) ctx.fail("keep loadout");
    g={};
    for(g.tick=1;g.tick<=Flight::arrival;g.tick++) {
        g.supply(); g.x=12; g.collect();
    }
    if(g.used || g.rolled!=5 || !g.items.empty()) ctx.fail("pass all five offers");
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
    g={}; in.reset(); g.rng=246913578u;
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
        if(g.tick==Flight::alarm && g.used!=3) ctx.fail("reach max before boss");
        in.latch(keys); g.step(in);
        if(g.phase==Victory) g.next();
    }
    if(g.phase!=Complete) ctx.fail("three stage route");
    if(!ctx.bootCart("SKY BREAKER")) return;
    ctx.shot("01_title");
    ctx.play({{kA,2,250,"02_reef"},{kStart,2,12,"03_pause"},{kStart,2,2,nullptr},
        {kB,2,111,"04_flight"},{0,1,4000,"05_loss"}});
    if(ctx.console.loadData("sky.best").empty()) ctx.fail("score not saved");
    const auto saved=ctx.console.loadData("sky.best");
    auto home=[&](uint16_t button,const char* name) {
        ctx.play({{button,1,0,nullptr}});
        if(!ctx.console.transitioning()) ctx.fail("home transition missing");
        ctx.play({{0,0,24,name}});
        if(ctx.console.transitioning()) ctx.fail("home transition stuck");
        if(ctx.console.loadData("sky.best")!=saved) ctx.fail("lost best score");
    };
    home(kSelect,"06_result_home");
    ctx.play({{kA,2,280,"07_best"}});
    home(kB,"08_title_home");
    ctx.play({{kA,2,280,nullptr},{kA,2,30,nullptr},{kSelect,2,0,nullptr}});
    if(ctx.console.transitioning()) ctx.fail("SELECT exited during flight");
    ctx.play({{kStart,2,4,nullptr}});
    home(kSelect,"09_pause_home");
}
URI_CART_TEST("sky",run);
}
}
