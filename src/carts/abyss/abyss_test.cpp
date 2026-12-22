#include "../../platform/native/cart_test.h"
#include "tides.h"
#include "forest.h"

namespace uri::abyss {
namespace {
void run(test::Context& ctx) {
    Dive d;
    d.depth=234; d.x=136;
    for (int j=0;j<40;++j) d.observe(true);
    if (d.scans) ctx.fail("dark subject seen under lamp");
    d.light=false;
    for (int j=0;j<29;++j) d.observe(true);
    if (d.scans || d.observe(true)!=1) ctx.fail("focus duration");
    d.oxygen=1;
    if (!d.tick(0,0,600)) ctx.fail("oxygen rescue");
    d={}; d.battery=1;
    d.tick(0,1,600);
    if (d.light || d.battery) ctx.fail("battery cutoff");
    d={};
    for(int j=0;j<100;++j) d.tick(0,1,600);
    if (!d.blocked || d.depth!=136) ctx.fail("reef collision");
    for(bool hide:{false,true}) {
        d={}; d.depth=314; d.x=d.shark(314);
        for (int j=0;j<40;++j) {
            if (j==10 && hide) d.light=false;
            d.tick(0,0,600);
        }
        if (bool(d.hurt)==hide) ctx.fail("shark evasion");
    }
    Log log;
    log.read("7 480");
    if (log.limit()!=1220 || log.gear) ctx.fail("legacy log");
    log.pearls=7;
    if (!log.buy(0) || log.buy(0) || !log.buy(1) || !log.buy(2) || log.cash()) ctx.fail("equipment");
    d.launch(log);
    if (d.oxygen!=6600 || d.battery!=4200) ctx.fail("upgrade");
    d.depth=1830; d.x=266; d.light=false;
    d.sonar();
    if (d.ready(11)) ctx.fail("missing song");
    d.known=relics; d.ping=0; d.sonar();
    if (!d.ready(11)) ctx.fail("whale call");

    if (!ctx.bootCart("ABYSS")) return;
    auto press=[&](uint16_t button,int frames=1,int wait=1,const char* shot=nullptr){
        ctx.play({{button,frames,wait,shot}});
    };
    ctx.shot("01_title");
    press(kSelect); press(kR,1,3,"10_hint"); press(kA);
    press(kA,1,5,"11_track"); press(kDown,47); press(kRight,88);
    press(kB,1,85,"12_meet"); press(kA,35,3,"13_new");
    press(kSelect,1,3,"14_pending"); press(kB); press(kR,1,35);
    Log first;
    first.read(ctx.storage[key]);
    if (first.rare!=1 || first.found!=0) ctx.fail("first contact from a new save");
    ctx.storage.clear();
    ctx.console.setPower(false);
    if (!ctx.bootCart("ABYSS")) return;
    for (int trip=0;trip<3;++trip) {
        press(kA);
        int x=300,y=0;
        auto across=[&](int dest) {
            if(dest!=x) press(x<dest?kRight:kLeft,std::abs(dest-x)/2);
            x=dest;
        };
        auto down=[&](int dest) {
            if(dest!=y) press(kDown,(dest-y)/2);
            y=dest;
        };
        bool light=true;
        int end=trip==0?3:trip==1?7:count;
        for (int i=0;i<end;++i) {
            if(i) {
                if (light) { press(kB); light=false; }
                auto rock=reefs[i-1];
                if(i==1 && trip==0) {
                    across(338); down(118);
                    press(kL,1,6,"02_pearl");
                }
                across((rock.x<300?rock.x+rock.w+25:rock.x-rock.w-25)/2*2);
                // Keep the travel grid even.
                down(rock.y+35+(rock.y%2==0));
            }
            down(sites[i].depth);
            across(sites[i].x-30);
            if (i<(trip==0?0:trip==1?3:7)) continue;
            if (light==sites[i].dark) { press(kB); light=!light; }
            if (i==11) press(kL,1,94);
            press(kA,38,1,i==1?"03_jelly":i==11?"04_whale":nullptr);
        }
        if (!trip) {
            press(kStart,1,30,"05_map");
            press(kStart);
            if (ctx.storage.count(key)) ctx.fail("saved before returning");
        }
        press(kR,1,380);
        Log saved;
        saved.read(ctx.storage[key]);
        if (saved.found!=(1<<end)-1 || saved.deepest!=y)
            ctx.fail("dive "+std::to_string(trip+1)+" "+saved.encode());
        if (!trip) {
            press(kL,1,1,"06_dock"); press(kA); press(kB);
            saved.read(ctx.storage[key]);
            if (!(saved.gear&1)) ctx.fail("dock purchase");
        }
    }
    ctx.shot("07_complete");
    // Two expeditions, starting from the actual whale campaign save.
    for (int leg=0;leg<2;++leg) {
        press(kA);
        press(kB);
        int x=300,y=0,r=0;
        auto across=[&](int dest) {
            if(dest!=x) press(dest<x?kLeft:kRight,std::abs(dest-x)/2);
            x=dest;
        };
        auto down=[&](int dest) {
            if (dest>y) press(kDown,(dest-y)/2);
            y=dest;
        };
        int end=leg?mysteryCount:5;
        for(int j=leg?5:0;j<end;++j) {
            const auto& m=mysteries[j];
            while(r<reefCount && reefs[r].y<m.y) {
                auto rock=reefs[r++];
                across((rock.x<300?rock.x+rock.w+25:rock.x-rock.w-25)/2*2);
                down(rock.y+35+(rock.y%2==0));
            }
            down(m.y);
            across(m.x-20);
            switch(m.habit) {
                case Drift: press(0,83); break;
                case Echo: press(kL,1,47); press(kL); break;
                case Beacon: press(kB); press(kB); press(kB); break;
                case Trail: press(kL); across(m.x-44); across(m.x+44); across(m.x-20); break;
                case Crown: press(kL,1,118); break;
            }
            press(kA,36,1);
            if (m.habit==Beacon) press(kB);
            auto name="unknown_"+std::to_string(j+1);
            ctx.shot(name.c_str());
        }
        press(kR,1,500);
        Log decoded;
        decoded.read(ctx.storage[key]);
        if(decoded.rare!=(1<<end)-1 || decoded.limit()!=trench || decoded.found!=all)
            ctx.fail("unknown log "+decoded.encode());
        if(leg && !decoded.complete()) ctx.fail("final expedition incomplete");
    }
    ctx.shot("08_final");
    press(kSelect,1,3,"09_archive");
    press(kR); press(kB);
    // Visit all three caves in one trip after recovering the whale song.
    press(kA); press(kB);
    int cx=300,cy=0,rockIndex=0;
    auto swim=[&](int dest) {
        if(dest!=cx) press(dest<cx?kLeft:kRight,std::abs(dest-cx)/2);
        cx=dest;
    };
    auto sink=[&](int dest) {
        if(dest>cy) press(kDown,(dest-cy)/2);
        cy=dest;
    };
    for(int i=0;i<3;++i) {
        auto grotto=caves[i];
        while(rockIndex<reefCount && reefs[rockIndex].y<grotto.y) {
            auto rock=reefs[rockIndex++];
            swim((rock.x<300?rock.x+rock.w+25:rock.x-rock.w-25)/2*2);
            sink(rock.y+35+(rock.y%2==0));
        }
        sink(grotto.y);
        swim(grotto.x);
        if(!i) ctx.shot("cave_mouth");
        press(kL);
        press(kRight,32);
        if(i==1) press(kL);
        press(kA,i==1?45:185);
        ctx.shot(("cave_first_"+std::to_string(i)).c_str());
        press(grotto.gap<138?kUp:kDown,std::abs(grotto.gap-138)/2);
        press(kRight,122);
        press(grotto.gap<138?kDown:kUp,std::abs(grotto.gap-138)/2);
        if(i==1) { press(kB); press(kB); }
        if(i==2) press(kL);
        press(kA,i?45:245);
        ctx.shot(("cave_second_"+std::to_string(i)).c_str());
        if(i<2) press(kStart);
    }
    press(kR,1,450);
    Log caveLog;
    caveLog.read(ctx.storage[key]);
    if(caveLog.notes!=63 || !caveLog.complete()) ctx.fail("cave archive: "+caveLog.encode());
    press(kR,1,4,"cave_notes");
    press(kB);
    Log original;
    original.read("4095 2350 7 3 4095");
    if(original.notes || !original.complete()) ctx.fail("pre-cave compatibility");
    Cavern isolated;
    isolated.id=0;
    int observed=0;
    for(int n=0;n<240;++n) isolated.step(1,0,true,false,true,observed);
    if(isolated.x!=204 || observed) ctx.fail("wall collision or false observation");
    Trace secret;
    for(int j=0;j<160;++j)
        secret.step(300,2350,false,false,false,j==0,0);
    if(secret.reveal) ctx.fail("final lock");
    Trace moving;
    for(int j=0;j<100;++j) moving.step(456,94,true,false,false,false,0);
    if(moving.reveal) ctx.fail("quiet contact while moving");
    Log old;
    old.read("4095 1830 7 3");
    if(old.rare || old.limit()!=1860 || old.cash()!=1) ctx.fail("old gear save");
    ctx.console.setPower(false);
    Log legacy;
    legacy.read("7 380 1 1 1 1");
    if(legacy.notes!=1 || legacy.rare!=1 || legacy.gear!=1 || legacy.tides || legacy.phase)
        ctx.fail("pre-tides save");
    for(int phase=1;phase<4;++phase) {
        Survey locked{phase};
        Dive probe;
        probe.x=locked.event().x;
        probe.depth=locked.event().y;
        for(int j=0;j<40;++j) locked.step(probe,true,false);
        if(locked.done || locked.progress) ctx.fail("inactive tide recorded");
    }
    ctx.storage.clear();
    if(!ctx.bootCart("ABYSS")) return;
    press(kLeft,1,2,"night_title");
    press(kRight);
    for(int phase=0;phase<4;++phase) {
        press(kA);
        press(kLeft,50);
        press(kDown,phase==0?40:phase==1?202:phase==2?112:270);
        if(phase==1) press(kRight,50);
        if(phase==2) {
            press(kA,40);
            press(kB);
        }
        if(phase==3) {
            press(kLeft,50);
            press(kL,1,125,"signal");
        }
        ctx.shot(("tide_"+std::to_string(phase)).c_str());
        press(kA,phase==1?180:36);
        ctx.shot(("record_"+std::to_string(phase)).c_str());
        press(kR,1,130);
        Log report;
        report.read(ctx.storage[key]);
        if(report.tides!=(2<<phase)-1 || report.phase!=(phase+1)%4 ||
           report.limit()!=600)
            ctx.fail("tide "+std::to_string(phase)+" "+report.encode());
    }
    ctx.console.setPower(false);
    if(!ctx.bootCart("ABYSS")) return;
    press(kLeft,1,4,"eclipse");
    // An eight-field TIDES save must open the lab without another sighting.
    ctx.storage[key]="0 540 0 0 0 0 15 3";
    ctx.console.setPower(false);
    if(!ctx.bootCart("ABYSS")) return;
    auto dock=[&]() {
        press(kA); press(kLeft,50); press(kDown,270); press(kLeft,50); press(kL);
    };
    dock();
    press(kRight,38,1,"lab_power");
    press(kA,42,1,"lab_log");
    press(kA); press(kR,1,125);
    Log progress;
    progress.read(ctx.storage[key]);
    if(progress.lab!=1 || progress.phase!=3) ctx.fail("power checkpoint "+progress.encode());
    ctx.console.setPower(false);
    if(!ctx.bootCart("ABYSS")) return;
    dock();
    press(kRight,55); press(kA,1,34,"lab_song"); press(0,70);
    press(kDown,1,105);
    press(kUp); press(kLeft); press(kRight); press(kUp,1,2,"lab_evacuation");
    press(kA); press(kRight,42,1,"lab_nursery");
    press(kB); press(kL); press(kRight,102,85,"lab_rescue");
    press(kA); press(kStart,1,5,"lab_family");
    press(kR,1,125);
    Log completeLab;
    completeLab.read(ctx.storage[key]);
    if(completeLab.lab!=3 || completeLab.tides!=15) ctx.fail("lab finale "+completeLab.encode());
    ctx.console.setPower(false);
    ctx.storage[key]="0 540 0 0 0 0 15 3";
    if(!ctx.bootCart("ABYSS")) return;
    dock();
    press(kRight,38); press(kA,45); press(kA); press(0,4250);
    if(ctx.storage[key]!="0 540 0 0 0 0 15 3") ctx.fail("lost lab progress on rescue");
    Forest check;
    Input buttons;
    check.x=160;
    buttons.latch(kA);
    for(int j=0;j<100;++j) check.step(buttons,true);
    if(check.found || check.scan || !check.solid(282,96)) ctx.fail("forest light gate");
    check.found=2; check.x=698; check.y=180;
    buttons.latch(kL); check.step(buttons,false);
    buttons.latch(0); check.step(buttons,false);
    buttons.latch(kL);
    if(check.step(buttons,false)!=5 || check.awake) ctx.fail("early echo");
    // A completed nine-field LAB save starts with an empty forest journal.
    ctx.console.setPower(false);
    ctx.storage[key]="0 540 0 0 0 0 15 3 3";
    if(!ctx.bootCart("ABYSS")) return;
    auto descend=[&]() {
        dock();
        press(kRight,80,2,"forest_hatch");
        press(kDown);
    };
    descend();
    press(kRight,62); press(kA,90);
    press(kB,1,55,"forest_bell"); press(kA,35);
    press(kSelect,1,4,"forest_page"); press(kB);
    press(kR,1,125);
    Log grove;
    grove.read(ctx.storage[key]);
    if(grove.forest!=1 || grove.phase!=3) ctx.fail("forest checkpoint "+grove.encode());
    ctx.console.setPower(false);
    if(!ctx.bootCart("ABYSS")) return;
    descend();
    press(kB); press(kRight,62); press(kUp,27); press(kRight,123,75,"forest_moth");
    press(kA,35); press(kDown,42); press(kRight,146);
    press(kL); press(kL); press(kA,35);
    press(kL,1,60,"forest_pulse"); press(kL,1,5,"forest_awake"); press(kA,35);
    press(kSelect,1,2,"forest_final"); press(kB);
    press(kL,1,5,"shell_entry"); press(kStart);
    press(kStart,1,3,"forest_back"); press(kR,1,125);
    Log full;
    full.read(ctx.storage[key]);
    if(full.forest!=3 || full.lab!=3 || full.tides!=15) ctx.fail("forest finale "+full.encode());
    ctx.console.setPower(false);
    ctx.storage[key]="4095 2350 7 3 4095 63 15 0 3 3";
    if(!ctx.bootCart("ABYSS")) return;
    press(kUp); press(kRight,30); press(kA,40); // Lamp still on.
    press(kRight,66); press(kDown,18); press(kL); press(kR,1,130);
    Log island;
    island.read(ctx.storage[key]);
    if(island.roots || island.forest!=3 || !island.complete()) ctx.fail("unearned bloom");
    press(kUp); press(kB); press(kRight,30); press(kA,35,1,"shell_seed");
    press(kRight,66); press(kDown,18); press(kL,1,80,"shell_crab"); press(kR,1,125);
    island.read(ctx.storage[key]);
    if(island.roots!=1) ctx.fail("island checkpoint "+island.encode());
    ctx.console.setPower(false);
    if(!ctx.bootCart("ABYSS")) return;
    press(kUp); press(kB); press(kUp,28); press(kRight,63); press(kA,35);
    press(kRight,70); press(kDown,30); press(kL,1,80,"shell_bee");
    press(kUp,13); press(kRight,50); press(kA,35); press(kRight,75); press(kDown,30);
    press(kL,1,118,"shell_star"); press(kSelect,1,2,"shell_journal"); press(kB);
    press(kR,1,135,"shell_rise");
    Log savedIsland;
    savedIsland.read(ctx.storage[key]);
    if(savedIsland.roots!=3 || !savedIsland.complete() || savedIsland.notes!=63 ||
       savedIsland.lab!=3 || savedIsland.forest!=3 || savedIsland.gear!=3)
        ctx.fail("island ending "+savedIsland.encode());
    press(0,360,1,"shell_fin"); press(kA,1,2,"shell_report"); press(kB,1,3,"shell_title");
    // Revisit the completed shell, then check an interrupted planting run.
    press(kUp); press(kR,1,130); press(kA); press(kA);
    press(kA); press(kDown,25); press(kR,1,20);
    Log replay;
    replay.read(ctx.storage[key]);
    if(replay.roots!=3 || replay.lab!=3) ctx.fail("postgame lost trees");
    ctx.console.setPower(false);
    const std::string beforeIsland="0 540 0 0 0 0 15 0 3 3";
    ctx.storage[key]=beforeIsland;
    if(!ctx.bootCart("ABYSS")) return;
    press(kUp); press(kB); press(kRight,30); press(kA,35);
    press(kRight,66); press(kDown,18); press(kL); press(0,4200);
    if(ctx.storage[key]!=beforeIsland) ctx.fail("island rescue overwrote save");
    ctx.storage[key]="7 380";
    ctx.console.setPower(false);
    if (!ctx.bootCart("ABYSS")) return;
    press(kA); press(kDown,45); press(kA,1,4200);
    if(ctx.storage[key]!="7 380") ctx.fail("rescue lost prior log");
}
URI_CART_TEST("abyss",run);
}
}
