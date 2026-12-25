#include <string>
#include <algorithm>
#include <cmath>
#include "gfx.h"
#include "trial.h"

#include <array>
#include <string_view>
#include <vector>

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- 共通
Sprite makeSprite(const std::vector<std::string_view>& rows, const Pal& pal) {
    Sprite sp;
    sp.h = static_cast<int>(rows.size());
    for (auto r : rows) sp.w = std::max(sp.w, static_cast<int>(r.size()));
    sp.px.assign(static_cast<size_t>(sp.w * sp.h), kClear);
    for (int y = 0; y < sp.h; ++y) {
        const auto r = rows[static_cast<size_t>(y)];
        for (int x = 0; x < static_cast<int>(r.size()); ++x) {
            const char ch = r[static_cast<size_t>(x)];
            int idx = -1;
            if (ch >= '0' && ch <= '9') idx = ch - '0';
            else if (ch >= 'a' && ch <= 'f') idx = ch - 'a' + 10;
            if (idx >= 0) sp.px[static_cast<size_t>(y * sp.w + x)] = pal[static_cast<size_t>(idx)];
        }
    }
    return sp;
}

// 16x16 のタイルを手続きで描くためのキャンバス
struct Canvas {
    Sprite sp;
    explicit Canvas(Color fill, int w = kTile, int h = kTile) {
        sp.w = w;
        sp.h = h;
        sp.px.assign(static_cast<size_t>(w * h), fill);
    }
    void p(int x, int y, Color c) {
        if (x >= 0 && y >= 0 && x < sp.w && y < sp.h) sp.px[static_cast<size_t>(y * sp.w + x)] = c;
    }
    void rect(int x, int y, int w, int h, Color c) {
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) p(x + i, y + j, c);
    }
    // ドット絵を重ねる ('.' は透明)
    void art(int x, int y, const std::vector<std::string_view>& rows, const Pal& pal) {
        for (size_t j = 0; j < rows.size(); ++j)
            for (size_t i = 0; i < rows[j].size(); ++i) {
                const char ch = rows[j][i];
                int idx = -1;
                if (ch >= '0' && ch <= '9') idx = ch - '0';
                else if (ch >= 'a' && ch <= 'f') idx = ch - 'a' + 10;
                if (idx >= 0) p(x + static_cast<int>(i), y + static_cast<int>(j), pal[static_cast<size_t>(idx)]);
            }
    }
};

// ---------------------------------------------------------------- 人物
// 頭 (13 行) + からだ (7 行) = 16x20。
// 1 りんかく 2 はだ 3 はだのかげ 4 かみ 5 ぼうし 6 ぼうしのリボン 7 ふく 8 ふくのかげ
// 9 ズボン a ズボンのかげ c くつ
using Rows = std::vector<std::string_view>;

const Rows kHatDown = {
    "................",
    ".....111111.....",
    "....15555551....",
    "....15555551....",
    "...1666666661...",
    ".11555555555511.",
    "1555555555555551",
    ".11444444444411.",
    "..142222222241..",
    "..142122221241..",
    "..142122221241..",
    "..132222222231..",
    "...1132222311...",
};
const Rows kHatUp = {
    "................",
    ".....111111.....",
    "....15555551....",
    "....15555551....",
    "...1666666661...",
    ".11555555555511.",
    "1555555555555551",
    ".11444444444411.",
    "..144444444441..",
    "..144444444441..",
    "..144444444441..",
    "..144444444441..",
    "...1144444411...",
};
const Rows kHatSide = {
    "................",
    ".....111111.....",
    "....15555551....",
    "....15555551....",
    "...1666666661...",
    ".11555555555511.",
    "1555555555555551",
    ".11444444444411.",
    "..122244444441..",
    "..121244444441..",
    "..121244444441..",
    "..132224444441..",
    "...1132244411...",
};
const Rows kHairDown = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".14442222224441.",
    ".14422222222441.",
    ".14212222221241.",
    ".14212222221241.",
    ".14322222222341.",
    "..113222222311..",
};
const Rows kHairUp = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    "..114444444411..",
};
const Rows kHairSide = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".12224444444441.",
    ".12222444444441.",
    ".12122444444441.",
    ".12122444444441.",
    ".13222444444441.",
    "..113224444411..",
};
// かんむりと ひげ (ゼノス)
const Rows kCrownDown = {
    "...5..5555..5...",
    "...55555555555..",
    "...55665566555..",
    "..1555555555551.",
    "..144444444441..",
    ".14422222222441.",
    ".14222222222241.",
    ".14211222211241.",
    ".14222222222241.",
    ".14244444444241.",
    ".14444433444441.",
    ".14444444444441.",
    "..144444444441..",
};
const Rows kCrownUp = {
    "...5..5555..5...",
    "...55555555555..",
    "...55665566555..",
    "..1555555555551.",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    "..144444444441..",
};
const Rows kCrownSide = {
    "...5..5555..5...",
    "...55555555555..",
    "...55665566555..",
    "..1555555555551.",
    "..144444444441..",
    ".12224444444441.",
    ".12222444444441.",
    ".12122444444441.",
    ".12222444444441.",
    ".14442444444441.",
    ".14444444444441.",
    ".14444444444441.",
    "..144444444441..",
};
// ながい かみ (ユラ)
const Rows kLongDown = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..166666666661..",
    ".16644444444661.",
    ".14444444444441.",
    ".14442222224441.",
    ".14422222222441.",
    ".14212222221241.",
    ".14212222221241.",
    ".14322222222341.",
    ".14113222231141.",
};
const Rows kLongUp = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..166666666661..",
    ".16644444444661.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
};
const Rows kLongSide = {
    "................",
    "....11111111....",
    "...1444444441...",
    "..144444444441..",
    "..166666666661..",
    ".14446666666661.",
    ".14444444444441.",
    ".12224444444441.",
    ".12222444444441.",
    ".12122444444441.",
    ".12122444444441.",
    ".13222444444441.",
    "..113224444441..",
};
// おだんご頭 (おばば)
const Rows kBunDown = {
    "......1111......",
    ".....144441.....",
    "....11444411....",
    "..114444444411..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".14442222224441.",
    ".14422222222441.",
    ".14211222211241.",
    ".14222222222241.",
    ".14322222222341.",
    "..113222222311..",
};
const Rows kBunUp = {
    "......1111......",
    ".....144441.....",
    "....11444411....",
    "..114444444411..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    ".14444444444441.",
    "..114444444411..",
};
const Rows kBunSide = {
    "......1111......",
    ".....144441.....",
    "....11444411....",
    "..114444444411..",
    "..144444444441..",
    ".14444444444441.",
    ".14444444444441.",
    ".12224444444441.",
    ".12222444444441.",
    ".12112444444441.",
    ".12222444444441.",
    ".13222444444441.",
    "..113224444411..",
};

const Rows kBodyFront = {
    "...1177777711...",
    "..178777777871..",
    ".12187777778121.",
    ".11188888888111.",
    "...1999999991...",
    "...19aa11aa91...",
    "...1cc1..1cc1...",
};
const Rows kBodyFrontWalk = {
    "...1177777711...",
    "..178777777871..",
    ".12187777778121.",
    ".11188888888111.",
    "...1999999991...",
    "...19aa11cc1....",
    "...1cc1.........",
};
const Rows kBodySide = {
    "....11777711....",
    "....17777781....",
    "....17722781....",
    "....18888881....",
    "....19999991....",
    ".....19a91......",
    "....1ccc1.......",
};
const Rows kBodySideWalk = {
    "....11777711....",
    "...177777781....",
    "...122777781....",
    "....18888881....",
    "....19999991....",
    "....19a119a1....",
    "...1cc1..1cc1...",
};

Rows concat(const Rows& a, const Rows& b) {
    Rows r = a;
    r.insert(r.end(), b.begin(), b.end());
    return r;
}

Pal personPal(Look look) {
    const Color out = hex(0x302830);
    Color skin = hex(0xF8D0A8), skinS = hex(0xE0A078);
    Color hair = hex(0x503020), hat = hex(0xF0D068), band = hex(0xD04040);
    Color shirt = hex(0xF8F8F8), shirtS = hex(0xC0C8D8), pants = hex(0x3868B8), pantsS = hex(0x284890);
    Color shoes = hex(0xD04040);
    switch (look) {
        case Look::Hero: break;
        case Look::Mom:
            hair = hex(0x804830); shirt = hex(0xF0A0B8); shirtS = hex(0xD07890);
            pants = hex(0xF8F0E0); pantsS = hex(0xD8C8B0); shoes = hex(0x806050);
            break;
        case Look::Obaba:
            hair = hex(0xD8D8E0); shirt = hex(0x8860A8); shirtS = hex(0x684888);
            pants = hex(0x685080); pantsS = hex(0x503868); shoes = hex(0x504040);
            break;
        case Look::Girl:
            hair = hex(0x282838); shirt = hex(0xF8E060); shirtS = hex(0xD0B040);
            pants = hex(0xE86080); pantsS = hex(0xC04060); shoes = hex(0xF8F8F8);
            break;
        case Look::Farmer:
            skin = hex(0xE8B080); skinS = hex(0xC08858); hair = hex(0x383030);
            shirt = hex(0x6890C0); shirtS = hex(0x4870A0); pants = hex(0xA08860); pantsS = hex(0x806840);
            shoes = hex(0x504030);
            break;
        case Look::Kid:
            hair = hex(0xC06830); shirt = hex(0x70C060); shirtS = hex(0x50A040);
            pants = hex(0x4060A0); pantsS = hex(0x304880); shoes = hex(0xE04040);
            break;
        case Look::Guard:
            hair = hex(0x202020); shirt = hex(0x405890); shirtS = hex(0x304070);
            pants = hex(0x303850); pantsS = hex(0x202838); shoes = hex(0x202020);
            break;
        case Look::Merchant:
            hat = hex(0xF8F8F8); band = hex(0x3858A8); hair = hex(0x383030);
            shirt = hex(0x3858A8); shirtS = hex(0x284080); pants = hex(0x484050); pantsS = hex(0x302838);
            shoes = hex(0x8A5A38);
            break;
        case Look::Lass:
            hair = hex(0x8A4A28); shirt = hex(0xF8B8D0); shirtS = hex(0xE090B0);
            pants = hex(0xA8D8F0); pantsS = hex(0x80B0D0); shoes = hex(0xE06080);
            break;
        case Look::Hiker:
            skin = hex(0xE8B080); skinS = hex(0xC08858); hat = hex(0xC8A060); band = hex(0x806030);
            hair = hex(0x303030); shirt = hex(0x90A050); shirtS = hex(0x708038); pants = hex(0x705838);
            pantsS = hex(0x584428); shoes = hex(0x403020);
            break;
        case Look::Magatsu:
            skin = hex(0xE8C0A0); skinS = hex(0xC09878); hat = hex(0x302838); band = hex(0xC02838);
            hair = hex(0x202028); shirt = hex(0x383040); shirtS = hex(0x282030); pants = hex(0x502838);
            pantsS = hex(0x381828); shoes = hex(0x201818);
            break;
        case Look::Smith:
            skin = hex(0xE0A878); skinS = hex(0xB88050); hat = hex(0xF8F8F8); band = hex(0xE04030);
            hair = hex(0x282020); shirt = hex(0xE07038); shirtS = hex(0xB85020); pants = hex(0x5A4030);
            pantsS = hex(0x403020); shoes = hex(0x302018);
            break;
        case Look::Miner:
            skin = hex(0xE0A878); skinS = hex(0xB88050); hat = hex(0xF8C830); band = hex(0xB08818);
            hair = hex(0x302820); shirt = hex(0x6878A0); shirtS = hex(0x505C80); pants = hex(0x584838);
            pantsS = hex(0x403428); shoes = hex(0x302018);
            break;
        case Look::Yukionna:
            skin = hex(0xF8E8E8); skinS = hex(0xD8C0C8); hair = hex(0x181828); shirt = hex(0xF8F8FF); shirtS = hex(0xC8D4EC); pants = hex(0xA8C8F0); pantsS = hex(0x88A8D8); shoes = hex(0x5878B0);
            break;
        case Look::Tsukuyomi:
            skin = hex(0xF0D8D0); skinS = hex(0xD0B0A8); hair = hex(0xC8C8E0); shirt = hex(0x283868); shirtS = hex(0x1C2850); pants = hex(0x484878); pantsS = hex(0x303058); shoes = hex(0x181828);
            break;
        case Look::Miko:
            skin = hex(0xF8D8C0); skinS = hex(0xD8B098); hair = hex(0x201818); shirt = hex(0xF8F8F8); shirtS = hex(0xD0D0D8); pants = hex(0xE03838); pantsS = hex(0xB02828); shoes = hex(0xF8F0E0);
            break;
        case Look::Yasomaga:
            skin = hex(0xE0C8C0); skinS = hex(0xB8A098); hair = hex(0xE8E8F0); shirt = hex(0x301838); shirtS = hex(0x200C28); pants = hex(0x501848); pantsS = hex(0x380C30); shoes = hex(0x100810);
            break;
        case Look::Tengu:
            skin = hex(0xE05038); skinS = hex(0xB03828); hat = hex(0x202020); band = hex(0xF8F8F8);
            hair = hex(0xF8F8F8); shirt = hex(0xF0F0E8); shirtS = hex(0xC8C8C0); pants = hex(0x406848);
            pantsS = hex(0x2C4C34); shoes = hex(0x5A3A20);
            break;
        case Look::Kanbu:
            skin = hex(0xE8C0A0); skinS = hex(0xC09878); hat = hex(0x201828); band = hex(0xE0B030);
            hair = hex(0xD8D8E0); shirt = hex(0x683878); shirtS = hex(0x482858); pants = hex(0x281828);
            pantsS = hex(0x181018); shoes = hex(0x101010);
            break;
        case Look::Yura:
            hair = hex(0xB8E8E8); band = hex(0x3898A8); shirt = hex(0xF8F8FF); shirtS = hex(0xC8D0F0); pants = hex(0x68B8C0); pantsS = hex(0x4890A0); shoes = hex(0xE0B050);
            break;
        case Look::Zenos:
            skin = hex(0xE8C0A0); skinS = hex(0xC09878); hat = hex(0xF0C040); band = hex(0xD03050); hair = hex(0xF0F0F8);
            shirt = hex(0x3858B0); shirtS = hex(0x284080); pants = hex(0xF0C040); pantsS = hex(0xC89028); shoes = hex(0x282048);
            break;
        case Look::Perio:
            hair = hex(0x503020); band = hex(0xF0C040); shirt = hex(0xF8F8F8); shirtS = hex(0xC8C8D8); pants = hex(0xC04838); pantsS = hex(0x903028); shoes = hex(0xB88040);
            break;
        case Look::Dais:
            hair = hex(0x383030); band = hex(0xF0C040); shirt = hex(0xB07840); shirtS = hex(0x805428); pants = hex(0x584030); pantsS = hex(0x403020); shoes = hex(0xB88040);
            break;
        case Look::Meria:
            hair = hex(0xC05828); band = hex(0xF0C040); shirt = hex(0xF878A0); shirtS = hex(0xD05078); pants = hex(0xF8E8F0); pantsS = hex(0xD8B8C8); shoes = hex(0xB88040);
            break;
        case Look::Risa:
            hair = hex(0xE8C060); band = hex(0xF0C040); shirt = hex(0xA878E0); shirtS = hex(0x8050B8); pants = hex(0xF8F0F8); pantsS = hex(0xD0C0E0); shoes = hex(0xB88040);
            break;
        case Look::Hippo:
            hair = hex(0x805030); band = hex(0xF0C040); shirt = hex(0x78A8E0); shirtS = hex(0x5080B8); pants = hex(0xF0E8D8); pantsS = hex(0xC8B8A0); shoes = hex(0xB88040);
            break;
        case Look::Agro:
            hair = hex(0x406030); band = hex(0xF0C040); shirt = hex(0x88B848); shirtS = hex(0x608830); pants = hex(0xE8D8B0); pantsS = hex(0xC0A880); shoes = hex(0xB88040);
            break;
        case Look::Astra:
            hair = hex(0x283060); band = hex(0xF0C040); shirt = hex(0x384890); shirtS = hex(0x283468); pants = hex(0xC8D0F0); pantsS = hex(0x98A0D0); shoes = hex(0xB88040);
            break;
        case Look::Lyra:
            hair = hex(0x282838); band = hex(0xF0C040); shirt = hex(0xF8D868); shirtS = hex(0xD0A838); pants = hex(0xF8F8F0); pantsS = hex(0xD8D0C0); shoes = hex(0xB88040);
            break;
        case Look::Koyomi:
            skin = hex(0xF8E0D0); skinS = hex(0xE0B8A0); hair = hex(0x38284A); band = hex(0xF8A030); shirt = hex(0xF8F0E0); shirtS = hex(0xE0C8A8); pants = hex(0xF08838); pantsS = hex(0xC86020); shoes = hex(0xD04030);
            break;
        case Look::Shige:
            skin = hex(0xD89868); skinS = hex(0xB07848); hat = hex(0xF0F0F0); band = hex(0x3060A8); hair = hex(0x707078); shirt = hex(0x305890); shirtS = hex(0x203C68); pants = hex(0xD8C8A0); pantsS = hex(0xB0A078); shoes = hex(0x403020);
            break;
        case Look::Nae:
            skin = hex(0xF0C090); skinS = hex(0xD09868); hair = hex(0x4A3020); shirt = hex(0x88B868); shirtS = hex(0x609048); pants = hex(0xF0E4C8); pantsS = hex(0xC8B898); shoes = hex(0x705038);
            break;
        case Look::Mame:
            skin = hex(0xF8D0A0); skinS = hex(0xE0A070); hair = hex(0x4A3020); shirt = hex(0xF8D048); shirtS = hex(0xD0A028); pants = hex(0x5890C0); pantsS = hex(0x406C98); shoes = hex(0x705038);
            break;
        case Look::Kurobe:
            skin = hex(0xD8A880); skinS = hex(0xB08058); hair = hex(0x181820); shirt = hex(0x605868); shirtS = hex(0x443C4C); pants = hex(0x484048); pantsS = hex(0x302830); shoes = hex(0x201818);
            break;
        case Look::Count: break;
    }
    return {kClear, out, skin, skinS, hair, hat, band, shirt, shirtS, pants, pantsS, kClear, shoes, kClear, kClear, kClear};
}

// [look][0 下立ち,1 下歩き,2 上立ち,3 上歩き,4 横立ち,5 横歩き]
const std::array<std::array<Sprite, 6>, static_cast<size_t>(Look::Count)>& personSprites() {
    static const auto sprites = [] {
        std::array<std::array<Sprite, 6>, static_cast<size_t>(Look::Count)> out;
        for (int l = 0; l < static_cast<int>(Look::Count); ++l) {
            const Look look = static_cast<Look>(l);
            const Pal pal = personPal(look);
            const Rows* down = &kHairDown;
            const Rows* up = &kHairUp;
            const Rows* side = &kHairSide;
            if (look == Look::Hero || look == Look::Merchant || look == Look::Hiker || look == Look::Magatsu ||
                look == Look::Smith || look == Look::Shige || look == Look::Miner || look == Look::Kanbu ||
                look == Look::Tengu) {
                down = &kHatDown; up = &kHatUp; side = &kHatSide;
            }
            if (look == Look::Zenos) { down = &kCrownDown; up = &kCrownUp; side = &kCrownSide; }
            if (look == Look::Meria || look == Look::Risa || look == Look::Lyra || look == Look::Astra) { down = &kLongDown; up = &kLongUp; side = &kLongSide; }
            if (look == Look::Yura || look == Look::Koyomi) { down = &kLongDown; up = &kLongUp; side = &kLongSide; }
            if (look == Look::Obaba || look == Look::Nae) { down = &kBunDown; up = &kBunUp; side = &kBunSide; }
            auto& o = out[static_cast<size_t>(l)];
            o[0] = makeSprite(concat(*down, kBodyFront), pal);
            o[1] = makeSprite(concat(*down, kBodyFrontWalk), pal);
            o[2] = makeSprite(concat(*up, kBodyFront), pal);
            o[3] = makeSprite(concat(*up, kBodyFrontWalk), pal);
            o[4] = makeSprite(concat(*side, kBodySide), pal);
            o[5] = makeSprite(concat(*side, kBodySideWalk), pal);
            if (down == &kLongDown && look != Look::Astra) {  // せなかまで とどく かみ
                auto hang = [&](const Rows& head, const Rows& body, bool sideways) {
                    Rows r = concat(head, body);
                    std::array<std::string, 4> own;  // かきかえた ぎょう
                    for (size_t j = 13; j < 17; ++j) {
                        std::string& l = own[j - 13];
                        l = r[j];
                        for (auto [i, ch] : {std::pair<size_t, char>{1, '1'}, {2, '4'}, {3, '4'}, {12, '4'}, {13, '4'}, {14, '1'}})
                            if (l[i] == '.' && (!sideways || i > 8)) l[i] = j == 16 ? '1' : ch;
                        r[j] = l;
                    }
                    return makeSprite(r, pal);
                };
                o[0] = hang(*down, kBodyFront, false);
                o[1] = hang(*down, kBodyFrontWalk, false);
                o[2] = hang(*up, kBodyFront, false);
                o[3] = hang(*up, kBodyFrontWalk, false);
                o[4] = hang(*side, kBodySide, true);
                o[5] = hang(*side, kBodySideWalk, true);
            }
        }
        return out;
    }();
    return sprites;
}

// ---------------------------------------------------------------- 地形
namespace col {
constexpr Color G0 = hex(0x80C868);  // くさ
constexpr Color G1 = hex(0x60A850);  // くさ (こい)
constexpr Color G2 = hex(0xA0E088);  // くさ (あかるい)
constexpr Color P0 = hex(0xE8D098);  // みち
constexpr Color P1 = hex(0xD0B478);
constexpr Color P2 = hex(0xF4E4B8);
constexpr Color W0 = hex(0x5898E0);  // みず
constexpr Color W1 = hex(0x88C0F8);
constexpr Color W2 = hex(0x4078C8);
constexpr Color WD = hex(0x8A5A38);  // き (もくざい)
constexpr Color WDd = hex(0x603820);
constexpr Color WDl = hex(0xB07C50);
}  // namespace col

void grassBase(Canvas& c, int variant) {
    using namespace col;
    // 「ノ」の字の草をちらす
    const int pts[2][3][2] = {{{2, 3}, {10, 10}, {12, 2}}, {{5, 6}, {1, 12}, {11, 13}}};
    for (const auto& pt : pts[variant & 1]) {
        c.p(pt[0], pt[1] + 1, G1);
        c.p(pt[0] + 1, pt[1], G1);
        c.p(pt[0] + 2, pt[1] + 1, G1);
        c.p(pt[0] + 1, pt[1] + 1, G2);
    }
}

Sprite tileGrass(int variant) {
    Canvas c(col::G0);
    grassBase(c, variant);
    return c.sp;
}

Sprite tileTallGrass() {
    using namespace col;
    Canvas c(G0);
    const Pal pal = {kClear, hex(0x307838), hex(0x48A048), hex(0x68C058), hex(0x90D878)};
    c.art(0, 0, {
        "................",
        "..3....3....3...",
        ".34...343..34...",
        ".343..343..343..",
        "13431.2431.3431.",
        "1243112431124311",
        "1242112421124211",
        "1122111221112211",
        ".......3.......3",
        "..3...343..3..34",
        ".343..343.343.34",
        "1343113431343131",
        "1243112431243124",
        "1242112421242124",
        "1122111221122112",
        "1111111111111111",
    }, pal);
    return c.sp;
}

Sprite tilePath() {
    using namespace col;
    Canvas c(P0);
    const int d[][2] = {{2, 2}, {9, 4}, {13, 9}, {5, 11}, {11, 14}, {1, 8}};
    for (const auto& p : d) {
        c.p(p[0], p[1], P1);
        c.p(p[0] + 1, p[1], P2);
    }
    return c.sp;
}

Sprite tileFlowers(int frame) {
    Canvas c(col::G0);
    grassBase(c, 1);
    const Pal pal = {kClear, hex(0xF05868), hex(0xFFF0A0), hex(0xFFFFFF), hex(0x60A850), hex(0xF8C040)};
    const int sway = frame & 1;
    // あかい はな と しろい はな
    c.art(1 + sway, 1, {".1.", "121", ".1.", ".4."}, pal);
    c.art(9 - sway, 3, {".3.", "353", ".3.", ".4."}, pal);
    c.art(4 - sway, 9, {".3.", "353", ".3.", ".4."}, pal);
    c.art(11 + sway, 10, {".1.", "121", ".1.", ".4."}, pal);
    return c.sp;
}

Sprite tileTree() {
    Canvas c(col::G0);
    const Pal pal = {kClear, hex(0x184828), hex(0x286838), hex(0x3C8A48), hex(0x58A858), hex(0x80C870),
                     hex(0x6A4428), hex(0x8A6038), hex(0x4A8040)};
    c.art(0, 0, {
        "....11111111....",
        "..112334454311..",
        ".12334455543321.",
        ".12334555544321.",
        "1233344554433321",
        "1223334444333221",
        "1233334433343321",
        "1223344433443221",
        "1222334443433221",
        ".12223333332221.",
        ".11222222222211.",
        "..111222222111..",
        "....11677611....",
        ".....167761.....",
        "...881677618....",
        "....8816618.8...",
    }, pal);
    return c.sp;
}

Sprite tileWater(int frame) {
    using namespace col;
    Canvas c(W0);
    const int o = (frame & 3) * 4;
    for (int i = 0; i < 4; ++i) {
        const int x = (o + i * 5) % 16;
        const int y = 2 + i * 4;
        c.p(x, y, W1);
        c.p((x + 1) % 16, y, W1);
        c.p((x + 2) % 16, y - 1, W1);
        c.p((x + 8) % 16, y + 1, W2);
        c.p((x + 9) % 16, y + 1, W2);
    }
    return c.sp;
}

Sprite tilePaddy(int frame) {
    Canvas c(hex(0x80A8A8));
    const Pal pal = {kClear, hex(0x3C8040), hex(0x60A848), hex(0x98D068), hex(0xA8C8C8)};
    const int sway = frame & 1;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 3; ++i) {
            const int x = 1 + i * 5 + (j ? 2 : 0);
            const int y = 1 + j * 8;
            c.art(x, y, {sway ? ".3.." : "..3.", ".23.", ".22.", "1221", ".44."}, pal);
        }
    // あぜ (へり)
    for (int x = 0; x < 16; ++x) c.p(x, 15, hex(0x907040));
    return c.sp;
}

// はし (たてに わたる。よこいたの うえを あるく)
Sprite tileBridge() {
    using namespace col;
    Canvas c(WD);
    for (int y = 0; y < 16; ++y) {
        if (y % 4 == 3) for (int x = 0; x < 16; ++x) c.p(x, y, WDd);
        if (y % 4 == 0) for (int x = 2; x < 14; ++x) c.p(x, y, WDl);
        c.p(0, y, hex(0x503018));
        c.p(1, y, WDd);
        c.p(14, y, WDd);
        c.p(15, y, hex(0x503018));
    }
    return c.sp;
}

Sprite tileFence() {
    using namespace col;
    Canvas c(G0);
    grassBase(c, 0);
    const Pal pal = {kClear, hex(0x503018), WDd, WD, WDl};
    c.art(0, 2, {
        ".1111.......1111",
        ".1431.......1431",
        "1111111111111111",
        "4444444444444444",
        "3333333333333333",
        "1111111111111111",
        ".1331.......1331",
        "1111111111111111",
        "4444444444444444",
        "3333333333333333",
        "1111111111111111",
        ".1331.......1331",
        ".1221.......1221",
    }, pal);
    return c.sp;
}

Sprite tileLedge() {
    using namespace col;
    Canvas c(G0);
    grassBase(c, 0);
    const Pal pal = {kClear, hex(0x406830), hex(0x5A9048), hex(0x78B060), G0};
    c.art(0, 9, {
        "3333333333333333",
        "2222222222222222",
        "1212121212121212",
        "2222222222222222",
        "1111111111111111",
        "4444444444444444",
        "4444444444444444",
    }, pal);
    return c.sp;
}

Sprite tileRock() {
    Canvas c(col::G0);
    grassBase(c, 1);
    const Pal pal = {kClear, hex(0x383840), hex(0x707078), hex(0x9898A0), hex(0xC0C0C8), hex(0x60A850)};
    c.art(0, 1, {
        "....111111......",
        "..1133443311....",
        ".133444433221...",
        ".1334443332221..",
        "13334333322221..",
        "13333332222221..",
        "12333322222211..",
        "12233222222121..",
        "122222222212211.",
        ".12222222122211.",
        ".11122222222211.",
        "5551111111111555",
    }, pal);
    return c.sp;
}

// --- かざん
uint32_t tileHash(int x, int y, int k) {
    uint32_t h = static_cast<uint32_t>(x * 73856093) ^ static_cast<uint32_t>(y * 19349663) ^ static_cast<uint32_t>(k * 83492791);
    h ^= h >> 13;
    h *= 0x5bd1e995;
    return h ^ (h >> 15);
}
Sprite tileAsh() {
    Canvas c(hex(0x7A6858));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint32_t h = tileHash(x, y, 1) % 23;
            if (h == 0) c.p(x, y, hex(0x5E4E42));
            else if (h == 1) c.p(x, y, hex(0x958272));
        }
    c.rect(3, 11, 2, 1, hex(0x5E4E42));
    c.rect(11, 4, 2, 1, hex(0x5E4E42));
    return c.sp;
}
Sprite tileCinder() {
    Canvas c(hex(0x6E5A4C));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint32_t h = tileHash(x, y, 2) % 19;
            if (h == 0) c.p(x, y, hex(0x4A3A30));
            else if (h == 1) c.p(x, y, hex(0x8A7464));
        }
    // ちいさな いしと くすぶる ひの こ
    const Pal pal = {kClear, hex(0x302420), hex(0x584840), hex(0x786458), hex(0xF86020), hex(0xF8B040)};
    c.art(0, 0, {
        "................",
        "..12...........",
        ".1321.....5.....",
        ".1221....545....",
        "..11......4.....",
        "........12......",
        "...4...1321.....",
        "..454...11...12.",
        "...4........1321",
        ".............11.",
        ".12.....5.......",
        "1321...545......",
        ".11.....4...12..",
        "...........1321.",
        "....4.......11..",
        "................",
    }, pal);
    return c.sp;
}
Sprite tileCliff() {
    Canvas c(hex(0x5A4838));
    for (int x = 0; x < 16; ++x) {
        c.p(x, 0, hex(0x8A7460));
        c.p(x, 1, hex(0x786250));
        c.p(x, 6, hex(0x403228));
        c.p(x, 7, hex(0x6A5644));
        c.p(x, 12, hex(0x403228));
        c.p(x, 13, hex(0x6A5644));
    }
    for (int y = 2; y < 16; ++y) {
        const int seg = y < 7 ? 0 : y < 13 ? 1 : 2;
        const int off = seg == 1 ? 8 : 3;
        c.p(off, y, hex(0x403228));
        c.p((off + 8) % 16, y, seg == 2 ? hex(0x403228) : hex(0x5A4838));
    }
    return c.sp;
}
Sprite tileLava(int f) {
    Canvas c(hex(0xD84010));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float v = std::sin((x + f * 2) * 0.6f) + std::sin((y * 0.9f) + f * 1.3f) + std::sin((x + y) * 0.35f);
            if (v > 1.4f) c.p(x, y, hex(0xF8D060));
            else if (v > 0.6f) c.p(x, y, hex(0xF89030));
            else if (v < -1.6f) c.p(x, y, hex(0xA02808));
        }
    return c.sp;
}

// --- かざぐるま
Sprite tileWindmill(int f) {
    Canvas c(col::G0);
    grassBase(c, 0);
    c.rect(7, 7, 2, 9, hex(0x8A5A38));
    c.rect(6, 15, 4, 1, hex(0x5A3A20));
    const Color blade[4] = {hex(0xE84040), hex(0xF8C040), hex(0x4088D8), hex(0x48B058)};
    for (int k = 0; k < 4; ++k) {
        const float a = (k * 1.5707963f) + f * 0.785398f;
        for (int r = 1; r <= 6; ++r)
            for (int w = 0; w <= r / 2; ++w) {
                const float aa = a + w * 0.18f;
                c.p(8 + static_cast<int>(std::lround(r * std::cos(aa))), 6 + static_cast<int>(std::lround(r * std::sin(aa))), blade[k]);
            }
    }
    c.rect(7, 5, 2, 2, hex(0xF8F0E0));
    return c.sp;
}

// --- こうざん
Sprite tileMineFloor() {
    Canvas c(hex(0x4A4048));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint32_t h = tileHash(x, y, 3) % 21;
            if (h == 0) c.p(x, y, hex(0x342C34));
            else if (h == 1) c.p(x, y, hex(0x5E545C));
        }
    return c.sp;
}
Sprite tileOreGravel() {
    Sprite s = tileMineFloor();
    Canvas c(kClear);
    c.sp = s;
    const Pal pal = {kClear, hex(0x241C24), hex(0x6A6068), hex(0x8A8088), hex(0xD0A040), hex(0xF8E070)};
    c.art(0, 0, {
        "................",
        ".12......12.....",
        "1342....1332....",
        ".11......11.....",
        ".....12.....12..",
        "....1532...1342.",
        ".....11.....11..",
        ".12.............",
        "1332.....12.....",
        ".11.....1342..12",
        "........ .11.1332",
        "...12.........11.",
        "..1342...12......",
        "...11...1532.....",
        ".........11......",
        "................",
    }, pal);
    return c.sp;
}
Sprite tileRail(bool vertical) {
    Sprite s = tileMineFloor();
    Canvas c(kClear);
    c.sp = s;
    if (vertical) {
        for (int y = 0; y < 16; ++y)
            if (y % 4 == 1) c.rect(2, y, 12, 2, hex(0x6A4830));
        for (int y = 0; y < 16; ++y) {
            c.p(4, y, hex(0xA8A8B8));
            c.p(5, y, hex(0x686878));
            c.p(10, y, hex(0xA8A8B8));
            c.p(11, y, hex(0x686878));
        }
        return c.sp;
    }
    for (int x = 0; x < 16; ++x) {
        if (x % 4 == 1) c.rect(x, 2, 2, 12, hex(0x6A4830));
    }
    for (int x = 0; x < 16; ++x) {
        c.p(x, 4, hex(0xA8A8B8));
        c.p(x, 5, hex(0x686878));
        c.p(x, 10, hex(0xA8A8B8));
        c.p(x, 11, hex(0x686878));
    }
    return c.sp;
}
Sprite tileCrystal() {
    Sprite s = tileMineFloor();
    Canvas c(kClear);
    c.sp = s;
    const Pal pal = {kClear, hex(0x182030), hex(0x4878C8), hex(0x78B0F0), hex(0xD0F0FF), hex(0x302830)};
    c.art(0, 0, {
        "................",
        "......1.........",
        ".....141........",
        ".....1431...1...",
        "..1..1431..141..",
        ".141.14321.1431.",
        ".1431143211.4321",
        ".14321432113321.",
        ".1432143211321..",
        "..132143211321..",
        "..13214321.321..",
        "..1321332113321.",
        ".55132132113215.",
        "5555511111111555",
        ".55555555555555.",
        "................",
    }, pal);
    return c.sp;
}

// --- ゆき・おんせん
Sprite tileSnow() {
    Canvas c(hex(0xF0F4FC));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint32_t h = tileHash(x, y, 5) % 29;
            if (h == 0) c.p(x, y, hex(0xC8D4EC));
            else if (h == 1) c.p(x, y, hex(0xFFFFFF));
        }
    return c.sp;
}
Sprite tileDeepSnow() {
    Sprite s = tileSnow();
    Canvas c(kClear);
    c.sp = s;
    const Pal pal = {kClear, hex(0xA8B8D8), hex(0xD0DCF0), hex(0xFFFFFF)};
    c.art(0, 0, {
        "................",
        "..333......333..",
        ".32221....32221.",
        "3222211..3222211",
        ".11111....11111.",
        "................",
        "......333.......",
        ".....32221......",
        "....3222211.....",
        ".....11111......",
        "................",
        ".333.......333..",
        "32221.....32221.",
        "222211...3222211",
        "11111.....11111.",
        "................",
    }, pal);
    return c.sp;
}
Sprite tileSnowPine() {
    Sprite s = tileSnow();
    Canvas c(kClear);
    c.sp = s;
    const Pal pal = {kClear, hex(0x183828), hex(0x285838), hex(0x3A7848), hex(0xFFFFFF), hex(0xD0DCF0), hex(0x6A4428)};
    c.art(0, 0, {
        ".......44.......",
        "......4544......",
        ".....122221.....",
        "....44433444....",
        "...1222322221...",
        "...4445434444...",
        "..122223322221..",
        "..444543544444..",
        ".12222233222221.",
        ".44445443544444.",
        "1222222332222221",
        "1111112222111111",
        "......1661......",
        "......1661......",
        ".....556655.....",
        "................",
    }, pal);
    return c.sp;
}
Sprite tileIce() {
    Canvas c(hex(0xB8E0F8));
    for (int i = 0; i < 16; ++i) {
        c.p(i, (i * 5 + 3) % 16, hex(0xE8F8FF));
        c.p((i * 3 + 7) % 16, i, hex(0x98C8E8));
    }
    c.rect(2, 3, 4, 1, hex(0xFFFFFF));
    c.rect(9, 10, 3, 1, hex(0xFFFFFF));
    return c.sp;
}
Sprite tileHotSpring(int f) {
    Canvas c(hex(0x68B8C8));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const float v = std::sin((x + f * 3) * 0.7f) + std::sin(y * 0.9f - f);
            if (v > 1.3f) c.p(x, y, hex(0x98D8E0));
            else if (v < -1.4f) c.p(x, y, hex(0x4898A8));
        }
    // ゆげ
    const int o = f * 3;
    for (int k = 0; k < 3; ++k) {
        const int x = (k * 6 + 2 + o) % 14, y = (k * 5 + 12 - f * 4) & 15;
        c.p(x, y, hex(0xF0F8FF));
        c.p(x + 1, y - 1, hex(0xF0F8FF));
        c.p(x, y - 2, hex(0xF0F8FF));
    }
    return c.sp;
}
Sprite tileStone() {
    Canvas c(hex(0xB0A898));
    for (int y = 0; y < 16; ++y) {
        c.p(0, y, hex(0x8A8070));
        c.p(8, y, (y < 8) ? hex(0x8A8070) : hex(0xB0A898));
    }
    for (int x = 0; x < 16; ++x) {
        c.p(x, 0, hex(0x8A8070));
        c.p(x, 8, hex(0x8A8070));
    }
    for (int y = 9; y < 16; ++y) c.p(4, y, hex(0x8A8070)), c.p(12, y, hex(0x8A8070));
    c.p(3, 3, hex(0xC8C0B0)), c.p(11, 12, hex(0xC8C0B0)), c.p(13, 4, hex(0x9A9080));
    return c.sp;
}

// --- すすき・とうろう
Sprite tileSusuki(int f) {
    Canvas c(col::G0);
    grassBase(c, 1);
    const Color stem = hex(0x8A9848), head = hex(0xE8D8B0), headS = hex(0xC8B088);
    for (int k = 0; k < 4; ++k) {
        const int x0 = 2 + k * 4, top = 2 + (k % 2) * 3;
        const int sway = ((f + k) & 1) ? 1 : 0;
        for (int y = top; y < 16; ++y) c.p(x0 + (y < top + 5 ? sway : 0), y, stem);
        for (int y = top; y < top + 5; ++y) {
            c.p(x0 + sway + 1, y, head);
            c.p(x0 + sway - 1, y + 1, headS);
        }
    }
    return c.sp;
}
Sprite tileLantern(bool stone) {
    Sprite s = stone ? tileStone() : tileMineFloor();
    Canvas c(kClear);
    c.sp = s;
    const Pal pal = {kClear, hex(0x302830), hex(0x8A8888), hex(0xB0B0B0), hex(0xF8D060), hex(0xF89830)};
    c.art(0, 0, {
        "................",
        ".......11.......",
        "....11122111....",
        "...1222222221...",
        "..111111111111..",
        ".....123321.....",
        ".....145541.....",
        ".....145541.....",
        ".....123321.....",
        "....11111111....",
        "......1221......",
        "......1231......",
        "......1231......",
        "....11222211....",
        "...1222222221...",
        "...1111111111...",
    }, pal);
    return c.sp;
}

// --- くもの うみ・くもの じめん・あまの はし
Sprite tileCloudSea(int f) {
    Canvas c(hex(0x9CCCF4));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const int xx = (x + f * 8) & 15;
            if (tileHash(xx, y, 9) % 41 == 0) c.p(x, y, hex(0xC8E4FC));
        }
    const Pal pal = {kClear, hex(0xD8ECFC), hex(0xFFFFFF)};
    if (f == 0) c.art(0, 0, {"................", "................", "...1111.........", "..122221........",
                            ".12222221.......", "..111111........", "................", "................",
                            "................", "................", "..........1111..", ".........122221.",
                            "........12222221", ".........111111.", "................", "................"}, pal);
    else c.art(0, 0, {"................", "................", ".....1111.......", "....122221......",
                     "...12222221.....", "....111111......", "................", "................",
                     "................", "................", "1111............", "22221...........",
                     "222221.........1", "11111...........", "................", "................"}, pal);
    return c.sp;
}
Sprite tileCloudGround() {
    Canvas c(hex(0xF4F6FC));
    for (int y = 0; y < 16; ++y)
        for (int x = 0; x < 16; ++x) {
            const uint32_t h = tileHash(x, y, 11) % 17;
            if (h == 0) c.p(x, y, hex(0xD8E2F4));
            else if (h == 1) c.p(x, y, hex(0xFFFFFF));
        }
    return c.sp;
}
Sprite tileSkyBridge() {
    Canvas c(hex(0xD89038));
    for (int y = 0; y < 16; y += 4) {
        for (int x = 0; x < 16; ++x) c.p(x, y, hex(0x9A5A20));
        for (int x = 0; x < 16; ++x) c.p(x, y + 1, hex(0xF0B858));
    }
    return c.sp;
}

// --- 室内
Sprite tileWall(bool window) {
    Canvas c(hex(0xF0E2C0));
    // しっくいのかべ + したの はめいた
    for (int x = 0; x < 16; ++x) {
        c.p(x, 0, hex(0x8A5A38));
        c.p(x, 1, hex(0xB07C50));
        for (int y = 10; y < 16; ++y) c.p(x, y, (x % 4 == 0) ? hex(0x8A5A38) : hex(0xB88858));
        c.p(x, 10, hex(0x603820));
    }
    if (window) {
        c.rect(3, 2, 10, 7, hex(0x603820));
        c.rect(4, 3, 8, 5, hex(0xA8D8F8));
        c.rect(4, 3, 3, 2, hex(0xE0F4FF));
        c.rect(7, 3, 1, 5, hex(0x603820));
        c.rect(4, 5, 8, 1, hex(0x603820));
    }
    return c.sp;
}

Sprite tileFloor() {
    Canvas c(hex(0xD8A868));
    for (int y = 0; y < 16; y += 4) {
        for (int x = 0; x < 16; ++x) c.p(x, y + 3, hex(0xB88848));
        const int seam = (y / 4 % 2) ? 5 : 12;
        c.p(seam, y, hex(0xB88848));
        c.p(seam, y + 1, hex(0xB88848));
        c.p(seam, y + 2, hex(0xB88848));
        c.p(seam + 2, y + 1, hex(0xE8C088));
    }
    return c.sp;
}

Sprite tileTatami() {
    Canvas c(hex(0xC8D088));
    for (int y = 1; y < 16; y += 2)
        for (int x = 0; x < 16; ++x) c.p(x, y, hex(0xB4BC74));
    for (int x = 0; x < 16; ++x) c.p(x, 15, hex(0x4A6848));  // へり
    for (int y = 0; y < 16; ++y) c.p(15, y, hex(0x8A9858));
    return c.sp;
}

Sprite tileMat() {
    Canvas base(hex(0xD8A868));
    Sprite floor = tileFloor();
    base.sp = floor;
    const Pal pal = {kClear, hex(0x803030), hex(0xD05848), hex(0xF08870), hex(0xF8D890)};
    base.art(0, 3, {
        "1111111111111111",
        "1222222222222221",
        "1244344344344321",
        "1232232232232321",
        "1222222222222221",
        "1244344344344321",
        "1232232232232321",
        "1222222222222221",
        "1111111111111111",
    }, pal);
    return base.sp;
}

Sprite onFloor(const std::vector<std::string_view>& art, const Pal& pal, bool tatami = false) {
    Canvas c(0);
    c.sp = tatami ? tileTatami() : tileFloor();
    c.art(0, 0, art, pal);
    return c.sp;
}

Sprite tileTable() {
    const Pal pal = {kClear, hex(0x402010), hex(0x7A4828), hex(0xA06838), hex(0xC88850), hex(0xF8F8F8),
                     hex(0x6890C0)};
    return onFloor({
        "................",
        "................",
        "...11111111.....",
        ".11444444441....",
        "1344455444431...",
        "1344566444431...",
        "1334444444331...",
        ".133333333331...",
        ".11111111111....",
        "..12.....12.....",
        "..12.....12.....",
        "...1......1.....",
        "................",
        "................",
        "................",
        "................",
    }, pal, true);
}

Sprite tileChest() {
    const Pal pal = {kClear, hex(0x301808), hex(0x6A3818), hex(0x8A5028), hex(0xA86838), hex(0xE0B048)};
    return onFloor({
        "1111111111111111",
        "1444444444444441",
        "1433333333333341",
        "1111111111111111",
        "1433335533333341",
        "1422222222222241",
        "1111111111111111",
        "1433335533333341",
        "1422222222222241",
        "1111111111111111",
        "1433335533333341",
        "1422222222222241",
        "1111111111111111",
        ".12..........21.",
        ".11..........11.",
        "................",
    }, pal);
}

Sprite tilePlant() {
    const Pal pal = {kClear, hex(0x204820), hex(0x3C8040), hex(0x68B058), hex(0x9AD878), hex(0x904830),
                     hex(0xC06840), hex(0x602818)};
    return onFloor({
        "......1.1.......",
        "....1141341.....",
        "...13443441.....",
        "..1343234431....",
        "..13234324431...",
        ".132123123231...",
        "..12212222121...",
        "...1112111......",
        "....777777......",
        "...76666667.....",
        "...75656567.....",
        "...76666667.....",
        "....766667......",
        "....777777......",
        "................",
        "................",
    }, pal);
}

Sprite tileFuton() {
    const Pal pal = {kClear, hex(0x403060), hex(0x6070C0), hex(0x8898E0), hex(0xF8F8F8), hex(0xD0D0E0),
                     hex(0xF0A0A0)};
    return onFloor({
        "................",
        ".11111111111111.",
        ".14444444444441.",
        ".14455555554441.",
        ".14444444444441.",
        ".11111111111111.",
        ".12323232323231.",
        ".13232362323231.",
        ".12323232326231.",
        ".13262323232321.",
        ".12323232323231.",
        ".13232326232321.",
        ".12323232323231.",
        ".11111111111111.",
        "................",
        "................",
    }, pal, true);
}

Sprite tileHearth() {
    const Pal pal = {kClear, hex(0x281810), hex(0x6A3818), hex(0x909090), hex(0xB8B0A8), hex(0x303038),
                     hex(0xF08030), hex(0xF8D040), hex(0x505058)};
    return onFloor({
        "1111111111111111",
        "1222222222222221",
        "1244444444444421",
        "1244448888444421",
        "1244485555844421",
        "1244855555584421",
        "1244855555584421",
        "1244485555844421",
        "1244444664444421",
        "1244446776444421",
        "1244444664444421",
        "1244344443344421",
        "1244444444444421",
        "1222222222222221",
        "1111111111111111",
        "................",
    }, pal, true);
}

struct TileSet {
    Sprite grass[2], tallGrass, path, flowers[2], tree, water[4], paddy[2], fence, ledge, rock, bridge;
    Sprite wall, wallWindow, floor, tatami, mat, table, chest, plant, futon, hearth;
    Sprite ash, cinder, cliff, lava[4], mine, ore, rail, railV, crystal, windmill[2], snow, deepSnow, snowPine, ice, spring[4], stone, susuki[2], lantern, lanternStone, cloudSea[2], cloudGround, skyBridge;
};

const TileSet& tiles() {
    static const TileSet t = [] {
        TileSet s;
        s.grass[0] = tileGrass(0);
        s.grass[1] = tileGrass(1);
        s.tallGrass = tileTallGrass();
        s.path = tilePath();
        s.flowers[0] = tileFlowers(0);
        s.flowers[1] = tileFlowers(1);
        s.tree = tileTree();
        for (int i = 0; i < 4; ++i) s.water[i] = tileWater(i);
        s.paddy[0] = tilePaddy(0);
        s.paddy[1] = tilePaddy(1);
        s.fence = tileFence();
        s.ledge = tileLedge();
        s.rock = tileRock();
        s.bridge = tileBridge();
        s.ash = tileAsh();
        s.cinder = tileCinder();
        s.cliff = tileCliff();
        for (int i = 0; i < 4; ++i) s.lava[i] = tileLava(i);
        s.mine = tileMineFloor();
        s.ore = tileOreGravel();
        s.rail = tileRail(false);
        s.railV = tileRail(true);
        s.crystal = tileCrystal();
        s.windmill[0] = tileWindmill(0);
        s.windmill[1] = tileWindmill(1);
        s.snow = tileSnow();
        s.deepSnow = tileDeepSnow();
        s.snowPine = tileSnowPine();
        s.ice = tileIce();
        for (int i = 0; i < 4; ++i) s.spring[i] = tileHotSpring(i);
        s.stone = tileStone();
        s.wall = tileWall(false);
        s.wallWindow = tileWall(true);
        s.floor = tileFloor();
        s.tatami = tileTatami();
        s.mat = tileMat();
        s.table = tileTable();
        s.chest = tileChest();
        s.plant = tilePlant();
        s.futon = tileFuton();
        s.hearth = tileHearth();
        s.susuki[0] = tileSusuki(0);
        s.susuki[1] = tileSusuki(1);
        s.lantern = tileLantern(false);
        s.lanternStone = tileLantern(true);
        s.cloudSea[0] = tileCloudSea(0);
        s.cloudSea[1] = tileCloudSea(1);
        s.cloudGround = tileCloudGround();
        s.skyBridge = tileSkyBridge();
        return s;
    }();
    return t;
}

}  // namespace

// ---------------------------------------------------------------- 人物
void drawPerson(Screen& s, Look look, Dir dir, int step, int x, int y) {
    const auto& sp = personSprites()[static_cast<size_t>(look)];
    const int top = y - 4;  // 頭がひとつ上のマスに 4 ドットはみ出す
    // かげ
    s.blendRect(x + 3, y + 13, 10, 2, hex(0x000000), 5);
    switch (dir) {
        case Dir::Down:
            s.blit(step ? sp[1] : sp[0], x, top, {.flipX = step == 2});
            break;
        case Dir::Up:
            s.blit(step ? sp[3] : sp[2], x, top, {.flipX = step == 2});
            break;
        case Dir::Left:
            s.blit(step ? sp[5] : sp[4], x, top);
            break;
        case Dir::Right:
            s.blit(step ? sp[5] : sp[4], x, top, {.flipX = true});
            break;
    }
}

void drawPersonBig(Screen& s, Look look, int x, int y, int scale, bool back) {
    const auto& sp = personSprites()[static_cast<size_t>(look)];
    s.blit(back ? sp[2] : sp[0], x, y, {.scale = scale});
}

void drawPortrait(Screen& s, Look look, int x, int y, int scale) {
    const Sprite& sp = personSprites()[static_cast<size_t>(look)][0];
    for (int j = 0; j < 16; ++j)
        for (int i = 0; i < sp.w; ++i) {
            const Color c = sp.at(i, j);
            if (c & kClear) continue;
            s.fillRect(x + i * scale, y + j * scale, scale, scale, c);
        }
}

// ---------------------------------------------------------------- 地形
bool tileSolid(char t) {
    switch (t) {
        case 'T': case '~': case '=': case '#': case 'o': case 'O': case '_':
        case 'w': case 'W': case 'k': case 'b': case 'p': case 'h': case 'u': case 'x': case ' ':
        case '1': case '2': case '3':
        case 'R': case 'L': case 'U': case 'Z': case 'P': case 'K': case 'X': case 'C': case 'M':
            return true;
        default:
            return false;
    }
}

// オリュンの みやこ: 0 だいりせきの ゆか  1 てすり  2 ふんすい  3 オリーブの き  4 モザイクの みち
void drawMarbleTile(Screen& s, char t, int x, int y, uint32_t frame) {
    const Color floor = hex(0xF0ECF4), line = hex(0xD4D0E0);
    s.fillRect(x, y, 16, 16, floor);
    s.hline(x, y + 15, 16, line);
    s.vline(x + 15, y, 16, line);
    s.pset(x + 4, y + 5, hex(0xE0DCEC));
    s.hline(x + 8, y + 10, 4, hex(0xE0DCEC));
    if (t == '1') {
        s.fillRect(x, y, 16, 5, hex(0xFFFFFF));
        s.hline(x, y + 4, 16, hex(0xE8B848));
        s.fillRect(x, y + 5, 16, 8, hex(0xB0B8D0));
        for (int k = 1; k < 16; k += 5) { s.fillRect(x + k, y + 5, 3, 8, hex(0xE8E8F4)); s.vline(x + k + 2, y + 5, 8, hex(0xC0C4D8)); }
        s.fillRect(x, y + 12, 16, 4, hex(0xD8D8E8));
    } else if (t == '2') {
        s.fillRect(x, y, 16, 16, hex(0x68C0E8));
        for (int k = 0; k < 3; ++k) s.hline(x + (static_cast<int>(frame / 8) + k * 6) % 12, y + 3 + k * 5, 4, hex(0xD0F0FF));
        for (int k = 0; k < 4; ++k) s.fillRect(x + 3 + k * 3, y + (static_cast<int>(frame / 3) + k * 5) % 14, 1, 3, hex(0xFFFFFF));
        s.rect(x, y, 16, 16, hex(0x90D0F0));
    } else if (t == '3') {
        s.fillRect(x + 6, y + 9, 4, 6, hex(0x907050));
        for (const auto& [cx, cy, r] : {std::array<int, 3>{8, 4, 7}, {3, 6, 4}, {13, 6, 4}})
            for (int d = -r; d <= r; ++d) {
                const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - d * d)));
                s.hline(x + cx - w, y + cy + d, w * 2 + 1, d < 0 ? hex(0x90B070) : hex(0x688850));
            }
        for (int k = 0; k < 4; ++k) s.fillRect(x + 2 + k * 4, y + 3 + (k * 5) % 6, 2, 2, hex(0x405028));
    } else if (t == '4') {
        s.fillRect(x, y, 16, 16, hex(0xF4E0C0));
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < 4; ++i) s.fillRect(x + i * 4, y + j * 4, 3, 3, (i + j) % 2 ? hex(0xE8C890) : hex(0xF8ECD8));
        s.fillRect(x + 6, y + 6, 4, 4, hex(0x58A0C8));
        s.fillRect(x + 7, y + 7, 2, 2, hex(0xF0C040));
    }
}

void drawTile(Screen& s, char t, int x, int y, uint32_t frame) {
    if (t >= '0' && t <= '4') return drawMarbleTile(s, t, x, y, frame);
    if (isTrialTile(t)) return drawTrialTile(s, TrialState{}, t, x / kTile, y / kTile, x, y, frame);
    const TileSet& ts = tiles();
    const Sprite* sp = nullptr;
    // 位置で模様を少し変える
    const int v = ((x >> 4) * 7 + (y >> 4) * 3) & 1;
    switch (t) {
        case '.': sp = &ts.grass[0]; break;
        case ',': sp = &ts.grass[1]; break;
        case '"': sp = &ts.tallGrass; break;
        case ':': sp = &ts.path; break;
        case '*': sp = &ts.flowers[((frame / 32) + v) & 1]; break;
        case 'T': sp = &ts.tree; break;
        case '~': sp = &ts.water[(frame / 16) & 3]; break;
        case '=': sp = &ts.paddy[((frame / 40) + v) & 1]; break;
        case '#': sp = &ts.fence; break;
        case '_': sp = &ts.ledge; break;
        case 'o': case 'O': sp = &ts.rock; break;
        case 'H': sp = &ts.bridge; break;
        case 'r': sp = &ts.ash; break;
        case 'Q': sp = &ts.cinder; break;
        case 'R': sp = &ts.cliff; break;
        case 'L': sp = &ts.lava[(frame / 20) & 3]; break;
        case 'n': sp = &ts.mine; break;
        case 'g': sp = &ts.ore; break;
        case 'Y': sp = &ts.rail; break;
        case 'V': sp = &ts.railV; break;
        case 'U': sp = &ts.crystal; break;
        case 'Z': sp = &ts.windmill[(frame / 12) & 1]; break;
        case 'C': sp = &ts.cloudSea[(frame / 40) & 1]; break;
        case 'N': sp = &ts.cloudGround; break;
        case 'A': sp = &ts.skyBridge; break;
        case 'E': sp = &ts.susuki[((frame / 30) + v) & 1]; break;
        case 'X': sp = &ts.lantern; break;
        case 'M': sp = &ts.lanternStone; break;
        case 'S': sp = &ts.snow; break;
        case 'J': sp = &ts.deepSnow; break;
        case 'P': sp = &ts.snowPine; break;
        case 'I': sp = &ts.ice; break;
        case 'K': sp = &ts.spring[(frame / 16) & 3]; break;
        case 'G': sp = &ts.stone; break;
        case 'w': sp = &ts.wall; break;
        case 'W': sp = &ts.wallWindow; break;
        case 'f': sp = &ts.floor; break;
        case 't': sp = &ts.tatami; break;
        case 'm': sp = &ts.mat; break;
        case 'k': sp = &ts.table; break;
        case 'b': sp = &ts.chest; break;
        case 'p': sp = &ts.plant; break;
        case 'u': sp = &ts.futon; break;
        case 'h': sp = &ts.hearth; break;
        default:
            s.fillRect(x, y, kTile, kTile, hex(0x101018));
            return;
    }
    s.blit(*sp, x, y, {.solid = kClear});
}

void drawTallGrassFront(Screen& s, int x, int y) {
    const Sprite& sp = tiles().tallGrass;
    for (int j = 9; j < kTile; ++j)
        for (int i = 0; i < kTile; ++i) {
            const Color c = sp.at(i, j);
            if (c == col::G0) continue;  // じめんの いろは すかす
            s.pset(x + i, y + j, c);
        }
}

// ---------------------------------------------------------------- 建物
void drawTreasure(Screen& s, int x, int y, bool open) {
    const Color line = hex(0x4A2C18), lid = hex(0xC89048), lidL = hex(0xE8B870), body = hex(0xA86C30), dark = hex(0x7A4820), cord = hex(0xD83838);
    s.blendRect(x + 1, y + 13, 14, 2, 0, 6);
    if (open) {
        s.fillRect(x + 1, y + 1, 14, 5, line);  // うしろに たおれた ふた
        s.fillRect(x + 2, y + 2, 12, 3, dark);
        s.fillRect(x + 1, y + 6, 14, 8, line);
        s.fillRect(x + 2, y + 7, 12, 2, hex(0x201008));
        s.fillRect(x + 2, y + 9, 12, 4, body);
    } else {
        s.fillRect(x + 1, y + 3, 14, 11, line);
        s.fillRect(x + 2, y + 4, 12, 4, lid);
        s.hline(x + 2, y + 4, 12, lidL);
        s.fillRect(x + 2, y + 9, 12, 4, body);
    }
    for (int i = 0; i < 12; i += 2) {  // あみめ
        if (!open) s.pset(x + 2 + i, y + 6, dark);
        s.pset(x + 3 + i, y + 10, dark);
        s.pset(x + 2 + i, y + 12, dark);
    }
    if (!open) {
        s.fillRect(x + 7, y + 3, 2, 11, cord);
        s.fillRect(x + 5, y + 7, 6, 2, cord);
        s.fillRect(x + 7, y + 7, 2, 2, hex(0xF8D060));
    }
}

namespace {
void roundTop(Screen& s, int cx, int base, int r, Color c, Color l) {
    for (int k = 0; k < r; ++k) {
        const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - k * k)));
        s.hline(cx - w, base - k, w * 2, c);
        s.hline(cx - w, base - k, w / 2, l);
    }
}
// しろい かべに きんの やね / きゅうでん / なおりかけの タロ
void drawCityBuilding(Screen& s, BuildingStyle style, int x, int y, int W, int H, int doorX) {
    const Color wall = hex(0xE4E4F0), lit = hex(0xFFFFFF), dark = hex(0xA8B0C8), gold = hex(0xE8B040), goldL = hex(0xF8E090), out = hex(0x505878);
    if (style == BuildingStyle::Taro) {
        const Color m = hex(0xA87038), l = hex(0xE0A860), d = hex(0x684020), rust = hex(0x58A088);
        const int cx = x + W / 2, b = y + H;
        for (int k = 0; k < 6; ++k) s.hline(cx - 30 + k, b - 1 - k / 2, 60 - k * 2, hex(0xC8C4D8));
        s.roundRect(cx - 29, b - 20, 24, 18, m, d);  // ひざ
        s.roundRect(cx + 5, b - 20, 24, 18, m, d);
        s.roundRect(cx - 22, b - 44, 44, 28, m, d);
        s.fillRect(cx - 20, b - 42, 8, 22, l);
        s.roundRect(cx - 32, b - 42, 13, 26, l, d);
        s.roundRect(cx + 19, b - 42, 13, 26, m, d);
        s.roundRect(cx - 11, b - 64, 22, 23, m, d);
        s.fillRect(cx - 9, b - 62, 5, 18, l);
        s.fillRect(cx - 8, b - 54, 16, 4, hex(0x281418));
        s.fillRect(cx - 5, b - 53, 3, 2, hex(0xF8E060));
        s.fillRect(cx + 3, b - 53, 3, 2, hex(0xF8E060));
        for (int k = 0; k < 11; ++k) s.fillRect(cx - 11 + k * 2, b - 68 - (k * (10 - k)) / 6, 2, 5, hex(0xC03848));
        for (int k = 0; k < 8; ++k) s.fillRect(cx - 16 + (k * 17) % 34, b - 38 + (k * 7) % 18, 3, 2, rust);
        return;
    }
    const bool palace = style == BuildingStyle::Palace;
    const int wallH = palace ? 40 : 30, top = y + H - wallH;
    s.fillRect(x + 2, top, W - 4, wallH, wall);
    s.rect(x + 2, top, W - 4, wallH, out);
    if (palace) {
        const int cx = x + W / 2;
        for (int k = 0; k < 18; ++k) s.hline(x + k * W / 40, top - k, W - k * W / 20, k % 6 == 0 ? lit : wall);
        roundTop(s, cx, top - 16, 22, gold, goldL);
        s.fillRect(cx - 1, top - 48, 3, 11, goldL);
        for (int d : {-46, 46}) { roundTop(s, cx + d, top - 1, 12, gold, goldL); s.vline(cx + d, top - 18, 6, goldL); }
        for (int k = 0; k < 8; ++k) {
            const int px = x + 6 + k * (W - 20) / 7;
            s.fillRect(px, top + 4, 8, wallH - 4, lit);
            s.vline(px + 5, top + 4, wallH - 4, dark);
            s.fillRect(px - 1, top + 2, 10, 3, goldL);
        }
    } else {
        const int r = std::min(W / 2 - 6, H - wallH - 5);
        roundTop(s, x + W / 2, top - 1, r, gold, goldL);
        s.vline(x + W / 2, top - r - 8, 8, goldL);
        for (int wx : {10, W - 24}) {
            s.fillRect(x + wx, top + 9, 14, 12, hex(0x4888A8));
            s.fillRect(x + wx, top + 9, 14, 3, hex(0x98D0E0));
            s.rect(x + wx, top + 9, 14, 12, out);
        }
    }
    s.fillRect(x, top - 2, W, 5, lit);
    s.hline(x, top + 2, W, gold);
    s.fillRect(x + doorX + 1, y + H - 20, 14, 20, hex(0x385878));
    s.rect(x + doorX + 1, y + H - 20, 14, 20, gold);
    s.fillRect(x + doorX + 11, y + H - 10, 2, 3, goldL);
    s.fillRect(x, y + H - 2, W, 2, dark);
}
}  // namespace

void drawPoleLantern(Screen& s, int x, int y, uint32_t frame) {
    const int sw = static_cast<int>(std::lround(std::sin(frame * 0.05 + x) * 1.2));
    s.fillRect(x + 7, y - 14, 2, 29, hex(0x6A4028));
    s.hline(x + 2, y - 14, 12, hex(0x6A4028));
    s.fillRect(x + 4 + sw, y - 12, 8, 2, hex(0x302028));
    s.roundRect(x + 2 + sw, y - 10, 12, 13, hex(0xE84038), hex(0x802020));
    s.fillRect(x + 5 + sw, y - 8, 6, 9, hex(0xF8B848));
    s.hline(x + 3 + sw, y - 5, 10, hex(0xC83030));
    s.fillRect(x + 4 + sw, y + 3, 8, 2, hex(0x302028));
}

void drawBuilding(Screen& s, BuildingStyle style, int x, int y, int wTiles, int hTiles, int doorCol) {
    if (style == BuildingStyle::Dome || style == BuildingStyle::Palace || style == BuildingStyle::Taro) return drawCityBuilding(s, style, x, y, wTiles * kTile, hTiles * kTile, doorCol * kTile);
    if (style == BuildingStyle::Tower) {
        // さんじゅうの とう: いちばん したは やしろと おなじ つくり。うえに 2だん かさねる
        const int W = wTiles * kTile, base = 3 * kTile, by = y + (hTiles - 3) * kTile;
        const Color wall = hex(0xF4E8D0), red = hex(0xD84830), roof = hex(0x3A7868), roofL = hex(0x78C0A8), out = hex(0x1E3C38);
        (void)base;
        drawBuilding(s, BuildingStyle::Shrine, x, by, wTiles, 3, doorCol);
        int bottom = by + 3;
        for (int k = 0; k < 2; ++k) {
            const int w = W - 22 - k * 14, wx = x + (W - w) / 2, wh = 11, wy = bottom - wh;
            s.fillRect(wx + 4, wy, w - 8, wh, wall);
            for (int i = 0; i <= 3; ++i) s.fillRect(wx + 4 + i * (w - 11) / 3, wy, 3, wh, red);
            s.fillRect(x + W / 2 - 3, wy + 3, 6, 6, hex(0x5A3420));
            s.fillRect(x + W / 2 - 2, wy + 4, 4, 4, hex(0xF8D870));
            const int rh = 11;
            for (int r = 0; r < rh; ++r) {
                const int in = (rh - 1 - r) * (w / 5) / (rh - 1);
                s.hline(wx - 3 + in, wy - rh + r, w + 6 - in * 2, r == rh - 1 ? out : r % 4 == 0 ? roofL : roof);
            }
            s.fillRect(wx - 5, wy - 4, 3, 3, out);
            s.fillRect(wx + w + 2, wy - 4, 3, 3, out);
            bottom = wy - rh + 3;
        }
        s.fillRect(x + W / 2 - 1, bottom - 12, 2, 11, hex(0xC89838));  // そうりん
        for (int i = 0; i < 3; ++i) s.hline(x + W / 2 - 3, bottom - 10 + i * 3, 6, hex(0xF8D060));
        return;
    }
    const int W = wTiles * kTile;
    const int H = hTiles * kTile;
    const int wallH = 26;
    const int roofH = H - wallH;

    Color r0, r1, r2, rOut;
    switch (style) {
        case BuildingStyle::House:
            r0 = hex(0x5A6C90); r1 = hex(0x7A8CB0); r2 = hex(0x44547A); rOut = hex(0x283048);
            break;
        case BuildingStyle::Farm:
            r0 = hex(0xC8A060); r1 = hex(0xE0C080); r2 = hex(0xA07C40); rOut = hex(0x5A4020);
            break;
        case BuildingStyle::Shrine:
        default:
            r0 = hex(0x4E9A88); r1 = hex(0x78C0A8); r2 = hex(0x3A7868); rOut = hex(0x1E3C38);
            break;
    }
    const bool shrine = style == BuildingStyle::Shrine;
    const Color wall = shrine ? hex(0xF4E8D0) : hex(0xF0ECE0);
    const Color wood = hex(0x8A5A38);
    const Color woodD = hex(0x5A3420);
    const Color pillar = shrine ? hex(0xD84830) : wood;

    // --- かべ
    const int wy = y + roofH;
    s.fillRect(x + 2, wy, W - 4, wallH, wall);
    s.fillRect(x + 2, wy, 3, wallH, pillar);
    s.fillRect(x + W - 5, wy, 3, wallH, pillar);
    for (int c = 1; c < wTiles; ++c)
        if (c != doorCol && c != doorCol + 1) s.fillRect(x + c * kTile - 1, wy, 2, wallH - 4, pillar);
    s.fillRect(x + 2, wy + 9, W - 4, 2, wood);
    s.fillRect(x + 2, y + H - 4, W - 4, 4, hex(0x9898A0));  // どだい
    s.hline(x + 2, y + H - 4, W - 4, hex(0x707078));
    // まど (こうし)
    for (int c = 0; c < wTiles; ++c) {
        if (c == doorCol || (c % 2) == (doorCol % 2)) continue;
        const int wx = x + c * kTile + 3;
        s.fillRect(wx, wy + 12, 10, 8, woodD);
        s.fillRect(wx + 1, wy + 13, 8, 6, shrine ? hex(0xF8E8A8) : hex(0xF8F0D0));
        for (int i = 2; i < 9; i += 2) s.vline(wx + i, wy + 13, 6, woodD);
    }
    // とびら
    {
        const int dx = x + doorCol * kTile + 1;
        const int dy = wy + 4;
        const int dh = y + H - 4 - dy;
        s.fillRect(dx, dy, 14, dh, woodD);
        if (shrine) {
            s.fillRect(dx + 1, dy + 1, 12, dh - 1, hex(0xC89838));
            for (int i = 3; i < 12; i += 3) s.vline(dx + i, dy + 1, dh - 1, hex(0x8A6020));
            for (int j = 4; j < dh; j += 4) s.hline(dx + 1, dy + j, 12, hex(0x8A6020));
        } else {
            s.fillRect(dx + 1, dy + 1, 6, dh - 1, hex(0xF0E4C0));
            s.fillRect(dx + 7, dy + 1, 6, dh - 1, hex(0xE4D4A8));
            s.vline(dx + 7, dy + 1, dh - 1, woodD);
            for (int j = 4; j < dh; j += 4) {
                s.hline(dx + 1, dy + j, 12, hex(0xB08858));
            }
            s.vline(dx + 4, dy + 1, dh - 1, hex(0xB08858));
            s.vline(dx + 10, dy + 1, dh - 1, hex(0xB08858));
        }
    }

    // --- やね
    const int inset0 = shrine ? W / 5 : W / 6;
    for (int r = 0; r < roofH; ++r) {
        const int inset = (roofH - 1 - r) * inset0 / std::max(1, roofH - 1);
        const int lx = x + inset;
        const int rw = W - inset * 2;
        Color c = r0;
        if (style == BuildingStyle::Farm) {
            c = (r % 3 == 0) ? r2 : r0;
        } else {
            if (r % 4 == 3) c = r2;
            else if (r % 4 == 0) c = r1;
        }
        s.hline(lx, y + r, rw, c);
        s.pset(lx, y + r, rOut);
        s.pset(lx + rw - 1, y + r, rOut);
        if (style == BuildingStyle::Farm) {
            // かやぶきの すじ
            for (int i = (r * 5) % 7; i < rw; i += 7) s.pset(lx + i, y + r, r2);
        } else if (r % 4 != 3) {
            // かわらの つなぎめ
            for (int i = ((r / 4) % 2) * 3 + 2; i < rw - 1; i += 6) s.pset(lx + i, y + r, r2);
        }
    }
    // むね (いちばん上)
    const int ridgeL = x + inset0;
    const int ridgeW = W - inset0 * 2;
    s.fillRect(ridgeL - 2, y - 2, ridgeW + 4, 4, rOut);
    s.hline(ridgeL - 1, y - 1, ridgeW + 2, style == BuildingStyle::Farm ? hex(0x7A5830) : r2);
    // のき (いちばん下) と かげ
    s.hline(x, y + roofH - 1, W, rOut);
    s.blendRect(x + 2, wy, W - 4, 3, 0, 6);
    if (shrine) {
        // そりあがった のきさき
        s.fillRect(x - 2, y + roofH - 4, 3, 3, rOut);
        s.fillRect(x + W - 1, y + roofH - 4, 3, 3, rOut);
        // しめなわ と しで
        const int ry = wy + 1;
        for (int i = 0; i < W - 12; ++i) {
            const int yy = ry + static_cast<int>(2 * (1 - ((i - (W - 12) / 2) * (i - (W - 12) / 2)) /
                                                       static_cast<float>(((W - 12) / 2) * ((W - 12) / 2))));
            s.pset(x + 6 + i, yy, hex(0xE8D8A0));
            s.pset(x + 6 + i, yy + 1, hex(0xC8B070));
        }
        for (int i = 1; i < 4; ++i) {
            const int sx = x + 6 + i * (W - 12) / 4;
            s.fillRect(sx, ry + 4, 2, 2, hex(0xFFFFFF));
            s.fillRect(sx + 1, ry + 6, 2, 2, hex(0xFFFFFF));
            s.fillRect(sx, ry + 8, 2, 2, hex(0xFFFFFF));
        }
    }
}

void drawTorii(Screen& s, int x, int y) {
    // 48x48: はしら 2 本と かさぎ
    const Color red = hex(0xE04830), redD = hex(0xA83020), black = hex(0x302830);
    s.fillRect(x - 2, y + 2, 52, 5, black);       // かさぎ
    s.fillRect(x - 4, y + 1, 4, 3, black);
    s.fillRect(x + 48, y + 1, 4, 3, black);
    s.fillRect(x + 1, y + 7, 46, 4, red);         // しまぎ
    s.hline(x + 1, y + 10, 46, redD);
    s.fillRect(x + 4, y + 16, 40, 4, red);        // ぬき
    s.hline(x + 4, y + 19, 40, redD);
    s.fillRect(x + 21, y + 11, 6, 5, redD);       // がくづか
    for (int px : {x + 7, x + 35}) {
        s.fillRect(px, y + 11, 6, 37, red);
        s.vline(px + 5, y + 11, 37, redD);
        s.vline(px, y + 11, 37, hex(0xF07858));
        s.fillRect(px - 1, y + 43, 8, 5, black);  // ねもと
    }
}

void drawStall(Screen& s, int x, int y) {
    const Color out = hex(0x302830);
    const Color wood = hex(0xA06838), woodL = hex(0xC88850), woodD = hex(0x704020);
    // はしら
    s.fillRect(x + 2, y - 10, 3, 24, woodD);
    s.fillRect(x + 27, y - 10, 3, 24, woodD);
    // やね (あかと しろの しま、すそは なみなみ)
    s.fillRect(x - 2, y - 20, 36, 2, out);
    for (int i = 0; i < 9; ++i) {
        const Color c = (i % 2) ? hex(0xF8F0E8) : hex(0xD84040);
        s.fillRect(x - 2 + i * 4, y - 18, 4, 9, c);
        s.fillRect(x - 1 + i * 4, y - 9, 2, 2, c);
    }
    s.hline(x - 2, y - 18, 36, hex(0xF89090));
    // のれんの もじ の かわりに だんごの もよう
    // だいの はこ
    s.fillRect(x, y + 1, 32, 15, wood);
    s.fillRect(x, y + 1, 32, 3, woodL);
    s.hline(x, y + 4, 32, woodD);
    s.vline(x + 10, y + 5, 11, woodD);
    s.vline(x + 21, y + 5, 11, woodD);
    s.rect(x, y + 1, 32, 15, out);
    // おさらと だんご
    s.fillRect(x + 6, y - 1, 20, 2, hex(0xF0F0F8));
    s.hline(x + 7, y + 1, 18, hex(0xB8B8C8));
    const Color cols[3] = {hex(0x78C060), hex(0xFFF8F0), hex(0xF8A0B8)};
    for (int k = 0; k < 2; ++k) {
        const int bx = x + 8 + k * 9;
        s.hline(bx - 1, y - 3, 9, hex(0x8A5A30));
        for (int b = 0; b < 3; ++b) {
            s.fillRect(bx + b * 2 + 0, y - 5, 2, 4, cols[b]);
        }
    }
}

void drawSign(Screen& s, int x, int y) {
    s.blendRect(x + 4, y + 13, 8, 2, 0, 5);
    s.fillRect(x + 7, y + 8, 2, 7, hex(0x5A3420));
    s.fillRect(x + 1, y + 1, 14, 9, hex(0x5A3420));
    s.fillRect(x + 2, y + 2, 12, 7, hex(0xC89060));
    s.hline(x + 4, y + 4, 8, hex(0x8A5A38));
    s.hline(x + 4, y + 6, 6, hex(0x8A5A38));
}

// ちびがみの おやしろ (あずかりどころ の ちいさな ほこら)。 1マスの うえに すこし はみだす
void drawHokora(Screen& s, int x, int y) {
    static const Pal pal = {kClear,          hex(0x302020), hex(0x3A7A78), hex(0x58A8A0), hex(0x285858),
                            hex(0xC88850),   hex(0xA06838), hex(0x704020), hex(0xE04040), hex(0xF8D060),
                            hex(0x9098A0),   hex(0x707880), hex(0xF8F0E0), kClear,        kClear,        kClear};
    static const Sprite sp = Sprite::fromArt({
        ".......11.......",
        ".....113311.....",
        "...1133333311...",
        ".11333333333311.",
        "1222222222222221",
        "1444444444444441",
        ".17556666665571.",
        ".17561111116571.",
        ".1756c9cc9c6571.",
        ".1756cc99cc6571.",
        ".17561111116571.",
        ".17588888888571.",
        ".17555555555571.",
        ".11111111111111.",
        "1aaaaaaaaaaaaaa1",
        "1bbbbbbbbbbbbbb1",
        ".11111111111111.",
    }, pal);
    s.blendRect(x + 1, y + 13, 14, 3, 0, 5);
    s.blit(sp, x, y - 2);
}

void drawMailbox(Screen& s, int x, int y) {
    s.blendRect(x + 4, y + 13, 8, 2, 0, 5);
    s.fillRect(x + 7, y + 9, 2, 6, hex(0x404048));
    s.fillRect(x + 3, y - 1, 10, 11, hex(0x802020));
    s.fillRect(x + 4, y, 8, 9, hex(0xE04040));
    s.hline(x + 4, y, 8, hex(0xF88070));
    s.fillRect(x + 5, y + 3, 6, 1, hex(0x401010));
}

const Sprite& chibigamiSprite(int frame) {
    static const Pal pal = {kClear, hex(0x405060), hex(0xFFFFFF), hex(0xD8E8F0), hex(0x48A048),
                            hex(0x80D068), hex(0xF8A0B0), hex(0x303040)};
    static const Sprite s[2] = {
        Sprite::fromArt({
            ".......54.......",
            "......5544......",
            ".......4........",
            ".....11111......",
            "...112222211....",
            "..12222222221...",
            "..12272227221...",
            ".1222722272221..",
            ".1262222222621..",
            ".1222227222221..",
            ".1322222222231..",
            "..13322222331...",
            "...113333311....",
            ".....11111......",
        }, pal),
        Sprite::fromArt({
            "......45........",
            ".....4455.......",
            ".......4........",
            ".....11111......",
            "...112222211....",
            "..12222222221...",
            "..12222222221...",
            ".1227722277221..",
            ".1262222222621..",
            ".1222227222221..",
            ".1322222222231..",
            "..13322222331...",
            "...113333311....",
            ".....11111......",
        }, pal),
    };
    return s[frame & 1];
}

}  // namespace uri::rpg
