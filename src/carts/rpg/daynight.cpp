// とけいと つながる せかい: あさ・ひる・ゆう・よる の いろ、あかり、であいの かわりかた
#include <algorithm>
#include <array>
#include <cmath>

#include "gfx.h"
#include "world.h"

namespace uri::rpg {

Tod todOf(int hour) {
    if (hour >= 5 && hour < 9) return Tod::Morning;
    if (hour >= 9 && hour < 16) return Tod::Day;
    if (hour >= 16 && hour < 19) return Tod::Evening;
    return Tod::Night;
}

const char* todName(Tod t) {
    static const char* const n[] = {"あさ", "ひる", "ゆうがた", "よる"};
    return n[static_cast<int>(t)];
}

const char* todGreeting(Tod t) {
    static const char* const n[] = {"おはよう！", "こんにちは！", "いらっしゃい！", "こんばんは！"};
    return n[static_cast<int>(t)];
}

// そらの みえない ばしょ (いえ・ほらあな・よみの さか・そらの うえ) は かわらない
bool hasSky(MapId m) {
    if (mapDef(m).indoor) return false;
    return m != MapId::Mine && m != MapId::Yomi && m != MapId::Iwayado && m != MapId::Takama && m != MapId::Kakehashi;
}

void drawTod(Screen& s, Tod t, const std::vector<Light>& lights, int x0, int y0, int w, int h) {
    if (t == Tod::Day) return;
    if (t == Tod::Morning) {
        s.blendRect(x0, y0, w, h, hex(0xFFE8C8), 2);
        return;
    }
    const bool night = t == Tod::Night;
    const Color tint = night ? hex(0x101850) : hex(0xE06020);
    const int base = night ? 8 : 4;
    static std::array<int8_t, static_cast<size_t>(kScreenW* kScreenH)> glow;
    glow.fill(0);
    for (const auto& L : lights) {
        for (int y = std::max(0, L.y - L.r); y < std::min(kScreenH, L.y + L.r); ++y)
            for (int x = std::max(0, L.x - L.r); x < std::min(kScreenW, L.x + L.r); ++x) {
                const int d2 = (x - L.x) * (x - L.x) + (y - L.y) * (y - L.y);
                if (d2 >= L.r * L.r) continue;
                const int g = L.power * (L.r * L.r - d2) / (L.r * L.r) + 1;
                int8_t& p = glow[static_cast<size_t>(y * kScreenW + x)];
                p = static_cast<int8_t>(std::max<int>(p, g));
            }
    }
    const Color warm = hex(0xFFC060);
    for (int y = std::max(0, y0); y < std::min(kScreenH, y0 + h); ++y)
        for (int x = std::max(0, x0); x < std::min(kScreenW, x0 + w); ++x) {
            const int g = glow[static_cast<size_t>(y * kScreenW + x)];
            Color c = mix(s.get(x, y), tint, std::max(0, base - g));
            if (g > 3) c = mix(c, warm, std::min(4, (g - 2) / 2));
            s.pset(x, y, c);
        }
}

void drawFireflies(Screen& s, int camX, int camY, uint32_t t) {
    for (int i = 0; i < 14; ++i) {
        const double a = t * 0.012 + i * 1.7;
        int x = static_cast<int>(i * 71 + 26 * std::sin(a) + 9 * std::sin(a * 2.3)) - camX;
        int y = static_cast<int>(i * 97 + 18 * std::cos(a * 1.3)) - camY;
        x = ((x % (kScreenW + 20)) + kScreenW + 20) % (kScreenW + 20) - 10;
        y = ((y % (kScreenH + 20)) + kScreenH + 20) % (kScreenH + 20) - 10;
        const int k = static_cast<int>(5 * std::sin(t * 0.05 + i * 2) + 4);
        if (k <= 0) continue;
        s.blendRect(x - 2, y - 1, 6, 4, hex(0xD0F060), k / 2);
        s.blendRect(x - 1, y - 2, 4, 6, hex(0xD0F060), k / 2);
        s.blendRect(x, y, 2, 2, hex(0xF8FFC0), 16);
    }
}

// じかんで あらわれる めずらしい おきゃくさん
const std::vector<TodGuest>& todGuests() {
    using S = SpeciesId;
    static const std::vector<TodGuest> v = {
        {MapId::Route1, Tod::Morning, S::Hiyokko, 4, 5},      {MapId::Route1, Tod::Day, S::Fukurasuzu, 4, 5},
        {MapId::Route1, Tod::Evening, S::Karasukko, 4, 5},    {MapId::Route1, Tod::Night, S::Houhou, 4, 6},
        {MapId::Forest, Tod::Morning, S::Takenokko, 9, 12},   {MapId::Forest, Tod::Day, S::Chagamaru, 9, 12},
        {MapId::Forest, Tod::Evening, S::Karakasakko, 9, 12}, {MapId::Forest, Tod::Night, S::Koumorin, 9, 12},
        {MapId::Kawase, Tod::Morning, S::Teruteru, 11, 14},   {MapId::Kawase, Tod::Day, S::Manekikko, 11, 14},
        {MapId::Kawase, Tod::Evening, S::Omenko, 11, 14},     {MapId::Kawase, Tod::Night, S::Tsukiusa, 11, 14},
        {MapId::Inaho, Tod::Morning, S::Tsurukko, 14, 17},    {MapId::Inaho, Tod::Day, S::Soyorin, 14, 17},
        {MapId::Inaho, Tod::Evening, S::Karasukko, 14, 17},   {MapId::Inaho, Tod::Night, S::Karakasakko, 14, 17},
        {MapId::Hinomoto, Tod::Morning, S::Houkikko, 17, 20}, {MapId::Hinomoto, Tod::Day, S::Fukurasuzu, 17, 20},
        {MapId::Hinomoto, Tod::Evening, S::Odorikko, 17, 20}, {MapId::Hinomoto, Tod::Night, S::Hitodama, 17, 20},
        {MapId::FireMt, Tod::Morning, S::Tsubomin, 20, 23},   {MapId::FireMt, Tod::Day, S::Haniwakko, 20, 23},
        {MapId::FireMt, Tod::Evening, S::Kogatana, 20, 23},   {MapId::FireMt, Tod::Night, S::Mukaebi, 20, 23},
        {MapId::Pass, Tod::Morning, S::Kururin, 22, 25},      {MapId::Pass, Tod::Day, S::Bekokko, 22, 25},
        {MapId::Pass, Tod::Evening, S::Korodaruma, 22, 25},   {MapId::Pass, Tod::Night, S::Hoshikuzu, 22, 25},
        {MapId::Narukami, Tod::Morning, S::Hiyokko, 25, 27},  {MapId::Narukami, Tod::Day, S::Takoppi, 25, 27},
        {MapId::Narukami, Tod::Evening, S::Suzurin, 25, 27},  {MapId::Narukami, Tod::Night, S::Bakezouri, 25, 27},
        {MapId::Tatara, Tod::Morning, S::Soyorin, 31, 33},   {MapId::Tatara, Tod::Day, S::Kagamikko, 31, 33},
        {MapId::Tatara, Tod::Evening, S::Kabutokko, 31, 33},  {MapId::Tatara, Tod::Night, S::Koumorin, 31, 33},
        {MapId::Kazahaya, Tod::Morning, S::Asahikko, 32, 35}, {MapId::Kazahaya, Tod::Day, S::Pokapo, 32, 35},
        {MapId::Kazahaya, Tod::Evening, S::Hirahira, 32, 35}, {MapId::Kazahaya, Tod::Night, S::Bakukko, 32, 35},
        {MapId::Tsumuji, Tod::Morning, S::Asahikko, 36, 38},  {MapId::Tsumuji, Tod::Day, S::Kazaguruma, 36, 38},
        {MapId::Tsumuji, Tod::Evening, S::Hirahira, 36, 38},  {MapId::Tsumuji, Tod::Night, S::Fukurouji, 36, 38},
        {MapId::Shirayuki, Tod::Morning, S::Asahikko, 37, 40},{MapId::Shirayuki, Tod::Day, S::Hinatan, 37, 40},
        {MapId::Shirayuki, Tod::Evening, S::Sennezuru, 37, 40},{MapId::Shirayuki, Tod::Night, S::Kiraboshi, 37, 40},
        {MapId::Yukimi, Tod::Morning, S::Tsurukko, 41, 43},   {MapId::Yukimi, Tod::Day, S::Daikichi, 41, 43},
        {MapId::Yukimi, Tod::Evening, S::Zashikiwarashi, 41, 43},{MapId::Yukimi, Tod::Night, S::Tsukiusa, 41, 43},
        {MapId::Tsukimi, Tod::Morning, S::Hikaribotaru, 44, 46},{MapId::Tsukimi, Tod::Day, S::Warashikko, 44, 46},
        {MapId::Tsukimi, Tod::Evening, S::Okuribi, 44, 46},   {MapId::Tsukimi, Tod::Night, S::Kiraboshi, 44, 46},
        {MapId::Lake, Tod::Morning, S::Mizuchi, 45, 48},      {MapId::Lake, Tod::Day, S::Shiotsuchi, 45, 48},
        {MapId::Lake, Tod::Evening, S::Okuribi, 45, 48},      {MapId::Lake, Tod::Night, S::Yumekui, 45, 48},
        {MapId::Asahi, Tod::Morning, S::Hikaribotaru, 50, 52},    {MapId::Asahi, Tod::Day, S::Ohisamaru, 50, 52},
        {MapId::Asahi, Tod::Evening, S::Uzume, 50, 52},       {MapId::Asahi, Tod::Night, S::Mikaboshi, 50, 52},
    };
    return v;
}

// マップの であい + じかんの えいきょう。よるは よる・たまの ちびがみが、ひるは ひかりの ちびがみが よく でる
std::vector<Encounter> encountersAt(MapId m, Tod t) {
    std::vector<Encounter> v = mapDef(m).encounters;
    if (v.empty() || !hasSky(m)) return v;
    int total = 0;
    for (auto& e : v) {
        const Type ty = speciesDef(e.species).type;
        const bool dark = ty == Type::Night || ty == Type::Spirit;
        const bool sunny = ty == Type::Light || ty == Type::Grass;
        e.weight *= 2;
        if (dark) e.weight = e.weight * (t == Tod::Night ? 5 : t == Tod::Evening ? 3 : 2) / 2;
        if (sunny) e.weight = e.weight * (t == Tod::Night ? 1 : t == Tod::Morning ? 4 : 3) / 2;
        total += e.weight;
    }
    for (const auto& g : todGuests())
        if (g.map == m && g.tod == t) v.push_back({g.species, g.minLevel, g.maxLevel, std::max(1, total * 14 / 100)});
    return v;
}

}  // namespace uri::rpg
