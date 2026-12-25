// やおよろず: さとの くらし … あるく・はたらく・しゃべる・まもる
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <iterator>

#include "../../core/theme.h"
#include "bond.h"
#include "extras.h"
#include "sato.h"
#include "ui.h"

namespace uri::rpg {
namespace {

enum Act : int { kActNone = 0, kActHammer, kActWater, kActField, kActSing, kActSleep, kActThink, kActCook, kActPlay, kActSweep, kActChat, kActLight, kActRain, kActAngry, kActFallen, kActGone };
enum Kind : int { kWeed = 0, kTimber, kRock, kBigTree, kTrunk2, kLamp, kBoard, kStake, kUme, kBush, kShine, kSoil, kTinyHouse, kHokora, kPrints, kStash, kBroken, kBoar, kGuest, kFlower, kMark };
enum Code : int {
    kCodeFire = 1, kCodeRest, kCodeInvited, kCodeHut, kCodeWelcome, kCodeSuspect, kCodeSorry, kCodeStorm, kCodeStormEnd, kCodeLampWho,
    kCodeFestEnd, kCodeQuarrel, kCodeFever, kCodeDish, kCodeFlower, kCodeHide, kCodeBoar, kCodeBath, kCodeBoarBack, kCodeRestYes,
};

constexpr SatoPos kWeeds[24] = {{13, 3}, {15, 3}, {13, 4}, {14, 4}, {15, 4}, {14, 5}, {12, 7}, {16, 7}, {18, 13}, {20, 12}, {11, 13}, {13, 9},
                                {16, 11}, {13, 17}, {16, 18}, {10, 20}, {22, 20}, {12, 22}, {17, 24}, {9, 25}, {23, 14}, {25, 7}, {9, 14}, {8, 11}};
constexpr SatoPos kJunk[14] = {{18, 7}, {21, 7}, {12, 11}, {8, 14}, {20, 14}, {24, 14}, {17, 22}, {11, 20},   // き
                               {10, 7}, {24, 11}, {8, 18}, {12, 25}, {24, 20}, {18, 25}};                       // いし
constexpr SatoPos kBushes[8] = {{8, 21}, {24, 23}, {12, 3}, {24, 5}, {8, 9}, {25, 21}, {3, 25}, {13, 21}};
constexpr SatoPos kUmes[3] = {{3, 8}, {7, 10}, {4, 13}};
constexpr SatoPos kSoils[8] = {{13, 8}, {16, 8}, {13, 10}, {16, 10}, {13, 16}, {16, 16}, {13, 18}, {16, 20}};
constexpr SatoPos kRelicPos[6] = {{9, 22}, {23, 24}, {11, 6}, {17, 7}, {8, 16}, {18, 20}};
constexpr SatoPos kPrintPos[5] = {{17, 14}, {16, 17}, {17, 20}, {18, 21}, {19, 21}};
constexpr SatoPos kStashPos{20, 21}, kBoarPos{8, 17}, kGuestPos{18, 13}, kTinyPos{16, 3};
constexpr SatoPos kFallen{23, 13}, kLeaving{25, 13};

int dx(Dir d) { return d == Dir::Left ? -1 : d == Dir::Right ? 1 : 0; }
int dy(Dir d) { return d == Dir::Up ? -1 : d == Dir::Down ? 1 : 0; }
Dir face(int ax, int ay, int bx, int by) {
    if (std::abs(bx - ax) >= std::abs(by - ay)) return bx < ax ? Dir::Left : Dir::Right;
    return by < ay ? Dir::Up : Dir::Down;
}
std::string mateName(const GameState& g, int i) {
    return i >= 0 && i < static_cast<int>(g.sato.mates.size()) ? std::string(g.sato.mates[static_cast<size_t>(i)].c.name()) : std::string("ちびがみ");
}
int hiddenBush(const GameState& g, int k) { return (g.sato.day * 3 + k * 3) % 8; }
bool present(const GameState& g, int who) {
    const SatoState& s = g.sato;
    switch (who) {
        case kKoyomi: return s.main < kSatoMissing || s.main >= kSatoFest;
        case kShige: return s.main >= kSatoHut;
        case kNae: case kMame: return s.main >= kSatoWater;
        case kKurobe: return s.main >= kSatoKurobe;
        case kFumi: return (s.main >= kSatoWarm && s.main < kSatoDone) || (s.main == kSatoDone && s.day % 3 == 0 && (g.tod == Tod::Day || g.tod == Tod::Morning));
        default: return false;
    }
}
Look lookOf(int who) {
    static const Look l[] = {Look::Koyomi, Look::Shige, Look::Nae, Look::Mame, Look::Kurobe, Look::Obaba};
    return l[who];
}
bool hiding(const GameState& g, bool person, int id) {
    const SatoState& s = g.sato;
    if (s.ev == kEvLostChild) return !person && id == s.evA;
    if (s.ev == kEvHide && (s.evStep & 1)) return person ? id == kMame && !(s.evStep & 2) : (id == s.evA && !(s.evStep & 4)) || (id == s.evB && !(s.evStep & 8));
    return false;
}
bool umeWet(const GameState& g, int x, int y) {
    const uint64_t wet = satoWet(g);
    const int cx = x - kDigX, cy = y - kDigY;
    for (const auto& [a, b] : {SatoPos{1, 0}, SatoPos{-1, 0}, SatoPos{0, 1}, SatoPos{0, -1}})
        if (cx + a >= 0 && cx + a < kDigW && cy + b >= 0 && cy + b < kDigH && (wet >> ((cy + b) * kDigW + cx + a) & 1)) return true;
    return false;
}
int boars(const GameState& g) {
    int n = 0;
    for (const auto& m : g.party) n += m.species == SpeciesId::Inoshin;
    for (const auto& m : g.box) n += m.species == SpeciesId::Inoshin;
    return n;
}
struct Guest { const char* name; const char* a; const char* b; };
const Guest kGuests[9] = {
    {"ミズキ", "ここの みずは いい おとが する。だれかが ていねいに ほった みぞだね。", "みずの やしろの みんなにも {S}の ことを はなして おくよ。"},
    {"ホムラ", "ほこらの ひを みた。ちいさいが いい ひだ。みんなで まもっている ひは つよい。", "かまどが いるなら いつでも よべ。{S}の かまどなら ただで つくる！"},
    {"ライゾウ", "おどろいたぞ！ とおくから わらいごえが どどんと きこえてな。それを たどって きた！", "まつりの ときは たいこを たたかせてくれ。{S}に あう おとを かんがえて おく。"},
    {"カナエ", "この とびらの かなぐ… まえの ひとが つくった ものね。40ねん たっても さびて いない。", "のこった ものを すてずに つかう。{S}の そういう ところが すきよ。"},
    {"ソラマル", "そらから みると ここだけ ぽつんと あかるいんじゃ。よるに とぶ ものは みんな たすかっとる。", "かぜも よく とおる。{S}は いい さとに なるぞ。"},
    {"シズリ", "…あたたかい ところは にがて。でも {S}は だいじょうぶだった。", "みんなが すこしずつ ばしょを あけて くれたから。…また きても いい？"},
    {"ヨイ", "つきの ひかりが とどくのに だれも いない さとだと おもって いた。まえに きた ときは。", "こんやは つきも うれしそうだ。{S}の よるは きれいだね。"},
    {"アサヒ", "あさひが いちばんに さす ところに ほこらが ある。むかしの ひとは ちゃんと しって いたのね。", "あの こ… コヨミさん。ふしぎな ひとね。とても ふるい ひかりの においが する。"},
    {"たびの あきんど", "この みちは もう 40ねん ちずから きえて いたんだよ。わしが かきたして おいた。", "『{S}』ってね。 ほら、ちゃんと なまえが のった！"},
};
Look guestLook(int i) {
    static const int who[] = {kTrainerMizuki, kTrainerHomura, kTrainerRaizou, kTrainerKanae, kTrainerSoramaru, kTrainerShizuri, kTrainerYoi, kTrainerAsahi};
    if (i < 0 || i >= 8) return Look::Merchant;
    for (int m = 0; m < static_cast<int>(MapId::Count); ++m)
        for (const auto& n : mapDef(static_cast<MapId>(m)).npcs)
            if (n.trainer == who[i]) return n.look;
    return Look::Miko;
}
struct Relic { const char* name; const char* look; const char* tale; };
const Relic kRelics[6] = {
    {"かけた ちゃわん", "ふちの かけた ちゃわん。うらに ちいさく『トメ』と ほって ある。", "トメさんは おちゃが すきで、とおりがかりの ひとを みんな よびとめて しまうの。だから この みちは いつも にぎやかだった。"},
    {"たけとんぼ", "つちの なかで ねむって いた たけとんぼ。まだ とびそうだ。", "これは… ふふ。おおくすの てっぺんまで とばした こが いたの。おりて こなくて わんわん ないて。いまごろ おちて きたんだね。"},
    {"さびた すず", "ふると かすかに ちりんと なった。", "うしの すずだよ。ゆうがたに なると この おとが かえって きて、みんな ごはんの したくを はじめたの。"},
    {"ふるい ものさし", "めもりの よこに ひとの なまえが ならんで いる。", "こどもたちの せの たかさ。いちばん うえは… フミ。そう、あの こが いちばん のっぽだった。"},
    {"いしの うす", "ずっしり おもい うすの かたわれ。", "ちびがみと ひとが いっしょに まわして いたの。だれが いちばん ながく まわせるか、まいとし しょうぶ して いた。"},
    {"かみの ひなにんぎょう", "いろの ぬけた ちいさな ひなにんぎょう。ふたつ、てを つないで いる。", "…これ、わたしが つくったの。もう ひとつは フミが つくった。ずっと さがして いたんだ。みつけて くれて ありがとう。"},
};
}  // namespace

SatoProbe& satoProbe() {
    static SatoProbe p;
    return p;
}
const char* satoRelicName(int i) { return kRelics[i].name; }

bool satoRain(const GameState& g) {
    const SatoState& s = g.sato;
    if (s.main < kSatoBuild || s.main == kSatoMissing || s.main == kSatoFest || s.main == kSatoKurobe) return false;
    return (static_cast<uint32_t>(s.day) * 2654435761u >> 16) % 7 == 0;
}

uint32_t SatoLife::rnd() {
    rng_ ^= rng_ << 13;
    rng_ ^= rng_ >> 17;
    rng_ ^= rng_ << 5;
    return rng_;
}

std::vector<BuildingDef> SatoLife::buildings(const GameState& g) const {
    std::vector<BuildingDef> v = {{19, 2, 5, 4, BuildingStyle::Farm, 2, MapId::Count, 0, 0}};
    if (g.sato.main > kSatoWaitWater) v.push_back({2, 20, 5, 4, BuildingStyle::Farm, 2, MapId::Count, 0, 0});
    for (int i = 0; i < kSatoPlots; ++i)
        if (g.sato.plot[i] > 0 && g.sato.plot[i] < kSatoWork)
            v.push_back({kSatoPlotPos[i].x, kSatoPlotPos[i].y, 4, 4, g.sato.plot[i] == kHouseStore ? BuildingStyle::Farm : BuildingStyle::House, 1, MapId::Count, 0, 0});
    return v;
}

// ---------------------------------------------------------------- おきもの
std::vector<SatoLife::Thing> SatoLife::things(const GameState& g) const {
    const SatoState& s = g.sato;
    std::vector<Thing> v;
    v.push_back({kSatoHokora.x, kSatoHokora.y, kHokora, 0, true});
    v.push_back({kSatoTree.x, kSatoTree.y, kBigTree, 0, true});
    v.push_back({kSatoTree.x + 1, kSatoTree.y, kTrunk2, 0, true});
    v.push_back({kSatoLamp.x, kSatoLamp.y, kLamp, 0, true});
    if (s.main > kSatoName) v.push_back({kSatoBoard.x, kSatoBoard.y, kBoard, 0, true});
    for (int i = 0; i < 24; ++i)
        if (!(s.weeds >> i & 1)) v.push_back({kWeeds[i].x, kWeeds[i].y, kWeed, i, true});
    for (int i = 0; i < 14; ++i)
        if (!(s.junk >> i & 1)) v.push_back({kJunk[i].x, kJunk[i].y, i < 8 ? kTimber : kRock, i, true});
    for (int i = 0; i < 8; ++i) v.push_back({kBushes[i].x, kBushes[i].y, kBush, i, true});
    for (int i = 0; i < 3; ++i) v.push_back({kUmes[i].x, kUmes[i].y, kUme, i, true});
    if (s.main >= kSatoBuild)
        for (int i = 0; i < kSatoPlots; ++i)
            if (s.plot[i] == 0) v.push_back({kSatoPlotPos[i].x + 1, kSatoPlotPos[i].y + 2, kStake, i, true});
    if (s.main >= kSatoLive2) v.push_back({kTinyPos.x, kTinyPos.y, kTinyHouse, 0, true});
    if (s.main == kSatoLost && (s.sub & 8) && !s.has(kMemoStash)) {
        for (int i = 0; i < 5; ++i) v.push_back({kPrintPos[i].x, kPrintPos[i].y, kPrints, i, false});
        v.push_back({kStashPos.x, kStashPos.y, kStash, 0, true});
    }
    if (s.ev == kEvRelic) {
        int k = 0;
        while (k < 5 && (s.relics >> k & 1)) ++k;
        v.push_back({kRelicPos[k].x, kRelicPos[k].y, kShine, k, true});
    }
    if (s.ev == kEvFlowers && s.evStep) {
        for (int i = 0; i < 8; ++i) v.push_back({kSoils[i].x, kSoils[i].y, (s.evStep >> (i + 1) & 1) ? kFlower : kSoil, i, !(s.evStep >> (i + 1) & 1)});
    } else if (s.has(kMemoYellow) || s.has(kMemoRed)) {
        for (int i = 0; i < 8; ++i) v.push_back({kSoils[i].x, kSoils[i].y, kFlower, i, false});
    }
    if (s.ev == kEvBoar) v.push_back({kBoarPos.x, kBoarPos.y, kBoar, 0, true});
    if (s.ev == kEvGuest) v.push_back({kGuestPos.x, kGuestPos.y, kGuest, s.evB, true});
    if (storm_ <= 0)
        for (int i = 0; i < 6; ++i)
            if (s.broken >> i & 1) v.push_back({kStormPos[i].x, kStormPos[i].y, kBroken, i, false});
    if (storm_ > 0)
        for (int i = 0; i < 6; ++i)
            if (stormHit_[i] < kStormNeed) v.push_back({kStormPos[i].x, kStormPos[i].y, kMark, i, false});
    return v;
}

bool SatoLife::pass(const GameState& g, int x, int y) const {
    if (x < 2 || y < 2 || x >= kSatoW - 1 || y >= kSatoH - 2) return false;
    if (tileSolid(satoTile(g, x, y))) return false;
    for (const auto& b : buildings(g))
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return false;
    for (int i = 0; i < kSatoPlots; ++i)  // こうじちゅう
        if (g.sato.plot[i] >= kSatoWork && x >= kSatoPlotPos[i].x && x < kSatoPlotPos[i].x + 4 && y >= kSatoPlotPos[i].y && y < kSatoPlotPos[i].y + 4) return false;
    for (const auto& t : things(g))
        if (t.solid && t.x == x && t.y == y) return false;
    return true;
}

bool SatoLife::solid(const GameState& g, int x, int y, bool player) const {
    if (!on_) return false;
    if (x < 0 || x >= kSatoW) return false;
    if (x == kSatoW - 1 && y == 13) return false;
    if (!pass(g, x, y)) return true;
    if (!player || (pushT_ > 0 && !storming())) return false;
    if (storming()) return false;  // あらしの ときは すりぬけて はしれる
    for (const auto& f : folk_)
        if (!f.hidden && f.x == x && f.y == y) return true;
    return false;
}

std::vector<SatoPos> SatoLife::route(const GameState& g, SatoPos a, SatoPos b) const {
    std::array<char, kSatoW * kSatoH> ok{};
    for (int y = 0; y < kSatoH; ++y)
        for (int x = 0; x < kSatoW; ++x) ok[static_cast<size_t>(y * kSatoW + x)] = 1;
    // pass を なんども よぶと おそいので、いちど だけ しらべる
    for (int y = 0; y < kSatoH; ++y)
        for (int x = 0; x < kSatoW; ++x)
            if (x < 2 || y < 2 || x >= kSatoW - 1 || y >= kSatoH - 2 || tileSolid(satoTile(g, x, y))) ok[static_cast<size_t>(y * kSatoW + x)] = 0;
    auto shut = [&](int x0, int y0, int w, int h) {
        for (int y = y0; y < y0 + h; ++y)
            for (int x = x0; x < x0 + w; ++x) ok[static_cast<size_t>(y * kSatoW + x)] = 0;
    };
    for (const auto& d : buildings(g)) shut(d.x, d.y, d.w, d.h);
    for (int i = 0; i < kSatoPlots; ++i)
        if (g.sato.plot[i] >= kSatoWork) shut(kSatoPlotPos[i].x, kSatoPlotPos[i].y, 4, 4);
    for (const auto& t : things(g))
        if (t.solid) shut(t.x, t.y, 1, 1);
    std::array<int, kSatoW * kSatoH> from{};
    from.fill(-1);
    const int s = a.y * kSatoW + a.x, e = b.y * kSatoW + b.x;
    std::deque<int> q = {s};
    from[static_cast<size_t>(s)] = s;
    while (!q.empty()) {
        const int c = q.front();
        q.pop_front();
        if (c == e) break;
        for (const auto& [ax, ay] : {SatoPos{0, 1}, SatoPos{0, -1}, SatoPos{1, 0}, SatoPos{-1, 0}}) {
            const int x = c % kSatoW + ax, y = c / kSatoW + ay;
            if (x < 0 || y < 0 || x >= kSatoW || y >= kSatoH) continue;
            const int n = y * kSatoW + x;
            if (from[static_cast<size_t>(n)] >= 0 || !ok[static_cast<size_t>(n)]) continue;
            from[static_cast<size_t>(n)] = c;
            q.push_back(n);
        }
    }
    std::vector<SatoPos> v;
    if (from[static_cast<size_t>(e)] < 0) return v;
    for (int c = e; c != s; c = from[static_cast<size_t>(c)]) v.push_back({c % kSatoW, c / kSatoW});
    std::reverse(v.begin(), v.end());
    return v;
}

// ---------------------------------------------------------------- くらしの よてい
namespace {
struct Spot { int x, y; Dir d; int act; };

void houseSpot(const GameState& g, std::vector<Spot>& v, int kind, int act) {
    for (int i = 0; i < kSatoPlots; ++i)
        if (g.sato.plot[i] == kind) {
            v.push_back({kSatoPlotPos[i].x + 1, kSatoPlotPos[i].y + 4, Dir::Up, act});
            v.push_back({kSatoPlotPos[i].x + 2, kSatoPlotPos[i].y + 4, Dir::Down, act});
        }
}

// その じかんに いきそうな ところ。はじめの ものほど すき
// ようじの ある ひとは よる おそくても そとに いる (よるしか あそべない ひとも すすめるように)
bool needed(const SatoState& s, int id) {
    if (s.main == kSatoLost || (s.main >= kSatoMissing && s.main <= kSatoFest) || s.main == kSatoStorm) return true;
    if (id == kShige) return s.main == kSatoHut || s.main == kSatoBuild;
    if (id == kNae) return s.main == kSatoWater || s.ev == kEvFever || s.ev == kEvDish;
    if (id == kMame) return s.main == kSatoWater || s.ev == kEvFlowers || s.ev == kEvHide;
    return false;
}

std::vector<Spot> wants(const GameState& g, bool person, int id, Tod t) {
    const SatoState& s = g.sato;
    std::vector<Spot> v;
    const bool rain = satoRain(g);
    auto plaza = [&](int act) {
        for (const Spot& p : {Spot{15, 14, Dir::Right, act}, Spot{17, 14, Dir::Left, act}, Spot{16, 13, Dir::Down, act}, Spot{16, 15, Dir::Up, act}, Spot{15, 15, Dir::Right, act}, Spot{12, 13, Dir::Right, act}}) v.push_back(p);
    };
    auto tree = [&](int act) {
        for (const Spot& p : {Spot{19, 23, Dir::Right, act}, Spot{22, 23, Dir::Left, act}, Spot{20, 23, Dir::Down, act}, Spot{21, 23, Dir::Down, act}}) v.push_back(p);
    };
    auto field = [&](int act) {
        for (const Spot& p : {Spot{8, 15, Dir::Left, act}, Spot{4, 19, Dir::Up, act}, Spot{7, 19, Dir::Up, act}, Spot{6, 14, Dir::Down, act}, Spot{3, 14, Dir::Down, act}}) v.push_back(p);
    };
    auto eaves = [&] {
        for (const Spot& p : {Spot{20, 6, Dir::Down, kActRain}, Spot{22, 6, Dir::Down, kActRain}, Spot{23, 6, Dir::Down, kActRain}, Spot{20, 23, Dir::Down, kActRain}, Spot{21, 23, Dir::Down, kActRain}}) v.push_back(p);
        if (s.main > kSatoWaitWater) v.push_back({3, 24, Dir::Down, kActRain}), v.push_back({6, 24, Dir::Down, kActRain});
        for (int k = 1; k < kHouseCount; ++k) houseSpot(g, v, k, kActRain);
    };
    if (person) {
        if (t == Tod::Night && id != kKoyomi && id != kFumi && id != kKurobe && s.main > kSatoWaitWater && needed(s, id)) {
            if (id == kShige) return {{20, 6, Dir::Down, kActLight}};
            if (id == kNae) return {{17, 14, Dir::Left, kActLight}};
            if (s.ev != kEvFever) return {{15, 14, Dir::Right, kActLight}};
        }
        switch (id) {
            case kKoyomi:
                if (s.main < kSatoFire) return {{16, 5, Dir::Left, kActThink}};
                if (t == Tod::Night || s.main < kSatoWaitShige) return {{14, 4, Dir::Down, kActLight}};
                if (rain) return {{15, 4, Dir::Down, kActRain}, {13, 4, Dir::Down, kActRain}};
                if (t == Tod::Morning) return {{15, 4, Dir::Left, kActSweep}, {13, 4, Dir::Right, kActSweep}, {14, 6, Dir::Down, kActSing}};
                if (t == Tod::Evening) { plaza(kActSing); return v; }
                v = {{14, 4, Dir::Down, kActSing}, {13, 12, Dir::Down, kActThink}, {8, 13, Dir::Left, kActThink}};
                tree(kActSing);
                return v;
            case kShige:
                if (t == Tod::Night && needed(s, id)) return {{20, 6, Dir::Down, kActLight}};
                if (t == Tod::Night) return {{21, 6, Dir::Up, kActGone}};
                if (rain) { eaves(); return v; }
                for (int i = 0; i < kSatoPlots; ++i)
                    if (s.plot[i] >= kSatoWork) return {{kSatoPlotPos[i].x + 1, kSatoPlotPos[i].y + 4, Dir::Up, kActHammer}, {kSatoPlotPos[i].x + 3, kSatoPlotPos[i].y + 4, Dir::Up, kActHammer}};
                if (t == Tod::Evening) { houseSpot(g, v, kHouseTea, kActSing); plaza(kActThink); return v; }
                v = {{20, 6, Dir::Up, kActHammer}, {22, 6, Dir::Up, kActHammer}, {23, 7, Dir::Down, kActThink}};
                for (int k = 1; k < kHouseCount; ++k) houseSpot(g, v, k, kActHammer);
                return v;
            case kNae:
                if (s.main <= kSatoWaitWater) return {{8, 14, Dir::Left, kActThink}, {8, 13, Dir::Left, kActThink}};
                if (t == Tod::Night) return {{4, 24, Dir::Up, kActGone}};
                if (rain) { eaves(); return v; }
                if (t == Tod::Evening) { v = {{5, 24, Dir::Down, kActCook}, {3, 24, Dir::Down, kActCook}}; houseSpot(g, v, kHouseTea, kActCook); return v; }
                field(kActField);
                houseSpot(g, v, kHouseTea, kActCook);
                houseSpot(g, v, kHouseMedicine, kActField);
                return v;
            case kMame:
                if (s.main <= kSatoWaitWater) return {{9, 13, Dir::Left, kActPlay}, {10, 13, Dir::Left, kActPlay}};
                if (t == Tod::Night || s.ev == kEvFever) return {{4, 24, Dir::Up, kActGone}};
                if (rain) { eaves(); return v; }
                if (t == Tod::Evening) { plaza(kActPlay); return v; }
                houseSpot(g, v, kHouseSchool, kActThink);
                tree(kActPlay);
                v.push_back({12, 13, Dir::Right, kActPlay});
                v.push_back({9, 24, Dir::Right, kActPlay});
                v.push_back({18, 13, Dir::Left, kActPlay});
                return v;
            case kKurobe:
                if (s.main == kSatoKurobe) return {{kFallen.x, kFallen.y, Dir::Down, kActFallen}};
                if (s.main == kSatoLost && s.has(kMemoAccused)) return {{kLeaving.x, kLeaving.y, Dir::Right, kActThink}};
                if (t == Tod::Night) return {{24, 13, Dir::Right, kActLight}, {8, 19, Dir::Left, kActLight}, {15, 9, Dir::Down, kActLight}, {15, 22, Dir::Down, kActLight}};
                if (rain) { eaves(); return v; }
                if (t == Tod::Evening && s.main < kSatoLive2) return {{25, 19, Dir::Right, kActThink}};
                if (t == Tod::Evening) { v = {{24, 7, Dir::Down, kActCook}}; plaza(kActCook); return v; }
                houseSpot(g, v, kHouseSmith, kActHammer);
                v.push_back({24, 7, Dir::Up, kActHammer});
                v.push_back({25, 19, Dir::Left, kActSweep});
                v.push_back({10, 24, Dir::Right, kActSweep});
                return v;
            default:
                if (s.main < kSatoDone) return {{15, 4, Dir::Left, kActThink}};
                return {{15, 4, Dir::Left, kActSing}, {13, 4, Dir::Right, kActSing}};
        }
    }
    const Chibi& c = s.mates[static_cast<size_t>(id)].c;
    const Type ty = c.def().type;
    const bool owl = ty == Type::Night || ty == Type::Spirit;  // よるの こは ひるに ねる
    if ((t == Tod::Night && !owl) || (t == Tod::Day && ty == Type::Night)) {
        for (const Spot& p : {Spot{12, 4, Dir::Down, kActSleep}, Spot{16, 4, Dir::Down, kActSleep}, Spot{12, 5, Dir::Down, kActSleep}, Spot{17, 5, Dir::Down, kActSleep}, Spot{19, 24, Dir::Down, kActSleep}, Spot{20, 24, Dir::Down, kActSleep}, Spot{21, 24, Dir::Down, kActSleep}, Spot{22, 24, Dir::Down, kActSleep}}) v.push_back(p);
        std::rotate(v.begin(), v.begin() + id % 8, v.end());
        v.resize(1);
        return v;
    }
    if (rain && ty != Type::Water) { eaves(); return v; }
    if (t == Tod::Evening && id % 2 == s.day % 2) { plaza(kActSing); return v; }
    switch (ty) {
        case Type::Fire: v = {{14, 5, Dir::Up, kActLight}, {15, 5, Dir::Up, kActLight}}; houseSpot(g, v, kHouseBath, kActLight); houseSpot(g, v, kHouseSmith, kActLight); break;
        case Type::Water: v = {{6, 4, Dir::Left, kActWater}, {5, 5, Dir::Up, kActWater}}; field(kActWater); houseSpot(g, v, kHouseBath, kActWater); break;
        case Type::Grass: v = {{2, 8, Dir::Right, kActField}, {7, 9, Dir::Down, kActField}}; tree(kActSing); houseSpot(g, v, kHouseMedicine, kActField); break;
        case Type::Wind: v = {{24, 13, Dir::Left, kActPlay}, {15, 21, Dir::Up, kActPlay}, {9, 12, Dir::Right, kActPlay}, {15, 7, Dir::Down, kActPlay}}; break;
        case Type::Earth: field(kActField); v.push_back({9, 19, Dir::Down, kActField}); break;
        case Type::Thunder: v = {{24, 12, Dir::Right, kActThink}, {17, 14, Dir::Left, kActLight}, {15, 9, Dir::Up, kActPlay}}; break;
        case Type::Snow: houseSpot(g, v, kHouseStore, kActSweep); v.push_back({6, 5, Dir::Up, kActPlay}); v.push_back({23, 7, Dir::Down, kActSing}); break;
        case Type::Metal: houseSpot(g, v, kHouseSmith, kActHammer); v.push_back({23, 6, Dir::Up, kActHammer}); v.push_back({17, 14, Dir::Left, kActSweep}); break;
        case Type::Light: tree(kActSleep); v.push_back({12, 13, Dir::Down, kActSing}); break;
        case Type::Night: case Type::Spirit: v = {{13, 5, Dir::Up, kActLight}, {15, 22, Dir::Down, kActLight}, {24, 12, Dir::Right, kActLight}, {8, 24, Dir::Left, kActThink}}; break;
        default: v = {{12, 12, Dir::Down, kActSweep}, {19, 12, Dir::Down, kActSweep}, {10, 24, Dir::Down, kActSweep}, {20, 6, Dir::Up, kActSweep}}; break;
    }
    if (c.nature == 0 || c.nature == 3) v.push_back({19, 23, Dir::Right, kActSleep});  // まいぺーす・どっしり
    if (c.nature == 7) v.push_back({5, 24, Dir::Up, kActCook});                         // くいしんぼう
    if (c.nature == 6) v.push_back({15, 18, Dir::Down, kActPlay});                      // おてんば
    if (c.nature == 8) v.push_back({12, 24, Dir::Down, kActThink});                     // はずかしがり
    return v;
}
}  // namespace

void SatoLife::plan(const GameState& g, Folk& f) {
    const SatoState& s = g.sato;
    f.partner = -1;
    f.chat = false;
    if (!f.person && s.ev == kEvQuarrel && (f.id == s.evA || f.id == s.evB)) {
        const bool a = f.id == s.evA;
        f.goal = {a ? 14 : 15, 15};
        f.goalDir = a ? Dir::Right : Dir::Left;
        f.act = kActAngry;
    } else if (storm_ > 0) {
        int k = f.person ? f.id : f.id;
        for (int i = 0; i < 6 && stormHit_[k % 6] >= kStormNeed; ++i) ++k;
        k %= 6;
        static const SatoPos stand[6] = {{4, 5}, {15, 14}, {19, 23}, {21, 6}, {4, 24}, {14, 4}};
        f.goal = stand[k];
        f.goalDir = Dir::Up;
        f.act = kActHammer;
    } else {
        // ときどき だれかの ところへ おしゃべりに いく
        const bool busy = f.person && (f.id == kFumi || (f.id == kKurobe && s.main == kSatoLost));
        if (!busy && life(g) != Tod::Night && s.main != kSatoMissing && rnd() % 3 == 0) {
            for (size_t tries = 0; tries < 4 && folk_.size() > 1; ++tries) {
                const size_t o = rnd() % folk_.size();
                Folk& p = folk_[o];
                if (&p == &f || p.hidden || !p.path.empty() || p.remain || p.partner >= 0 || p.act >= kActAngry || p.act == kActSleep || (!f.person && !p.person && s.mates[static_cast<size_t>(f.id)].pal != p.id && rnd() % 2)) continue;
                for (const auto& [ax, ay] : {SatoPos{1, 0}, SatoPos{-1, 0}, SatoPos{0, 1}}) {
                    if (!pass(g, p.x + ax, p.y + ay)) continue;
                    bool taken = false;
                    for (const auto& q : folk_) taken = taken || (&q != &f && !q.hidden && q.goal.x == p.x + ax && q.goal.y == p.y + ay);
                    if (taken) continue;
                    f.goal = {p.x + ax, p.y + ay};
                    f.goalDir = face(f.goal.x, f.goal.y, p.x, p.y);
                    f.act = kActChat;
                    f.partner = static_cast<int>(o);
                    f.path = route(g, {f.x, f.y}, f.goal);
                    return;
                }
            }
        }
        auto v = wants(g, f.person, f.id, life(g));
        for (size_t i = v.size(); i-- > 0;) {  // だれかが いる・ふさがっている ところは さける
            bool bad = !pass(g, v[i].x, v[i].y);
            for (const auto& q : folk_) bad = bad || (&q != &f && !q.hidden && q.goal.x == v[i].x && q.goal.y == v[i].y);
            if (bad) v.erase(v.begin() + static_cast<std::ptrdiff_t>(i));
        }
        if (v.empty()) {
            f.goal = {f.x, f.y};
            f.act = kActThink;
        } else {
            const size_t k = rnd() % 2 ? 0 : rnd() % v.size();
            f.goal = {v[k].x, v[k].y};
            f.goalDir = v[k].d;
            f.act = v[k].act;
        }
    }
    f.path = route(g, {f.x, f.y}, f.goal);
    if (f.path.empty()) f.goal = {f.x, f.y};
}

void SatoLife::populate(const GameState& g, bool walkIn) {
    std::vector<Folk> old;
    old.swap(folk_);
    auto add = [&](bool person, int id) {
        if (hiding(g, person, id)) return;
        for (const auto& o : old)
            if (walkIn && o.person == person && o.id == id) { folk_.push_back(o); folk_.back().partner = -1; folk_.back().chat = false; return; }
        Folk f;
        f.person = person;
        f.id = id;
        f.x = 14;
        f.y = 12;
        folk_.push_back(f);
        Folk& n = folk_.back();
        rnd();
        plan(g, n);
        if (n.act == kActChat) { n.act = kActThink; n.partner = -1; }
        n.x = n.goal.x;
        n.y = n.goal.y;
        n.dir = n.goalDir;
        n.path.clear();
        n.hidden = n.act == kActGone;
        n.actT = 200 + static_cast<int>(rnd() % 700);
    };
    for (int i = 0; i < kSatoPeople; ++i)
        if (present(g, i)) add(true, i);
    for (int i = 0; i < static_cast<int>(g.sato.mates.size()); ++i) add(false, i);
}

void SatoLife::enter(const GameState& g, MapId m, uint32_t seed) {
    on_ = m == MapId::Sato;
    storm_ = fest_ = 0;
    stormEnd_ = festEnd_ = false;
    folk_.clear();
    pushT_ = 0;
    if (!on_) return;
    rng_ = seed | 1u;
    for (int i = 0; i < 4; ++i) rnd();
    key_ = -1;
    populate(g, false);
}

void SatoLife::update(GameState& g, int px, int py, bool free, uint32_t frame) {
    if (!on_) return;
    px_ = px;
    py_ = py;
    if (pushT_ > 0) --pushT_;
    const SatoState& s = g.sato;
    // すがたの かわる ことが おこったら いれなおす
    const int key = s.main * 100000 + s.ev * 4000 + (s.evStep & 15) * 200 + static_cast<int>(s.mates.size()) * 10 + static_cast<int>(life(g)) * 2 + (s.has(kMemoAccused) ? 1 : 0);
    if (key_ >= 0 && key != key_) {
        populate(g, true);
        for (auto& f : folk_) f.actT = std::min(f.actT, static_cast<int>(rnd() % 90));
    }
    key_ = key;
    if (fest_ > 0) {
        if (--fest_ == 0) festEnd_ = true;
        return;
    }
    if (storm_ > 0 && free) {
        --storm_;
        for (const auto& f : folk_)  // みんなも てつだう
            if (!f.hidden && f.path.empty() && !f.remain && f.act == kActHammer && (storm_ + f.id * 37) % 300 == 0)
                for (int i = 0; i < 6; ++i)
                    if (std::abs(f.x - kStormPos[i].x) + std::abs(f.y - kStormPos[i].y) <= 2 && stormHit_[i] < kStormNeed) { ++stormHit_[i]; break; }
        bool all = true;
        for (int h : stormHit_) all = all && h >= kStormNeed;
        if (all || storm_ == 0) {
            storm_ = 0;
            stormEnd_ = true;
        }
    }
    for (size_t i = 0; i < folk_.size(); ++i) {
        Folk& f = folk_[i];
        if (f.remain > 0) {
            f.remain = std::max(0, f.remain - (storm_ > 0 || f.act == kActPlay ? 2 : 1));
            continue;
        }
        if (!f.path.empty()) {
            if (!free) continue;
            const SatoPos n = f.path.front();
            f.dir = face(f.x, f.y, n.x, n.y);
            if ((n.x == px && n.y == py) || !pass(g, n.x, n.y)) {  // まえに しゅじんこうが いる: まつ → みちを かえる
                if (rnd() % 120 == 0) plan(g, f);
                continue;
            }
            f.x = n.x;
            f.y = n.y;
            f.remain = kTile;
            f.parity = !f.parity;
            f.hidden = false;
            f.path.erase(f.path.begin());
            if (f.path.empty()) {
                f.dir = face(f.x - dx(f.dir), f.y - dy(f.dir), f.x, f.y);
                f.actT = 420 + static_cast<int>(rnd() % 900);
            }
            continue;
        }
        if (f.act == kActGone) { f.hidden = true; }
        if (f.partner >= 0 && !f.chat) {  // ついた: あいてが まだ いれば おしゃべり
            Folk& p = folk_[static_cast<size_t>(std::min<size_t>(static_cast<size_t>(f.partner), folk_.size() - 1))];
            if (&p != &f && !p.hidden && !p.remain && p.path.empty() && std::abs(p.x - f.x) + std::abs(p.y - f.y) == 1) {
                f.chat = p.chat = true;
                p.partner = static_cast<int>(i);
                f.dir = face(f.x, f.y, p.x, p.y);
                p.dir = face(p.x, p.y, f.x, f.y);
                f.actT = p.actT = 700 + static_cast<int>(rnd() % 500);
            } else {
                f.partner = -1;
                f.act = kActThink;
                f.actT = 60;
            }
        }
        if (!f.chat && frame % 8 == 0 && f.act != kActFallen && (std::abs(px - f.x) + std::abs(py - f.y) != 1 || f.actT % 300 > 240)) f.dir = f.goalDir;
        if (!free || f.act == kActAngry || f.act == kActFallen || f.act == kActGone) continue;
        if (--f.actT <= 0) {
            if (f.partner >= 0 && f.partner < static_cast<int>(folk_.size())) {
                Folk& p = folk_[static_cast<size_t>(f.partner)];
                p.partner = -1;
                p.chat = false;
                p.actT = std::min(p.actT, 60);
            }
            plan(g, f);
            if (f.path.empty()) f.actT = 300 + static_cast<int>(rnd() % 400);
        }
    }
}

void SatoLife::startStorm(GameState&) {
    storm_ = kStormTime;
    for (int& h : stormHit_) h = 0;
    for (auto& f : folk_) { f.hidden = false; f.actT = 1; f.partner = -1; f.chat = false; f.act = kActHammer; f.path.clear(); }
}
void SatoLife::startFest(const GameState& g) {
    fest_ = kFestTime;
    static const SatoPos ring[14] = {{15, 13}, {17, 13}, {15, 15}, {17, 15}, {16, 12}, {14, 14}, {18, 14}, {16, 16}, {14, 12}, {18, 12}, {13, 15}, {13, 13}, {19, 13}, {12, 12}};
    folk_.clear();
    auto put = [&](bool person, int id) {
        const size_t k = folk_.size();
        if (k >= 14) return;
        Folk f;
        f.person = person;
        f.id = id;
        f.x = f.goal.x = ring[k].x;
        f.y = f.goal.y = ring[k].y;
        f.dir = f.goalDir = face(f.x, f.y, kSatoLamp.x, kSatoLamp.y);
        f.act = kActSing;
        folk_.push_back(f);
    };
    for (int i : {kKoyomi, kFumi, kShige, kNae, kMame, kKurobe}) put(true, i);
    for (int i = 0; i < static_cast<int>(g.sato.mates.size()); ++i) put(false, i);
}

void SatoLife::liveOn(GameState& g) {
    SatoState& s = g.sato;
    s.evLast = s.ev;
    s.ev = kEvNone;
    s.evStep = 0;
    ++s.lived;
}

SatoOut SatoLife::poll(GameState& g) {
    SatoState& s = g.sato;
    SatoOut o;
    if (stormEnd_) {
        stormEnd_ = false;
        s.broken = 0;
        int ok = 0;
        for (int i = 0; i < 6; ++i) {
            if (stormHit_[i] >= kStormNeed) ++ok;
            else s.broken |= 1u << i;
        }
        s.main = kSatoMissing;
        satoNote(g, 16);
        std::vector<std::string> l = {ok == 6 ? "6つ ぜんぶ まもった！ かぜが うなる なか みんなで こやに とびこんだ。" : std::to_string(ok) + "つの ばしょを まもった。もう たって いられない！ みんなで こやに とびこんだ。",
                                      "シゲ「てを つなげ！ だれも はなすなよ！」", "マメ「…コヨミは？ コヨミが いない！」", "そとへ でようと したが、とびらは かぜで びくとも しなかった。"};
        o.lines = satoSay(g, l);
        o.act = SatoOut::Night;
        o.arg = 1;
        return o;
    }
    if (festEnd_) {
        festEnd_ = false;
        s.main = kSatoDone;
        s.sub = 0;
        s.lived = 0;
        satoNote(g, 20);
        o.lines = satoSay(g, {"おばば「…コヨミ。わたしは もう しわくちゃの おばあさんだよ。」", "コヨミ「フミは フミだよ。おどると ひだりあしが さきに でるのも おなじ。」", "おばばは こえを たてて わらった。やしろでは きいた ことの ない、おんなのこみたいな こえだった。",
                              "コヨミ「ねえ {N}。わたし ずっと、さとが もとに もどるのを まって いたの。」", "コヨミ「でも ちがった。ここは もう むかしの さとじゃない。」", "コヨミ「みんなが つくった、あたらしい {S}だ。」", "ー さとづくり だい1ぶ『あかりの きえた さと』 ー", "ほこらの ひは これからも もえつづける。{S}の くらしは まだまだ つづく。"});
        o.sound = SatoOut::Get;
        o.act = SatoOut::Night;
        return o;
    }
    if (s.ev == kEvBoar && s.evStep == 2) return answer(g, kCodeBoarBack, true);  // いのししとの しょうぶの あと
    return o;
}

BattleSetup SatoLife::fight(const GameState& g) const {
    int lv = 10;
    for (const auto& m : g.party) lv = std::max(lv, m.level);
    BattleSetup b;
    b.enemies = {makeChibi(SpeciesId::Inoshin, std::clamp(lv - 2, 10, 70))};
    b.enemies[0].nature = 1;
    return b;
}

// ---------------------------------------------------------------- ことば
namespace {
struct Say { bool ok; const char* t; };
Lines choose(const GameState& g, const std::vector<Say>& v, int n) {
    std::vector<const char*> c;
    for (const auto& s : v)
        if (s.ok) c.push_back(s.t);
    if (c.empty()) return satoSay(g, {"…"});
    std::string t = c[static_cast<size_t>(n) % c.size()];
    std::vector<std::string> pages(1);  // '|' で ページ
    for (char ch : t) {
        if (ch == '|') pages.emplace_back();
        else pages.back() += ch;
    }
    return satoSay(g, pages);
}
int season(const GameState& g) {  // 0 はる 1 なつ 2 あき 3 ふゆ
    int y = 0, m = 1;
    const int z = g.sato.date + 719468, era = z / 146097, doe = z - era * 146097;
    const int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    m = mp < 10 ? mp + 3 : mp - 9;
    (void)y;
    return m >= 3 && m <= 5 ? 0 : m >= 6 && m <= 8 ? 1 : m >= 9 && m <= 11 ? 2 : 3;
}
}  // namespace

// ふだんの ことば: ときと ばしょと、いままでに あった ことで かわる
Lines SatoLife::smallTalk(const GameState& g, int who, int act) {
    const SatoState& s = g.sato;
    const Tod t = life(g);
    const int se = season(g), n = said_[who]++;
    const bool mo = t == Tod::Morning, da = t == Tod::Day, ev = t == Tod::Evening, ni = t == Tod::Night, rain = satoRain(g);
    const bool kuro = s.main > kSatoWaitKurobe, after = s.main >= kSatoFest, ok = s.main == kSatoDone, water = s.main > kSatoWaitWater;
    switch (who) {
        case kKoyomi:
            return choose(g, {
                {rain, "コヨミ「あめの ひは ほこらの やねが とんとん いうの。だれかが たずねて きた みたいで すき。」"},
                {s.main == kSatoWaitShige, "コヨミ「{S}… {S}… ふふ。なんかいも いって みたく なる。」"},
                {mo, "コヨミ「おはよう！ きょうの さいしょの あしあとは {N}だね。」"},
                {da && s.main >= kSatoHut, "コヨミ「みて、くさの した。まえの ひとが ならべた いしが のこってる。みちは ちゃんと おぼえて いるんだ。」"},
                {ev && s.main > kSatoHut, "コヨミ「ゆうがたが いちばん すき。いえの あかりが ひとつずつ つくのを かぞえるの。きょうは " "だれが いちばんかな。」"},
                {ni, "コヨミ「みんな ねちゃった。…ひとりで あかりを みていても、いまは さびしくないよ。」"},
                {!after, "コヨミ「わたし？ わたしは ずっと ここに いるよ。ずーっと。」"},
                {!after && s.main > kSatoHut, "コヨミ「ともだちを まってるの。かならず かえって くるって いったから。…おそいなあ。」"},
                {water && !after, "コヨミ「ナエさんは わたしにも ごはんを よそって くれるの。…おちゃわんが あるって いいね。」"},
                {s.main == kSatoLive2, "コヨミ「わたしの いえ！ とびらが あって、しめると なかが くらくて、あけると みんなが いるの！」"},
                {after, "コヨミ「40ねんって ながいと おもってた。でも フミの かおを みたら、きのうの つづき みたいだった。」"},
                {after, "コヨミ「あかりは ひとりで もえてるんじゃ ないんだね。きえてから わかった。」"},
                {ok, "コヨミ「さいきんね、わすれないように がんばらなくても いいの。みんなが かわりに おぼえて いて くれるから。」"},
                {ok && s.has(kMemoTogether), "コヨミ「まつりの ひは みんなで つけたでしょ。だから この あかりは みんなの においが する。」"},
                {ok && !s.has(kMemoTogether), "コヨミ「フミの ては しわしわで あったかかった。ひを つけた とき、ふたりとも ふるえてたの。」"},
                {se == 0 && water, "コヨミ「うめの つぎは さくら。そのつぎは なんだと おもう？ …タケノコ！」"},
                {se == 1, "コヨミ「なつの よるは ほこらに ほたるが くるの。しずかに してたら あたまに とまるよ。」"},
                {se == 2, "コヨミ「おおくすの したで ねころぶと、はっぱの おちる おとが する。ぱさ、って。」"},
                {se == 3, "コヨミ「いきが しろい！ みて、わたしのも しろい！ …うれしいな。いきてる みたい。」"},
            }, n);
        case kShige:
            return choose(g, {
                {rain, "シゲ「あまおとを きけば やねの できが わかる。…よし、もって ない。」"},
                {act == kActHammer, "シゲ「とん、とん、かん。 …おう、{N}か。てを とめると くぎが すねるんでな。このまま はなすぞ。」"},
                {mo, "シゲ「あさめしの まえに ひとしごと。これが いちばん うまい めしの くいかただ。」"},
                {ev, "シゲ「じぶんの たてた いえに あかりが つく。だいくってのは これが みたくて やってるんだ。」"},
                {s.main <= kSatoWaitBuild, "シゲ「まちじゃ いえは はやく たてろ やすく たてろだ。おれは もう いちど、すむ ひとの かおを みて たてて みたかった。」"},
                {water, "シゲ「マメのやつ、カナヅチの もちかたが いい。…おだてるなよ。すぐ ちょうしに のる。」"},
                {s.houses() >= 3, "シゲ「" "あきちの くいを みると てが うずうず する。つぎは どこに なにを たてる？」"},
                {kuro && s.has(kMemoAccused), "シゲ「クロベの けんじゃ おれも うたがった。だいくが ものを みぬけんとは はずかしい。…{N}、おたがいさまだ。」"},
                {kuro && !s.has(kMemoAccused), "シゲ「クロベは はしらを だまって ささえて くれる。ああいう おとこが いると いえは たおれねえ。」"},
                {s.main >= kSatoLive2, "シゲ「" "あの ちいさな いえな。くぎが まがって すきまだらけだ。…だが おれには あれは たてられん。」"},
                {after, "シゲ「あの あらしで わかった。いえは はしらで たってるんじゃ ない。なかの ひとが ささえてるんだ。」"},
                {ok, "シゲ「つぎの でしが ほしいって？ もう いるだろ。せの ちいさいのが ひとり。」"},
                {se == 3, "シゲ「さむい ひは きが しまって いい おとが する。ほれ、かーんと いったろう。」"},
                {se == 1, "シゲ「なつの やねの うえは てっぱんだ。ひるは ねる。これも だいくの ちえよ。」"},
            }, n);
        case kNae:
            return choose(g, {
                {rain, "ナエ「めぐみの あめだねえ。せんたくものは まあ、もう いっかい あらえば いいさ。」"},
                {act == kActCook, "ナエ「いい においだろ？ {N}も たべて いきな。ひとり ふえるくらい、みずを たせば すむ はなしだよ。」"},
                {act == kActField, "ナエ「いねはね、あしおとを きいて そだつんだ。だから ようが なくても まいにち みに くるのさ。」"},
                {mo, "ナエ「おはよう。" "かおは あらったかい？ …ああ、マメにも おなじ ことを いったところだよ。」"},
                {water, "ナエ「まえの むらは みずが かれてね。ひとりへり、ふたりへり… さいごは うちだけに なった。だから この みずの おとが うれしくて。」"},
                {water && s.rice == 2, "ナエ「なえが ねづいたよ。ほら、まっすぐ たってる。」"},
                {water && s.rice >= 3, "ナエ「" "こがねいろに なって きた。もう すこしで いねかりだ。てつだいは おおい ほうが いいよ！」"},
                {water && s.rice == 1, "ナエ「たうえが おわったばかり。ここからは まつのが しごとさ。」"},
                {kuro, "ナエ「クロベさん、おかわりを いわないんだよ。だから だまって よそって やるの。ぜんぶ たべるんだから。」"},
                {s.has(kMemoFever), "ナエ「あの ときの やくそう、ほんとうに たすかった。あの こったら もう わすれて かけまわってるけどね。」"},
                {s.has(kMemoFed), "ナエ「うりぼの おやこ、あれから はたけの すみしか たべないの。やくそくを まもってるんだよ。」"},
                {s.has(kMemoChased), "ナエ「いのししは こなく なった。…すこし だけ しんぱいだねえ。おなかを すかせて いないと いいけど。」"},
                {s.main == kSatoLive2, "ナエ「コヨミちゃん、ごはんを よそっても ちっとも へらないの。でも『おいしい』って いうんだよ。…まあ、いいさ。」"},
                {after, "ナエ「コヨミちゃんが なにものでも、おちゃわんは ひとつ。それだけの ことだよ。」"},
                {s.has(kMemoSweet) || s.has(kMemoPickle), "ナエ「めいぶつが ひょうばんでね。たびの ひとが わざわざ よって くれるように なった。」"},
                {se == 0, "ナエ「はるは いそがしいよ。ねむいし いそがしいし はなは さくし。」"},
                {se == 2, "ナエ「あきは たべものが おいしくて こまるねえ。…ちっとも こまって ないけど。」"},
                {se == 3, "ナエ「ふゆは つけものと はなしを ねかせる きせつ。いい あじに なるよ。」"},
            }, n);
        case kMame:
            return choose(g, {
                {rain, "マメ「あまやどり きょうそう！ …ぬれたほうが かち！」"},
                {act == kActPlay && !ni, "マメ「いま しろの てき！ じめんに おちたら だめなの！」"},
                {s.built(kHouseSchool), "マメ「まなびやで じを ならった！『マ』と『メ』だけ かける！ もう なまえは ばっちり！」"},
                {!s.built(kHouseSchool) && water, "マメ「じぶんの なまえ、かけるように なりたいな。シゲじいの かんばん、かっこいいんだもん。」"},
                {mo, "マメ「きょうは なにして あそぶ？ あさごはんの まえから かんがえてたの！」"},
                {ev, "マメ「あと 1かい！ あと 1かい だけ！ …かあちゃんには ないしょ！」"},
                {water, "マメ「とうちゃんは とおくの まちで はたらいてるの。ここが いい さとに なったら よぶんだ！ だから はやく いい さとに するの！」"},
                {kuro, "マメ「クロベの かたぐるま、すっごく たかいんだよ！ とりの すが みえた！」"},
                {kuro && s.has(kMemoAccused), "マメ「クロベ、あの とき ないてたよ。めに ゴミが はいったんだって。…ほんとかなあ。」"},
                {s.has(kMemoFever), "マメ「ねつの とき、ゆめに コヨミが でてきて ずっと てを にぎっててくれたの。おきたら ちょっと あったかかった。」"},
                {s.has(kMemoHidePro), "マメ「{N}は かくれんぼの おにが うまいよね。あたまが みえてたって？ うそだあ！」"},
                {s.main == kSatoLive2, "マメ「コヨミって かくれんぼで ぜったい みつからないの。すーって いなくなるんだもん。」"},
                {after, "マメ「コヨミが ひとじゃなくても ともだちだもん。だって じゃんけん よわいし！」"},
                {ok, "マメ「とうちゃんに てがみ かいた！『はやく きて。マメ』って！ …つぎの なつに くるって！」"},
                {se == 1, "マメ「カブトムシの いる き しってる！ …おしえて ほしい？ ほしい？」"},
                {se == 3, "マメ「ゆきが ふったら かまくら つくる！ ちびがみも はいれる おっきいの！」"},
            }, n);
        case kKurobe:
            return choose(g, {
                {s.main == kSatoWaitKurobe, "クロベ「…めしの においで めが さめた。いつ ぶりだろうな。」"},
                {rain, "クロベ「あめは すきだ。だれも そとに でない。だれとも めが あわない。…いまは すこし ちがうが。」"},
                {act == kActHammer, "クロベ「まきわりは いい。おとが して、かずが ふえる。わるい ことは なにも おきない。」"},
                {ni, "クロベ「よまわりだ。…ねむれないだけだと おもうなら、そう おもって おけ。」"},
                {kuro && s.main < kSatoStorm, "クロベ「くろい はおりを ぬいだら、ただの ひとに なれると おもった。なまえは ついて くるもんだな。」"},
                {kuro && s.has(kMemoWelcome), "クロベ「『いて いい』と いわれた。あの ひとことを、おれは まいばん おもいだす。」"},
                {kuro && s.has(kMemoAccused), "クロベ「うたがわれるのは なれている。…あやまられたのは はじめてだった。」"},
                {kuro && !s.has(kMemoAccused), "クロベ「まっさきに おれを うたがうと おもった。…おまえは へんな やつだ。」"},
                {s.main >= kSatoLive2, "クロベ「マメに じを おしえろと いわれた。おれの じは きたないぞ。…おなじ じに なって しまった。」"},
                {after, "クロベ「あらしの よる、てを つなげと いわれた。みぎが シゲ、ひだりが マメ。はなしたら いけないと おもった。」"},
                {ok, "クロベ「ここの なまえを きかれたら『{S}の クロベ』と こたえる。…わるくない。」"},
                {ev && s.main < kSatoLive2, "クロベ「むこうで わらいごえが する。…いや、ここで いい。ここからでも きこえる。」"},
            }, n);
        default:
            if (s.main < kSatoRelight) return satoSay(g, {"おばば「みんなの あかりを あつめて おくれ。わたしは ここで コヨミに はなしかけて いるよ。」"});
            return choose(g, {
                {true, "おばば「やしろは いいのかって？ きょうは るすばんを たのんで きた。ミナモは しっかりもの だからね。」"},
                {true, "おばば「コヨミと わたしが ならぶと、まごと ばあさまに みえるだろう？ ほんとうは おないどし なんだよ。」"},
                {true, "おばば「40ねん かかって しまった。けれど おそすぎる ということは なかった。{N}、おまえの おかげだ。」"},
                {rain, "おばば「あめだねえ。こどもの ころは この きの したで、ふたりで やむのを まったものだ。」"},
            }, n);
    }
}

// たちばなし (となりで きいて しまう)
Lines SatoLife::chatter(const GameState& g, const Folk& a, const Folk& b) {
    const SatoState& s = g.sato;
    if (!a.person && !b.person) {
        const std::string x = mateName(g, a.id), y = mateName(g, b.id);
        const SatoMate& m = s.mates[static_cast<size_t>(a.id)];
        if (m.pal == b.id && m.kind == 1) return satoSay(g, {x + "と " + y + "が ぴったり くっついて なにか はなしている。", "ふたりだけに わかる ことば みたいだ。じゃま しない ほうが よさそう。"});
        if (m.pal == b.id && m.kind == 2) return satoSay(g, {x + "と " + y + "が どちらが たかく とべるか くらべっこ している！", "…かわりばんこに かって いるようだ。どちらも とても たのしそう。"});
        return satoSay(g, {x + "が " + y + "に きのう みつけた ものの はなしを している。", y + "は めを まるくして うなずいた。"});
    }
    if (a.person != b.person) {
        const int who = a.person ? a.id : b.id;
        const std::string m = mateName(g, a.person ? b.id : a.id);
        switch (who) {
            case kKoyomi: return satoSay(g, {"コヨミ「それでね、そのとき フクロウが…」", m + "は むかしばなしに むちゅうだ。つぎの ページを せがむように そでを ひっぱった。"});
            case kShige: return satoSay(g, {"シゲ「いいか " + m + "。くぎは きの めを みて うつ。…おう、すじが いいぞ。」", m + "は とくいそうに むねを はった。"});
            case kNae: return satoSay(g, {"ナエ「" + m + "、つまみぐいは 1こまでだよ。」", m + "は 2つめを うしろに かくした。ナエは みて みぬふりを している。"});
            case kMame: return satoSay(g, {"マメ「" + m + "が ちびがみの ことば おしえてくれた！『ぷい』が ありがとうで、『ぷい』が ごめんなさい！」", m + "は「ぷい」と ないた。どっちだろう。"});
            case kKurobe: return satoSay(g, {"クロベ「…おまえ、また きたのか。」", m + "は クロベの ひざの うえで まるく なった。クロベは うごけなく なっている。"});
            default: return satoSay(g, {"おばば「" + m + "や、{N}は ちゃんと たべて いるかい？」", m + "は げんきよく うなずいた。"});
        }
    }
    int x = std::min(a.id, b.id), y = std::max(a.id, b.id);
    const int late = s.main >= kSatoFest;
    const int v = static_cast<int>(rnd() % 2);
    switch (x * 10 + y) {
        case 1: return satoSay(g, v ? std::vector<std::string>{"シゲ「なあ コヨミ、まえの いえの まどは どっちを むいてた？」", "コヨミ「ひがし！ トメさんが あさひで めを さますの。」", "シゲ「…よし、そう しよう。」"} : std::vector<std::string>{"コヨミ「シゲさんの ては きの においが する。」", "シゲ「じいさんの においって いわれるより いいな。」"});
        case 2: return satoSay(g, {"ナエ「コヨミちゃん、ちゃんと たべてるかい？」", "コヨミ「うん！ においで おなか いっぱい！」", "ナエ「…そうかい。じゃあ おおもりに しとくね。」"});
        case 3: return satoSay(g, v ? std::vector<std::string>{"マメ「コヨミは なんさい？」", "コヨミ「えっとね、わすれちゃった。」", "マメ「じゃあ おなじ 7さいね！」", "コヨミ「…うん！」"} : std::vector<std::string>{"コヨミ「いち、に、さん…」", "マメ「コヨミ、10の つぎは？」", "コヨミ「11。むかしから そうだよ。」"});
        case 4: return satoSay(g, {"クロベ「…さむくないのか。そんな うすぎで。」", "コヨミ「へいき。クロベさんこそ なかが さむそう。」", "クロベ「……。」"});
        case 12: return satoSay(g, v ? std::vector<std::string>{"ナエ「シゲさん、また あまもり！」", "シゲ「あれは あまもりじゃない。やねが ないているんだ。」", "ナエ「なきやませて ちょうだい！」"} : std::vector<std::string>{"シゲ「この つけもの、しょっぱいぞ。」", "ナエ「あせを かく ひと むけだよ。」", "シゲ「…おかわり。」"});
        case 13: return satoSay(g, {"マメ「シゲじい！ くぎ 3ぼん もてた！」", "シゲ「じゃあ つぎは 3ぼん うってみろ。まがっても おこらん。」", "マメ「ほんと！？ 5ほん まげる！」"});
        case 14: return satoSay(g, s.main < kSatoLive2 ? std::vector<std::string>{"シゲ「…おい。その まき、ずいぶん きれいに そろってるな。」", "クロベ「……むかしの くせだ。」"} : std::vector<std::string>{"シゲ「クロベ、そっち もて。せーのだ。」", "クロベ「…せーの。」", "シゲ「こえが ちいさい！」", "クロベ「せーの！」"});
        case 23: return satoSay(g, v ? std::vector<std::string>{"ナエ「マメ、そでで はなを ふかない！」", "マメ「ふいてない！ ないしょばなし してただけ！」"} : std::vector<std::string>{"マメ「かあちゃん、ここ すき？」", "ナエ「…そうだねえ。あんたの こえが よく ひびくからね。」"});
        case 24: return satoSay(g, {"ナエ「クロベさん、にもつ もって もらえる？」", "クロベ「…もう もってる。」", "ナエ「あら ほんとだ。」"});
        case 34: return satoSay(g, late ? std::vector<std::string>{"マメ「クロベ、わらって！」", "クロベ「わらってる。」", "マメ「もっと！ はが みえるやつ！」", "クロベ「…こうか？」", "マメ「こわい！ でも すき！」"} : std::vector<std::string>{"マメ「おじさん、なんで かおに きずが あるの？」", "クロベ「…ころんだ。」", "マメ「マメも きのう ころんだ！ おそろい！」"});
        default: return satoSay(g, {std::string(satoWhoName(x)) + "と " + satoWhoName(y) + "が おもいで ばなしに はなを さかせている。", "わらいごえが {S}に ひびいた。"});
    }
}

// ものがたりに かかわる ことば。なければ から
SatoOut SatoLife::story(GameState& g, int who) {
    SatoState& s = g.sato;
    SatoOut o;
    auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
    const std::string lead = g.party.empty() ? g.name : std::string(g.party[0].name());
    const int n = static_cast<int>(s.mates.size());
    switch (s.main) {
        case kSatoNew:
            s.main = kSatoWeeds;
            say({"「…だれか きた？ ほんとうに ひと？」", "コヨミ「わたし コヨミ。ここで ずっと まってたの。」", "コヨミ「むかしは ここにも たくさん ひとが いたんだよ。でも ひとり またひとり いなくなって… あかりが きえちゃった。」", "コヨミ「おねがい。ほこらの まわりの くさを とって。くらくて みえなく なりそうなの。」"});
            return o;
        case kSatoWeeds:
            if ((s.weeds & 63u) != 63u) { say({"コヨミ「ほこらの まわりの くさ、あと " + std::to_string(6 - satoDigCount(s.weeds & 63u)) + "つ。" "しゃがんで Aボタンだよ。」"}); return o; }
            s.main = kSatoFire;
            [[fallthrough]];
        case kSatoFire:
            say({"コヨミ「わあ… ほこらの かおが みえた。ひさしぶり。」", "コヨミ「ここの ひは 40ねん きえた ままなの。{N}の ちびがみなら ともせるかも。」", lead + "に ひを ともして もらいますか？"});
            o.ask = true;
            o.yes = "たのむ";
            o.no = "まだ";
            o.code = kCodeFire;
            return o;
        case kSatoInvite:
            if (n == 0) {
                say({"コヨミ「ひとりより ふたり。ふたりより もっと。」", "コヨミ「この さとに すんで くれる ちびがみは いないかな。おやしろで まっている こでも いいよ。」"});
                o.act = SatoOut::Menu;
                o.arg = SatoMenu::Mates;
                return o;
            }
            s.main = kSatoName;
            [[fallthrough]];
        case kSatoName:
            say({mateName(g, 0) + "は くさはらを ころげまわって、きにいった ばしょを きめたようだ。", "コヨミ「ふふ。もう じぶんの さと みたいな かおを してる。」", "コヨミ「そうだ、なまえ！ むかしの なまえは だれも おぼえていないの。{N}が つけて！」"});
            o.act = SatoOut::Name;
            return o;
        default: break;
    }
    if (who == kShige && s.main == kSatoHut) {
        if (!(s.sub & 1)) {
            s.sub |= 1;
            say({"シゲ「おれは シゲ。だいくだ。よみちで まよってな、ちいさな あかりが みえたんだ。」", "シゲ「40ねん つかわれてない さとが あると きいた ことは あったが… ひが ついてるとはな。」", "シゲ「きに いった。あの こわれた こやを なおして やる。きを 6つ あつめて くれ。」", "シゲ「その へんに ころがってる ざいもくで じゅうぶんだ。」"});
            return o;
        }
        if (s.wood < 6) { say({"シゲ「きが あと " + std::to_string(6 - s.wood) + "つ いるな。ころがってる ざいもくを さがして くれ。」"}); return o; }
        say({"シゲ「おう、そろったな。よし、こんやの うちに やねを ふいて やる！」", "きを 6つ わたしますか？"});
        o.ask = true;
        o.code = kCodeHut;
        return o;
    }
    if (who == kShige && s.main == kSatoBuild) {
        int busy = 0;
        for (int p : s.plot) busy += p >= kSatoWork;
        (void)busy;
        say({"シゲ「つぎは {N}の ばんだ。あきちに くいを うって おいた。」", "シゲ「どこに なにを たてるか、くいの まえで きめて くれ。" "ひとの ながれは たてもので きまる。よく かんがえろよ。」"});
        return o;
    }
    if (who == kNae && s.main == kSatoWater) {
        if (!(s.sub & 2)) {
            s.sub |= 2;
            say({"ナエ「はじめまして。ナエと いいます。こっちは むすこの マメ。」", "マメ「マメだよ！ 7さい！ あしが はやい！」", "ナエ「まえの むらは みずが なくなってね。たんぼの できる ところを さがして いるんだけど…」", "ナエ「ここの たんぼも からからだ。" "でも にしの いけには みずが ある。みぞを ほれば ひいて これるかも しれない。」", "ナエ「3ぼんの うめの きも かれかけてる。そばを とおして やれたら いいねえ。」", "つちに むかって Aボタンで みぞを ほる。もういちどで うめもどす。いちどに ほれるのは " + std::to_string(satoDigMax(g)) + "マス。"});
            return o;
        }
        int ume = 0;
        satoWatered(g, &ume);
        say({"ナエ「みずの とどいた うめは " + std::to_string(ume) + "ほん。いけから たんぼまで つなぎながら、3ぼんとも そばを とおすんだよ。」", satoDigMax(g) > 16 ? "ナエ「つちの ちびがみが いるから たくさん ほれるね！」" : "ナエ「すむ こに つちの ちびがみが いれば もっと ほれるんだけどねえ。」"});
        return o;
    }
    if (who == kMame && s.main == kSatoWater) { say({"マメ「みず きた？ まだ？ きた？ …まだかあ！」"}); return o; }
    if (s.main == kSatoKurobe && who == kKurobe) {
        const bool herb = g.item(ItemId::Yakusou) > 0;
        if (herb) --g.item(ItemId::Yakusou);
        say({"おとこが たおれている。くろい はおりは どろだらけだ。", herb ? "{N}は やくそうを のませた。" : "{N}は みずを のませて、せなかを さすった。", "「…すまん。もう いい。ほうって おいて くれ。」", "「おれは クロベ。まがつしゅうに いた。…そう いえば みんな いなくなる。」", "シゲが こちらを みている。ナエは マメを うしろに かくした。", "{N}は なんと こたえますか？"});
        o.ask = true;
        o.yes = "ここに いて いいよ";
        o.no = "げんきに なるまでね";
        o.code = kCodeWelcome;
        return o;
    }
    if (s.main == kSatoLost && !s.has(kMemoStash)) {
        if (who == kShige && !(s.sub & 1)) { s.sub |= 1; say({"シゲ「カンナが ない。30ねん つかった カンナだ。ゆうべ この てで しまったんだ。」", "シゲ「…いいたかないが、さいきん ふえたのは ひとりだけだ。」", "シゲの どうぐばこの そばに きの くずが こぼれている。"}); return o; }
        if (who == kNae && !(s.sub & 2)) { s.sub |= 2; say({"ナエ「おなべが ないの。いちばん ちいさいの。」", "ナエ「とられる ような ものじゃ ないのにねえ。おもちゃに しか ならない おおきさだよ。」"}); return o; }
        if (who == kMame && !(s.sub & 4)) { s.sub |= 4; say({"マメ「ぼくの コマが ないの！ …でもね、クロベじゃないよ。」", "マメ「だって クロベ、ゆうべ ずっと よまわり してたもん。まどから みてた。」", "マメ「それに あしあとが すっごく ちいさかった！」"}); return o; }
        if (who == kKurobe && !s.has(kMemoAccused)) { say({"クロベ「…おれを うたがって いるんだろう。」", "クロベ「やってない。いっても むだだろうが、いちどだけ いう。やってない。」"}); return o; }
        if (who == kKurobe) { say({"クロベ「…はなす ことは ない。にもつを まとめて いる。」", "クロベの そばに にもつは ない。はじめから なにも もって いなかったのだ。"}); return o; }
        if (who == kKoyomi && (s.sub & 7) != 7) { say({"コヨミ「みんなの はなしを きいて きて。わるい ことじゃ ない きが するんだ。…なんとなく。」"}); return o; }
        if (who == kKoyomi && !(s.sub & 8)) {
            say({"コヨミ「カンナと、いちばん ちいさい おなべと、コマ。…へんな くみあわせ。」", "コヨミ「シゲさんは クロベさんを うたがってる。{N}は どう おもう？」"});
            o.ask = true;
            o.yes = "クロベが あやしい";
            o.no = "ほかに だれか いる";
            o.code = kCodeSuspect;
            return o;
        }
        if (who == kKoyomi) { say({"コヨミ「ひろばに ちいさな あしあとが あるよ。おおくすの ほうへ つづいてる。」"}); return o; }
    }
    if (s.main == kSatoLost && s.has(kMemoStash) && who == kKurobe) {
        say({"クロベは ひがしの みちを みて いた。", "{N}は はしって きて、わけを ぜんぶ はなした。そして あたまを さげた。", "クロベ「…ちびがみが、いえを。」", "クロベは しばらく だまって いた。かたが ふるえて いる。…わらって いるのだ。", "クロベ「うたがわれるのには なれている。あやまられたのは… はじめてだ。」", "クロベ「…もどっても いいのか。」"});
        o.code = kCodeSorry;
        return o;
    }
    if (s.main == kSatoStorm && who == kShige) {
        say({"シゲ「こりゃ でかいのが くる。40ねん まえの あらしも こんな そら だったかも しれん。」", "シゲ「まもる ばしょは 6つ。すいもん、ひろばの あかり、おおくす、こや、ナエの いえ、ほこらだ。」", "シゲ「やじるしの でている ところで Aボタンを 5かい。みんなも てつだう。てわけ するぞ！」", "あらしの したくは できましたか？"});
        o.ask = true;
        o.yes = "いこう！";
        o.no = "まだ";
        o.code = kCodeStorm;
        return o;
    }
    if (s.main == kSatoStorm && who == kKoyomi) { say({"コヨミ「…この かぜ、しってる。」", "コヨミ「まえも こうだった。あらしが きて、いえが こわれて、みんな いなくなったの。」", "コヨミ「…こんどは だいじょうぶだよね？」"}); return o; }
    if (s.main == kSatoMissing) {
        static const char* const l[] = {"", "シゲ「あさから さがしてるが どこにも いねえ。…ほこらの ひが きえてるんだ。」", "ナエ「コヨミちゃんの おちゃわん、ゆうべの ごはんが そのまま なの。」", "マメ「かくれんぼだよね？ …ねえ、もう こうさんって いったのに でてこないの。」", "クロベ「よどおし あるいた。あしあとが ひとつも ない。…あの こには、はじめから なかったのかも しれん。」", ""};
        say({l[who]});
        return o;
    }
    if (s.main == kSatoFumi) {
        static const char* const l[] = {"", "シゲ「『フミ』か。…ねっこむらの やしろの ばあさんなら むかしの ことを しってる だろうよ。」", "ナエ「だれも いない さとで 40ねんも まって いたなんて。…はやく おしえて あげて。」", "マメ「フミって ひとを つれてきて！ ぼくは ここで おおごえ だしてる！ コヨミに きこえるように！」", "クロベ「まって いる やつが いるってのは つよいもんだ。…いそげ。」", ""};
        say({l[who]});
        return o;
    }
    if (s.main == kSatoWarm) {
        const int bit = who == kFumi ? 0 : who;  // 1〜4 → ビット 0〜3
        if (who != kFumi && !(s.sub >> (bit - 1) & 1)) {
            s.sub |= 1 << (bit - 1);
            static const char* const l[] = {"", "シゲ「あかり？ …よし。おれの ちょうちんの ひを もってけ。よみちで さいしょに みた、あの ひの おかえしだ。」", "ナエ「かまどの ひを わけて あげる。これは ごはんの ひ。あの こに『おいしい』を もういちど いわせて やって。」", "マメ「ぼくの は これ！ …ひは ないけど、いっぱい はしって あっためた て！ ぎゅーって して！」", "クロベ「よまわりの あかりだ。…まいばん ほこらの まえで、あの こに『いじょうなし』と いって いた。へんじは いつも『おつかれさま』だった。」"};
            say({l[who], "あかりを ひとつ わけて もらった。"});
            o.sound = SatoOut::Get;
        } else if (who != kFumi) {
            say({std::string(satoWhoName(who)) + "「みんなの ぶんも あつめて きて くれ。まって いる。」"});
            if (who == kNae) say({"ナエ「みんなの ぶんも おねがいね。まってるよ。」"});
            if (who == kMame) say({"マメ「みんなの ても ぎゅーって してきて！」"});
        }
        const int need = 15 | (((1 << n) - 1) << 4);
        if ((s.sub & need) == need) {
            s.main = kSatoRelight;
            s.sub = 0;
            for (const auto& x : satoSay(g, {"りょうてが あかりで いっぱいに なった。おばばの ところへ いこう。"})) o.lines.push_back(x);
        }
        if (o.any()) return o;
    }
    if (s.main == kSatoRelight && who == kFumi) {
        s.main = kSatoFest;
        s.sub = 0;
        satoNote(g, 19);
        say({"おばば「…こんなに。これが みんな、あの こを よぶ ひ なんだね。」", "{N}は あつめた あかりを ほこらに そっと いれた。", "ぽ… ぽ… ちいさな ひは ゆれて、きえそうに なった。", "おばば「コヨミ。わたしだよ。フミだよ。…おそくなって ごめんよ。」", "マメ「コヨミー！」 シゲ「おーい！」 ナエ「ごはんだよー！」 クロベ「…いじょう、なし！」", "ぼうっ！", "ひは おおきく もえあがり、ひかりの なかに ちいさな かげが たった。", "コヨミ「…フミ？ フミだ！ おそいよ！ もう、ものすごーく おそいよ！」", "コヨミ「わたしね、ほこらの ひ だったみたい。みんなが でて いって、フミが さいごに けした、あの ひ。」", "コヨミ「だれかが『ただいま』って いうのを まって いる うちに、わたしに なったの。」", "おばば「…ただいま。コヨミ。」", "コヨミ「おかえりなさい！」"});
        o.sound = SatoOut::Get;
        return o;
    }
    if (s.main == kSatoFest) {
        if (who == kKoyomi) {
            say({"コヨミ「まつりを しよう！ むかしは あらしの あとに かならず『あかりまつり』を したの。」", "コヨミ「ひろばの おおきな あかりを ともすんだよ。…だれが ともすのが いいかな？」"});
            o.ask = true;
            o.yes = "フミと コヨミ";
            o.no = "みんなで いっしょに";
            o.code = kCodeLampWho;
            return o;
        }
        static const char* const l[] = {"", "シゲ「やぐらは まかせろ。…なんだ、めが あかい？ けむりだ、けむり。」", "ナエ「おまつりの ごはん、100にんぶん つくっちゃった！」", "マメ「コヨミに いわれたの。『おおごえ、きこえてたよ』って！」", "クロベ「…まつりなんて ものに よばれるのは はじめてだ。どんな かおを して いれば いい。」", "おばば「40ねん、あの さとの ことは いわないで きた。…これからは いくらでも はなせるねえ。」"};
        say({l[who]});
        return o;
    }
    return o;
}

SatoOut SatoLife::talkPerson(GameState& g, Folk& f) {
    SatoState& s = g.sato;
    if (SatoOut o = story(g, f.id); o.any()) return o;
    SatoOut o;
    auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
    // できごと
    if (s.ev == kEvFever && f.id == kNae) {
        const bool herb = g.item(ItemId::Yakusou) > 0;
        say({"ナエ「マメが ねつを だしてね。いつも うるさいのに、しずかで… しずかすぎて。」", s.built(kHouseMedicine) ? "くすりやの たなに ちょうど いい やくそうが ある。せんじて のませますか？" : herb ? "やくそうを 1つ せんじて のませますか？" : "ナエ「やくそうが 1つ あれば らくに なると おもうんだけど…」"});
        if (herb || s.built(kHouseMedicine)) { o.ask = true; o.code = kCodeFever; }
        return o;
    }
    if (s.ev == kEvDish && f.id == kNae) {
        say({"ナエ「さとの めいぶつを つくろうと おもってね。あじみして おくれ。」", "ひとつめは ほかほかの あまい まんじゅう。ふたつめは ぽりぽりの しょっぱい つけもの。", "ナエ「どっちが {S}らしいと おもう？」"});
        o.ask = true;
        o.yes = "あまい まんじゅう";
        o.no = "ぽりぽり つけもの";
        o.code = kCodeDish;
        return o;
    }
    if (s.ev == kEvFlowers && f.id == kMame) {
        if (s.evStep) { say({"マメ「ひろばの みちの よこに ほった あなに うえてね！ ぜんぶで 8つ！」"}); return o; }
        say({"マメ「みてみて！ はなの たね みつけたの！ みちの よこに うえたら ぜったい かわいい！」", "マメ「きいろと あか、どっちが いい？」"});
        o.ask = true;
        o.yes = "おひさまの きいろ";
        o.no = "ゆうひの あか";
        o.code = kCodeFlower;
        return o;
    }
    if (s.ev == kEvHide && f.id == kMame && !s.evStep) {
        say({"マメ「かくれんぼ しよ！ {N}が おにね！ " + mateName(g, s.evA) + "と " + mateName(g, s.evB) + "も やるって！」"});
        o.ask = true;
        o.yes = "いいよ！";
        o.no = "あとでね";
        o.code = kCodeHide;
        return o;
    }
    // となりで だれかと はなして いた
    if (f.chat && f.partner >= 0 && f.partner < static_cast<int>(folk_.size())) {
        const Folk p = folk_[static_cast<size_t>(f.partner)];
        o.lines = chatter(g, f, p);
        return o;
    }
    o.lines = smallTalk(g, f.id, f.act);
    // ひのそばで やすむ (まつ だんかいの ときは かならず きく)
    if (f.id == kKoyomi && s.main > kSatoName && s.main != kSatoStorm && (satoWaiting(s.main) || said_[kKoyomi] % 2 == 0 || s.main == kSatoLive1 || s.main == kSatoLive2)) {
        for (const auto& x : satoSay(g, {"コヨミ「ひのそばで やすんで いく？ つぎの ひまで みんなで いよう。」"})) o.lines.push_back(x);
        o.ask = true;
        o.yes = "やすむ";
        o.no = "またこんど";
        o.code = kCodeRest;
    }
    return o;
}

SatoOut SatoLife::talkMate(GameState& g, Folk& f) {
    SatoState& s = g.sato;
    SatoMate& m = s.mates[static_cast<size_t>(f.id)];
    const std::string nm(m.c.name());
    SatoOut o;
    o.sound = SatoOut::Cry;
    o.cry = m.c.species;
    auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
    if (s.main == kSatoWarm && !(s.sub >> (f.id + 4) & 1)) {
        s.sub |= 1 << (f.id + 4);
        say({nm + "は めを とじて、からだを あたためた。", "あかりを ひとつ わけて もらった。"});
        o.sound = SatoOut::Get;
        const int need = 15 | (((1 << static_cast<int>(s.mates.size())) - 1) << 4);
        if ((s.sub & need) == need) {
            s.main = kSatoRelight;
            s.sub = 0;
            for (const auto& x : satoSay(g, {"りょうてが あかりで いっぱいに なった。おばばの ところへ いこう。"})) o.lines.push_back(x);
        }
        return o;
    }
    if (s.ev == kEvQuarrel && (f.id == s.evA || f.id == s.evB)) {
        const std::string a = mateName(g, s.evA), b = mateName(g, s.evB);
        static const char* const why[] = {"いちばん ひあたりの いい いし", "シゲの つくった ちいさな いす", "ナエの やきおにぎりの さいごの 1こ", "あめあがりの みずたまり"};
        say({a + "と " + b + "が " + why[s.day % 4] + "を めぐって けんか している！", "どちらも ゆずらない。{N}は どう しますか？"});
        o.ask = true;
        o.yes = "はんぶんこ しよう";
        o.no = "かけっこで きめよう";
        o.code = kCodeQuarrel;
        return o;
    }
    if (f.chat && f.partner >= 0 && f.partner < static_cast<int>(folk_.size())) {
        const Folk p = folk_[static_cast<size_t>(f.partner)];
        o.lines = chatter(g, f, p);
        return o;
    }
    if (f.act == kActSleep) {
        say({nm + "は すやすや ねむっている。", mateSaid_[f.id]++ % 2 ? "ねごとで だれかの なまえを よんだ。{N}の なまえに にて いた。" : "あしが ぴくぴく している。ゆめの なかで はしって いるようだ。"});
        return o;
    }
    const int k = mateSaid_[f.id]++ % 4;
    if (k == 0) {
        static const char* const work[] = {
            "", "は とんとん いそがしそうに はたらいている。" , "は みずを はこんでいる。こぼした あとが てんてんと つづいている。", "は つちの においを かいで、まんぞくそうに うなずいた。",
            "は はなうたを うたっている。" , "", "は とおくを みて かんがえごとを している。", "は なべを のぞきこんでいる。まだだよ、と いわれた。",
            "は かけまわっている！ こえを かけたら いっしょに はしろうと さそわれた。", "は せっせと はいている。おちばの やまが できた。", "", "は あかりの ばんを している。きえないように じっと みている。",
            "は のきさきで あまつぶを かぞえている。", "", "", ""};
        const char* w = work[f.act < 16 ? f.act : 0];
        say({nm + (*w ? w : "は さとの くらしを たのしんでいる。"), "しごと: " + std::string(satoJob(m.c.def().type)) + "\nすんで " + std::to_string(m.days) + "にちめ"});
    } else if (k == 1 && m.pal >= 0) {
        const std::string p = mateName(g, m.pal);
        say(m.kind == 1 ? std::vector<std::string>{nm + "は " + p + "の ほうを ちらちら みている。あとで いっしょに あそぶ やくそくを したらしい。"}
                        : std::vector<std::string>{nm + "は " + p + "に まけまいと こっそり とっくんを している。みなかった ことに しよう。"});
    } else if (k == 2 && s.main > kSatoWaitBuild) {
        const int who = (f.id + s.day) % (s.main > kSatoWaitKurobe && s.main != kSatoLost ? 4 : 3);
        static const char* const like[] = {"は シゲの まねを して きの ぼうを みみに はさんでいる。", "は ナエに もらった ちいさな まえかけを じまんしている。", "は マメに おしえて もらった うたを くちずさんでいる。", "は クロベの かたに のるのが おきにいりらしい。けが 3ぼん ついている。"};
        say({nm + like[who]});
    } else {
        o.lines = bondLines(g, m.c, static_cast<uint32_t>(s.day * 7 + f.id + k));
    }
    return o;
}

// ---------------------------------------------------------------- しらべる
SatoOut SatoLife::use(GameState& g, int x, int y, Dir dir) {
    SatoState& s = g.sato;
    SatoOut o;
    if (!on_ || fest_ > 0) return o;
    if (storm_ > 0) {
        for (int i = 0; i < 6; ++i)
            if (std::abs(x - kStormPos[i].x) + std::abs(y - kStormPos[i].y) <= 1 && stormHit_[i] < kStormNeed) {
                ++stormHit_[i];
                o.sound = stormHit_[i] == kStormNeed ? SatoOut::Get : SatoOut::Bump;
                o.arg = -1;  // ことばは ない。おとだけ
                return o;
            }
        return o;
    }
    for (auto& f : folk_)
        if (!f.hidden && f.x == x && f.y == y && f.remain < 8) {
            const Dir back = dir == Dir::Down ? Dir::Up : dir == Dir::Up ? Dir::Down : dir == Dir::Left ? Dir::Right : Dir::Left;
            if (!f.chat && f.act != kActFallen && f.act != kActSleep) f.dir = back;
            f.actT = std::max(f.actT, 200);
            o = f.person ? talkPerson(g, f) : talkMate(g, f);
            return o;
        }
    for (const auto& t : things(g))
        if (t.x == x && t.y == y)
            if (o = useThing(g, t); o.any() || o.arg < 0) return o;
    // たてもの
    const auto bs = buildings(g);
    for (size_t i = 0; i < bs.size(); ++i) {
        const auto& b = bs[i];
        if (x < b.x || x >= b.x + b.w || y != b.y + b.h - 1 || dir != Dir::Up) continue;
        const bool night = life(g) == Tod::Night;
        auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
        auto gift = [&](int bit) {
            if (s.gift >> bit & 1) return false;
            s.gift |= 1u << bit;
            o.sound = SatoOut::Get;
            return true;
        };
        if (b.x == 19 && b.y == 2) {
            if (s.main <= kSatoWaitHut) say({"やねの ぬけた ふるい こや。はしらに『トメ フミ コヨミ』と ちいさな じで ほって ある。"});
            else {
                say({night && s.main >= kSatoBuild ? "こやの なかから シゲの いびきが きこえる。…かべが ふるえて いる。" : "みんなの こや。いろりの まわりに ふとんが ならんで いる。", "とまって いきますか？"});
                if (s.main == kSatoStorm) o.lines.pop_back();
                else { o.ask = true; o.code = kCodeRestYes; }
            }
        } else if (b.y == 20) {
            if (s.ev == kEvFever) say({"マメの せきが きこえる。ナエが そとで やくそうを さがして いるようだ。"});
            else say(night ? std::vector<std::string>{"まどから ちいさな あかりが もれて いる。", "マメ「…それで？ つづきは？」 ナエ「つづきは あした。」 マメ「けち！」"} : std::vector<std::string>{"ナエと マメの いえ。とぐちに たかさの ちがう ぞうりが ならんで いる。"});
        } else {
            int kind = kHouseNone;
            for (int k = 0; k < kSatoPlots; ++k)
                if (kSatoPlotPos[k].x == b.x && kSatoPlotPos[k].y == b.y) kind = s.plot[k];
            switch (kind) {
                case kHouseTea:
                    if (gift(0)) { g.item(ItemId::Dango) = std::min(kItemMax, g.item(ItemId::Dango) + 2); say({"ちゃやの えんだいに おだんごが 2つ おいて ある。『{N}の ぶん』と かいて ある。", "おだんごを 2こ もらった！"}); }
                    else say({"ちゃや。ゆげの むこうで だれかの わらいごえが する。", s.has(kMemoSweet) ? "めいぶつ『{S} まんじゅう』が ならんで いる。" : s.has(kMemoPickle) ? "めいぶつ『{S} づけ』が ならんで いる。" : "まだ めいぶつは きまって いない。"});
                    break;
                case kHouseSmith:
                    if (gift(1)) { const int m = 120 + 20 * static_cast<int>(s.mates.size()); g.money = std::min(kMoneyMax, g.money + m); say({"なおした クワが よそへ うれたらしい。『{N}の とりぶん』の つつみが ある。", std::to_string(m) + "もん もらった！"}); }
                    else say({"かじば。" "ふいごが すうすう いきを している。まがった くぎも ここで まっすぐに なる。"});
                    break;
                case kHouseBath:
                    say({"ゆや。のれんの むこうから ゆげが もくもく でて いる。", "ちびがみと おゆに つかりますか？"});
                    o.ask = true;
                    o.code = kCodeBath;
                    break;
                case kHouseSchool: say({"まなびや。かべいちめんに『マメ』と かいた かみが はって ある。", s.mates.empty() ? "だれかが くるのを まって いる。" : "すみの ほうに " + mateName(g, s.day) + "の あしがたも 1まい はって ある。"}); break;
                case kHouseMedicine:
                    if (gift(2)) { const ItemId it = s.day % 4 == 0 ? ItemId::OoYakusou : ItemId::Yakusou; g.item(it) = std::min(kItemMax, g.item(it) + 1); say({"のきさきで ほした くさが ちょうど いい ころあいだ。", std::string(itemDef(it).name) + "を もらった！"}); }
                    else say({"くすりや。" "にがい においが する。でも なれると おちつく においだ。"});
                    break;
                case kHouseStore: say({"くら。き " + std::to_string(s.wood) + "・いし " + std::to_string(s.stone) + "・みのり " + std::to_string(s.food), "すみに ちいさな すなば が できて いる。だれかの ひみつきちらしい。"}); break;
                default: break;
            }
        }
        return o;
    }
    // みぞを ほる
    if (s.main == kSatoWater && x >= kDigX && x < kDigX + kDigW && y >= kDigY && y < kDigY + kDigH && !tileSolid(satoTile(g, x, y))) {
        if (!(s.sub & 2)) return o;
        const uint64_t bit = 1ull << ((y - kDigY) * kDigW + x - kDigX);
        if (!(s.dig & bit) && satoDigCount(s.dig) >= satoDigMax(g)) {
            o.lines = satoSay(g, {"うでが ぱんぱんだ。これいじょうは ほれない。ほった みぞを しらべると うめもどせる。"});
            o.sound = SatoOut::Bump;
            return o;
        }
        s.dig ^= bit;
        o.arg = -1;
        o.sound = SatoOut::Bump;
        if (satoWatered(g)) {
            s.main = kSatoWaitWater;
            s.sub = 0;
            satoNote(g, 10);
            o.sound = SatoOut::Get;
            o.arg = 0;
            o.lines = satoSay(g, {"さらさら… さらさらさら！ みずが たんぼに とどいた！", "マメ「きた！ みず きたーっ！ かあちゃん！」", "ナエは だまって みずに てを ひたした。…ないて いるのかも しれない。", "ナエ「ありがとう。わたしたち、ここに すんでも いいかい？」", "シゲ「いえなら まかせろ！」"});
        }
        return o;
    }
    return o;
}

SatoOut SatoLife::useThing(GameState& g, const Thing& t) {
    SatoState& s = g.sato;
    SatoOut o;
    auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
    switch (t.kind) {
        case kWeed:
            if (s.main == kSatoNew) { say({"くさが ぼうぼうだ。だれか いるのかな…？"}); return o; }
            s.weeds |= 1u << t.arg;
            o.arg = -1;
            o.sound = SatoOut::Bump;
            if (t.arg >= 6 && t.arg % 6 == 0) { ++g.item(ItemId::Yakusou); g.item(ItemId::Yakusou) = std::min(kItemMax, g.item(ItemId::Yakusou)); say({"くさの なかに やくそうが まじって いた！"}); o.sound = SatoOut::Get; o.arg = 0; }
            if (s.main == kSatoWeeds && (s.weeds & 63u) == 63u && t.arg < 6) { say({"ほこらの まわりが すっきり した！ コヨミに はなしかけよう。"}); o.sound = SatoOut::Get; o.arg = 0; }
            return o;
        case kTimber: case kRock:
            if (s.main < kSatoHut) { say({t.kind == kTimber ? "ふるい ざいもくが ころがって いる。まだ つかえそうだ。" : "いしがきの いし だろうか。どっしりと おもい。"}); return o; }
            s.junk |= 1u << t.arg;
            (t.kind == kTimber ? s.wood : s.stone) = std::min(99, (t.kind == kTimber ? s.wood : s.stone) + 2);
            o.sound = SatoOut::Get;
            say({t.kind == kTimber ? "ざいもくを ひろった。き +2 (いま " + std::to_string(s.wood) + ")" : "いしを ひろった。いし +2 (いま " + std::to_string(s.stone) + ")"});
            return o;
        case kHokora:
            if (s.main < kSatoInvite) { say({"こけむした ほこら。なかは まっくらだ。"}); return o; }
            if (s.main == kSatoMissing) {
                s.main = kSatoFumi;
                satoNote(g, 17);
                say({"ひが きえて いる。はいが つめたい。", "はいの したに ふるい にっきが あった。こどもの じで『コヨミと フミの にっき』と かいて ある。", "『きょう あらしで いえが こわれた。みんな ひっこすって。』", "『わたしが さいごに ほこらの ひを けした。コヨミが ないた。コヨミは ひとに みえないのに、なみだは みえた。』", "『かならず かえって くるね。やくそく。 ー フミ』", "シゲ「フミ… ねっこむらの としよりなら しってるかも しれねえな。」"});
                return o;
            }
            if (s.main == kSatoFumi || s.main == kSatoWarm) { say({"ひの きえた ほこら。…かすかに あたたかい きが する。"}); return o; }
            say({"ちいさな ひが ゆれて いる。" + (s.lamp.empty() ? std::string("だれか") : s.lamp) + "が ともした ひ。", s.main == kSatoDone ? "すすけた かべに ちいさな てがたが ふたつ。ひとつは しわしわで、ひとつは とても ちいさい。" : "みて いると、だれかに『おかえり』と いわれた きが した。"});
            return o;
        case kBigTree: case kTrunk2: say({"おおくす。さとが できる まえから ここに いる。", s.main > kSatoWaitBuild ? "みきに せくらべの きずが ある。いちばん あたらしい きずは マメの たかさだ。" : "みきに ふるい せくらべの きずが ある。いちばん たかい ところに『フミ』。"}); return o;
        case kLamp: say({s.main >= kSatoDone ? "ひろばの おおきな あかり。まつりの よるに ともして から、いちども きえて いない。" : "ひろばの おおきな あかり。ひは はいって いない。"}); return o;
        case kBoard: o.act = SatoOut::Menu; o.arg = SatoMenu::Now; return o;
        case kStake: o.act = SatoOut::Menu; o.arg = 100 + t.arg; return o;
        case kUme: say({s.main > kSatoWater || umeWet(g, t.x, t.y) ? "うめの き。えだの さきまで みずが とどいて いる。" : "かれかけた うめの き。ねもとの つちが ひびわれて いる。"}); return o;
        case kBush: {
            int found = -1;
            if (s.ev == kEvLostChild && hiddenBush(g, 0) == t.arg) found = 0;
            if (s.ev == kEvHide && (s.evStep & 1))
                for (int k = 0; k < 3; ++k)
                    if (hiddenBush(g, k) == t.arg && !(s.evStep >> (k + 1) & 1)) found = k + 1;
            if (found < 0) { say({"がさがさ… だれも いない。はっぱが てに ついた。"}); return o; }
            if (found == 0) {
                const std::string n = mateName(g, s.evA);
                SatoMate& m = s.mates[static_cast<size_t>(s.evA)];
                static const char* const why[kNatureCount] = {"ひなたで ねていたら よるに なって いたらしい。", "ひみつの とっくんを していたようだ。きずだらけで わらって いる。", "おおきな いしを もちあげて うごけなく なっていた！", "きのうから ずっと ここに すわって いたらしい。…ただ すわって いた。", "はねを いためた むしを ひとばん かんびょう していた。", "あわてて はしって まいごに なり、もっと あわてて いたらしい。", "きの うえから おりられなく なって、そのまま ねて いた。", "おちている きのみを たどって いったら ここに ついたらしい。おなかが まんまるだ。", "みんなの まえで うたうのが はずかしくて、ひとりで れんしゅうを していた。", "おどろかそうと まちぶせ していて、まちくたびれて ねて いた。"};
                say({n + "を みつけた！", why[m.c.nature % kNatureCount], n + "は {N}の ふくを つかんで はなさない。いっしょに かえろう。"});
                gainBond(m.c, 15);
                satoNote(g, 21, n);
                o.sound = SatoOut::Cry;
                o.cry = m.c.species;
                liveOn(g);
                return o;
            }
            s.evStep |= 1 << found;
            const std::string n = found == 1 ? "マメ" : mateName(g, found == 2 ? s.evA : s.evB);
            const bool all = (s.evStep & 14) == 14;
            std::vector<std::string> v = {found == 1 ? "マメ「うわっ！ みつかったあ！ なんで わかったの！？」" : n + "を みつけた！ くやしそうに でてきた。"};
            if (found == 1 && !all) v.push_back("マメの あたまに はっぱが 5まい のって いる。");
            if (all) {
                v.push_back("これで ぜんいん！ " + n + "が さいごまで のこった。");
                v.push_back("マメ「つぎは {N}が かくれる ばん！ …あ、かあちゃんが よんでる！ また あした！」");
                gainBond(s.mates[static_cast<size_t>(s.evA)].c, 8);
                gainBond(s.mates[static_cast<size_t>(s.evB)].c, 8);
                s.memo |= kMemoHidePro;
                satoNote(g, 29, n);
                s.food = std::min(99, s.food + 2);
                liveOn(g);
            }
            say(v);
            o.sound = SatoOut::Get;
            return o;
        }
        case kShine: {
            const std::string n = mateName(g, s.evA);
            say({n + "が つちを ほって なにかを みせて くれた。", std::string("『") + kRelics[t.arg].name + "』だ。", kRelics[t.arg].look, "コヨミに みせた。", std::string("コヨミ「") + kRelics[t.arg].tale + "」"});
            s.relics |= 1u << t.arg;
            gainBond(s.mates[static_cast<size_t>(s.evA)].c, 6);
            satoNote(g, 25, n, kRelics[t.arg].name);
            g.money = std::min(kMoneyMax, g.money + 200);
            if (satoDigCount(s.relics) == 6) for (const auto& x : satoSay(g, {"むかしの ものが 6つ そろった！ ほこらの よこに ならべて おこう。", "コヨミから おれいに『きわみだんご』を 3こ もらった！"})) o.lines.push_back(x);
            if (satoDigCount(s.relics) == 6) g.item(ItemId::KiwamiDango) = std::min(kItemMax, g.item(ItemId::KiwamiDango) + 3);
            o.sound = SatoOut::Get;
            liveOn(g);
            return o;
        }
        case kSoil: {
            s.evStep |= 1 << (t.arg + 1);
            o.arg = -1;
            o.sound = SatoOut::Bump;
            if ((s.evStep >> 1 & 255) == 255) {
                o.arg = 0;
                o.sound = SatoOut::Get;
                const bool yellow = s.evA == 1;
                s.memo |= yellow ? kMemoYellow : kMemoRed;
                satoNote(g, 28, yellow ? "きいろい" : "あかい");
                say({"8つの たねを うえた！ …と おもったら、もう めが でて、つぼみが ふくらんで… ぽん！", "マメ「さいた！ はやっ！」 コヨミ「ふふ。はやく あいたかったんだって。」"});
                liveOn(g);
            }
            return o;
        }
        case kTinyHouse: say({"『こよみの いえ』と まがった じで かいて ある。", s.hero + "が つくった せかいで いちばん ちいさな いえ。なかには おなべと コマが ちゃんと ならべて ある。"}); return o;
        case kStash: {
            s.memo |= kMemoStash;
            satoNote(g, 14, s.hero);
            std::vector<std::string> v = {"おおくすの うしろに ちいさな… いえ？ がある！", s.hero + "が カンナを だきしめて びくっと した。", "カンナで けずった いた。やねは おなべ。とびらの とっては コマだ。", "ひょうさつに ふるえた じで『こよみの いえ』。", "みんなには いえが ある。コヨミにだけ ない。だから つくって いたのだ。", "シゲ「…こりゃ まいった。カンナは やる。いや、かす。すきなだけ つかえ！」"};
            if (s.has(kMemoAccused)) v.push_back("ナエ「たいへん！ クロベさんが でて いっちゃう！ ひがしの みちだよ！」");
            else {
                v.push_back("クロベ「……。」 クロベは だまって まがった くぎを 1ぽん、まっすぐに うちなおした。");
                v.push_back("シゲ「クロベ。…うたがって すまなかった。」 クロベ「なれている。」 シゲ「なれるな。そんな ものに。」");
                s.main = kSatoWaitLost;
                s.sub = 0;
            }
            say(v);
            o.sound = SatoOut::Get;
            return o;
        }
        case kBoar:
            say({"おおきな いのししが いねの においを かいで いる。うしろに ちいさな うりぼが 3びき。おなかを すかせて いるようだ。", "{N}は どう しますか？"});
            o.ask = true;
            o.yes = "みのりを わける";
            o.no = "おいはらう";
            o.code = kCodeBoar;
            return o;
        case kGuest: {
            const Guest& q = kGuests[std::clamp(t.arg, 0, 8)];
            std::vector<std::string> v = {std::string(q.name) + "「" + q.a + "」", std::string(q.name) + "「" + q.b + "」"};
            if (!s.evStep) {
                s.evStep = 1;
                const bool sweet = s.has(kMemoSweet), pick = s.has(kMemoPickle);
                if (sweet || pick) v.push_back(std::string(q.name) + "は " + (sweet ? "{S} まんじゅうを 3つも たべた！" : "{S} づけを ぽりぽり たべて おちゃを 4はい のんだ！"));
                g.money = std::min(kMoneyMax, g.money + 300);
                g.item(ItemId::TokuDango) = std::min(kItemMax, g.item(ItemId::TokuDango) + 1);
                v.push_back("おみやげに『とくせいだんご』と 300もんを もらった！");
                if (t.arg < 8) s.guests |= 1u << t.arg;
                satoNote(g, 26, q.name);
                ++s.lived;
                s.evLast = kEvGuest;
                o.sound = SatoOut::Get;
            }
            say(v);
            return o;
        }
        case kBroken:
            if (s.wood < 2) { say({std::string("あらしで こわれた ") + kStormName[t.arg] + "。なおすには きが 2つ いる。"}); return o; }
            s.wood -= 2;
            s.broken &= ~(1u << t.arg);
            satoNote(g, 49, kStormName[t.arg]);
            say({std::string(kStormName[t.arg]) + "を みんなで なおした！ まえより すこし がんじょうに なった。"});
            o.sound = SatoOut::Get;
            return o;
        default: return o;
    }
}

// ---------------------------------------------------------------- えらんだ あと
SatoOut SatoLife::answer(GameState& g, int code, bool yes) {
    SatoState& s = g.sato;
    SatoOut o;
    auto say = [&](const std::vector<std::string>& v) { o.lines = satoSay(g, v); };
    switch (code) {
        case kCodeFire: {
            if (!yes) return o;
            const bool fire = !g.party.empty() && g.party[0].def().type == Type::Fire;
            s.lamp = g.party.empty() ? g.name : std::string(g.party[0].name());
            s.main = kSatoInvite;
            s.day = 1;
            s.frames = g.playFrames;
            satoNote(g, 1);
            satoNote(g, 2, s.lamp);
            say({fire ? s.lamp + "が ふうっと いきを ふきかけると、ひは うれしそうに もえた！" : s.lamp + "が ほこらに そっと ふれた。…ぽっ。ちいさな ひが ともった！", "ちいさな ひかりが くさはらを てらす。みちの いしが ひとつずつ めを さます みたいに ひかった。", "コヨミ「…ついた。ほんとうに ついた！」", "コヨミ「ねえ、この さと… もういちど はじめられるかな。」"});
            o.sound = SatoOut::Get;
            return o;
        }
        case kCodeRest:
            if (!yes) return o;
            [[fallthrough]];
        case kCodeRestYes:
            if (yes) o.act = SatoOut::Night;
            return o;
        case kCodeHut:
            if (!yes || s.wood < 6) return o;
            s.wood -= 6;
            s.main = kSatoWaitHut;
            s.sub = 0;
            say({"シゲ「まかせとけ。つぎの ひには やねの したで ねられるぞ。」", "ちびがみたちが ざいもくを せおって ついて いった。"});
            o.sound = SatoOut::Get;
            return o;
        case kCodeWelcome:
            if (yes) s.memo |= kMemoWelcome;
            s.main = kSatoWaitKurobe;
            satoNote(g, 12);
            say(yes ? std::vector<std::string>{"クロベは かおを あげた。なにか いいかけて、やめた。", "ナエ「…おかゆを つくるよ。はなしは それから。」"} : std::vector<std::string>{"クロベ「…ああ。すぐに でて いく。」", "ナエ「たてない ひとが なに いってるの。…おかゆを つくるよ。」"});
            return o;
        case kCodeSuspect:
            s.sub |= 8;
            if (yes) {
                s.memo |= kMemoAccused;
                say({"コヨミ「…そっか。」", "その こえは クロベにも きこえて いた。クロベは なにも いわずに たちあがった。", "クロベ「せわに なった。」", "コヨミ「まって！ …{N}、あしあとが あるよ。ほんとうの ことを たしかめよう。ひろばから おおくすの ほう！」"});
            } else say({"コヨミ「うん。わたしも そう おもう。」", "コヨミ「みて。ひろばに ちいさな あしあとが ある。おおくすの ほうへ つづいてるよ。」"});
            return o;
        case kCodeSorry:
            s.main = kSatoWaitLost;
            s.sub = 0;
            satoNote(g, 15);
            say({"マメが はしって きて、クロベの あしに だきついた。", "マメ「かえろ！ ごはん！」", "クロベ「…ああ。かえろう。」"});
            o.sound = SatoOut::Get;
            return o;
        case kCodeStorm:
            if (!yes) return o;
            startStorm(g);
            say({"ごろごろ… ざあああっ！ あらしが きた！ やじるしの ところへ はしれ！"});
            return o;
        case kCodeLampWho:
            if (!yes) s.memo |= kMemoTogether;
            say(yes ? std::vector<std::string>{"コヨミ「…うん。フミと いっしょに つける。やくそくの つづきだもの。」", "ゆうやみの ひろばに みんなが あつまった。"} : std::vector<std::string>{"コヨミ「みんなで！ うん、それが いい！ ひとつの ひを みんなで もつの！」", "ゆうやみの ひろばに みんなが あつまった。"});
            o.act = SatoOut::Fest;
            return o;
        case kCodeQuarrel: {
            const size_t a = static_cast<size_t>(s.evA), b = static_cast<size_t>(s.evB);
            if (s.ev != kEvQuarrel || a >= s.mates.size() || b >= s.mates.size() || a == b) return o;
            for (size_t i = 0; i < s.mates.size(); ++i)  // まえの あいては しぜんに はなれる
                if (s.mates[i].pal == s.evA || s.mates[i].pal == s.evB) s.mates[i].pal = -1, s.mates[i].kind = 0;
            s.mates[a].pal = s.evB;
            s.mates[b].pal = s.evA;
            s.mates[a].kind = s.mates[b].kind = yes ? 1 : 2;
            gainBond(s.mates[a].c, 10);
            gainBond(s.mates[b].c, 10);
            const std::string na = mateName(g, s.evA), nb = mateName(g, s.evB);
            if (yes) say({na + "が はんぶんを さしだした。…ちょっと ちいさい ほう だった。", nb + "は わらって、おおきい ほうを " + na + "に かえした。"});
            else {
                const bool win = s.mates[a].c.spd() >= s.mates[b].c.spd();
                say({"いちに ついて… よーい どん！", (win ? na : nb) + "が はなの さで かった！", (win ? nb : na) + "「もういっかい！」と いって いる かおだ。…けんかの りゆうは もう わすれて いる。"});
            }
            satoNote(g, yes ? 22 : 23, na, nb);
            o.sound = SatoOut::Get;
            liveOn(g);
            return o;
        }
        case kCodeFever:
            if (!yes || s.ev != kEvFever) return o;
            if (!s.built(kHouseMedicine)) g.item(ItemId::Yakusou) = std::max(0, g.item(ItemId::Yakusou) - 1);
            s.memo |= kMemoFever;
            satoNote(g, 24);
            say({"マメは にがい かおで ぜんぶ のんだ。", "ゆうがたには「おなか すいた！」という おおきな こえが さとじゅうに ひびいた。", "ナエ「…ああ、うるさい。よかった。」", "おれいに みのりを 3つ もらった！"});
            s.food = std::min(99, s.food + 3);
            o.sound = SatoOut::Get;
            liveOn(g);
            return o;
        case kCodeDish: {
            if (s.ev != kEvDish) return o;
            s.memo |= yes ? kMemoSweet : kMemoPickle;
            const std::string n = s.call() + (yes ? "まんじゅう" : "づけ");
            satoNote(g, 27, n);
            say({"ナエ「きまりだね！ なまえは『" + n + "』！」", yes ? "シゲ「あまい ものなんか… もう 1つ。」" : "マメ「しょっぱい！ …もう 1まい！」", "さとの めいぶつが できた！ おきゃくさんにも だそう。"});
            o.sound = SatoOut::Get;
            liveOn(g);
            return o;
        }
        case kCodeFlower:
            if (s.ev != kEvFlowers) return o;
            s.evStep = 1;
            s.evA = yes ? 1 : 0;
            say({"マメ「じゃあ これ！ みちの よこの 8つの あなに Aボタンで うえてね！」"});
            return o;
        case kCodeHide:
            if (!yes || s.ev != kEvHide) return o;
            s.evStep = 1;
            say({"マメ「10 かぞえてね！ ずるは だめ！」", "いち、に、さん… じゅう！ もういいかい？ …「もーいいよー！」"});
            return o;
        case kCodeBoar:
            if (s.ev != kEvBoar) return o;
            if (yes) {
                s.food = std::max(0, s.food - 3);
                s.memo |= kMemoFed;
                satoNote(g, 30);
                say({"{N}は たんぼの すみに みのりを おいた。いのししは じっと {N}の めを みた。", "うりぼたちが がつがつ たべはじめた。", "ナエ「すみの 1れつは あの こたちの ぶん。そういう ことに しよう。」"});
                o.sound = SatoOut::Get;
                liveOn(g);
                return o;
            }
            if (!g.partyAlive()) { say({"ちびがみが つかれている。いまは むりだ。"}); return o; }
            s.evStep = 2;
            s.evB = boars(g);
            o.act = SatoOut::Fight;
            return o;
        case kCodeBoarBack:
            if (s.ev != kEvBoar) return o;
            s.memo |= kMemoChased;
            satoNote(g, 31);
            if (boars(g) > s.evB) {
                say({"おやの いのししは {N}に ついて くる ことに した。うりぼたちは もりの おばあさん いのししに むかえられて いる。", "シゲ「…いのししにも となりきんじょが あるんだな。」"});
                liveOn(g);
                return o;
            }
            say({"いのししは うりぼを つれて もりへ かえって いった。", "シゲ「さくを つくって おく。…こんどは くいものを もりの ほうに まいて おくか。」"});
            liveOn(g);
            return o;
        case kCodeBath:
            if (!yes) return o;
            g.healParty();
            say({"ざぶーん！ …ふう。ちびがみたちも とろんと した かおを して いる。", "ちびがみは すっかり げんきに なった！"});
            o.sound = SatoOut::Get;
            return o;
        default: return o;
    }
}

Talk satoObaba(GameState& g) {
    SatoState& s = g.sato;
    if (s.main != kSatoFumi) return {};
    s.main = kSatoWarm;
    s.sub = 0;
    satoNote(g, 18);
    return Talk(Lines(satoSay(g, {"{N}は ふるい にっきを おばばに みせた。", "おばばの てが とまった。", "おばば「…どこで これを。」", "おばば「フミ。それは わたしの なまえだよ。もう だれも よばなく なった なまえだ。」", "おばば「あの さとで うまれてね。あらしの つぎの ひ、わたしが さいごに ほこらの ひを けした。」", "おばば「あの こは ひとの めには みえない ともだち だった。…おとなに なったら わたしにも みえなく なった。」", "おばば「かえると やくそくして、かえれなかった。あって あやまるのが こわかったんだ。40ねんも。」", "{N}は ゆうべの ことを ぜんぶ はなした。", "おばば「…あの ひは ひとの おもいで もえる。きえたなら、さとの みんなの あかりを ひとつずつ あつめて おくれ。」", "おばば「わたしも いくよ。こんどこそ、な。」"})), Action::None);
}


// ---------------------------------------------------------------- え
namespace {
// あたまの うえの ふきだし。なにを しているか ひとめで わかる
void drawBubble(Screen& s, int x, int y, int act, uint32_t f) {
    static const char* const icon[16][7] = {
        {}, {".aaaa..", ".aaaa..", "...b...", "...b...", "...b...", "...b...", "......."},                    // カナヅチ
        {"...c...", "...c...", "..ccc..", ".ccccc.", ".cwccc.", ".ccccc.", "..ccc.."},                      // しずく
        {".......", "..g.g..", ".gg.gg.", "..ggg..", "...g...", "...g...", ".bbbbb."},                      // め
        {"...dddd", "...d..d", "...d..d", "...d..d", ".ddd.dd", ".dd..dd", "......."},                      // おんぷ
        {"eeee...", "..e....", ".e.....", "eeeeee.", "...ee..", "..e....", "..eee.."},                      // zzz
        {".......", ".......", ".......", ".d.d.d.", ".......", ".......", "......."},                      // …
        {"..w.w..", ".w.w...", "..w.w..", "aaaaaaa", ".aaaaa.", ".aaaaa.", "..aaa.."},                      // なべ
        {"...h...", "...h...", ".hhhhh.", "..hhh..", "..hhh..", ".h...h.", "......."},                      // ほし
        {"......b", ".....b.", "....b..", "..hh...", ".hhh...", "hhh....", "hh....."},                      // ほうき
        {}, {"...h...", "..hrh..", "..rrh..", ".hrrrh.", ".rrrrr.", ".rrwrr.", "..rrr.."},                  // ひ
        {"...c...", ".ccccc.", "ccccccc", "...b...", "...b...", ".b.b...", "..b...."},                      // かさ
        {"r.....r", ".r...r.", "..r.r..", ".......", "..r.r..", ".r...r.", "r.....r"}, {"...r...", "...r...", "...r...", "...r...", ".......", "...r...", "......."}, {}};
    if (act <= 0 || act >= 15 || act == kActChat || !icon[act][0]) return;
    const int bob = static_cast<int>(f / 24) % 2;
    y -= bob;
    s.roundRect(x, y, 13, 12, kWhite, hex(0x706878));
    s.fillRect(x + 5, y + 11, 3, 2, kWhite);
    s.pset(x + 6, y + 13, hex(0x706878));
    for (int j = 0; j < 7; ++j)
        for (int i = 0; i < 7; ++i) {
            const char c = icon[act][j][i];
            if (c == '.' || !c) continue;
            s.pset(x + 3 + i, y + 2 + j, c == 'a' ? hex(0x606878) : c == 'b' ? hex(0xA06830) : c == 'c' ? hex(0x4090E0) : c == 'd' ? hex(0x504858) : c == 'e' ? hex(0x6070C0) : c == 'g' ? hex(0x40A048) : c == 'h' ? hex(0xE8A820) : c == 'r' ? hex(0xE05030) : hex(0xB8D0E8));
        }
}
void drawSay(Screen& s, int x, int y, uint32_t f) {  // おしゃべり: てんが うごく
    s.roundRect(x, y, 19, 11, kWhite, hex(0x706878));
    s.fillRect(x + 8, y + 10, 3, 2, kWhite);
    for (int i = 0; i < 3; ++i) s.fillRect(x + 4 + i * 4, y + 5 - (static_cast<int>(f / 10) % 4 == i ? 2 : 0), 2, 2, hex(0x504858));
}
void blob(Screen& s, int cx, int cy, int r, Color c) {
    for (int d = -r; d <= r; ++d) {
        const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - d * d)));
        s.hline(cx - w, cy + d, w * 2 + 1, c);
    }
}
void drawFlame(Screen& s, int x, int y, uint32_t f) {
    const int k = static_cast<int>(f / 7) % 3;
    s.fillRect(x - 2, y - 4, 5, 5, hex(0xF07028));
    s.fillRect(x - 1 + (k == 1), y - 7 - k % 2, 3, 4, hex(0xF07028));
    s.fillRect(x - 1, y - 3, 3, 4, hex(0xF8D048));
    s.pset(x, y - 5, hex(0xF8F0A0));
}
void drawHouseScaffold(Screen& s, int x, int y, uint32_t f) {
    s.fillRect(x + 2, y + 40, 60, 22, hex(0xC8A878));
    for (int i = 0; i < 5; ++i) s.hline(x + 2, y + 42 + i * 4, 60, hex(0xA88858));
    for (int i = 0; i < 5; ++i) s.fillRect(x + 2 + i * 15, y + 14, 3, 48, hex(0x9A6A38));
    for (int i = 0; i < 3; ++i) s.fillRect(x, y + 16 + i * 14, 64, 3, hex(0xB88850));
    for (int i = 0; i < 24; ++i) { s.pset(x + 4 + i, y + 38 - i, hex(0x704820)); s.pset(x + 5 + i, y + 38 - i, hex(0x704820)); }
    if (f / 20 % 2) s.text(x + 40, y + 2, "とん", hex(0xF8F0D0), hex(0x503820));
}
}  // namespace

void SatoLife::drawGround(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const {
    if (!on_) return;
    const SatoState& st = g.sato;
    auto X = [&](int x) { return x * kTile - camX; };
    auto Y = [&](int y) { return y * kTile - camY; };
    // かわいた たんぼ / いねの そだち
    for (int y = 15; y <= 18; ++y)
        for (int x = 2; x <= 7; ++x) {
            const int px = X(x), py = Y(y);
            if (px < -16 || px > kScreenW || py < -16 || py > kScreenH) continue;
            if (st.main <= kSatoWaitWater) {
                s.fillRect(px, py, 16, 16, hex(0xC8AC80));
                for (int k = 0; k < 4; ++k) { s.hline(px + (k * 5 + x) % 9, py + 2 + k * 4, 6, hex(0xA08458)); s.vline(px + (k * 7 + y * 3) % 15, py + 1 + k * 4, 3, hex(0xA08458)); }
                s.hline(px, py + 15, 16, hex(0xB09468));
            } else if (st.rice >= 2) {
                const Color a = st.rice >= 4 ? hex(0xE8B838) : st.rice == 3 ? hex(0xB8C048) : hex(0x58B050), b = st.rice >= 4 ? hex(0xB88820) : st.rice == 3 ? hex(0x889838) : hex(0x388838);
                const int h = 4 + st.rice * 2;
                for (int j = 0; j < 2; ++j)
                    for (int k = 0; k < 4; ++k) {
                        const int sx = px + 1 + k * 4 + ((static_cast<int>(f / 30) + x + j) % 4 == 0), sy = py + 7 + j * 8;
                        s.vline(sx, sy - h / 2, h / 2 + 1, b);
                        s.vline(sx + 1, sy - h / 2 - 1, h / 2 + 1, a);
                        if (st.rice >= 4) s.pset(sx + 2, sy - h / 2, a);
                    }
            }
        }
    // みぞ
    if (st.main >= kSatoWater) {
        const uint64_t wet = satoWet(g);
        for (int i = 0; i < kDigW * kDigH; ++i) {
            if (!(st.dig >> i & 1)) continue;
            const int px = X(kDigX + i % kDigW), py = Y(kDigY + i / kDigW);
            const bool w = wet >> i & 1;
            s.fillRect(px, py, 16, 16, hex(0x8A6840));
            s.fillRect(px + 2, py + 2, 12, 12, w ? hex(0x48A0E0) : hex(0x6A4C2C));
            auto open = [&](int dxx, int dyy) {
                const int x = i % kDigW + dxx, y = i / kDigW + dyy;
                if (y < 0) return x == 1;
                if (y >= kDigH) return true;
                return x >= 0 && x < kDigW && (st.dig >> (y * kDigW + x) & 1);
            };
            const Color c = w ? hex(0x48A0E0) : hex(0x6A4C2C);
            if (open(-1, 0)) s.fillRect(px, py + 2, 2, 12, c);
            if (open(1, 0)) s.fillRect(px + 14, py + 2, 2, 12, c);
            if (open(0, -1)) s.fillRect(px + 2, py, 12, 2, c);
            if (open(0, 1)) s.fillRect(px + 2, py + 14, 12, 2, c);
            if (w) for (int k = 0; k < 2; ++k) s.hline(px + 3 + (static_cast<int>(f / 6) + k * 5 + i * 3) % 8, py + 5 + k * 5, 3, hex(0xC0E8F8));
        }
    }
    for (int i = 0; i < kSatoPlots; ++i) {  // あきち: なわばり
        const int px = X(kSatoPlotPos[i].x), py = Y(kSatoPlotPos[i].y);
        if (st.main >= kSatoBuild && st.plot[i] == 0) {
            for (int k = 0; k < 64; k += 6) {
                s.hline(px + k, py, 3, hex(0xF0E0A8)); s.hline(px + k, py + 63, 3, hex(0xF0E0A8));
                s.vline(px, py + k, 3, hex(0xF0E0A8)); s.vline(px + 63, py + k, 3, hex(0xF0E0A8));
            }
            for (int a : {0, 61}) for (int b : {0, 58}) s.fillRect(px + a, py + b, 3, 6, hex(0x906030));
        } else if (st.plot[i] >= kSatoWork) drawHouseScaffold(s, px, py, f);
    }
    for (const auto& t : things(g))
        if (t.kind == kPrints) {
            const int px = X(t.x), py = Y(t.y);
            for (int k = 0; k < 3; ++k) { s.fillRect(px + 2 + k * 5, py + 5 + (k % 2) * 5, 3, 3, hex(0x6A5030)); s.pset(px + 3 + k * 5, py + 4 + (k % 2) * 5, hex(0x6A5030)); }
        } else if (t.kind == kSoil) {
            s.fillRect(X(t.x) + 3, Y(t.y) + 4, 10, 9, hex(0x7A5430));
            s.fillRect(X(t.x) + 5, Y(t.y) + 6, 6, 5, hex(0x4A3018));
        }
}

void SatoLife::drawHouses(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const {
    if (!on_) return;
    const SatoState& st = g.sato;
    static const Color noren[] = {0, hex(0xD84830), hex(0x404858), hex(0x3878C8), hex(0x388848), hex(0x80A040), hex(0x8A6030)};
    static const char* const mark[] = {"", "茶", "カ", "ゆ", "学", "薬", "蔵"};
    static const char* const kana[] = {"", "ちゃ", "かじ", "ゆ", "まなび", "くすり", "くら"};
    (void)mark;
    for (int i = 0; i < kSatoPlots; ++i) {
        const int k = st.plot[i];
        if (k <= 0 || k >= kSatoWork) continue;
        const int x = kSatoPlotPos[i].x * kTile - camX, y = kSatoPlotPos[i].y * kTile - camY;
        for (int j = 0; j < 3; ++j) s.fillRect(x + 17 + j * 5, y + 42, 4, 8, noren[k]);  // のれん
        const int w = Screen::textWidth(kana[k]) + 6;
        s.roundRect(x + 32 - w / 2, y + 24, w, 12, hex(0xF0E0C0), hex(0x6A4020));
        s.text(x + 35 - w / 2, y + 26, kana[k], hex(0x4A2C18), kClear);
        if (k == kHouseBath || k == kHouseSmith || k == kHouseTea) {  // けむり
            const int cx = x + 48;
            s.fillRect(cx - 3, y - 4, 7, 12, hex(0x8A7060));
            for (int q = 0; q < 4; ++q) {
                const int t = (static_cast<int>(f) / 2 + q * 14) % 56;
                const int r = 2 + t / 14;
                s.blendRect(cx - r + static_cast<int>(3 * std::sin(t * 0.12 + i)), y - 8 - t / 2, r * 2, r * 2, k == kHouseSmith ? hex(0x909098) : kWhite, 9 - t / 8);
            }
        }
        if (k == kHouseMedicine) for (int q = 0; q < 4; ++q) s.fillRect(x + 6 + q * 14, y + 38, 3, 6, hex(0x589848));
        if (k == kHouseSchool) { s.fillRect(x + 50, y + 46, 9, 9, kWhite); s.text(x + 51, y + 47, "マ", hex(0x303030), kClear); }
    }
    if (st.main <= kSatoWaitHut) {  // こわれた こや
        const int x = 19 * kTile - camX, y = 2 * kTile - camY;
        s.blendRect(x, y, 80, 64, hex(0x403830), 6);
        for (const auto& [a, b, w, h] : {std::array<int, 4>{16, 10, 14, 9}, {46, 18, 18, 11}, {30, 28, 9, 6}}) { s.fillRect(x + a, y + b, w, h, hex(0x181418)); s.hline(x + a + 2, y + b + h / 2, w - 5, hex(0x5A4830)); }
        for (int k = 0; k < 6; ++k) s.fillRect(x + 6 + k * 13, y + 56 - k % 3 * 2, 6, 7, hex(0x588040));
    }
}

std::vector<SatoLife::Item> SatoLife::items(const GameState& g) const {
    std::vector<Item> v;
    if (!on_) return v;
    const auto ts = things(g);
    for (size_t i = 0; i < ts.size(); ++i)
        if (ts[i].kind != kTrunk2 && ts[i].kind != kPrints && ts[i].kind != kSoil && ts[i].kind != kMark) v.push_back({ts[i].y * kTile + (ts[i].kind == kBigTree ? 1 : 0), 0, static_cast<int>(i)});
    for (size_t i = 0; i < folk_.size(); ++i)
        if (!folk_[i].hidden) v.push_back({folk_[i].py(), 1, static_cast<int>(i)});
    return v;
}

void SatoLife::drawItem(Screen& s, const GameState& g, const Item& it, int camX, int camY, uint32_t f) const {
    const SatoState& st = g.sato;
    if (it.kind == 1) {
        const Folk& k = folk_[static_cast<size_t>(it.index)];
        const int x = k.px() - camX, y = k.py() - camY;
        if (x < -32 || y < -32 || x > kScreenW + 16 || y > kScreenH + 32) return;
        const int hop = fest_ > 0 ? std::abs(static_cast<int>(5 * std::sin(f * 0.11 + it.index * 1.3))) : 0;
        const bool still = !k.remain && k.path.empty();
        if (k.person) {
            if (k.act == kActFallen) {  // たおれている
                s.fillRect(x - 2, y + 7, 20, 7, hex(0x302830));
                s.fillRect(x - 6, y + 6, 7, 7, hex(0xD8A880));
                s.fillRect(x - 7, y + 5, 6, 4, hex(0x181820));
                s.fillRect(x + 14, y + 9, 6, 4, hex(0x484048));
            } else {
                drawPerson(s, lookOf(k.id), k.dir, k.remain ? (k.remain * 2 > kTile ? (k.parity ? 1 : 2) : 0) : (still && k.act == kActHammer && f / 14 % 2 ? 1 : 0), x, y - hop);
                if (k.id == kKoyomi && st.main < kSatoMissing && f / 8 % 6 == 0) s.pset(x + 3 + static_cast<int>(f / 8 % 11), y - 2, hex(0xF8E070));
            }
        } else {
            const Chibi& c = st.mates[static_cast<size_t>(k.id)].c;
            const int bob = k.act == kActSleep && still ? 0 : static_cast<int>((f + static_cast<uint32_t>(k.id) * 9) / (k.remain ? 6 : 16)) % 2;
            s.blendRect(x + 1, y + 13, 14, 2, 0, 5);
            // ちいさく かく (32 → 16+): 2ドットに 1つ とる
            static Screen tmp;
            tmp.fillRect(0, 0, 34, 34, hex(0xF800F8));
            drawChibi(tmp, c.species, 1, 1, 1, k.dir == Dir::Right, kClear, 1 << 20, c.kira);
            const Color key = hex(0xF800F8);
            for (int j = 0; j < 22; ++j)
                for (int i = 0; i < 22; ++i) {
                    const Color p = tmp.get(1 + i * 32 / 22, 1 + j * 32 / 22);
                    if (p != key) s.pset(x - 3 + i, y - 7 + j - bob - hop, p);
                }
        }
        if (!still || fest_ > 0) return;
        const int top = y - (k.person ? 19 : 21);
        if (k.chat) { if ((f / 90 + static_cast<uint32_t>(k.person ? k.id : k.id + 1)) % 2 == 0) drawSay(s, x - 1, top, f); }
        else if (k.act == kActAngry || k.act == kActFallen || k.act == kActSleep || (f + static_cast<uint32_t>(it.index) * 97) % 420 < 200) drawBubble(s, x + 2, top, k.act, f);
        return;
    }
    const auto ts = things(g);
    if (it.index >= static_cast<int>(ts.size())) return;
    const Thing& t = ts[static_cast<size_t>(it.index)];
    const int x = t.x * kTile - camX, y = t.y * kTile - camY;
    if (x < -90 || y < -90 || x > kScreenW + 60 || y > kScreenH + 90) return;
    switch (t.kind) {
        case kWeed:
            for (int k = 0; k < 6; ++k) {
                const int h = 9 + (k * 5 + t.arg) % 7, sway = (static_cast<int>(f / 26) + k + t.x) % 4 == 0;
                s.vline(x + 2 + k * 2 + sway, y + 15 - h, h, k % 2 ? hex(0x387838) : hex(0x589848));
                s.pset(x + 1 + k * 2 + sway * 2, y + 15 - h, hex(0x90C060));
            }
            break;
        case kTimber:
            for (int k = 0; k < 3; ++k) { s.fillRect(x + 1 + (k == 2 ? 2 : 0), y + 11 - k * 4 + 1, 13, 4, hex(0x9A6838)); s.hline(x + 1 + (k == 2 ? 2 : 0), y + 12 - k * 4, 13, hex(0xC89058)); s.fillRect(x + 1 + (k == 2 ? 2 : 0), y + 12 - k * 4, 3, 3, hex(0xE8C890)); }
            break;
        case kRock:
            blob(s, x + 8, y + 9, 6, hex(0x707880)); blob(s, x + 7, y + 8, 5, hex(0x98A0A8)); s.fillRect(x + 4, y + 5, 3, 2, hex(0xC8D0D0));
            s.fillRect(x + 11, y + 12, 5, 4, hex(0x808890));
            break;
        case kBigTree: {
            const int cx = x + 16, by = y + 15;
            s.blendRect(cx - 34, by - 4, 68, 6, 0, 5);
            s.fillRect(cx - 9, by - 34, 18, 34, hex(0x6A4830));
            s.fillRect(cx - 9, by - 34, 5, 34, hex(0x8A6444));
            for (int k = 0; k < 4; ++k) s.fillRect(cx - 14 + k * 8, by - 5 + k % 2, 7, 5, hex(0x6A4830));
            for (int k = 0; k < 3; ++k) s.hline(cx - 5, by - 5 - k * 5, 5, hex(0x4A3020));
            s.fillRect(cx - 11, by - 13, 22, 3, hex(0xF0E8D0));  // しめなわ
            for (int k = 0; k < 3; ++k) s.fillRect(cx - 8 + k * 7, by - 10, 3, 5, kWhite);
            const Color d = hex(0x286038), m = hex(0x3C8848), l = hex(0x68B058);
            for (const auto& [a, b, r] : {std::array<int, 3>{-20, -30, 13}, {20, -30, 13}, {0, -28, 14}, {-10, -42, 13}, {11, -42, 13}}) blob(s, cx + a, by + b, r, d);
            for (const auto& [a, b, r] : {std::array<int, 3>{-21, -32, 10}, {19, -32, 10}, {-2, -31, 11}, {-11, -44, 10}, {9, -44, 10}}) blob(s, cx + a, by + b, r, m);
            for (const auto& [a, b, r] : {std::array<int, 3>{-25, -36, 4}, {15, -36, 4}, {-13, -48, 4}, {6, -48, 4}, {-5, -35, 4}}) blob(s, cx + a, by + b, r, l);
            break;
        }
        case kLamp: {
            s.fillRect(x + 6, y - 18, 4, 32, hex(0x6A4020));
            s.fillRect(x + 3, y + 11, 10, 4, hex(0x808890));
            const bool lit = fest_ > 0 ? fest_ < kFestTime - 120 : st.main >= kSatoDone;
            s.roundRect(x, y - 30, 16, 16, lit ? hex(0xF8E090) : hex(0xA0A098), hex(0x5A3018));
            s.vline(x + 5, y - 29, 14, lit ? hex(0xE09030) : hex(0x787870)); s.vline(x + 10, y - 29, 14, lit ? hex(0xE09030) : hex(0x787870));
            s.fillRect(x - 2, y - 33, 20, 4, hex(0x5A3018));
            if (lit) drawFlame(s, x + 8, y - 19, f);
            break;
        }
        case kBoard: drawSign(s, x, y); break;
        case kStake:
            s.fillRect(x + 6, y + 2, 4, 13, hex(0x906030));
            s.fillRect(x + 1, y + 1, 14, 8, hex(0xE8D0A0));
            s.rect(x + 1, y + 1, 14, 8, hex(0x6A4020));
            s.hline(x + 6, y + 5, 5, hex(0xC04830)); s.vline(x + 8, y + 3, 5, hex(0xC04830));
            break;
        case kUme: {
            const bool n = umeWet(g, t.x, t.y);
            s.fillRect(x + 6, y, 4, 15, hex(0x5A4038));
            for (int k = 0; k < 5; ++k) { s.pset(x + 5 - k, y + 2 - k, hex(0x5A4038)); s.pset(x + 4 - k, y + 2 - k, hex(0x5A4038)); s.pset(x + 10 + k, y + 3 - k, hex(0x5A4038)); s.pset(x + 11 + k, y + 3 - k, hex(0x5A4038)); }
            s.vline(x + 8, y - 7, 8, hex(0x5A4038));
            if (n) for (const auto& [a, b] : {SatoPos{0, -3}, SatoPos{14, -2}, SatoPos{7, -8}, SatoPos{3, -5}, SatoPos{11, -6}, SatoPos{4, 0}, SatoPos{12, 1}}) { s.fillRect(x + a - 1, y + b, 5, 3, hex(0xF090B0)); s.fillRect(x + a, y + b - 1, 3, 5, hex(0xF8B8D0)); s.pset(x + a + 1, y + b + 1, hex(0xF8E070)); }
            break;
        }
        case kBush: {
            bool shake = st.ev == kEvLostChild && hiddenBush(g, 0) == t.arg;
            if (st.ev == kEvHide && (st.evStep & 1))
                for (int k = 0; k < 3; ++k) shake = shake || (hiddenBush(g, k) == t.arg && !(st.evStep >> (k + 1) & 1));
            const int w = shake && f / 40 % 3 == 0 ? static_cast<int>(f / 4) % 3 - 1 : 0;
            s.blendRect(x, y + 13, 16, 3, 0, 5);
            blob(s, x + 4 + w, y + 9, 5, hex(0x2C6838)); blob(s, x + 11 + w, y + 9, 5, hex(0x2C6838)); blob(s, x + 8 + w, y + 6, 6, hex(0x2C6838));
            blob(s, x + 4 + w, y + 8, 3, hex(0x489850)); blob(s, x + 10 + w, y + 7, 4, hex(0x489850)); blob(s, x + 7 + w, y + 4, 3, hex(0x78C068));
            break;
        }
        case kShine: {
            s.fillRect(x + 3, y + 9, 10, 5, hex(0x8A6038));
            const int k = static_cast<int>(f / 6) % 8;
            if (k < 5) { s.hline(x + 8 - k, y + 6, k * 2 + 1, hex(0xF8F0A0)); s.vline(x + 8, y + 6 - k, k * 2 + 1, hex(0xF8F0A0)); }
            break;
        }
        case kFlower: {
            const bool yellow = st.ev == kEvFlowers ? st.evA == 1 : st.has(kMemoYellow);
            for (const auto& [a, b] : {SatoPos{3, 6}, SatoPos{10, 4}, SatoPos{7, 11}, SatoPos{13, 11}}) {
                const int sway = (static_cast<int>(f / 30) + a) % 5 == 0;
                s.vline(x + a, y + b, 4, hex(0x3C8840));
                s.fillRect(x + a - 2 + sway, y + b - 2, 5, 3, yellow ? hex(0xF8D030) : hex(0xE84838));
                s.fillRect(x + a - 1 + sway, y + b - 3, 3, 5, yellow ? hex(0xF8D030) : hex(0xE84838));
                s.pset(x + a + sway, y + b - 1, yellow ? hex(0xA06820) : hex(0xF8E070));
            }
            break;
        }
        case kTinyHouse:
            s.fillRect(x + 2, y + 4, 12, 11, hex(0xD8B078)); s.vline(x + 6, y + 4, 11, hex(0xA87840)); s.vline(x + 11, y + 4, 11, hex(0xA87840));
            s.fillRect(x + 6, y + 8, 5, 7, hex(0x6A4020)); s.fillRect(x + 9, y + 11, 2, 2, hex(0xE04838));
            blob(s, x + 8, y + 3, 7, hex(0x585868)); s.fillRect(x, y + 4, 17, 2, hex(0x383840)); s.fillRect(x + 7, y - 6, 3, 3, hex(0x383840));
            s.hline(x + 4, y - 1, 4, hex(0x9898A8));
            break;
        case kHokora:
            drawHokora(s, x, y);
            if (st.main >= kSatoInvite && st.main != kSatoMissing && st.main != kSatoFumi && st.main != kSatoWarm && st.main != kSatoRelight) drawFlame(s, x + 8, y + 8, f);
            if (st.main < kSatoFire) s.blendRect(x, y - 4, 16, 20, hex(0x406040), 6);
            if (st.main == kSatoWarm) {  // あつめた あかり
                int k = 0;
                for (int i = 0; i < 12; ++i)
                    if (st.sub >> i & 1) { const double a = f * 0.03 + k++ * 0.52; s.fillRect(x + 7 + static_cast<int>(14 * std::cos(a)), y + 4 + static_cast<int>(7 * std::sin(a)), 3, 3, hex(0xF8D860)); }
            }
            break;
        case kStash:
            s.fillRect(x + 2, y + 5, 12, 10, hex(0xD8B078)); s.hline(x + 2, y + 9, 12, hex(0xA87840)); s.fillRect(x, y + 2, 16, 4, hex(0x585868));
            break;
        case kBroken:
            for (int k = 0; k < 4; ++k) s.fillRect(x + 1 + k * 4, y + 10 + k % 2 * 3, 6, 2, hex(0x9A6838));
            s.roundRect(x + 2, y - 20, 13, 12, kWhite, hex(0x706878));
            s.fillRect(x + 7, y - 18, 3, 5, hex(0xE05030)); s.fillRect(x + 7, y - 12, 3, 2, hex(0xE05030));
            break;
        case kBoar: {
            drawChibi(s, SpeciesId::Inoshin, x - 8, y - 16);
            for (int k = 0; k < 3; ++k) {
                blob(s, x - 20 + k * 11 - (k == 2 ? -14 : 0), y + 12 - static_cast<int>(f / 12 + static_cast<uint32_t>(k)) % 2, 4, hex(0xA87040));
                s.hline(x - 23 + k * 11 - (k == 2 ? -14 : 0), y + 10 - static_cast<int>(f / 12 + static_cast<uint32_t>(k)) % 2, 5, hex(0xF0D8A0));
            }
            break;
        }
        case kGuest:
            drawPerson(s, guestLook(t.arg), Dir::Down, 0, x, y);
            if (!st.evStep) drawBubble(s, x + 2, y - 20, kActFallen, f);
            break;
        default: break;
    }
}

void SatoLife::lights(const GameState& g, std::vector<Light>& v, int camX, int camY) const {
    if (!on_) return;
    const SatoState& st = g.sato;
    auto at = [&](int x, int y, int r, int p) { v.push_back({x * kTile + 8 - camX, y * kTile + 4 - camY, r, p}); };
    if (st.main >= kSatoInvite && (st.main < kSatoMissing || st.main > kSatoRelight)) at(kSatoHokora.x, kSatoHokora.y, 46, 8);
    if (st.main == kSatoWarm) at(kSatoHokora.x, kSatoHokora.y, 10 + 5 * satoDigCount(static_cast<uint64_t>(st.sub)), 7);
    if (st.main >= kSatoDone || (fest_ > 0 && fest_ < kFestTime - 120)) at(kSatoLamp.x, kSatoLamp.y - 1, fest_ > 0 ? std::min(110, kFestTime - 120 - fest_) : 64, 8);
    for (const auto& f : folk_)
        if (!f.hidden && f.act == kActLight) v.push_back({f.px() + 8 - camX, f.py() + 6 - camY, 28, 7});
    if (fest_ > 0)  // ちょうちんが じゅんに ともる
        for (int i = 0; i < 10; ++i)
            if (kFestTime - fest_ > 200 + i * 18) v.push_back({12 + i * 24, 22 + (i % 2) * 5, 30, 8});
}

void SatoLife::drawOver(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const {
    if (!on_) return;
    if (fest_ > 0) {
        for (int x = 0; x < kScreenW; ++x) s.pset(x, 9 + static_cast<int>(5 * std::sin((x % 48) * 3.14159 / 48)), hex(0x302018));
        static const Color c[] = {hex(0xF05848), hex(0xF8C840), hex(0x58B8E0), hex(0xF090B8), hex(0x80C860)};
        for (int i = 0; i < 10; ++i) {
            const bool on = kFestTime - fest_ > 200 + i * 18;
            const int x = 5 + i * 24, y = 14 + (i % 2) * 5;
            s.roundRect(x, y, 14, 17, on ? c[i % 5] : hex(0x484050), hex(0x302018));
            if (on) s.fillRect(x + 4, y + 4, 6, 8, hex(0xF8F0C0));
        }
        if (kFestTime - fest_ > 330)
            for (int i = 0; i < 26; ++i) {  // ひの こ
                const int t = (static_cast<int>(f) + i * 23) % 150;
                s.fillRect(kSatoLamp.x * kTile - camX + 8 + static_cast<int>((i % 9 - 4) * t * 0.22 + 6 * std::sin(t * 0.08 + i)), kSatoLamp.y * kTile - camY - 24 - t, 2, 2, i % 2 ? hex(0xF8D060) : hex(0xF89038));
            }
        return;
    }
    if (satoRain(g) || storm_ > 0) {
        const bool big = storm_ > 0;
        if (!big) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x405878), 3);
        for (int i = 0; i < (big ? 130 : 46); ++i) {
            const int k = static_cast<int>(f) * (big ? 9 : 5) + i * 67;
            const int y = k % (kScreenH + 20) - 10, x = (((i * 53 - (big ? k / 3 : k / 12) - camX / 2) % kScreenW) + kScreenW) % kScreenW;
            const int len = big ? 9 : 6;
            for (int j = 0; j < len; ++j) s.pset(x - (big ? j / 2 : j / 5), y + j, hex(0xA8C8E8));
        }
        if (big && f % 240 < 5) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, 8);
    }
    if (g.sato.main == kSatoStorm && storm_ <= 0) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x303848), 5);
    if (storm_ > 0) {
        for (int i = 0; i < 6; ++i) {
            if (stormHit_[i] >= kStormNeed) continue;
            int x = kStormPos[i].x * kTile - camX + 8, y = kStormPos[i].y * kTile - camY - 14 + static_cast<int>(f / 10) % 2 * 3;
            const bool out = x < 14 || x > kScreenW - 14 || y < 48 || y > kScreenH - 34;
            x = std::clamp(x, 14, kScreenW - 14);
            y = std::clamp(y, 48, kScreenH - 34);
            blob(s, x, y, out ? 8 : 9, hex(0xE05030));
            const std::string n = std::to_string(kStormNeed - stormHit_[i]);
            s.text(x - 4, y - 4, n, kWhite, hex(0x702010));
            if (!out) for (int j = 0; j < 5; ++j) s.hline(x - 4 + j, y + 10 + j, 9 - j * 2, hex(0xE05030));
        }
        s.roundRect(6, 6, kScreenW - 12, 30, hex(0x202838), hex(0xA0B0C8));
        int done = 0;
        for (int h : stormHit_) done += h >= kStormNeed;
        s.text(14, 12, "さとを まもれ！ " + std::to_string(done) + "/6", kWhite, hex(0x101018));
        const int w = (kScreenW - 30) * storm_ / kStormTime;
        s.fillRect(14, 25, kScreenW - 30, 5, hex(0x485068));
        s.fillRect(14, 25, w, 5, storm_ < 900 ? hex(0xE85838) : hex(0x68C0E8));
    }
}

}  // namespace uri::rpg
