#include "../../platform/native/cart_test.h"
#include "dive.h"

namespace uri::abyss {
namespace {
void run(test::Context& ctx) {
    Dive d;
    d.depth=234;
    d.x=65;
    if (d.scan(1)) ctx.fail("dark observation with lamp on");
    d.light=false;
    if (!d.scan(1) || d.scan(1)) ctx.fail("scan or duplicate");
    d.oxygen=1;
    if (!d.tick(0,0,600)) ctx.fail("oxygen rescue");
    d={};
    d.battery=1;
    d.tick(0,1,600);
    if (d.light || d.battery) ctx.fail("battery cutoff");
    Log invalid;
    invalid.read("5000 123");
    if (invalid.found) ctx.fail("bad save accepted");
    if (!ctx.bootCart("ABYSS")) return;
    ctx.shot("01_title");
    auto press=[&](uint16_t key,int frames=1,int wait=1,const char* shot=nullptr){
        ctx.play({{key,frames,wait,shot}});
    };
    for (int trip=0;trip<3;++trip) {
        press(kA);
        int x=120,y=0;
        bool light=true;
        int end=trip==0?3:trip==1?7:count;
        for (int i=trip==0?0:trip==1?3:7;i<end;++i) {
            auto& point=sites[i];
            press(kDown,(point.depth-y)/2);
            y=point.depth;
            int target=point.x<120?point.x+36:point.x-36;
            int steps=(target-x)/2;
            if (steps) press(steps>0?kRight:kLeft,std::abs(steps));
            x+=steps*2;
            if (light==point.dark) { press(kB); light=!light; }
            if (i==1) ctx.shot("02_jelly");
            if (i==2) ctx.shot("03_wreck");
            if (i==11) ctx.shot("04_whale");
            press(kA);
        }
        if (!trip) {
            press(kStart,1,45);
            press(kStart);
            press(kDown,130);
            if (ctx.storage.count(key)) ctx.fail("saved before returning");
        }
        press(kR,1,400);
        Log log;
        log.read(ctx.storage[key]);
        if (log.found!=(1<<end)-1 || log.deepest!=(trip?y:600)) ctx.fail("dive "+std::to_string(trip+1));
        if (!trip) ctx.shot("05_upgrade");
    }
    ctx.shot("06_complete");
    press(kSelect,1,5,"07_album");
    press(kB);
    press(kA);
    press(kDown,45);
    press(kA,1,3600);
    Log saved;
    saved.read(ctx.storage[key]);
    if (saved.found!=all || saved.deepest!=1830) ctx.fail("rescue lost prior log");
}
URI_CART_TEST("abyss",run);
}
}
