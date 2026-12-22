#include "sound.h"
#include "journal.h"
#include "../../platform/native/cart_test.h"
#include "visuals.h"

namespace uri::gravity {
namespace {
void run(test::Context& ctx) {
    auto check=[&](bool ok,const std::string& why){ if (!ok) ctx.fail(why); };
    for (int i=0;i<4;++i) {
        Game g(123);
        g.gravity=i;
        g.spawn({1,2});
        check(g.rotate(-1) && g.rotate(1),"wall kick");
        for (int t=0;t<60 && !g.placed;++t) g.tick(true);
        for (int t=0;t<36;++t) g.tick();
        check(g.phase==Phase::Falling && g.placed==1,"respawn");
        int n=0;
        for (int j=0;j<100;++j) if (g.board[j]) {
            ++n;
            check(!(Point{j%10,j/10}+dirs[i]).inside(),"wrong floor");
        }
        check(n==2,"lost block");
        g.board[g.pivot.index()]=1;
        g.spawn({1,2});
        check(g.phase==Phase::Over,"blocked spawn");
    }
    Game g(42);
    auto first=g.piece;
    check(g.reserve() && !g.reserve() && g.hold.a==first.a,"hold limit");
    check(g.lock(1) && g.gravity==1 && g.energy==4,"clockwise");
    for (int i=0;i<40;++i) g.tick();
    check(g.board[0]!=0 && g.board[1]!=0,"shift left");
    check(g.lock(-1) && !g.gravity && !g.energy,"counterclockwise");
    for (int i=0;i<55;++i) g.tick();
    g.energy=0;
    check(g.phase==Phase::Falling && !g.lock(1) && !g.gravity,"no charge");
    Game h(7);
    for (int i:{0,11,22,33}) h.board[i]=1;
    check(h.groups()==0,"diagonals");
    h.board.fill(0);
    for (int i:{0,1,2,3,95,96,97,98}) h.board[i]=i<4?1:2;
    check(h.groups()==8,"simultaneous clears");
    Game cascade(9);
    cascade.phase=Phase::Settling;
    cascade.energy=0;
    for (int i:{90,91,92,82}) cascade.board[i]=1;
    for (int i:{80,81,72,93}) cascade.board[i]=2;
    artwork::Effects fx;
    for (int i=0;i<60;++i) {
        fx.advance();
        if (cascade.phase==Phase::Flash && cascade.clock==Game::kFlashFrames-1) {
            fx.capture(cascade);
            check(std::count(fx.debris.begin(),fx.debris.end(),cascade.chain)==4,"particle colors");
        }
        cascade.tick();
    }
    check(fx.burst>0,"missing chain burst");
    for (int i=0;i<24;++i) fx.advance();
    check(fx.burst==0,"particle lifetime");
    check(cascade.score==200 && cascade.chain==2 && cascade.energy==10,"two chains");
    for (int cell:cascade.board) check(!cell,"all clear");

    // A legacy save containing puzzle 1 and missions 1 and 3 must stay intact.
    ctx.storage[Journal::key]="500 0 40 0 0 0 4 1 1 0 0 41 1";
    Journal legacy;
    legacy.load(ctx.console);
    check(legacy.wins==41 && legacy.puzzleTotal()==1 && legacy.skin==1,"v1 compatibility");
    Game last(1,Puzzle,puzzleCount-1);
    last.won=true;
    Journal baseline;
    legacy.update(ctx.console,last,baseline);
    Journal migrated;
    migrated.load(ctx.console);
    check(migrated.wins==41 && migrated.solved(puzzleCount-1) && migrated.puzzleTotal()==2,"independent mission bits");
    ctx.storage.clear();

    for (int level=0;level<puzzleCount;++level) {
        Game p(1,Puzzle,level);
        check(!p.reserve(),"puzzle hold");
        check(p.phase==Phase::Falling && !p.groups(),"initial board "+std::to_string(level+1));
        for (int t=0;t<600;++t) p.tick();
        check(p.pivot.index()==4 && !p.placed,"puzzle waits for player");
        for (int j=0;j<level;++j) check(p.board!=Game(1,Puzzle,j).board,"duplicate board");
        for (char key:puzzles[level].route) {
            if (key=='a' || key=='b') check(p.rotate(key=='a'?1:-1),"rotation");
            if (key=='<' || key=='>') check(p.move({key=='>'?1:-1,0}),"move");
            if (key=='L' || key=='R') check(p.lock(key=='R'?1:-1),"shift");
            if (key=='d') { p.tick(true); p.tick(); }
            if (key=='D') for (int i=0;i<40;++i) p.tick(true);
        }
        for (int t=0;t<400;++t) p.tick();
        check(p.won && p.placed==1 && p.phase==Phase::Over,"puzzle solution "+std::to_string(level+1));
        check(p.chain>=1+level/chapterSize,"chapter chain "+std::to_string(level+1));
    }
    Game timed(2,Timed);
    timed.remaining=2;
    timed.tick();
    check(timed.phase==Phase::Falling,"timer early");
    timed.tick();
    check(timed.phase==Phase::Over && !timed.remaining,"timeout");
    Game zen(1,Zen);
    zen.board[4]=1;
    zen.spawn({2,3});
    check(zen.phase==Phase::Falling && !zen.board[4],"zen recovery");
    Game extreme(2,Extreme);
    extreme.placed=3;
    extreme.energy=0;
    extreme.lock(0);
    check(extreme.gravity==1 && extreme.energy==0,"automatic shift");
    Game spec(87);
    spec.board[90]=spec.board[91]=1;
    spec.board[92]=block(2,Wild);
    spec.board[93]=block(1,Bomb);
    spec.board[84]=block(2,Bolt);
    spec.board[24]=block(4,Metal);
    check(spec.groups()==6 && spec.marked[24],"wild and chained specials");
    Game rush(2);
    rush.phase=Phase::Settling;
    rush.meter=20;
    rush.energy=0;
    rush.board[90]=block(3,Charge);
    rush.board[91]=rush.board[92]=rush.board[93]=3;
    rush.board[94]=block(1,Ice);
    for (int t=0;t<30;++t) rush.tick();
    check(rush.fever>0 && rush.energy==12 && rush.board[94]==1,"thaw and fever");
    rush.lock(-1);
    check(rush.energy==12,"free shift");
    Game triple(2,Mission,0);
    triple.fever=100;
    triple.cleared=16;
    triple.phase=Phase::Settling;
    for (int j=90;j<94;++j) triple.board[j]=1;
    for (int t=0;t<40;++t) triple.tick();
    check(triple.won && triple.score==120,"mission and multiplier");
    Journal j,previous,loaded;
    j.update(ctx.console,triple,previous);
    j.update(ctx.console,triple,previous);
    loaded.load(ctx.console);
    check(loaded.cleared==20 && loaded.best[Mission]==120 && loaded.wins==8,"journal");
    ctx.storage[Journal::key]="corrupt";
    Journal blank;
    blank.load(ctx.console);
    check(blank.badges()==0,"corrupt journal");
    ctx.storage.clear();
    for (auto song:{&sound::orbit,&sound::flight,&sound::danger,&sound::rush,&sound::finish}) {
        auto tracks=compileSong(*song);
        for (auto& tr:tracks)
            check(!tr.notes.empty() && tr.total==tracks[0].total,"song length "+std::to_string(song->bpm));
    }

    if (!ctx.bootCart("GRAVITY SHIFT")) return;
    ctx.shot("01_title");
    ctx.play({{kSelect,2,5,"06_help"},{kRight,2,4,nullptr},{kRight,2,4,"07_items"},
              {kB,2,4,nullptr},{kR,2,4,"08_records"},{kB,2,4,nullptr}});
    ctx.play({{kA,2,8,nullptr},{kSelect,2,5,nullptr},{kRight,2,4,nullptr},
              {kA,2,3,nullptr},{kDown,10,2,"02_play"},{kR,2,10,"03_sweep"},{0,0,26,"03_left"},
              {kStart,2,30,"04_pause"},{kStart,2,3,nullptr},{kL,2,40,"05_down"}});
    ctx.play({{kStart,2,2,nullptr},{kB,2,4,nullptr},{kRight,2,3,nullptr},{kRight,2,3,"09_puzzle"},
              {kA,2,2,nullptr},{kDown,36,42,"10_win"},{kA,2,2,nullptr},{kR,2,62,"11_win"},
              {kA,2,2,nullptr},{kB,2,2,nullptr},{kLeft,2,2,nullptr},{kLeft,2,2,nullptr},
              {kDown,38,60,"12_win"}});
    Journal result;
    result.load(ctx.console);
    check((result.wins&7)==7 && result.chain==2,"three puzzles via controller");
    for (int level=3;level<puzzleCount;++level) {
        ctx.play({{kA,2,4,nullptr}});
        if (level==3) {
            ctx.play({{kLeft,2,3,nullptr},{kDown,2,3,nullptr},{kUp,2,3,nullptr},
                      {kSelect,2,4,"17_hint"},{kSelect,2,4,nullptr}});
        }
        if (level==29) ctx.shot("18_final");
        for (char key:puzzles[level].route) {
            Button button=key=='a'?kA:key=='b'?kB:key=='<'?kLeft:key=='>'?kRight:
                          key=='L'?kL:key=='R'?kR:kDown;
            ctx.play({{button,key=='D'?40:2,2,nullptr}});
        }
        ctx.play({{0,0,210,nullptr}});
        result.load(ctx.console);
        check(result.solved(level) && result.puzzleTotal()==level+1,"controller puzzle "+std::to_string(level+1));
    }
    ctx.shot("19_complete");
    check(result.chain>=6 && (result.wins&56)==0,"six chains and mission isolation");
    ctx.play({{kB,2,4,"20_progress"},{kDown,2,3,nullptr},{kL,2,3,"21_jump"},
              {kUp,2,3,nullptr},{kR,2,3,nullptr},{kA,2,4,"16_badges"},{kB,2,3,nullptr},
              {kRight,2,3,nullptr},{kB,2,3,nullptr},{kLeft,2,4,nullptr},{kA,2,5,"13_timed"}});
    auto timer=[&] {
        const auto* p=ctx.console.rgba()+4*240*5;
        return std::vector<uint8_t>(p,p+4*240*8);
    };
    auto priorTime=timer();
    ctx.play({{kStart,2,150,"14_wait"},{kStart,2,4,"15_resume"}});
    check(timer()==priorTime,"pause must freeze timer");
    ctx.play({{0,0,70,nullptr}});
    check(timer()!=priorTime,"timer must resume");
    result.load(ctx.console);
    check(result.skin==1,"palette save");
}
URI_CART_TEST("gravity",run);
}
}
