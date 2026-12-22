#pragma once
#include <array>
#include <cstdint>

namespace uri::gravity {
struct Point {
    int x, y;
    Point operator+(Point b) const { return {x+b.x,y+b.y}; }
    Point turn(int sign) const { return {-sign*y,sign*x}; }
    bool inside() const { return x>=0 && x<10 && y>=0 && y<10; }
    int index() const { return 10*y+x; }
};
constexpr Point dirs[] = {{0,1},{-1,0},{0,-1},{1,0}};
struct Pair { int a=0,b=0; };
enum class Phase { Falling, Settling, Flash, Over };

enum Mode { Endless, Timed, Puzzle, Mission, Zen, Extreme, ModeCount };
enum Kind { Plain, Bomb, Bolt, Charge, Wild, Ice, Metal };
constexpr int colorOf(int id) { return id ? 1+(id-1)%4 : 0; }
constexpr int kindOf(int id) { return id ? (id-1)/4 : 0; }
constexpr int block(int color,Kind kind) { return color+4*kind; }

struct Game {
    Mode mode;
    int stage, generated=0, cleared=0, bestChain=0, shifts=0, perfects=0, fevers=0;
    int meter=0, fever=0, remaining=10751;
    bool won=false, autoShift=false;
    static constexpr int kRush=597;
    static constexpr int kMeter=24;
    bool danger() const;
    void setupPuzzle();
    bool missionDone() const;
    static constexpr int kFlashFrames=16;
    std::array<int,100> board{};
    std::array<bool,100> marked{};
    Point pivot{}, arm{};
    Pair piece{}, next{}, hold{};
    Phase phase=Phase::Falling;
    int gravity=0, energy=8, chain=0, score=0, clock=0, placed=0;
    bool held=false;
    uint32_t seed;
    explicit Game(uint32_t s,Mode m=Endless,int level=0);
    Pair generate();
    void spawn(Pair p);
    bool empty(Point p) const { return p.inside() && !board[p.index()]; }
    bool fits(Point p, Point d) const { return empty(p) && empty(p+d); }
    bool move(Point d);
    bool rotate(int sign);
    bool reserve();
    bool lock(int turn);
    bool settle();
    int groups();
    void tick(bool fast=false);
};
}
