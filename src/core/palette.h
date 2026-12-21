// 液晶の色 (4階調) のプリセット
#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace uri {

struct Palette {
    std::string_view name;
    std::array<uint32_t, 4> rgb;  // 0xRRGGBB, 明るい順
};

inline constexpr std::array<Palette, 6> kPalettes = {{
    {"クラシック", {0xE0F8D0, 0x88C070, 0x346856, 0x081820}},
    {"ポケット", {0xE4E8D0, 0xA6AE8C, 0x5E6450, 0x1E2018}},
    {"ライト", {0x7CF0D0, 0x3CB8A0, 0x18705C, 0x02302A}},
    {"セピア", {0xF8E8C8, 0xD8A878, 0x906048, 0x302018}},
    {"さくら", {0xFFF0F4, 0xF4A4BC, 0xA04870, 0x3A1428}},
    {"モノクロ", {0xF4F4F0, 0xACACA8, 0x5C5C58, 0x101010}},
}};

// 電源 OFF の液晶 (真っ暗)
inline constexpr uint32_t kLcdOff = 0x070A08;

}  // namespace uri
