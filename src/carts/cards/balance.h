#pragma once
#include "rules.h"
#include <sstream>
#include <string>

namespace uri::cards {
// Free play uses a separate counter per game and room. Each rival also has its own.
struct Momentum {
    static constexpr int rooms=5, games=3;
    int losses[(games+1)*rooms]{};
    static int slot(bool story,int game,int table,int opponent) {
        return story ? games*rooms+opponent : game*rooms+table;
    }
    int lead(int slot,int level) const {
        if(level>=2) return losses[slot]>=3?1:0;
        return std::max(0,losses[slot]-1);
    }
    void finish(int slot,bool won) {
        losses[slot]=won?0:std::min(3,losses[slot]+1);
    }
    std::string save() const {
        std::ostringstream out;
        for(int n:losses) out<<n<<' ';
        return out.str();
    }
    void load(const std::string& raw) {
        std::istringstream in(raw);
        for(int& n:losses) if(!(in>>n) || n<0 || n>3) n=0;
    }
};

struct SplitHands {
    Hand other{};
    int size=0, phase=0;
    bool aces=false;
    void start(Hand& h,Deck& deck) {
        phase=1;
        size=2;
        aces=rank(h[0])==14;
        other[0]=h[1];
        h[1]=deck.draw();
        other[1]=deck.draw();
    }
    void next(Hand& h,int& n) {
        phase=2;
        std::swap(other,h);
        std::swap(size,n);
    }
    // No naturals after splitting. Dealer naturals resolve before the player's turn.
    int result(const Hand& h,int n,int dealer) const {
        auto outcome=[&](int value) {
            if(value>21) return -1;
            return dealer>21?1:(value>dealer)-(value<dealer);
        };
        return outcome(total(other,size))+outcome(total(h,n));
    }
};

inline int pokerChance(Score hand,int discarded,int level,bool facingBet,int aggression) {
    int category=hand[0];
    if(facingBet) {
        if(category>=2) return 100;
        if(category==1) return std::min(100,69+hand[1]*2+aggression*10);
        // Call repeated bluffs more often, especially with an ace.
        return std::min(100,18+aggression*31+(hand[1]==14?14:0)+4*discarded);
    }
    if(level==0) return category>=2?47:category?27:32;
    if(category>=2) return 74+5*level;
    if(category==1) return 17+hand[1]*3+3*(discarded-2);
    return discarded>=3?19+level*3:8;
}
}
