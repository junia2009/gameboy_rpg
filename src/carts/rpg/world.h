// やおよろず: マップ (町・家の中・みち) と 会話・イベント
#pragma once

#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

#include "game.h"
#include "gfx.h"

namespace uri::rpg {

// 会話。'\n' で 2 行目、ページは配列で分ける。{N} は主人公の名前になる。
using Lines = std::vector<std::string>;

// 会話のあとに おこること
enum class Action : int {
    None = 0,
    Sleep,          // ふとんで ねる (はい/いいえ)
    Heal,           // ちびがみを やすませる
    ChooseStarter,  // ぎしき: さいしょの ちびがみを えらぶ
    Supply,         // おばば: やすませて、おだんごと やくそうを わけてくれる
    Shop,           // だんごや: かいものを する
    Box,            // おやしろ: ちびがみを あずける / つれていく / にがす
    Ending,         // エンディングへ
    Got,            // なにか もらった (おとを ならす だけ)
    Tower,          // ためしの とうに いどむ
    BuyCharm,       // ひがわりの おまもりを かう
    RematchMinamo,  // クリアの あとの ミナモと しょうぶ
    Shade,          // かげの くにへ
    OlyunBack,      // みやこから むらへ
    Musubi,         // えんむすびちょう
    ThreadPlay,     // いとむすび あそび
    Matsuri,        // ふたつの くにの おまつり
};

struct Talk {
    Lines lines;
    Action action = Action::None;
    bool ask = false;  // さいごに はい/いいえ を きく (はい のときだけ action)
    Talk() = default;
    Talk(std::initializer_list<std::string> l) : lines(l) {}
    Talk(Lines l, Action a, bool q = false) : lines(std::move(l)), action(a), ask(q) {}
};
using TalkFn = Talk (*)(GameState&);
using ShowFn = bool (*)(const GameState&);

struct NpcDef {
    int x, y;
    Dir dir;
    Look look;
    bool wander;  // うろうろ あるく
    TalkFn talk;
    ShowFn show = nullptr;  // nullptr = いつも いる
    int trainer = -1;       // うでくらべを もうしこんでくる ひと (trainerDef の ばんごう)
};

// みちで うでくらべを もうしこんでくる ひと
struct TrainerMon {
    SpeciesId species;
    int level;
};
struct TrainerDef {
    const char* name;       // バトルで よばれる なまえ
    int sight;              // みえる きょり (マス)
    std::vector<TrainerMon> team;
    Lines before;           // みつけたとき
    std::string lose;       // バトルで まけたとき (1ぎょう)
    Lines after;            // まけたあとに はなしかけたとき
    int reward;             // もらえる もん
    std::string prize = {}; // かったときに もらえる もの (しるし など。からなら なし)
};
const TrainerDef& trainerDef(int id);
constexpr int kTrainerMizuki = 8;  // みずの やしろの かんぬし (かつと みずの しるし)
constexpr int kTrainerHomura = 13;   // ひの やしろの かじや (ひの しるし)
constexpr int kTrainerHidane = 14;   // ひだねを ぬすんだ まがつしゅう
constexpr int kTrainerRaizou = 26;   // いかずちの やしろの たいこうち (いかずちの しるし)
constexpr int kTrainerMukuro = 31;   // まがつしゅうの かんぶ ムクロ (やたの かがみ)
constexpr int kTrainerKanae = 34;    // たたらしの カナエ (かねの しるし)
constexpr int kTrainerMinamo3 = 39;  // つむじの さとの ミナモ (39〜41)
constexpr int kTrainerSoramaru = 44; // てんぐの ソラマル (かぜの しるし)
constexpr int kTrainerShizuri = 52;  // ゆきおんなの シズリ (ゆきの しるし)
constexpr int kTrainerYodomi = 57;   // まがつしゅう かんぶの ヨドミ (やさかにの まがたま)
constexpr int kTrainerYoi = 62;      // つきよみの ヨイ (よるの しるし)
constexpr int kTrainerMinamo4 = 65;  // あさひの みやの ミナモ (65〜67)
constexpr int kTrainerAsahi = 70;    // みこの アサヒ (ひかりの しるし)
constexpr int kTrainerYasomaga = 75; // まがつしゅうの かしら ヤソマガ
constexpr int kTrainerMinamo5 = 76;  // たかまがはらの ミナモ (76〜78)
constexpr int kLegendBit = 200;      // でんせつ: kLegendBit + (かぐつち 0 … おおくに 11)
constexpr int kLegendAmateru = kLegendBit + 8;
constexpr int kTrainerMinamo2 = 21;  // かみなり とうげの ミナモ (21〜23: あいての さいしょの ちびがみ べつ)

// しるし (てちょうに ならぶ じゅん)
struct BadgeDef {
    int trainer;      // この ひとに かつと もらえる
    const char* name; // みじかい なまえ (てちょう)
    Type type;
};
const std::vector<BadgeDef>& badges();
int badgeCount(const GameState& g);

enum class PropKind { Sign, Mailbox, Hidden, Stall, Hokora, Treasure, Gate, Lantern };  // Hokora = ちびがみの おやしろ  // Hidden = 絵はなく しらべられるだけ
struct PropDef {
    int x, y;
    PropKind kind;
    TalkFn read;
    int treasure = -1;  // つづらの ばんごう (extras.h)
    ShowFn show = nullptr;
};

// その ばに いる でんせつの ちびがみ (はなしかけると しょうぶ。かつか なかまに すると beaten[bit])
struct LegendDef {
    int x, y;
    SpeciesId species;
    int level;
    int bit;          // 200〜
    TalkFn talk;      // しょうぶの まえの ことば
    ShowFn show = nullptr;
};
// たおした だけの でんせつは、エンディングを もういちど みるか ためしの とうで かつと もどってくる
// (たおした きろく beaten は のこすので、ものがたりの みちは とじない)
bool legendGone(const GameState& g, int bit);                 // いまは いない
void legendBeaten(GameState& g, int bit);                     // かった・なかまに した
int reviveLegends(GameState& g);                              // もどってきた かず
std::vector<SpeciesId> missingLegends(const GameState& g, bool gone);  // まだ なかまに していない (gone = たおして しまった ものだけ)
constexpr int kClearBit = 199;  // エンディングを みた

struct BuildingDef {
    int x, y, w, h;
    BuildingStyle style;
    int doorCol;    // とびらの列 (いちばん下の段)
    MapId to;       // はいった先
    int toX, toY;   // はいった先で立つ場所
};

struct ToriiDef {
    int x, y;  // 3x3 マス。下の段の左右が はしら
};

// でぐち (マットの上で 下をおすと そとへ)
struct ExitDef {
    int x, y;
    MapId to;
    int toX, toY;
};

// ふむと べつの マップへ (みちの つなぎめ)
struct WarpDef {
    int x, y;
    MapId to;
    int toX, toY;
    Dir face;
};

// ふむと イベントが おこるマス
struct TriggerDef {
    int x, y, w, h;
    int id;
};

// くさむらに でる やせいの ちびがみ
struct Encounter {
    SpeciesId species;
    int minLevel, maxLevel;
    int weight;
};

struct MapDef {
    std::string_view name;  // かんばんに出る なまえ
    bool indoor;
    char border;            // マップの外に しきつめる タイル
    std::vector<std::string_view> rows;
    std::vector<BuildingDef> buildings;
    std::vector<ToriiDef> toriis;
    std::vector<NpcDef> npcs;
    std::vector<PropDef> props;
    std::vector<ExitDef> exits;
    std::vector<WarpDef> warps;
    std::vector<TriggerDef> triggers;
    std::vector<Encounter> encounters;
    std::vector<LegendDef> legends;

    int w() const { return static_cast<int>(rows.empty() ? 0 : rows[0].size()); }
    int h() const { return static_cast<int>(rows.size()); }
    char at(int x, int y) const {
        if (x < 0 || y < 0 || x >= w() || y >= h()) return border;
        return rows[static_cast<size_t>(y)][static_cast<size_t>(x)];
    }
};

const MapDef& mapDef(MapId id);

// ひとっとびで いける ばしょ (かぜの しるしと、かぜタイプの ちびがみが いる)
struct FlySpot {
    MapId map;
    int x, y;
    int trainer;  // ふるい セーブで「いった ことが ある」と みなす しるし (-1 = いつも、-2 = いった ときだけ)
    bool town;
};
const std::vector<FlySpot>& flySpots();
// ちずの うえの ばしょ (0〜100)。x < 0 = のっていない
struct MapPos { int x = -1, y = -1; };
MapPos worldPos(MapId id);
// すみか: その ちびがみが くさむらに でる ばしょ。when = 4つの じかんたいの ビット (15 = いつでも)
struct Habitat {
    MapId map;
    int when;
};
std::vector<Habitat> habitatsOf(SpeciesId s);

// ---- とけいと つながる せかい (daynight.cpp)
bool hasSky(MapId m);
struct Light { int x, y, r, power; };  // がめんの ざひょう
void drawTod(Screen& s, Tod t, const std::vector<Light>& lights, int x, int y, int w, int h);
void drawFireflies(Screen& s, int camX, int camY, uint32_t t);
struct TodGuest { MapId map; Tod tod; SpeciesId species; int minLevel, maxLevel; };
const std::vector<TodGuest>& todGuests();
std::vector<Encounter> encountersAt(MapId m, Tod t);

// トリガーの ばんごう
enum TriggerId : int { kTriggerNorthGate = 1 };
bool northGateOpen(const GameState& g);
// こみちの うでじまん 3にんに かつと、きたの がけくずれの いわが なくなる
bool rocksCleared(const GameState& g);
Lines northGateLines(GameState& g);

// ぎしき まわりの セリフ
Lines starterChosenLines(SpeciesId mine);
SpeciesId rivalStarterFor(SpeciesId mine);
Lines afterRivalLines(bool won);

// はじめから の スタート位置
constexpr MapId kStartMap = MapId::Home;
constexpr int kStartX = 8;
constexpr int kStartY = 3;
// まけたときに もどる ばしょ (やしろの おばばの まえ)
constexpr MapId kRecoverMap = MapId::Shrine;
constexpr int kRecoverX = 4;
constexpr int kRecoverY = 3;

}  // namespace uri::rpg
