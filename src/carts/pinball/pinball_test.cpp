#include "game.h"
#include "../../platform/native/cart_test.h"
namespace uri::pin {
namespace {
int playLegend(const Game& g){
    switch(g.kind){
    case 7:return g.elapsed%86==44?kA:0;
    case 8:return std::abs(g.player-g.moon())<3?0:g.player<g.moon()?kRight:kLeft;
    case 9:{
        if(g.delay || g.elapsed%8)return 0;
        for(int mask=1;mask<32;mask++){
            int state=g.buds,first=-1;
            for(int j=4;j>=0;j--)if(mask&(1<<j)){
                state^=Game::bloom(j);first=j;
            }
            if(state==31)return g.player==first?kA:g.player<first?kRight:kLeft;
        }
        return 0;
    }
    case 10:return g.player/10>g.skyGate()+12 && g.velocity>0?kA:0;
    case 11:return g.player<g.heat()?kA:0;
    case 12:return !g.delay && std::abs(g.stone()-g.slabs[g.progress])<=5?kA:0;
    }
    return 0;
}
void testIsland(test::Context& ctx){
    auto check=[&](bool ok,const char* msg){if(!ok)ctx.fail(msg);};
    if(!ctx.bootCart(title))return;
    ctx.shot("opening");
    ctx.play({{kStart,1,2,"home"}});
    check(ctx.storage[storyKey]=="1" && ctx.storage[key].empty(),"skip only saves opening flag");
    ctx.play({{kA,1,2,"start"},{kA,36,1,"launch"},{kStart,1,20,"pause"},{kB,1,2,nullptr},
        {kDown,1,1,nullptr},{kA,1,1,"build"},{kB,1,1,nullptr},{kDown,1,1,nullptr},
        {kA,1,1,"book"},{kB,1,1,nullptr},{kDown,1,1,nullptr},{kA,1,1,"help"}});
    Game g;auto& c=ctx.console;
    auto step=[&](int buttons){c.input().latch(buttons);g.update(c);};
    for(const auto& p:story){
        check(Screen::textWidth(p.a)<=216 && Screen::textWidth(p.b)<=216,"opening text fits");
    }
    ctx.storage.erase(key);
    ctx.storage.erase(storyKey);
    g.enter(c);
    check(g.page==Story,"first boot plays story");
    step(0);step(kA);step(0);step(kLeft);
    check(g.opening.line==0,"previous scene");
    for(auto& p:story)for(int i=0;i<p.frames;i++)step(0);
    check(g.page==Ready && !g.held && ctx.storage[storyKey]=="1","automatic opening ends at first ball");
    ctx.storage.erase(storyKey);
    g=Game{};g.enter(c);
    for(size_t i=0;i<std::size(story);i++){step(0);step(kA);}
    step(kA);step(0);
    check(g.page==Ready && !g.held,"advance button cannot launch the first ball");
    Save prior;prior.stars=47;prior.level[0]=2;prior.built=3;prior.cleared=1;prior.pal=0;
    ctx.storage[key]=prior.pack();
    ctx.storage.erase(storyKey);
    g=Game{};g.enter(c);
    check(g.page==Story && !g.opening.launch,"existing save gets opening once");
    for(size_t i=0;i<std::size(story);i++){step(kA);step(0);}
    check(g.page==Home && ctx.storage[key]==prior.pack(),"returning player keeps progress");
    g=Game{};g.enter(c);
    check(g.page==Home,"subsequent boot goes home");
    g.area=1;g.menu=2;step(kSelect);step(0);
    check(g.page==Story && g.opening.line==0,"manual replay");
    step(kStart);step(0);
    check(g.page==Home && g.area==1 && g.menu==2 && ctx.storage[key]==prior.pack(),"skip replay in place");
    ctx.storage.erase(key);
    g=Game{};
    g.start();
    for(int frame=0;frame<3600 && g.page!=Intro && g.page!=Over;frame++){
        if(g.page==Ready)step(g.held && g.charge>=26?0:kA);
        else step(g.table.ball.y>216 && g.table.v.y>0?kLeft|kRight:0);
    }
    check(g.page==Intro && g.save.stars>=5,"launch to encounter");
    g.beginTrial();
    while(g.page==Trial)step(0);
    check(!g.won && g.save.stars>=6,"timeout keeps fruit");
    g=Game{};
    for(int area=0;area<3;area++){
        g.area=area;g.start();
        for(int i=0;i<4;i++){
            int kind=i==3?3:Game::challenge(g.nextFriend());
            g.mission();check(g.kind==kind,"mission order");g.beginTrial();
            while(g.page==Trial){
                int b=0;
                if(!kind && !g.delay && std::abs(g.cursor()-g.spot())<12)b=kA;
                if(kind==1)b=g.player<g.fallingX()?kRight:kLeft;
                if(kind==2 && !g.delay)b=g.hole()==0?kLeft:g.hole()==1?kA:kRight;
                if(kind==3)b=std::abs(g.bossX()-g.player)<16?(!g.delay?kA:0):g.bossX()>g.player?kRight:kLeft;
                if(kind==4 && g.elapsed>=144 && g.elapsed%5==0){
                    int seq=g.sequence(g.progress);b=seq==0?kLeft:seq==1?kA:kRight;
                }
                if(kind==5 && g.elapsed%60==46)b=kA;
                if(kind==6 && g.player==g.drift())b=g.player==48?kRight:kLeft;
                step(b);
            }
            check(g.won,"trial playable with buttons");step(0);
        }
        for(int j=0;j<3;j++){
            if(j==2)g.gain(4);
            check(g.save.build(area,j),"construct");
            check(!g.save.build(area,j),"no duplicate");
        }
        g.write(c);
    }
    for(int variant=0;variant<3;variant++){
        for(int side:{0,1}){
            Table wave;wave.layout=variant;wave.ball={side?210.f:30.f,122};wave.v={0,-3};
            wave.tick(0,false,false);
            check(wave.ride==1,"wave ramp entry");
            for(int k=0;k<splitFrame+27;k++)wave.tick(0,false,false);
            check(wave.bonus && !wave.ride && std::abs(wave.ball.x-(side?30:210))<1,
                  "wave crosses to opposite lane");
            wave.tick(0,false,false);
            check(!wave.bonus,"award once");
        }
        Table forest;forest.layout=variant;
        forest.ball={120,169};forest.v={0,-3};
        forest.tick(1,false,false);
        check(forest.bonus && (forest.hits&4),"moving mushroom bonus");
        for(int k=0;k<50;k++)forest.tick(1,false,false);
        check(forest.bumper(1,2).x>139,"mushroom travels along track");
        Table lava;lava.layout=variant;lava.cool=90;
        for(int i=2;i<6;i++){
            lava.ball=lava.fieldData(2).posts[i]+V{0,11};lava.v={0,-3};
            lava.tick(2,false,false);
            check(!lava.visible(i),"rock breaks on hit");
        }
        check(lava.bonus && lava.openVent(),"four rocks open the vent");
        lava.ball=lava.bumper(2,3)+V{0,17};lava.v={0,-3};
        lava.tick(2,false,false);
        check(lava.bonus && lava.v.y< -6,"open vent propels ball");
        for(int k=0;k<6;k++)lava.tick(2,false,false);
        check(lava.ball.y<lava.bumper(2,3).y-16,"ball clears the vent");
    }
    for(int a=0;a<3;a++){
        Table launch;
        launch.launcher=1;
        for(int f=0;f<52;f++){
            launch.tick(a,false,false);
            float screenY=launch.ball.y+launch.camera;
            check(screenY>=30 && screenY<256,"express stays in frame");
        }
        check(!launch.launcher && launch.ball.y< -120 && launch.camera>180,"express reaches upper field");
        Table trip;
        trip.ball=trip.bumper(a,3)+V{0,17};trip.v={0,-3};
        trip.tick(a,false,false);
        check(trip.ascent==1,"gold star starts ascent");
        for(int f=0;f<36;f++)trip.tick(a,false,false);
        check(!trip.ascent && trip.ball.y< -60 && trip.v.y<0,"star releases ball above upper bats");
        Table lamps;
        for(int j=0;j<3;j++){
            lamps.ball=lamps.target(a,j)+V{0,-19};lamps.v={0,3};
            lamps.tick(a,false,false);
            check(lamps.jackpot==(j==2),"three distinct lights required");
        }
        check(!lamps.lights && lamps.prize,"jackpot resets lights");
    }
    Table flower;
    flower.ball=blossom(0);flower.tick(1,false,false);
    check(flower.warp && flower.ball.x>180 && flower.v.y<0,"flowers teleport once");
    for(int side=0;side<2;side++){
        Table upper;
        upper.ball={side?146.f:94.f,-17};upper.v={0,2};
        for(int k=0;k<5;k++)upper.tick(0,!side,side);
        check(upper.v.y< -3,"upper bat impulse");
    }
    Game stages;stages.area=2;
    for(int i=0;i<3;i++){
        stages.ready();
        check(stages.table.layout==i,"rescue changes next layout");
        stages.save.level[6+i]=1;
    }
    stages.attempt=2;stages.table.broken=4;stages.ready();
    check(stages.table.broken==4,"rubble persists across balls");
    stages.start();check(!stages.table.broken,"fresh match resets rocks");
    Game reload;reload.enter(c);
    check(reload.save.count()==9 && reload.save.totalBuilt()==9 && reload.save.cleared==7,"persistence");
    reload.start();check(reload.rescue,"lighthouse");
    reload.page=Live;reload.table.ball.y=268;reload.update(c);
    check(!reload.rescue && reload.balls==3,"rescue used");
    reload.page=Live;reload.table.ball.y=268;reload.update(c);
    check(reload.balls==2,"drain");
    reload.ready();reload.page=Live;
    reload.table.ball.y=268;reload.guard=2;step(0);reload.update(c);
    check(!reload.protectedLaunch && reload.balls==2,"early save cannot loop");
    Game port;
    port.start();port.page=Live;port.meter=port.goal()-2;
    port.table.ride=splitFrame+27;port.update(c);
    check(port.table.harbor && port.page==Live && port.meter==port.goal(),"wave opens harbor without forcing cutaway");
    port.ready();
    check(port.table.harbor,"open harbor survives relaunch");
    port.page=Live;port.table.ball={120,145};port.table.v={0,-3};
    port.update(c);
    check(port.page==Intro && !port.meter && port.target==0,"dock starts rescue");
    port.ready();
    check(!port.table.harbor,"dock closes after encounter");
    for(int side=0;side<2;side++){
        Table route;
        route.side=side;route.ride=1;
        for(int k=0;k<splitFrame;k++)route.tick(0,k==40,false);
        check(route.bonus && route.bridge==1 && !route.ride,"late input diverts wave to bridge");
        for(int k=0;k<42;k++)route.tick(0,false,false);
        check(route.mouth && route.side!=side,"bridge crosses to opposite whale");
        for(int k=0;k<36;k++)route.tick(0,false,false);
        route.tick(0,false,true);
        check(route.aim==1 && route.spout,"fire toward highlighted target");
        for(int k=0;k<24;k++)route.tick(0,false,false);
        check(route.hits==32 && route.lights==2,"shot lights selected target");
        Table wind;
        wind.ball={side?201.f:39.f,-149};
        wind.tick(0,false,false);
        check(wind.spin[side] && wind.pearlsOn==1,"windmill lights one lamp");
        wind.tick(0,false,false);
        check(wind.pearlsOn==1,"windmill cannot repeat on contact");
    }
    Table idle;
    idle.swallow(1);
    for(int k=0;k<144;k++)idle.tick(0,false,false);
    check(idle.spout && !idle.mouth,"whale releases automatically");
    Table shells;
    for(auto p:pearls){shells.ball=p;shells.v={};shells.tick(0,false,false);}
    check(shells.crab && !shells.pearlsOn,"shell collection arms rescue");
    shells.ball={120,255};shells.v={0,3};shells.tick(0,false,false);
    check(shells.caughtBall && !shells.crab && shells.v.y<0,"crab returns live ball once");
    Game chest;
    chest.start();chest.page=Live;
    chest.table.lights=5;chest.table.spout=24;chest.table.aim=1;
    chest.update(c);
    check(chest.table.treasure && chest.points==3100,"third light unlocks treasure");
    chest.table.ball={120,-73};chest.table.v={0,-3};chest.update(c);
    check(chest.table.slide && chest.table.crab && chest.points==8100,"treasure opens slide");
    for(int k=0;k<110 && chest.table.slide;k++)chest.update(c);
    check(!chest.table.slide && chest.table.ball.y==165 && chest.points==8100,"slide returns to lower lane once");
    chest.ready();
    check(chest.table.crab,"rescue persists on relaunch");
    chest.start();
    check(!chest.table.crab,"new game resets rescue");
    for(int island:{1,2})for(int layout=0;layout<3;layout++){
        Table course;
        course.layout=layout;
        int ore=2+layout%2;
        course.ball=island==1?course.bumper(1,2)+V{0,21}:course.fieldData(2).posts[ore]+V{0,11};
        course.v={0,-3};course.tick(island,false,false);
        check(course.waiting==1,"mushroom or arrow rock boards ride");
        for(int j=0;j<32;j++)course.tick(island,false,false);
        course.tick(island,!course.signal,course.signal);
        check(course.perfect && course.travel==1,"correct flower or pressure");
        for(int j=0;j<66;j++){
            course.tick(island,false,false);
            float pos=course.ball.y+course.camera;
            check(pos>=30 && pos<=255,"transfer keeps ball visible");
        }
        check(course.lights && !course.travel,"transfer lights a target");
        if(island==2)check(std::popcount(unsigned(course.broken))==2,"cart breaks one extra rock");
        else check(course.warp==36,"vine routes through flower");
        Table automatic;
        automatic.boardRide(island);
        for(int j=0;j<125;j++)automatic.tick(island,false,false);
        check(automatic.travel && !automatic.perfect,"timeout travels without award");
        Table payout;
        payout.treasure=1;
        payout.ball=island==1?blossom(0):ember(1,0)+V{12,0};
        payout.v={-3,0};
        payout.tick(island,false,false);
        check(payout.loot && payout.slide && payout.crab,"island jackpot return");
        Game gate;gate.area=island;gate.start();gate.meter=gate.goal();
        gate.ready();gate.table.layout=layout;
        check(gate.table.harbor,"full meter survives launch");
        gate.page=Live;
        gate.table.ball=gate.table.bumper(island,Table::gateIndex(island))+V{0,24};
        gate.table.v={0,-3};gate.update(c);
        check(gate.page==Intro && gate.target==island*3,"island gate starts encounter");
    }
    Save migrated;
    migrated.read("819 451 7 99800 8 1 2 3 1 2 3 1 2 3");
    check(migrated.count()==9 && migrated.best==99800 && migrated.stars==819 &&
          migrated.built==451 && migrated.cleared==7 && migrated.pal==8 && migrated.skill(2)==3,
          "legacy album preserves progress and partner");
    int tiers[4]{};
    for(int pos=0;pos<speciesCount;pos++){
        int id=idAt(pos);
        check(numberOf(id)==pos && Game::challenge(id)!=3 && (rarity(id)==3?Game::challenge(id)==7+tiers[3]:Game::challenge(id)<7),"album mapping");
        ++tiers[rarity(id)];
        check(Screen::textWidth(species(id).name)*2<=224 && Screen::textWidth(species(id).note)<=216,"entry fits");
        for(int j=0;j<pos;j++)check(string(guide[j].name)!=guide[pos].name,"distinct species name");
        migrated.level[id]=1+pos%3;
    }
    check(tiers[0]==54 && tiers[1]==30 && tiers[2]==18 && tiers[3]==6,"rarity distribution");
    migrated.pal=idAt(107);
    Save full;full.read(migrated.pack());
    check(full.count()==108 && full.pal==107 && full.skill(2)==3,"full album save");
    for(int island=0;island<3;island++){
        Save collection;
        for(int k=0;k<60;k++){
            int id=collection.encounter(island,true);
            check(rarity(id)<3,"legend locked before boss");
            collection.record(island,id);
        }
        collection.cleared=7;
        for(int k=0;k<300;k++){
            auto& h=collection.visit[island];
            int id=collection.encounter(island,k%2);
            check(numberOf(id)/perIsland==island,"island habitats");
            for(int prev:h.recent)check(prev!=id,"no repeat in last three");
            if(h.normal==4)check(rarity(id)>=1,"rare guarantee");
            if(h.low==11)check(rarity(id)>=2,"super guarantee");
            if(h.drought==24)check(rarity(id)==3,"legend guarantee");
            collection.record(island,id);collection.level[id]=1;
        }
        check(collection.local(island)==36,"every island species collectible");
        Save back;back.read(collection.pack());
        check(back.pack()==collection.pack(),"history survives restart");
    }
    Game skipped;skipped.save=full;skipped.save.cleared=0;skipped.start();
    skipped.mission();
    check(skipped.kind==3,"boss after three distinct rescues");
    Game resumed;resumed.save.read(skipped.save.pack());resumed.start();
    check(!resumed.bossNext(),"friend follows a missed boss");
    resumed.mission();check(resumed.bossNext(),"boss returns after one friend");
    Game rolling;rolling.save=full;rolling.start();rolling.page=Live;
    rolling.meter=rolling.goal();rolling.update(c);
    int preview=rolling.nextFriend();
    rolling.table.lights=5;rolling.table.spout=24;rolling.table.aim=1;rolling.update(c);
    check(rolling.nextFriend()==preview && rolling.save.visit[0].lucky,"late jackpot keeps preview");
    rolling.mission();check(rolling.target==preview && rolling.save.visit[0].lucky,"boost carries over");
    for(int i=0;i<6;i++){
        Game legend;legend.area=i/2;legend.save.cleared=7;
        int id=idAt(legend.area*36+34+i%2);
        legend.revealed=id;legend.table.harbor=true;
        check(legend.omen(),"legend sign");
        legend.mission();
        check(legend.page==Legend && legend.target==id,"legend entrance");
        auto frame=[&](int key){c.input().latch(key);legend.update(c);};
        frame(kStart);frame(0);frame(kA);frame(0);
        check(legend.page==Legend && legend.sceneFrame==1,"pause preserves entrance");
        for(int j=1;j<Game::sceneEnd && legend.page==Legend;j++)frame(i%2?kA*(j==24):0);
        check(legend.page==Intro && !legend.timer && legend.sceneFrame==(i%2?25:Game::sceneEnd),"legend playback and skip");
        for(int j=0;j<15;j++)frame(kA);
        check(legend.page==Intro,"held button does not start trial");
        frame(0);frame(kA);frame(0);
        check(legend.page==Trial && legend.timer==legend.limit-1,"full trial time");
        for(int j=0;j<1300 && legend.page==Trial;j++)frame(playLegend(legend));
        check(legend.page==Prize && legend.won && legend.save.level[id]==1,"dedicated trial winnable");
        Game idle;idle.kind=legend.kind;idle.target=id;idle.beginTrial();
        for(int j=0;j<1900 && idle.page==Trial;j++){c.input().latch(0);idle.update(c);}
        check(idle.page==Prize && !idle.won && !idle.save.level[id],"legend needs player action");
    }
    Game book;book.save=full;book.menu=2;
    auto keyStep=[&](int key){c.input().latch(key);book.update(c);c.input().latch(0);book.update(c);};
    keyStep(kA);keyStep(kL);
    check(book.page==Book && book.choice==99,"page wraps");
    keyStep(kSelect);keyStep(kR);
    check(book.choice==36,"island and page jumps");
    keyStep(kA);keyStep(kA);
    check(book.bookDetail && book.save.pal==3,"choose partner via album");
    keyStep(kB);keyStep(kB);
    check(book.page==Home,"album back");
    Save oldTown;
    auto oldData=full.pack();
    oldTown.read(oldData.substr(0,oldData.find(" T1")));
    check(oldTown.built==full.built && oldTown.totalBuilt()==std::popcount(unsigned(full.built)) &&
          oldTown.count()==108 && oldTown.pal==full.pal,"pre-town V2 migration");
    Game towns;towns.save.stars=99999;
    check(!towns.save.build(1,0) && !towns.save.build(0,11) && towns.save.stars==99999,
          "stars cannot skip island gates or restoration");
    towns.save.cleared=7;
    for(int a=0;a<3;a++){
        towns.area=a;
        for(int j=0;j<3;j++)check(towns.save.build(a,j),"first district");
        check(!towns.save.build(a,3),"local route required");
        for(int i=0;i<18;i++)towns.save.level[idAt(a*36+i)]=1;
        for(auto& n:towns.save.town[a].events)n=999;
        for(int k=3;k<works;k++){
            int j=towns.nextWork(),cost=towns.save.cost(a,j),stock=towns.save.stars;
            check(towns.save.build(a,j) && towns.save.stars==stock-cost,"upgrade is reachable and charged once");
            Save round;round.read(towns.save.pack());
            check(round.pack()==towns.save.pack() && round.restored(a)==k+1,"upgrade persists");
        }
        check(!towns.save.build(a,11) && towns.save.stars==99999-3623*(a+1),"maximum project cost");
        towns.start();
        check(towns.balls==4 && towns.table.crab && towns.rescue && towns.protection()==360,"restoration play perks");
        towns.kind=3;towns.beginTrial();check(towns.limit==24*60 && towns.victoryFruit()==11,"late trial perks");
    }
    check(towns.save.totalBuilt()==108,"all restoration stages");
    Game economy;economy.start();economy.page=Live;
    economy.table.ball={30,122};economy.table.v={0,-3};
    economy.update(c);economy.update(c);
    check(economy.save.town[0].events[Routes]==1 && !economy.save.town[1].events[Routes],"route credit once per entry");
    Game map;map.page=Build;map.save.stars=24;
    auto tapMap=[&](int key){c.input().latch(key);map.update(c);c.input().latch(0);map.update(c);};
    tapMap(kA);tapMap(kR);tapMap(kA);tapMap(kR);tapMap(kA);
    check(map.save.stars==0 && map.save.restored(0)==3,"starter map navigation and price");
    tapMap(kDown);check(map.choice==6,"map moves one row");
    tapMap(kB);check(map.page==Home,"map exit");
    Table peg;
    peg.ball=peg.fieldData(0).posts[0]+V{0,10};peg.v={0,-3};
    peg.tick(0,false,false);
    check(peg.v.y>0 && peg.v.y<.7f,"fixed peg gives no power");
    for(int side=0;side<2;side++){
        Edge e=rails[4+side];
        V axis=e.b-e.a, mid=(e.a+e.b)*.5f;
        V tangent=axis*(1/std::sqrt(axis.dot(axis)));
        V front={side?-tangent.y:tangent.y,-std::abs(tangent.x)};
        auto strike=[&](V point,V normal,bool powered){
            Table t;
            t.ball=point+normal*7.8f;
            t.v=normal*(-2.f);
            t.sling(e);
            float expected=powered?2.92f:.24f;
            check(std::abs(t.v.dot(normal)-expected)<.001f,"sling return speed");
            check(t.sound==(powered?2:0),"only powered face clicks");
        };
        strike(mid,front,true);
        strike(mid,front*(-1),false);
        strike(e.a,tangent*(-1),false);
        strike(e.b,tangent,false);
        strike(e.a,(front-tangent)*.70710678f,false);
        strike(e.b,(front+tangent)*.70710678f,false);
        Table slide;
        slide.ball={side?220.9f:19.1f,155};
        slide.v={side?.6f:-.6f,3};
        slide.tick(0,false,false);
        check(std::abs(slide.v.x)<.001f && slide.v.y>3,"glancing impact preserves downward roll");
        Table hard;
        hard.ball={side?220.9f:19.1f,155};
        hard.v={side?5.f:-5.f,0};
        hard.tick(0,false,false);
        check(std::abs(std::abs(hard.v.x)-.6f)<.01f,"wall retains only 12 percent of normal speed");
        for(int island=0;island<3;island++)for(int layout=0;layout<3;layout++)
        for(int x=20;x<=28;x++)for(int speed=1;speed<=8;speed++){
            Table lane;
            lane.layout=layout;
            lane.ball={float(side?240-x:x),166};
            lane.v={0,speed*.5f};
            bool kicked=false;
            for(int k=0;k<120 && lane.ball.y<231;k++){
                lane.tick(island,false,false);
                kicked|=lane.sound==2 || lane.v.y<-.1f;
            }
            check(!kicked && lane.ball.y>=231,"return lane feeds flipper without kick");
        }
        Table b;b.ball={side?144.f:96.f,235};b.v={0,2};
        for(int k=0;k<5;k++)b.tick(0,!side,side);
        check(b.v.y< -3,"bat impulse");
    }
}
URI_CART_TEST("pinball",testIsland);
}
}
