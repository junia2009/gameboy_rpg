#include "../../platform/native/cart_test.h"
#include "rules.h"
#include "purse.h"
#include "balance.h"
#include "voyage.h"
#include "coach.h"

namespace uri::cards {
namespace {
void run(test::Context& ctx) {
    auto check=[&](bool ok,const char* msg){if(!ok) ctx.fail(msg);};
    Momentum boosts;
    int room=Momentum::slot(false,0,0,0);
    boosts.finish(room,false);
    check(!boosts.lead(room,0),"no boost after a single loss");
    boosts.finish(room,false);
    check(boosts.lead(room,0)==1 && boosts.lead(room,2)==0,"difficulty threshold");
    boosts.finish(room,false);
    Momentum restored;
    restored.load(boosts.save());
    check(restored.lead(room,0)==2 && restored.lead(room,4)==1 &&
          !restored.lead(Momentum::slot(true,0,0,0),0) &&
          !restored.lead(Momentum::slot(false,1,0,0),0),"persist and isolate streaks");
    restored.finish(room,true);
    check(!restored.lead(room,0),"win resets support");
    Deck cards;
    cards.cards[0]=8;cards.cards[1]=7;
    Hand pair{6,19};
    SplitHands split;
    int n=2;
    split.start(pair,cards);
    split.next(pair,n);
    check(total(pair,2)==17 && total(split.other,2)==18 && cards.next==2,"split hands");
    check(split.result(pair,n,16)==2 && split.result(pair,n,17)==1 &&
          split.result(pair,n,18)==-1 && split.result(pair,n,19)==-2,"split scoring");
    pair[2]=8;
    check(split.result(pair,3,22)==0,"busted split still loses to busted dealer");
    check(exchangeMask({0,13,2,3,4})==28 && exchangeMask({0,1,2,3,4})==0,"exchange hint");
    check(pokerChance({0,12},3,1,true,3)>pokerChance({0,12},3,1,true,0),"adapt to repeated bets");
    check(total({12,25,8},3)==12 && total({12,25,7},3)==21,"soft aces");
    check(blackjack({12,8},2,{1,6,8},3)==1,"natural beats 21");
    check(blackjack({8,8,1},3,{12,8},2)==-1,"bust");
    check(blackjack({12,8},2,{25,26+9},2)==0,"push");
    check(score({12,0,1,2,3})==Score{8,5},"wheel");
    check(score({12,25,11,6,7})>score({12,25,11,6,5}),"kicker");
    check(score({12,25,11,24,7})>score({11,24,10,23,12}),"two pair");
    std::array<int,9> counts{};
    for(int a=0;a<48;a++) for(int b=a+1;b<49;b++)
        for(int c=b+1;c<50;c++) for(int d=c+1;d<51;d++)
            for(int e=d+1;e<52;e++) ++counts[score({a,b,c,d,e})[0]];
    check(counts==std::array<int,9>{1302540,1098240,123552,54912,10200,5108,3744,624,40},"all five-card hands");
    std::mt19937 rng(137);
    Deck deck;
    for(int i=0;i<500;i++) {
        deck.shuffle(rng);
        bool seen[52]{};
        for(auto id:deck.cards) { check(!seen[id],"duplicate"); seen[id]=true; }
        Hand h{};
        for(int j=0;j<5;j++) h[j]=deck.draw();
        auto old=score(h);
        int n=cpuDraw(h,deck);
        check(n<=3 && deck.next==5+n && (old[0]<4 || n==0),"cpu redraw");
    }
    Purse wallet;
    check(!wallet.reserve(1,1) && wallet.reserve(0,5) && !wallet.reserve(0,1),"gate and debit once");
    check(wallet.finish(true)==500 && wallet.coins==1500 && wallet.finish(true)==0,"single payout");
    check(wallet.equip(2) && !wallet.equip(1) && wallet.coins==0,"shop balance");
    check(wallet.equip(2) && wallet.coins==0 && !wallet.worn,"free re-equip");
    for(int t=1;t<5;t++) {
        wallet.load(std::to_string(gates[t]-100)+" "+std::to_string(gates[t]-100)+" 0 0");
        check(wallet.level()==t-1 && wallet.reserve(0,1),"gate boundary");
        wallet.finish(true);
        check(wallet.level()==t && wallet.reserve(t,1),"new table");
        wallet.finish(false);
        Purse copy;
        copy.load(wallet.pack());
        check(copy.level()==t && copy.coins==gates[t]-minimum[t],"peak persists");
    }
    constexpr auto key="cards.purse.v1";
    ctx.storage["cards.record.v1"]="8 3 14";
    if(!ctx.bootCart("うりぼうカジノ")) return;
    film::Movie rewind;
    for(int i=0;i<720;i++) rewind.advance();
    rewind.previous();
    check(rewind.line==1 && rewind.tick==0 && rewind.shotTime==360,"rewind within shot");
    rewind.previous();
    rewind.previous();
    check(!rewind.line && !rewind.shotTime,"rewind stops at chapter start");
    // The cut back from the pier must leave the shoes on the floor.
    film::Movie fitting{2};
    Screen frame;
    int checks=0;
    do {
        auto shot=fitting.beat().shot;
        if((shot==film::TryOn || shot==film::RunOut) && fitting.shotTime==420) {
            fitting.draw(frame);
            check(fitting.flashback(),"shoe scene in the past");
            for(int x:{162,192}) check(frame.get(x,200)==mix(red,gold,3),"red shoes remain on floor");
            check(frame.get(120,199)==mix(hex(0x834743),gold,3) ||
                  frame.get(120,199)==mix(film::brass,gold,3),"wood floor instead of piano");
            ++checks;
        }
    } while(!fitting.advance());
    check(checks==2,"both sides of the cut");
    // Check both sides of the cut from the invitation to the piano.
    film::Movie invitation{5};
    int conversation=0,seating=0;
    do {
        auto shot=invitation.beat().shot;
        if(shot==film::Concert) break;
        if(shot!=film::Passage && shot!=film::Keys) continue;
        if(invitation.shotTime<(shot==film::Passage?240:24)) continue;
        invitation.draw(frame);
        auto pixels=[&](int x,int y,int w,int h,Color color) {
            int count=0;
            for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) count+=frame.get(i,j)==color;
            return count;
        };
        if(shot==film::Passage) {
            ++conversation;
            check(pixels(130,80,100,40,hex(0x4851a3))>200,"Rin at adult height");
            check(pixels(130,110,100,55,hex(0xdb5930))>950,"Rin visible beside Uri");
            check(pixels(30,202,64,9,film::night)>300 &&
                  pixels(146,202,64,9,film::night)>300,"same floor");
        } else {
            ++seating;
            check(pixels(0,155,120,33,hex(0xa73e53))>300 &&
                  pixels(120,155,120,33,hex(0x4851a3))>300,"Mio and Rin seated together");
            check(!pixels(0,150,240,40,hex(0x288589)),"Uri stays off the piano bench");
        }
    } while(!invitation.advance());
    check(conversation==600 && seating==576,"both conversations covered");
    // Check contact through the whole concert, including subtitle changes.
    film::Movie concert{5};
    int contacts[4]={};
    do {
        if(concert.beat().shot!=film::Concert || concert.shotTime<24) continue;
        concert.draw(frame);
        int depths[24]={};
        for(int arm=0;arm<4;arm++) {
            auto p=film::stroke(concert.shotTime,arm);
            if(p.key<0 || p.key>=24) {check(false,"piano key range");continue;}
            depths[p.key]=p.depth;
            if(p.depth) {
                ++contacts[arm];
                check(!p.height && !p.slide,"hand centered on depressed key");
                check(frame.get(10*p.key+4,192+p.depth)==hex(arm<2?0xd99158:0xdb5930),
                      "player touches the depressed key");
            }
        }
        for(int i=0;i<24;i++) {
            int y=207+depths[i];
            check(frame.get(10*i+4,y-1)==paper && frame.get(10*i+4,y)==film::night,
                  "piano keys follow hands");
        }
    } while(!concert.advance());
    for(int count:contacts) check(count>0,"each hand plays");
    int runningTime=0;
    for(int chapter=0;chapter<6;chapter++) {
        film::Movie movie{chapter};
        do {
            auto& b=movie.beat();
            if(!movie.tick) check(Screen::textWidth(b.a)<=216 && Screen::textWidth(b.b)<=216,"subtitle fit");
            runningTime++;
        } while(!movie.advance());
    }
    check(runningTime==620*60,"film duration");
    Voyage route;
    for(int i=0;i<5;i++) {
        route.seen=i+1;
        route.draft(rng);
        check(Voyage::count(route.offer)==3 && !(route.bag&route.offer),"three unique gifts");
        Voyage copy;
        copy.load(route.pack());
        check(copy.offer==route.offer,"keep offers after restart");
        route.bag|=1<<route.option(i%3);
        route.offer=0;
        ++route.stage;
    }
    for(int seen=0;seen<=5;++seen) {
        Voyage progress{seen,(1<<seen)-1,seen,0,0};
        Voyage saved;
        saved.load(progress.pack());
        check(saved.archiveRows()==seen,"only unlocked chapters in theater");
        for(int i=0;i<6;++i) {
            check(saved.canReplay(i,false)==(i<seen),"no unreached chapter");
            check(!saved.canReplay(i,true),"no marathon before ending");
        }
    }
    for(auto progress:{Voyage{5,31,6,0,1},Voyage{0,0,0,0,1}}) {
        Voyage saved;
        saved.load(progress.pack());
        check(saved.archiveRows()==7 && saved.canReplay(5,true) && !saved.canReplay(6,true),
              "clear unlocks all films, including on replay");
    }
    for(int i=0;i<9;i++) check(score(examples[i].cards)[0]==i,"poker example matches role");
    ctx.shot("title");
    ctx.play({{kDown,1,1,nullptr},{kDown,1,1,nullptr},{kA,1,2,"class"},
              {kA,1,2,"high1"},{kB,1,2,"highWrong"},{kA,1,2,"high2"},
              {kB,1,2,"high3"},{kA,1,2,"graduated"},{kA,1,2,nullptr},
              {kB,1,2,nullptr},{kUp,1,2,nullptr},{kUp,1,2,nullptr}});
    check(ctx.storage[coachKey]=="4" && ctx.storage[key].empty() && ctx.storage[voyageKey].empty(),
          "class practice is separate from story and coins");
    ctx.play({{kUp,1,2,nullptr},{kA,1,2,"theater"},{kDown,1,1,nullptr},{kA,1,15,"empty"},
              {kB,1,2,nullptr},{kDown,1,1,nullptr}});
    check(ctx.storage[voyageKey].empty(),"empty theater does not advance story");
    ctx.play({{kA,1,210,"intro"},{kStart,1,3,"film_pause"},{kA,1,2,"draft"},
              {kA,1,2,"duel"},{kA,1,2,"invite"},{kA,1,2,"pokerDemo"},
              {kA,1,1,"wrong"},{kLeft,1,1,nullptr},{kA,1,1,"marked"},{kB,1,1,"twoPoints"},
              {kB,1,1,"callDemo"},{kA,1,1,"practiceWin"},{kA,1,1,nullptr},{kA,1,1,nullptr},
              {kA,1,35,"story_poker"},{kSelect,1,1,"book"},{kLeft,1,1,"strongest"},{kUp,1,1,"myRole"},
              {kB,1,1,"afterbook"},{kStart,1,1,"gifts"},{kB,1,2,nullptr}});
    check(ctx.storage[coachKey]=="6","poker practice completed");
    Voyage loaded;
    loaded.load(ctx.storage[voyageKey]);
    check(loaded.seen==1 && Voyage::count(loaded.bag)==1 && ctx.storage[key].empty(),"story checkpoint separate");
    ctx.play({{kUp,1,2,nullptr},{kA,1,2,"one_chapter"},{kUp,1,2,nullptr},
              {kA,1,60,"replay"},{kStart,1,2,nullptr},{kA,1,2,"back_to_list"},
              {kB,1,2,nullptr},{kDown,1,2,nullptr}});
    check(ctx.storage[voyageKey]==loaded.pack(),"replay leaves story progress unchanged");
    ctx.play({{kA,1,2,"resume"},{kB,1,2,nullptr},{kDown,1,2,nullptr},{kA,1,2,"lobby"}});
    ctx.play({{kStart,1,2,"shop"},{kA,1,2,"confirm"},{kA,1,2,"bought"},{kB,1,2,nullptr}});
    check(ctx.storage[key]=="600 1000 1 1","shop purchase");
    ctx.play({{kA,1,2,nullptr},{kDown,1,2,"lock"},{kA,1,2,nullptr},{kB,1,2,nullptr}});
    check(ctx.storage[key]=="600 1000 1 1","locked table no charge");
    ctx.play({{kA,1,3,"rules"},{kA,1,2,nullptr},{kA,1,2,"black1"},
              {kA,1,1,"black2"},{kA,1,1,"risk"},{kB,1,1,"black3"},{kA,1,1,nullptr},{kA,1,1,nullptr}});
    check(ctx.storage[key]=="600 1000 1 1" && ctx.storage[coachKey]=="7","no charge for blackjack lesson");
    ctx.play({{kA,1,35,"blackjack"},{kSelect,1,1,"blackInfo"},{kB,1,1,"blackResume"},{kB,1,160,"dealer"}});
    check(ctx.storage[key]=="500 1000 1 1","one fee per match");
    for(auto name:{"poker","highlow"}) {
        ctx.play({{kStart,1,3,"pause"},{kB,1,3,nullptr},{kDown,1,3,nullptr},
                  {kA,1,3,nullptr},{kA,1,36,name},{kA,1,38,"choice"}});
        if(std::string_view(name)=="poker")
            ctx.play({{kB,1,25,"bet"},{kA,1,46,"open"}});
    }
    check(ctx.storage["cards.record.v1"]=="8 3 14","existing records");
    ctx.play({{kStart,1,2,nullptr},{kB,1,2,nullptr},{kB,1,3,nullptr},{kB,1,80,"home"}});
    ctx.console.setPower(false);
    ctx.storage[key]="0 100000 7 7";
    if(!ctx.bootCart("うりぼうカジノ")) return;
    ctx.play({{kDown,1,2,nullptr},{kA,1,2,nullptr},{kA,1,3,"rescue"},{kA,1,20,"rescueplay"}});
    for(int i=0;i<100 && ctx.storage[key]=="0 100000 7 7";i++)
        ctx.play({{kA,1,45,nullptr}});
    check(ctx.storage[key]=="500 100000 7 7","free rescue and reload");
    ctx.shot("recovered");
    Coach reloaded;
    reloaded.load(ctx.console);
    check(reloaded.known==7,"lesson flags survive reboot");
    reloaded.book(Poker,examples[6].cards,5,"",0);
    check(reloaded.rolePage()==10 && reloaded.pages()==13,"full house shortcut");
    reloaded.invite(Black);
    reloaded.known=0;
    ctx.console.input().latch(0);
    ctx.console.input().latch(kStart);
    reloaded.update(ctx.console);
    check(reloaded.mode==Coach::Off && !reloaded.fresh(Black) && reloaded.fresh(Poker),"skip only one lesson");
}
URI_CART_TEST("cards",run);
}
}
