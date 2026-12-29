#pragma once
#include <algorithm>
#include <sstream>
#include <string>

namespace uri::cards {
constexpr int gates[]={0,5000,10000,50000,100000};
constexpr int minimum[]={100,500,1000,5000,10000};
constexpr int prices[]={400,800,1500};
constexpr int goal[]={3,3,3,4,4};
struct Purse {
    static constexpr int cap=99999999;
    int coins=1000,peak=1000,owned=0,worn=0,held=0;
    int level() const {
        int i=0;
        while(i<4 && peak>=gates[i+1]) ++i;
        return i;
    }
    std::string pack() const {
        std::ostringstream o;
        o<<coins<<' '<<peak<<' '<<owned<<' '<<worn;
        return o.str();
    }
    void load(const std::string& raw) {
        Purse p;
        std::istringstream in(raw);
        if(in>>p.coins>>p.peak>>p.owned>>p.worn && p.coins>=0 && p.coins<=p.peak &&
           p.peak>=1000 && p.peak<=cap && p.owned>=0 && p.owned<8 && (p.worn&~p.owned)==0)
            *this=p;
    }
    bool equip(int item) {
        int bit=1<<item;
        if(!(owned&bit)) {
            if(coins<prices[item]) return false;
            coins-=prices[item];
            owned|=bit;
        }
        worn^=bit;
        return true;
    }
    bool reserve(int table,int step) {
        if(held || table<0 || table>level() || step<1 || step>5) return false;
        int cost=minimum[table]*step;
        if(cost>coins) return false;
        coins-=cost;
        held=cost;
        return true;
    }
    int finish(bool victory,bool rescue=false) {
        int before=coins+held;
        if(victory) coins=std::min(cap,coins+(rescue?500:2*held));
        held=0;
        peak=std::max(peak,coins);
        return coins-before;
    }
};
}
