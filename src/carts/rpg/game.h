// やおよろず: ゲームの進行状況 (セーブデータ)
#pragma once

#include <bitset>
#include <cstdint>
#include <string>
#include <vector>

#include "creatures.h"
#include "gfx.h"
#include "sato_state.h"

namespace uri {
class Console;
}

namespace uri::rpg {

// じかんたい (ほんたいの とけい から)
enum class Tod : int { Morning = 0, Day, Evening, Night };  // 5じ〜 / 9じ〜 / 16じ〜 / 19じ〜
Tod todOf(int hour);
const char* todName(Tod t);
const char* todGreeting(Tod t);

// 進行フラグ
enum Flag : uint32_t {
    kFlagTalkedMom = 1u << 0,    // おかあさんと はなした
    kFlagMetObaba = 1u << 1,     // おばばに あった
    kFlagMetMinamo = 1u << 2,    // ミナモと はなした
    kFlagReadMailbox = 1u << 3,  // ゆうびんうけを みた
    kFlagDay2 = 1u << 4,         // ひとばん ねた (ぎしきの ひ)
    kFlagGotStarter = 1u << 5,   // さいしょの ちびがみを もらった
    kFlagBeatRival = 1u << 6,    // さいしょの しょうぶで ミナモに かった
};

enum class MapId : int { Town = 0, Home, Neighbor, Shrine, Route1, Forest, Kawase, Trial, Inaho, Hinomoto, FireTrial, FireMt, Pass, Narukami,
                         ThunderTrial, Mine, Tatara, MetalTrial, Kazahaya, Tsumuji,
                         WindTrial, Shirayuki, Yukimi, SnowTrial, Tsukimi, Lake, Yomi, NightTrial, Asahi, LightTrial, Kakehashi, Iwayado, Takama, Tower, Olyun, Sato, Count };

// どうぐ
// (セーブに ならびじゅんで はいるので、ふやすときは うしろに)
enum class ItemId : int { Dango = 0, Yakusou, Dokudamicha, Kitsuke, TokuDango, OoYakusou, ChikaraMochi, KiwamiDango, Mannouyaku, Count };
constexpr int kItemCount = static_cast<int>(ItemId::Count);
struct ItemDef {
    const char* name;
    const char* desc;  // 2ぎょうまで
    int price;         // だんごやの ねだん (もん)
    int badges;        // しるしが この かず あると だんごやに ならぶ
};
const ItemDef& itemDef(ItemId id);
constexpr int kYakusouHeal = 20;   // やくそうで かいふくする HP
constexpr int kOoYakusouHeal = 80;
bool isDango(ItemId id);           // のやまの ちびがみに さしだす もの
bool isMedicine(ItemId id);        // なかまを えらんで つかう くすり
// くすりを つかう。きいたら true。note に けっか (「○○の HPが かいふくした！」 など)
bool applyMedicine(ItemId id, Chibi& c, std::string& note);
constexpr int kItemMax = 99;
constexpr int kMoneyMax = 99999;

// せってい
struct Options {
    int text = 1;      // もじの はやさ 0 ゆっくり / 1 ふつう / 2 いっき
    int battle = 0;    // バトルの えんしゅつ 0 ふつう / 1 はやい
    int run = 0;       // 1 = いつも はしる (B で あるく)
    int autosave = 1;  // オートにっき
    int bgm = 3, se = 3;  // おとの おおきさ 0〜3
};

struct GameState {
    Options opt;
    std::bitset<64> visited;  // いった ことの ある ばしょ (MapId)
    std::string name = "ウリ";
    MapId map = MapId::Home;
    int x = 3;
    int y = 3;
    Dir dir = Dir::Down;
    uint32_t flags = 0;
    uint32_t playFrames = 0;  // プレイじかん (フレーム)
    std::vector<Chibi> party; // なかまの ちびがみ (さいだい 6)
    std::vector<Chibi> box;   // おやしろに あずけた ちびがみ (さいだい kBoxMax)
    int items[kItemCount] = {}; // どうぐの かず
    int charms[kCharmCount] = {};  // もっている おまもり (もたせている ぶんは ふくまない)
    int wday = 0;             // ようび (セーブ しない)
    int money = 300;          // おこづかい (もん)
    std::bitset<256> beaten;  // うでくらべで かった ひと (trainerDef の ばんごうの ビット)

    uint32_t musubi = 0;      // むすびの まき (musubi.h の ビット)
    uint32_t threads = 0;     // いとむすび あそびで とけた もの
    uint32_t legendBack = 0;  // たおした あと もどってきた でんせつ (kLegendBit からの ビット)
    SatoState sato;           // さとづくり
    int towerFloor = 0;       // ためしの とう: いま かっている かず (セーブ しない)
    int towerBest = 0;        // ためしの とうの きろく
    Tod tod = Tod::Day;       // いまの じかんたい (セーブ しない)

    bool beat(int trainer) const { return beaten.test(static_cast<size_t>(trainer)); }

    // ずかん (SpeciesId の ばんごうの ビット)
    std::bitset<256> seen;    // みつけた
    std::bitset<256> caught;  // なかまに した
    std::bitset<256> kira;    // きらめく ちびがみを なかまに した
    void see(SpeciesId s) { seen.set(static_cast<size_t>(s)); }
    void own(const Chibi& c) {
        own(c.species);
        if (c.kira) kira.set(static_cast<size_t>(c.species));
    }
    void own(SpeciesId s) { see(s); caught.set(static_cast<size_t>(s)); }
    bool hasSeen(SpeciesId s) const { return seen.test(static_cast<size_t>(s)); }
    bool hasCaught(SpeciesId s) const { return caught.test(static_cast<size_t>(s)); }

    void addCharm(CharmId id) {
        int& n = charms[static_cast<int>(id)];
        if (id != CharmId::None && n < 9) ++n;
    }
    int& item(ItemId id) { return items[static_cast<int>(id)]; }
    int item(ItemId id) const { return items[static_cast<int>(id)]; }
    // もっている どうぐ (ならびじゅん)
    std::vector<ItemId> ownedItems() const {
        std::vector<ItemId> v;
        for (int i = 0; i < kItemCount; ++i)
            if (items[i] > 0) v.push_back(static_cast<ItemId>(i));
        return v;
    }
    // おばばが わけてくれる (たりない ぶんだけ)。ふえたら true
    bool refillItems() {
        bool added = false;
        if (item(ItemId::Dango) < 5) { item(ItemId::Dango) = 5; added = true; }
        if (item(ItemId::Yakusou) < 3) { item(ItemId::Yakusou) = 3; added = true; }
        return added;
    }

    bool has(Flag f) const { return (flags & f) != 0; }
    void set(Flag f) { flags |= f; }
    void healParty() {
        for (auto& c : party) c.heal();
    }
    bool partyAlive() const {
        for (const auto& c : party)
            if (!c.fainted()) return true;
        return false;
    }

    std::string serialize() const;
    bool deserialize(const std::string& s);
};

constexpr const char* kSaveKey = "yaoyorozu.save";
constexpr const char* kAutoKey = "yaoyorozu.auto";  // オートにっき (じぶんで つけた たびにっきは うわがき しない)

bool hasSave(Console& c);
bool loadGame(Console& c, GameState& out, const char* key = kSaveKey);
void saveGame(Console& c, const GameState& g, const char* key = kSaveKey);
void applyOptions(Console& c, const Options& o);  // おとと もじの はやさ

// プレイじかん "12:34" のような文字列
std::string playTimeText(uint32_t frames);

}  // namespace uri::rpg
