#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <numeric>

namespace uri::cards {
using Hand = std::array<int,12>;
inline int rank(int card) { return card % 13 + 2; }
inline int suit(int card) { return card / 13; }

struct Deck {
    std::array<int,52> cards{};
    int next = 0;
    void shuffle(std::mt19937& rng) {
        std::iota(cards.begin(),cards.end(),0);
        std::shuffle(cards.begin(),cards.end(),rng);
        next = 0;
    }
    int draw() { return cards.at(next++); }
};

inline int total(const Hand& h,int n) {
    int sum=0, aces=0;
    for(int i=0;i<n;++i) {
        int r=rank(h[i]);
        aces += r==14;
        sum += r==14 ? 1 : std::min(r,10);
    }
    return aces && sum<=11 ? sum+10 : sum;
}
inline int blackjack(const Hand& you,int n,const Hand& cpu,int m) {
    int a=total(you,n), b=total(cpu,m);
    if(a>21) return -1;
    if(b>21) return 1;
    if(a==21 && b==21) return (n==2)-(m==2);
    return (a>b)-(a<b);
}

// Lexicographic order: category, then groups by multiplicity and high kickers.
using Score = std::array<int,6>;
inline Score score(const Hand& h) {
    int count[15]{};
    bool flush=true;
    for(int i=0;i<5;i++) {
        ++count[rank(h[i])];
        flush &= suit(h[i])==suit(h[0]);
    }
    Score s{};
    int pos=1;
    for(int n=4;n>=1;n--)
        for(int r=14;r>=2;r--) if(count[r]==n) s[pos++]=r;
    if(pos==6) {
        bool wheel=s[1]==14 && s[2]==5;
        if(wheel || s[1]-s[5]==4) return {flush?8:4,wheel?5:s[1]};
        s[0]=flush?5:0;
    } else if(count[s[1]]==4) s[0]=7;
    else if(count[s[1]]==3) s[0]=pos==3?6:3;
    else s[0]=pos==4?2:1;
    return s;
}

inline int exchangeMask(const Hand& h) {
    auto s=score(h);
    if(s[0]>=4) return 0;
    int suits[4]{}, ranks[15]{};
    for(int i=0;i<5;i++) {
        ++suits[suit(h[i])];
        ++ranks[rank(h[i])];
    }
    int flush=-1, run=0;
    if(!s[0]) {
        for(int i=0;i<4;i++) if(suits[i]==4) flush=i;
        ranks[1]=ranks[14];
        for(int low=1;low<=10;low++)
            if(std::accumulate(ranks+low,ranks+low+5,0)==4) run=low;
    }
    int mask=0;
    for(int i=0;i<5;i++) {
        int r=rank(h[i]);
        bool keep=ranks[r]>=2;
        if(!s[0]) {
            if(flush>=0) keep=suit(h[i])==flush;
            else if(run) keep=(r>=run && r<run+5) || (run==1 && r==14);
            else keep=r>=s[2];
        }
        if(!keep) mask|=1<<i;
    }
    return mask;
}
inline int cpuDraw(Hand& h,Deck& deck) {
    int mask=exchangeMask(h), changed=0;
    for(int i=0;i<5;i++) if(mask&(1<<i)) {h[i]=deck.draw(); ++changed;}
    return changed;
}
}
