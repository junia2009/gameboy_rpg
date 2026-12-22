#include "puzzles.h"
#include <algorithm>
#include <utility>

namespace uri::gravity {
Game::Game(uint32_t s,Mode m,int level) : mode(m),stage(level),seed(s ? s : 1) {
    piece=generate();
    next=generate();
    if (mode==Puzzle) setupPuzzle();
    spawn(piece);
}

void Game::setupPuzzle() {
    stage=std::clamp(stage,0,puzzleCount-1);
    const auto& spec=puzzles[stage];
    next={};
    piece=spec.piece;
    int i=spec.firstRow*10;
    for (char c:spec.cells) board[i++]=c=='.'?0:c-'0';
}

bool Game::missionDone() const {
    return stage==0 ? cleared>=20 : stage==1 ? bestChain>=2 : score>=1200;
}

bool Game::danger() const {
    if (mode==Zen || mode==Puzzle) return false;
    for (int i=0;i<100;++i) if (board[i]) {
        int distance[]={i/10,9-i%10,9-i/10,i%10};
        if (distance[gravity]<2) return true;
    }
    return false;
}

Pair Game::generate() {
    auto color=[this] {
        seed ^= seed<<13;
        seed ^= seed>>17;
        seed ^= seed<<5;
        return 1+int(seed%4);
    };
    Pair p{color(),color()};
    ++generated;
    if (mode!=Puzzle && generated%5==0) {
        constexpr Kind cycle[]={Bomb,Bolt,Charge,Wild,Ice,Bomb,Metal,Charge};
        p.b=block(p.b,cycle[(generated/5-1)%8]);
    }
    return p;
}

void Game::spawn(Pair p) {
    piece=p;
    constexpr Point starts[]={{4,0},{9,4},{5,9},{0,5}};
    pivot=starts[gravity];
    arm=dirs[gravity].turn(-1);
    clock=0;
    if (mode==Zen && !fits(pivot,arm)) {
        board.fill(0);
        energy=12;
    }
    phase=fits(pivot,arm) ? Phase::Falling : Phase::Over;
}

bool Game::move(Point d) {
    if (phase!=Phase::Falling || !fits(pivot+d,arm)) return false;
    pivot=pivot+d;
    return true;
}

bool Game::rotate(int sign) {
    if (phase!=Phase::Falling) return false;
    Point d=arm.turn(sign);
    // 壁ぎわだけ軸を一マス戻して回す。
    Point p=pivot;
    if (!(p+d).inside()) p=p+Point{-d.x,-d.y};
    if (!fits(p,d)) return false;
    pivot=p;
    arm=d;
    return true;
}

bool Game::reserve() {
    if (mode==Puzzle || phase!=Phase::Falling || held) return false;
    Pair incoming=hold;
    hold=piece;
    held=true;
    if (!incoming.a) incoming=std::exchange(next,generate());
    spawn(incoming);
    return true;
}

bool Game::lock(int turn) {
    if (phase!=Phase::Falling || (turn && !fever && energy<4)) return false;
    autoShift=mode==Extreme && !turn && (placed+1)%4==0;
    if (autoShift) turn=1;
    if (turn) {
        gravity=(gravity+turn+4)%4;
        if (!fever && !autoShift) energy-=4;
        ++shifts;
    }
    board[pivot.index()]=piece.a;
    board[(pivot+arm).index()]=piece.b;
    ++placed;
    chain=clock=0;
    phase=Phase::Settling;
    return true;
}

bool Game::settle() {
    // 床側から走査し、各ブロックを一回だけ進める。
    bool moved=false;
    for (int i=0;i<100;++i) {
        int j=(gravity==0 || gravity==3) ? 99-i : i;
        Point dst=Point{j%10,j/10}+dirs[gravity];
        if (board[j] && empty(dst)) {
            std::swap(board[j],board[dst.index()]);
            moved=true;
        }
    }
    return moved;
}

int Game::groups() {
    marked.fill(false);
    // Search each color separately so a wild card may join two groups.
    std::array<int,100> queue{};
    for (int color=1;color<=4;++color) {
        std::array<bool,100> seen{};
        auto matches=[&](int id) {
            return kindOf(id)==Wild || (kindOf(id)<Ice && colorOf(id)==color);
        };
        for (int i=0;i<100;++i) {
            if (seen[i] || !matches(board[i])) continue;
            queue[0]=i;
            seen[i]=true;
            int size=1;
            for (int k=0;k<size;++k) {
                int j=queue[k];
                for (auto d:dirs) {
                    Point p=Point{j%10,j/10}+d;
                    if (!p.inside() || seen[p.index()] || !matches(board[p.index()])) continue;
                    queue[size++]=p.index();
                    seen[p.index()]=true;
                }
            }
            if (size>=4) for (int k=0;k<size;++k) marked[queue[k]]=true;
        }
    }
    // Queue each cell at most once, including secondary detonations.
    int count=0;
    for (int i=0;i<100;++i) if (marked[i]) queue[count++]=i;
    auto hit=[&](Point p) {
        if (p.inside() && board[p.index()] && !marked[p.index()]) {
            marked[p.index()]=true;
            queue[count++]=p.index();
        }
    };
    for (int k=0;k<count;++k) {
        int i=queue[k], kind=kindOf(board[i]);
        Point p{i%10,i/10};
        if (kind==Bomb)
            for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) hit(p+Point{x,y});
        if (kind==Bolt)
            for (int j=0;j<10;++j) hit(gravity%2?Point{j,p.y}:Point{p.x,j});
    }
    return count;
}

void Game::tick(bool fast) {
    if (phase==Phase::Over) return;
    if (fever) --fever;
    if (mode==Timed && --remaining<=0) { phase=Phase::Over; return; }
    // No time pressure in puzzle mode. A tap advances once; holding drops.
    if (mode==Puzzle && phase==Phase::Falling) {
        if (!fast) { clock=0; return; }
        ++clock;
        if (clock==1 || (clock>=12 && clock%2==0)) {
            if (!move(dirs[gravity])) lock(0);
        }
        return;
    }
    ++clock;
    if (phase==Phase::Falling) {
        if (clock < (fast ? 3 : std::max(10,(mode==Extreme?26:42)-placed/3))) return;
        clock=0;
        if (!move(dirs[gravity])) lock(0);
    } else if (phase==Phase::Settling && clock>=3) {
        clock=0;
        if (settle()) return;
        int n=groups();
        if (n) {
            ++chain;
            bestChain=std::max(bestChain,chain);
            cleared+=n;
            score=std::min(9999999,score+10*n*chain*chain*(fever?3:1));
            if (fever && chain>1) fever=std::min(kRush,fever+60);
            if (!fever && mode!=Puzzle) {
                meter+=n*chain;
                if (meter>=kMeter) { meter=0; fever=kRush; ++fevers; }
            }
            for (int i=0;i<100;++i)
                if (marked[i] && kindOf(board[i])==Charge) energy=12;
            energy=std::min(12,energy+n+2*(chain-1));
            phase=Phase::Flash;
        } else {
            if (mode==Puzzle || (mode==Mission && missionDone())) {
                won=mode==Mission || perfects>0;
                phase=Phase::Over;
                return;
            }
            held=false;
            spawn(std::exchange(next,generate()));
        }
    } else if (phase==Phase::Flash && clock>=kFlashFrames) {
        for (int i=0;i<100;++i) if (marked[i]) {
            board[i]=0;
            for (Point d:dirs) {
                Point p=Point{i%10,i/10}+d;
                if (p.inside() && kindOf(board[p.index()])==Ice)
                    board[p.index()]=colorOf(board[p.index()]);
            }
        }
        if (std::none_of(board.begin(),board.end(),[](int id){return id!=0;})) ++perfects;
        clock=0;
        phase=Phase::Settling;
    }
}
}
