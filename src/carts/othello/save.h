// せっていと、かくし レベル「ぬし」の かいほう じょうきょう。
#pragma once
#include <algorithm>
#include <sstream>
#include <string>
#include "ai.h"

namespace uri::othello {

inline constexpr const char* kSaveKey = "othello.save";
inline constexpr int kNushiWins = 5;  // 「つよい」に なんかい かつと ぬしが でるか

struct Progress {
    bool twoPlayers = false;
    Level level = Normal;
    Side human = Dark;
    bool hints = true;
    int hardWins = 0;

    bool nushi() const { return hardWins >= kNushiWins; }
    int levels() const { return nushi() ? kLevels : Nushi; }
    // 「つよい」に かった。ちょうど ぬしが でたら true
    bool winHard() {
        if (nushi()) return false;
        ++hardWins;
        return nushi();
    }

    std::string encode() const {
        std::ostringstream out;
        out << "1 " << twoPlayers << ' ' << level << ' ' << human << ' ' << hints << ' ' << hardWins;
        return out.str();
    }
    // こわれた データは はじめからと おなじに する
    static Progress decode(const std::string& text) {
        std::istringstream in(text);
        int version = 0, two = 0, level = 0, human = 0, hints = 0, wins = 0;
        if (!(in >> version >> two >> level >> human >> hints >> wins) || version != 1) return {};
        Progress p;
        p.hardWins = std::clamp(wins, 0, kNushiWins);
        p.twoPlayers = two != 0;
        p.level = static_cast<Level>(std::clamp(level, 0, p.levels() - 1));
        p.human = human ? Light : Dark;
        p.hints = hints != 0;
        return p;
    }
};

}  // namespace uri::othello
