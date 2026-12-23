#include "../../platform/native/cart_test.h"
#include "story.h"
namespace uri::sky {
namespace {
void run(test::Context& ctx) {
    Flight g;
    Input in;
    for(Mod a:{Wide,Cannon,Hull}) for(Mod b:{Wide,Cannon,Hull}) for(Mod c:{Wide,Cannon,Hull}) {
        g={}; g.slots={a,b,c}; g.used=2;
        auto& preview=g.burst(c);
        g.used=3;
        if(&preview!=&g.burst()) ctx.fail("preview differs");
        int counts[3]={};
        for(char ch:std::string(preview.code)) ++counts[ch=='W'?0:ch=='C'?1:2];
        for(Mod k:{Wide,Cannon,Hull}) if(counts[k]!=g.count(k)) ctx.fail("recipe order");
        g.hp=1; g.charge=100; g.foes.push_back({120,65,120,3,150});
        in.reset(); in.latch(kB); g.step(in);
        if(g.foes[0].hp!=108-preview.bonus || g.hp!=1+preview.heal ||
           g.charge!=preview.refund || g.inv!=preview.guard || g.sweep!=preview.sweep)
            ctx.fail("burst stats");
        g.shots.clear(); g.volleys=0; g.fire();
        if(g.cooldown!=(preview.rapid?3:6+counts[1]) ||
           g.shots[0].damage!=1+2*counts[1]+(preview.main?3:0) ||
           (counts[0] && g.shots[1].damage!=(preview.wing?3:1))) ctx.fail("burst fire");
    }
    // At warning time the approach must be empty and low hull must be repaired.
    for(int health=1;health<=5;health++) {
        g={}; in.reset(); g.hp=health; g.tick=Flight::alarm-1;
        g.foes.push_back({g.x,g.y,120,0,2});
        g.bullets.push_back({g.x,g.y,0,0});
        g.step(in);
        if(!g.foes.empty() || !g.bullets.empty() || g.hp!=std::max(3,health)
            || g.repaired!=g.hp-health) ctx.fail("boss repairs or clear");
        g.hp=health; g.next();
        if(g.hp!=std::min(health+3,5)) ctx.fail("sector repair cap");
    }
    for(int st=0;st<=finale;st++) {
        for(float x:{11.f,120.f,229.f}) {
            g={}; in.reset(); g.x=x; g.stage=st; g.tick=Flight::arrival+117;
            g.foes.push_back({120,65,120,3,g.armor(),117});
            g.bullets.push_back({x+4,g.y,0,0});
            g.step(in);
            for(int i=0;i<Flight::warn+Flight::beam-1;i++) {
                in.latch(i>=18 && i<29?(x<120?kRight:kLeft):0);
                g.step(in);
                if(g.hp!=5 || !g.bullets.empty()) ctx.fail("laser sidestep / overlapping fire");
            }
        }
    }
    g={}; in.reset();
    g.bullets.push_back({g.x+Flight::hitRadius,g.y,0,0});
    g.step(in);
    if(g.hit || !g.near) ctx.fail("bullet edge should graze");
    g.bullets.push_back({g.x+Flight::hitRadius-1,g.y,0,0});
    g.step(in);
    if(!g.hit || g.inv<120) ctx.fail("bullet damage recovery");
    for(int mode=0;mode<4;mode++) {
        g={}; in.reset(); g.charge=100; g.tick=Flight::arrival+117;
        g.foes.push_back({120,65,120,3,150,117});
        g.step(in);
        if(g.laser!=Flight::warn+Flight::beam || g.lockX!=120) ctx.fail("laser warning");
        for(int i=0;i<Flight::warn;i++) {
            in.latch((mode==1 || mode==2) && i<10?kRight:mode==3 && i==1?kB:0);
            g.step(in);
        }
        if(g.hp!=(mode==0?4:5)) ctx.fail("laser dodge");
        if(mode==2) {
            int hp=g.foes[0].hp; int before=g.score+50*int(g.bullets.size());
            in.latch(kB); g.step(in);
            if(!g.counter || g.score!=before+2000 || g.laser || hp-g.foes[0].hp<62)
                ctx.fail("counter");
        }
        if(mode==3 && (g.counter || g.laser)) ctx.fail("early cancel");
    }
    g={}; in.reset();
    std::array<bool,9> pairs{};
    for(unsigned seed=1;seed<=64;seed++) {
        Flight level;
        level.rng=seed*123456789u;
        level.plan();
        if(level.rng!=seed*123456789u || level.raids.back()!=Ace) ctx.fail("route polluted items");
        for(int k=Dive;k<=Ace;k++) if(std::count(level.raids.begin(),level.raids.end(),k)!=1)
            ctx.fail("missing raid");
        pairs[(level.raids[0]-Dive)*3+level.raids[1]-Dive]=true;
        for(int i=0;i<4;i++) {
            level.tick=Flight::starts[i]-1;
            if(level.upcoming()!=level.raids[i]) ctx.fail("raid warning");
            level.tick++; level.wave();
            if(level.foes.back().type!=level.raids[i]) ctx.fail("wrong raid");
        }
    }
    if(std::count(pairs.begin(),pairs.end(),true)!=6) ctx.fail("missing raid permutations");
    Enemy dart{60,64,60,Dive,4,81};
    g.special(dart);
    if(dart.x!=60 || dart.y!=64) ctx.fail("dive lock");
    dart.age=113; g.special(dart);
    if(dart.y<=64) ctx.fail("dive launch");
    Enemy cross{20,70,48,Cross,4,43};
    g.special(cross);
    if(cross.x<=20 || g.bullets.size()!=1) ctx.fail("cross fire");
    Enemy mine{120,80,120,Mine,6,127};
    g.special(mine);
    if(g.bullets.size()!=9 || mine.y<=304) ctx.fail("mine ring");
    g={}; g.tick=1600; g.foes.push_back({120,70,48,Ace,1});
    g.shots.push_back({{123,79,0,-7},1}); g.step(in);
    if(!g.aceBonus || g.score!=3100 || g.charge!=34) ctx.fail("ace reward");
    g={};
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
    Flight stored;
    if(decode("10 5 0 0 1 1 0",stored) || decode("4 5 0 0 1 1 4",stored)
        || decode("1 6 0 0 1 1 0",stored) || decode("1 1 0 0 1 1 1 3",stored))
        ctx.fail("invalid save accepted");
    std::string ninth;
    std::vector<int> replay;
    g={}; in.reset(); g.rng=123456789u;
    for(int i=0;i<50000 && g.phase==Flying;i++) {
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
        if(g.laser && std::abs(g.x-g.lockX)<18) keys=g.lockX<120?kRight:kLeft;
        for(auto& e:g.foes) {
            if(e.type==Dive && e.age>=80 && e.y<g.y && std::abs(e.x-g.x)<24)
                keys=e.x<120?kRight:kLeft;
        }
        for(auto& b:g.bullets) {
            if(!g.inv && std::abs(b.x+b.u*6-g.x)<9 && std::abs(b.y+b.v*6-g.y)<9)
                keys=b.x+b.u*6<g.x?kRight:kLeft;
        }
        if(g.tick==Flight::alarm && g.used!=3) ctx.fail("reach max before boss");
        if(g.stage>=8) replay.push_back(keys);
        in.latch(keys); g.step(in);
        if(g.phase==Victory) {
            g.next();
            auto data=encode(g);
            if(!decode(data,stored) || encode(stored)!=data) ctx.fail("checkpoint roundtrip");
            if(g.stage==8) ninth=data;
            g=stored;
        }
    }
    if(g.phase!=Complete || g.stage!=9) ctx.fail("ten stage route");
    Story story;
    story.enabled=true;
    Flight chapter;
    if(story.load("9 "+ninth,chapter) || !story.load("5 "+ninth,chapter) || story.ending()!=10)
        ctx.fail("story boundary");
    chapter.tick=Story::drop+160;
    chapter.x=story.px(chapter.stage);
    chapter.y=story.py(chapter.tick);
    if(!story.update(chapter) || story.update(chapter) || story.ending()!=11)
        ctx.fail("one log per chapter and ending threshold");
    if(!story.load("5 "+ninth,chapter) || story.logs!=5) ctx.fail("retry log rollback");
    for(auto& c:chapters) for(auto& line:c.lines)
        if(Screen::textWidth(line.first)>208 || Screen::textWidth(line.second)>208)
            ctx.fail("story text overflow");
    if(!ctx.bootCart("SKY BREAKER")) return;
    ctx.shot("01_title");
    ctx.play({{kSelect,2,2,"10_guide"},{kRight,2,2,"11_enemy"},{kB,2,2,nullptr}});
    if(ctx.console.transitioning()) ctx.fail("guide back should stay on title");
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
    ctx.console.saveData(checkpointKey,ninth);
    ctx.play({{kA,2,280,"12_resume"},{kA,1,0,nullptr}});
    bool advanced=false;
    for(int keys:replay) {
        ctx.console.setButtons(keys); ctx.console.step();
        if(!advanced && ctx.console.loadData(checkpointKey)!=ninth) {
            if(!decode(ctx.console.loadData(checkpointKey),stored) || stored.stage!=9)
                ctx.fail("final sector not saved");
            ctx.play({{0,0,50,"13_final_ready"},{kA,1,0,nullptr}});
            advanced=true;
        }
    }
    ctx.play({{0,0,60,"14_all_clear"}});
    if(!advanced || !ctx.console.loadData(checkpointKey).empty())
        ctx.fail("resume or completion failed");
    ctx.play({{kB,2,4,nullptr},{kDown,2,2,"15_story"},{kA,2,8,"16_yui"},
              {kA,2,4,"17_nagi"},{kA,2,4,"18_rin"},{kB,2,2,nullptr},{kSelect,1,0,nullptr}});
    if(!ctx.console.transitioning()) ctx.fail("home during transmission");
    ctx.play({{0,0,25,nullptr}});
    ctx.console.saveData(checkpointKey,ninth);
    for(int count:{0,6}) {
        std::string start=std::to_string(count)+" "+ninth;
        ctx.console.saveData(storyKey,start);
        ctx.play({{kA,2,280,nullptr},{kDown,2,2,nullptr},{kA,1,2,"19_continue"},{kStart,1,0,nullptr}});
        bool finalReady=false;
        for(int keys:replay) {
            ctx.console.setButtons(keys); ctx.console.step();
            if(!finalReady && ctx.console.loadData(storyKey)!=start) {
                if(!story.load(ctx.console.loadData(storyKey),stored) || stored.stage!=9 ||
                    story.logs<count || story.logs>count+1) ctx.fail("story stage save");
                ctx.play({{0,0,50,nullptr},{kA,1,2,nullptr},{kStart,1,0,nullptr}});
                finalReady=true;
            }
        }
        ctx.play({{0,0,70,count?"21_chorus":"20_duet"},{kA,2,2,"22_contact"},
                  {kA,2,2,nullptr},{kA,2,2,nullptr},{kSelect,1,0,nullptr}});
        if(!finalReady || !ctx.console.transitioning() || !ctx.console.loadData(storyKey).empty()
           || ctx.console.loadData(checkpointKey)!=ninth) ctx.fail("story completion / isolation");
        ctx.play({{0,0,25,nullptr}});
    }
}
URI_CART_TEST("sky",run);
}
}
