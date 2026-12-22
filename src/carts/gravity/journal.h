#pragma once
#include "puzzles.h"
#include <bit>
#include "../../core/console.h"
#include <algorithm>
#include <sstream>

namespace uri::gravity {
struct Journal {
    static constexpr auto key="gravity.records.v1";
    int best[ModeCount]{};
    int cleared=0, chain=0, perfects=0, fevers=0, shifts=0, wins=0;
    int skin=0;
    // v1 already uses bits 0..2 for puzzles and 3..5 for missions.
    // Append a separate field for puzzle 4 onward, leaving that prefix intact.
    uint32_t extra=0;
    static_assert(puzzleCount<=34);
    bool solved(int level) const {
        return level<3 ? (wins&(1<<level)) : (extra&(1u<<(level-3)));
    }
    int puzzleTotal() const { return std::popcount(unsigned(wins&7))+std::popcount(extra); }
    static constexpr int goals[10][5]={
        {4,50,250,1000,5000},{2,3,4,5,6},{1,3,10,25,50},{1,5,20,50,100},
        {5,25,100,500,2000},{100,500,1500,5000,10000},{100,500,1200,2500,5000},
        {100,300,800,1500,3000},{1,2,3,4,6},{100,500,2000,5000,10000}
    };
    int value(int i) const {
        int count=std::popcount(extra);
        for (int n=wins;n;n>>=1) count+=n&1;
        int data[]={cleared,chain,perfects,fevers,shifts,best[Endless],best[Timed],best[Extreme],count,best[Zen]};
        return data[i];
    }
    int tier(int i) const {
        int n=0;
        while (n<5 && value(i)>=goals[i][n]) ++n;
        return n;
    }
    int badges() const {
        int total=0;
        for (int i=0;i<10;++i) total+=tier(i);
        return total;
    }
    void load(Console& c) {
        std::istringstream in(c.loadData(key));
        Journal tmp;
        for (int& n:tmp.best) if (!(in>>n) || n<0 || n>9999999) return;
        for (int* v:{&tmp.cleared,&tmp.chain,&tmp.perfects,&tmp.fevers,&tmp.shifts,&tmp.wins,&tmp.skin})
            if (!(in>>*v) || *v<0 || *v>99999999) return;
        if (tmp.skin>2 || tmp.wins>63) return;
        uint32_t more=0;
        if (in>>more && more<(1u<<(puzzleCount-3))) tmp.extra=more;
        *this=tmp;
    }
    void save(Console& c) const {
        std::ostringstream out;
        for (int n:best) out<<n<<' ';
        out<<cleared<<' '<<chain<<' '<<perfects<<' '<<fevers<<' '<<shifts<<' '<<wins<<' '<<skin<<' '<<extra;
        c.saveData(key,out.str());
    }
    void update(Console& c,const Game& g,Journal& prior) {
        auto old=*this;
        best[g.mode]=std::max(best[g.mode],g.score);
        chain=std::max(chain,g.bestChain);
        auto add=[](int& total,int& last,int value) {
            total=std::min(99999999,total+value-last);
            last=value;
        };
        add(cleared,prior.cleared,g.cleared);
        add(perfects,prior.perfects,g.perfects);
        add(fevers,prior.fevers,g.fevers);
        add(shifts,prior.shifts,g.shifts);
        if (g.won) {
            if (g.mode==Puzzle && g.stage>=3) extra|=1u<<(g.stage-3);
            else wins|=1<<(g.stage+(g.mode==Mission?3:0));
        }
        if (old.best[g.mode]!=best[g.mode] || old.chain!=chain || old.cleared!=cleared ||
            old.perfects!=perfects || old.fevers!=fevers || old.shifts!=shifts || old.wins!=wins || old.extra!=extra)
            save(c);
    }
};
}
