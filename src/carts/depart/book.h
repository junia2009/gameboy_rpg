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
    uint32_t recipes = 0, foes = 0, combos = 0, shiny = 0, wishes = 0, chats = 0;
    uint32_t lost = 0, back = 0, nightsTalk = 0;
    uint32_t pieces = 0;  // ぬしに もらった かけら
    int tsugi = 0;        // 1=「なおせなかった もの」を よんだ 2=ツギが うまれた
    // みつけた わすれもの・かえした わすれもの・みた よるの おしゃべり
    int fac[FacilityCount] = {};
    int count[FoeCount] = {}, star[FoeCount] = {}, heard[FoeCount] = {};  // heard = きいた おもいでの かず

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
    // もう すんでいる こ の ざんぞうを つれて かえると わすれた おもいでが もどる (★+1)
    void take(const Ally& a) {
        star[a.kind] = std::min(3, count[a.kind] ? std::max(star[a.kind] + 1, a.star) : a.star);
        ++count[a.kind];
        if (a.shiny) shiny |= 1u << a.kind;
    }
    Loadout loadout() const {
        static constexpr int carts[] = {2, 3, 4, 6}, beds[] = {0, 8, 16, 26};
        Loadout l;
        l.cart = carts[fac[AtCart]], l.hp = beds[fac[AtBed]], l.perks = std::min(2, fac[AtTools]), l.pan = fac[AtTools] >= 3;
        l.food = fac[AtKitchen], l.luck = fac[AtLantern], l.saved = kinds(), l.wishes = wishes, l.lost = lost, l.tsugi = tsugi >= 2;
        return l;
    }
    std::string encode() const {
        std::ostringstream o;
        o << 5;
        for (int v : {nights, coins, best, wins, ending, story}) o << ' ' << v;
        for (uint32_t v : {recipes, foes, combos, shiny}) o << ' ' << v;
        for (int v : fac) o << ' ' << v;
        for (int i = 0; i < FoeCount; ++i) o << ' ' << count[i] << ' ' << star[i];
        for (int v : heard) o << ' ' << v;
        o << ' ' << wishes << ' ' << chats << ' ' << lost << ' ' << back << ' ' << nightsTalk << ' ' << pieces << ' ' << tsugi;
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
            if (version >= 3) {
                for (int k = 0; k < FoeCount; ++k) i >> b.heard[k], b.heard[k] = std::clamp(b.heard[k], 0, 3);
                i >> b.wishes >> b.chats;
                if (version >= 4) i >> b.lost >> b.back >> b.nightsTalk;
                if (version >= 5) i >> b.pieces >> b.tsugi, b.pieces &= (1u << kNushi) - 1, b.tsugi = std::clamp(b.tsugi, 0, 2);
            }
        }
        for (int* v : {&b.nights, &b.coins, &b.best, &b.wins}) *v = std::clamp(*v, 0, 100000000);
        for (int& v : b.count) v = std::clamp(v, 0, 1000000);
        b.ending = std::clamp(b.ending, 0, 1), b.story = std::clamp(b.story, 0, 10);
        *this = !i.fail() && version >= 1 && version <= 5 ? b : Book{};
    }
};

}  // namespace uri::depart
