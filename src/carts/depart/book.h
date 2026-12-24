// よるを またいで のこる おみせの きろく (depart.book)
#pragma once
#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>

#include "game.h"

namespace uri::depart {

struct Book {
    int nights = 0, coins = 0, best = 0, wins = 0, ending = 0, story = 0;
    uint32_t recipes = 0, foes = 0, combos = 0, shiny = 0;
    int fac[FacilityCount] = {};
    int count[FoeCount] = {}, star[FoeCount] = {};

    uint32_t kinds() const {
        uint32_t m = 0;
        for (int i = 0; i < FoeCount; ++i) m |= count[i] ? 1u << i : 0u;
        return m;
    }
    int rescued() const {  // おおどけいを のぞく しゅるい
        int n = 0;
        for (int i = 0; i < kFriends; ++i) n += count[i] > 0;
        return n;
    }
    int missing() const {
        int n = 0;
        for (int i = 0; i < kNeeded; ++i) n += !count[i];
        return n;
    }
    void take(const Ally& a) {
        ++count[a.kind];
        star[a.kind] = std::max(star[a.kind], a.star);
        if (a.shiny) shiny |= 1u << a.kind;
    }
    Loadout loadout() const {
        static constexpr int carts[] = {2, 3, 4, 6}, beds[] = {0, 8, 16, 26};
        Loadout l;
        l.cart = carts[fac[AtCart]], l.hp = beds[fac[AtBed]], l.perks = std::min(2, fac[AtTools]), l.pan = fac[AtTools] >= 3;
        l.food = fac[AtKitchen], l.luck = fac[AtLantern], l.saved = kinds();
        return l;
    }
    std::string encode() const {
        std::ostringstream o;
        o << 2;
        for (int v : {nights, coins, best, wins, ending, story}) o << ' ' << v;
        for (uint32_t v : {recipes, foes, combos, shiny}) o << ' ' << v;
        for (int v : fac) o << ' ' << v;
        for (int i = 0; i < FoeCount; ++i) o << ' ' << count[i] << ' ' << star[i];
        return o.str();
    }
    void decode(const std::string& s) {
        std::istringstream i(s);
        Book b;
        int version = 0;
        i >> version;
        if (version == 1) {  // まえの ばん: あわせわざの ずかんだけ ひきつぐ
            int skip = 0;
            for (int k = 0; k < 7; ++k) i >> skip;
            i >> b.recipes;
        } else {
            i >> b.nights >> b.coins >> b.best >> b.wins >> b.ending >> b.story >> b.recipes >> b.foes >> b.combos >> b.shiny;
            for (int& v : b.fac) i >> v, v = std::clamp(v, 0, 3);
            for (int k = 0; k < FoeCount; ++k) i >> b.count[k] >> b.star[k], b.star[k] = std::clamp(b.star[k], 0, 3);
        }
        *this = !i.fail() && (version == 1 || version == 2) ? b : Book{};
    }
};

}  // namespace uri::depart
