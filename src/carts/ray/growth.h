// そだてる もの: スキルツリー と そうび (なまえ・せつめい・つながり。ききめは stage.cpp)
#pragma once
#include <array>
#include <string>

namespace uri::ray {

// ------------------------------------------------------------ スキルツリー
// 5にんの えだ × 6つ。0=ね  1,2=ひだり・みぎ  3,4=その さき  5=★おうぎ (3 か 4 の どちらかで ひらく)
enum Node {
    Wide, Twin, Quick, Storm, Counter, Overload,          // レイ: パルス
    Reload, Support, Pierce, Drone, Treasure, Burst,      // パウロ: じゅうと サポート
    Flaps, Kick, Ghost, Combo, AirDash, SunBreaker,       // ソル: そらの わざ
    Vigor, Guard, Shield, Phoenix, Impact, Aegis,         // パラス: まもり
    Voice, Step, Duet, Spring, Cover, Rewind,             // エコー: きおく (第2部から)
    kTree
};
constexpr int kBranches = 5;
constexpr int kEchoBranch = 4;
struct NodeInfo { const char* name; const char* desc; int max; int cost; };
inline constexpr const char* kBranchName[kBranches] = {"レイ", "パウロ", "ソル", "パラス", "エコー"};
inline constexpr NodeInfo kTreeInfo[kTree] = {
    {"ワイドパルス", "パルスが ひろく つよく なる", 3, 1},
    {"ツインパルス", "パルスの すぐ あとに もういちど しょうげきはが はしる", 1, 2},
    {"クイックチャージ", "ためパルスが はやく たまる", 2, 1},
    {"ストーム", "パルスで たおすと いなずまが ちかくの てき 2たいへ とびうつる", 1, 3},
    {"カウンター", "はねかえした たまの いりょくが 2ばい。 ENも かいふく", 1, 2},
    {"★オーバーロード", "ためパルスが がめんを つつむ おおきさに なる", 1, 4},

    {"クイックリロード", "じゅうの れんしゃが はやくなる", 3, 1},
    {"パウロの えんご", "パウロが ちかくの てきを じどうで うつ", 2, 1},
    {"つらぬきだん", "じゅうの たまが てきと たてを つらぬいて もう 1たいに あたる", 1, 2},
    {"しゅうりドローン", "10びょうごとに パウロが HPを なおしてくれる", 1, 3},
    {"おたからセンサー", "たねや アイテムを ひきよせる。 たねも ふえる", 2, 1},
    {"★フルバースト", "じゅうを 6かい うつごとに きょだいな ビームが でる", 1, 4},

    {"はばたき", "くうちゅうで はばたける かいすう +1", 3, 1},
    {"りゅうせいキック", "くうちゅうで ↓+A。 きゅうこうかして ちゃくちで しょうげきは", 1, 2},
    {"ゴーストウイング", "はばたいた しゅんかん こうげきを すりぬける", 2, 1},
    {"れんぞくふみつけ", "ちゃくち せずに ふむほど いりょくアップ。 たねも でる", 1, 2},
    {"エアダッシュ", "くうちゅうで ←← か →→。 むてきの たいあたり", 1, 3},
    {"★サンブレイカー", "ダッシュか キックの あと 3びょう たいように なり てきを けちらす", 1, 4},

    {"げんき", "HPの さいだいが +10", 3, 1},
    {"まもり", "うける ダメージが 2 へる", 3, 1},
    {"シールド", "20びょうに 1かい こうげきを ふせぐ", 1, 2},
    {"フェニックス", "ステージで 1かい そのばで たちあがる", 1, 3},
    {"インパクト", "ダメージを うけると まわりを ふきとばす。 むてきも ながい", 1, 2},
    {"★アイギスの たて", "12びょうごとに はる ふるさとの たて。 ふせぐと しょうげきはと じかんていし", 1, 4},

    {"こだまの こえ", "エコーの パルスが つよく なる", 3, 1},
    {"あしばめいじん", "SELECTの あしばが ながもちして ENも へりにくい", 2, 1},
    {"ふたりの じゅう", "エコーも おくれて じゅうを うつ", 1, 2},
    {"こだまの ばね", "あしばを ふむと たかく はねる。 ↓で はねない", 1, 2},
    {"かばう", "エコーに あたった てきの たまが きえる", 1, 2},
    {"★まきもどし", "たおれた とき ステージで 1かい 3びょうまえに もどる", 1, 4},
};
inline int branchOf(int node) { return node / 6; }
// ひらくのに いる スキル (どちらか 1つ)。-1 = いらない
struct Need { int a, b; };
inline Need needOf(int node) {
    const int base = node / 6 * 6;
    switch (node % 6) {
        case 0: return {-1, -1};
        case 1: case 2: return {base, base};
        case 3: return {base + 1, base + 1};
        case 4: return {base + 2, base + 2};
        default: return {base + 3, base + 4};
    }
}

// くみあわせボーナス: 2つとも おぼえると つく
struct PairInfo { int a, b; const char* name; const char* desc; };
enum Pair { BarrierPulse, MeteorPulse, TreasureHunt, Resonance, kPairs };
inline constexpr PairInfo kPairInfo[kPairs] = {
    {Quick, Shield, "バリアパルス", "ためパルスの あと むてき"},
    {Kick, Twin, "メテオパルス", "キックで ためパルスが でる"},
    {Pierce, Treasure, "おたからハンター", "じゅうで たおすと たねが でる"},
    {Storm, Voice, "きょうめい", "エコーの パルスも いなずま"},
};

// ------------------------------------------------------------ そうび
// よこ 1れつ = セット、たて 1れつ = ぶい (0=あたま 1=からだ 2=あし)。ばんごう = セット × 3 + ぶい
enum Gear {
    Goggles, Jacket, Boots,
    StrawHat, NightCape, Sandals,
    BubbleHelm, ScaleCape, SnowShoes,
    RockHelm, HeatCoat, IronShoes,
    FlowerCrown, StarCoat, DaedalusShoes,
    kGear
};
constexpr int kSets = 5, kSlots = 3, kMaxPlus = 3;
struct GearInfo { const char* name; const char* desc; int cost; int world; int stat; };  // stat = きほんの つよさ
inline constexpr const char* kSlotName[kSlots] = {"あたま", "からだ", "あし"};
inline constexpr int kPlusStat[kSlots] = {2, 1, 5};  // きょうか 1だんの のび
inline constexpr const char* kStatName[kSlots] = {"こうげき", "まもり", "HP"};
inline constexpr GearInfo kGearInfo[kGear] = {
    {"ひこうゴーグル", "じゅうの いりょくが 1.2ばい", 40, 0, 2},
    {"ひこうジャケット", "ダメージを うけても のけぞらない", 40, 0, 1},
    {"ひこうブーツ", "はしりと ジャンプが パワーアップ", 60, 1, 4},
    {"むぎわらぼうし", "ひろう たねが 1.5ばい。 ミモザの てづくり", 30, 0, 0},
    {"よるの マント", "くらやみが よく みえる。 ねむらない", 130, 4, 3},
    {"そよかぜサンダル", "A ながおしで ふんわり おりる", 80, 2, 6},
    {"あわの ヘルメット", "スタートと ちゅうけいで あわが まもってくれる", 90, 1, 3},
    {"うろこの マント", "ENの かいふくが 1.6ばい", 100, 1, 2},
    {"ゆきぐつ", "こおりで すべらない。 とげの ダメージ はんぶん", 100, 2, 8},
    {"いわおの かぶと", "ボスへの ダメージが 1.2ばい", 150, 3, 5},
    {"たいねつコート", "ようがんと ひかりの はしらの ダメージ はんぶん", 160, 3, 4},
    {"てつの くつ", "ふみつけ 1.5ばい。 トゲの てきも ふめる", 180, 4, 14},
    {"はなかんむり", "HPが すこしずつ かいふくする", 240, 6, 6},
    {"ほしの コート", "うける ダメージが 4ぶんの 3", 280, 7, 6},
    {"ダイダロスの くつ", "はばたき +1かい。 はしりも はやい", 320, 8, 24},
};
struct SetInfo { const char* name; const char* desc; };
inline constexpr SetInfo kSetInfo[kSets] = {
    {"パイロット", "くうちゅうで こうげき 1.3ばい"},
    {"たびびと", "もらえる XPが 1.3ばい"},
    {"しんかい", "ほしのはの ENが はんぶん"},
    {"ごうか", "たおした てきが ばくはつ"},
    {"ほしわたり", "HPまんたんで こうげき 1.4ばい"},
};
// その ほしで やくにたつ そうび (ちずに でる)
inline constexpr int kGearTip[10] = {Goggles, BubbleHelm, SnowShoes, HeatCoat, NightCape, RockHelm, FlowerCrown, HeatCoat, NightCape, StarCoat};
// まえの セーブの そうび → いまの そうび (-1 = たねで かえす)
inline constexpr int kOldGear[10] = {-1, Jacket, StrawHat, Goggles, Boots, NightCape, -1, FlowerCrown, DaedalusShoes, StarCoat};

// メニューの せつめい
inline std::string pairText(const PairInfo& q, int node) { return std::string("＋") + kTreeInfo[q.a == node ? q.b : q.a].name + " → " + q.name + ": " + q.desc; }
inline std::string setText(int set) { return std::string("3つ そろえると: ") + kSetInfo[set].desc; }

}  // namespace uri::ray
