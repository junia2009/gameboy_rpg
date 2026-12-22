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

struct Game {
    static constexpr int kFlashFrames=16;
    std::array<int,100> board{};
    std::array<bool,100> marked{};
    Point pivot{}, arm{};
    Pair piece{}, next{}, hold{};
    Phase phase=Phase::Falling;
    int gravity=0, energy=8, chain=0, score=0, clock=0, placed=0;
    bool held=false;
    uint32_t seed;
    explicit Game(uint32_t s);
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
