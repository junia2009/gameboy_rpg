// やおよろず: さとづくりの きろく (GameState に はいる。しくみは sato.h)
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "creatures.h"

namespace uri::rpg {

// ものがたりの だんかい (セーブに はいるので じゅんばんを かえない)
enum SatoStep : int {
    kSatoNew = 0,      // まだ きた ことが ない
    kSatoWeeds,        // ほこらの くさを かる
    kSatoFire,         // ほこらに ひを ともす
    kSatoInvite,       // さいしょの こを よぶ
    kSatoName,         // さとの なまえ
    kSatoWaitShige,    // ＊つぎの ひ
    kSatoHut,          // こやを なおす き を あつめる
    kSatoWaitHut,      // ＊
    kSatoBuild,        // さいしょの たてもの
    kSatoWaitBuild,    // ＊
    kSatoWater,        // みずを ひく
    kSatoWaitWater,    // ＊
    kSatoLive1,        // くらす (2ひき・2けん)
    kSatoKurobe,       // ゆきだおれの クロベ
    kSatoWaitKurobe,   // ＊
    kSatoLost,         // きえた どうぐ
    kSatoWaitLost,     // ＊
    kSatoLive2,        // くらす (3けん)
    kSatoStorm,        // あらしの したく
    kSatoMissing,      // コヨミが いない
    kSatoFumi,         // おばばに きく
    kSatoWarm,         // みんなの あかりを あつめる
    kSatoRelight,      // もういちど ひを ともす
    kSatoFest,         // あかりまつり
    kSatoDone,         // くらしは つづく
};
bool satoWaiting(int step);  // つぎの ひを まっている だんかい

// ものがたりで えらんだ こと (memo の ビット)
enum SatoMemo : uint32_t {
    kMemoWelcome = 1u << 0,   // クロベを すぐに うけいれた
    kMemoAccused = 1u << 1,   // クロベを うたがった
    kMemoStash = 1u << 2,     // ひみつの ちいさな いえを みつけた
    kMemoTogether = 1u << 3,  // あかりを みんなで ともした (なければ フミと コヨミ)
    kMemoSweet = 1u << 4,     // めいぶつは まんじゅう
    kMemoPickle = 1u << 5,    // めいぶつは つけもの
    kMemoYellow = 1u << 6,    // はなみちは きいろ
    kMemoRed = 1u << 7,       // はなみちは あか
    kMemoFed = 1u << 8,       // うりぼに ごはんを わけた
    kMemoChased = 1u << 9,    // うりぼを おいはらった
    kMemoFever = 1u << 10,    // マメの ねつを なおした
    kMemoHidePro = 1u << 11,  // かくれんぼを した
    kMemoIntro = 1u << 12,    // むらで うわさを きいた
    kMemoHokoraLit = 1u << 13,
};

enum SatoWho : int { kKoyomi = 0, kShige, kNae, kMame, kKurobe, kFumi, kSatoPeople };
const char* satoWhoName(int who);

// たてもの
constexpr int kSatoPlots = 6;
enum SatoHouse : int { kHouseNone = 0, kHouseTea, kHouseSmith, kHouseBath, kHouseSchool, kHouseMedicine, kHouseStore, kHouseCount };
struct SatoHouseDef { const char* name; const char* desc; int wood, stone; };
const SatoHouseDef& satoHouseDef(int kind);
constexpr int kSatoWork = 10;  // plot の ねうち: kind + 10 = こうじちゅう

// くらしの できごと (ちいさな おねがい)
enum SatoEvent : int { kEvNone = 0, kEvLostChild, kEvQuarrel, kEvFever, kEvRelic, kEvGuest, kEvDish, kEvFlowers, kEvHide, kEvBoar, kEvCount };

struct SatoMate {
    Chibi c;
    int days = 0;  // すんでから なんにち
    int pal = -1;  // とくべつな あいて (mates の ばんごう)
    int kind = 0;  // 1 なかよし / 2 ライバル
};
struct SatoNote {
    int day = 0, id = 0;
    std::string a, b;
};
constexpr int kSatoMates = 8;
constexpr int kSatoNotes = 60;

struct SatoState {
    int main = kSatoNew;
    int sub = 0;           // だんかいの なかの きろく (ビット)
    int day = 0;           // さとの なんにちめ
    int lived = 0;         // まえの ものがたりから かなえた できごとの かず
    uint32_t weeds = 0, junk = 0;
    uint64_t dig = 0;      // ほった みぞ (6x10)
    int plot[kSatoPlots] = {};
    int wood = 0, stone = 0, food = 0;
    uint32_t memo = 0;
    int rice = 0;          // いねの そだち 0〜4
    uint32_t broken = 0;   // あらしで こわれた ところ
    int ev = 0, evA = 0, evB = 0, evStep = 0, evLast = 0;
    uint32_t relics = 0, guests = 0;
    int date = 0;          // さいごに きた ひ (1970ねんから)
    uint32_t frames = 0;   // さいごに ときが すすんだ プレイじかん
    uint32_t gift = 0;     // きょう もらった もの
    std::string name;      // さとの なまえ
    std::string lamp;      // さいしょの ひを ともした こ
    std::string hero;      // ちいさな いえを つくった こ
    std::vector<SatoNote> notes;
    std::vector<SatoMate> mates;

    bool has(SatoMemo m) const { return (memo & m) != 0; }
    bool built(int kind) const {
        for (int p : plot)
            if (p == kind) return true;
        return false;
    }
    int houses() const {
        int n = 0;
        for (int p : plot) n += p > 0 && p < kSatoWork;
        return n;
    }
    int room() const;  // すめる かず
    std::string call() const { return name.empty() ? "この さと" : name; }
    std::string pack() const;            // s=
    std::string packMates() const;       // h=
    void unpack(const std::string& s, const std::string& h);
};

}  // namespace uri::rpg
