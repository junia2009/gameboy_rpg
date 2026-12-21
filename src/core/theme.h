// 本体メニューのテーマカラー (DS のユーザーカラーのように選べる)
#pragma once

#include <array>
#include <string_view>

#include "screen.h"

namespace uri {

struct Theme {
    std::string_view name;
    Color main;   // バー・枠
    Color light;  // 背景の方眼
    Color bg;     // 背景
};

inline constexpr std::array<Theme, 6> kThemes = {{
    {"パールブルー", hex(0x5A8CD8), hex(0xD4E4F8), hex(0xF0F6FF)},
    {"さくら", hex(0xE0708C), hex(0xF8D8E0), hex(0xFFF4F6)},
    {"わかば", hex(0x48A860), hex(0xD4F0D8), hex(0xF2FBF2)},
    {"みかん", hex(0xE8882C), hex(0xF8E0C4), hex(0xFFF8EE)},
    {"ぶどう", hex(0x8A62C8), hex(0xE4D8F4), hex(0xF8F4FF)},
    {"すみ", hex(0x505868), hex(0xD8DCE2), hex(0xF4F5F7)},
}};

inline constexpr Color kInk = hex(0x303040);        // 文字
inline constexpr Color kInkShadow = hex(0xC8C8D0);  // 文字の影 (エメラルド風)
inline constexpr Color kWhite = hex(0xFFFFFF);

}  // namespace uri
