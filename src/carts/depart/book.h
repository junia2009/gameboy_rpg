// ぼうけんを またいで のこる きろく (depart.book)
#pragma once
#include <cstdint>
#include <sstream>
#include <string>

#include "data.h"

namespace uri::depart {

struct Book {
    int best = 0, clears = 0, hardClears = 0, bestTurns = 0, runs = 0, day = 0, dayBest = 0;
    uint32_t recipes = 0, foes = 0;

    std::string encode() const {
        std::ostringstream o;
        o << 1;
        for (int v : {best, clears, hardClears, bestTurns, runs, day, dayBest}) o << ' ' << v;
        o << ' ' << recipes << ' ' << foes;
        return o.str();
    }
    void decode(const std::string& s) {
        std::istringstream i(s);
        Book b;
        int version = 0;
        i >> version >> b.best >> b.clears >> b.hardClears >> b.bestTurns >> b.runs >> b.day >> b.dayBest >> b.recipes >> b.foes;
        if (!i.fail() && version == 1) *this = b;
        else *this = Book{};
    }
};

}  // namespace uri::depart
