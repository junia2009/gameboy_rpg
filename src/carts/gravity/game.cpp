#include "game.h"
#include <algorithm>
#include <utility>

namespace uri::gravity {
Game::Game(uint32_t s) : seed(s ? s : 1) {
    piece=generate();
    next=generate();
    spawn(piece);
}

Pair Game::generate() {
    auto color=[this] {
        seed ^= seed<<13;
        seed ^= seed>>17;
        seed ^= seed<<5;
        return 1+int(seed%4);
    };
    return {color(),color()};
}

void Game::spawn(Pair p) {
    piece=p;
    constexpr Point starts[]={{4,0},{9,4},{5,9},{0,5}};
    pivot=starts[gravity];
    arm=dirs[gravity].turn(-1);
    clock=0;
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
    if (phase!=Phase::Falling || held) return false;
    Pair incoming=hold;
    hold=piece;
    held=true;
    if (!incoming.a) incoming=std::exchange(next,generate());
    spawn(incoming);
    return true;
}

bool Game::lock(int turn) {
    if (phase!=Phase::Falling || (turn && energy<4)) return false;
    if (turn) {
        gravity=(gravity+turn+4)%4;
        energy-=4;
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
    std::array<bool,100> seen{};
    std::array<int,100> queue{};
    int count=0;
    for (int i=0;i<100;++i) {
        if (!board[i] || seen[i]) continue;
        queue[0]=i;
        seen[i]=true;
        int size=1;
        for (int k=0;k<size;++k) {
            int j=queue[k];
            for (auto d:dirs) {
                Point p=Point{j%10,j/10}+d;
                if (!p.inside() || seen[p.index()] || board[p.index()]!=board[i]) continue;
                queue[size++]=p.index();
                seen[p.index()]=true;
            }
        }
        if (size<4) continue;
        for (int k=0;k<size;++k) marked[queue[k]]=true;
        count+=size;
    }
    return count;
}

void Game::tick(bool fast) {
    if (phase==Phase::Over) return;
    ++clock;
    if (phase==Phase::Falling) {
        if (clock < (fast ? 3 : std::max(10,42-placed/3))) return;
        clock=0;
        if (!move(dirs[gravity])) lock(0);
    } else if (phase==Phase::Settling && clock>=3) {
        clock=0;
        if (settle()) return;
        int n=groups();
        if (n) {
            ++chain;
            score=std::min(9999999,score+10*n*chain*chain);
            energy=std::min(12,energy+n+2*(chain-1));
            phase=Phase::Flash;
        } else {
            held=false;
            spawn(std::exchange(next,generate()));
        }
    } else if (phase==Phase::Flash && clock>=kFlashFrames) {
        for (int i=0;i<100;++i) if (marked[i]) board[i]=0;
        clock=0;
        phase=Phase::Settling;
    }
}
}
