// セリフの おりかえし と、わくごとの もじすう (はみださないかは ray_test.cpp で ぜんぶの セリフを しらべる)
#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "../../core/screen.h"

namespace uri::ray {

struct Frame { int cols, lines; };          // 1ぎょうの もじすう・ぎょうすう
inline constexpr Frame kTalkFrame{21, 3};   // かおの ある かいわ
inline constexpr Frame kNarrFrame{26, 3};   // じのぶん
inline constexpr Frame kFlightFrame{24, 2}; // そらの たびの むせん
inline constexpr Frame kRadioFrame{25, 3};  // ステージの むせん
inline constexpr Frame kDescFrame{24, 3};   // メニューの せつめい
inline constexpr Frame kWideFrame{27, 2};   // スキルと そうびの せつめい
inline constexpr Frame kGunFrame{26, 2};    // 銃の せつめい

// くうはくで おりかえす。「R で」のような ボタンの なまえは つぎの ことばと はなさない
inline std::vector<std::string> wrapText(std::string_view text, int cols) {
    std::vector<std::string> out{""};
    size_t i = 0;
    while (i < text.size()) {
        size_t e = text.find(' ', i);
        if (e == i + 1 && text[i] >= 'A' && text[i] <= 'Z') e = text.find(' ', e + 1);
        if (e == std::string_view::npos) e = text.size();
        const std::string word(text.substr(i, e - i));
        std::string& line = out.back();
        const int w = Screen::textWidth(word) / 8, have = Screen::textWidth(line) / 8;
        if (have && have + 1 + w > cols) out.push_back(word);
        else line += (have ? " " : "") + word;
        i = e + 1;
    }
    return out;
}

}  // namespace uri::ray
