// レイの そだちぐあい と セーブ
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>

#include "growth.h"

namespace uri::ray {

constexpr int kWorlds = 10;     // 0〜5 = 第1部、6〜9 = 第2部「もんの むこう」
constexpr int kFirstPart = 6;
constexpr int kNodes = 32;      // ステージと ボスの かず。ほしごとに さいごの 1つが ボス
constexpr int kOldNodes = 17;   // 第1部の かず (セーブの ならびに つかう)
constexpr int kNodeBase[kWorlds + 1] = {0, 3, 6, 9, 12, 15, 17, 21, 25, 29, 32};
constexpr int kMaxLevel = 60;
constexpr const char* kSaveKey = "ray.save";

inline int nodeOf(int world, int k) { return kNodeBase[world] + k; }
inline int nodesIn(int world) { return kNodeBase[world + 1] - kNodeBase[world]; }
inline int bossOf(int world) { return kNodeBase[world + 1] - 1; }
inline int worldOf(int node) { int w = 0; while (w < kWorlds - 1 && node >= kNodeBase[w + 1]) ++w; return w; }
inline bool isBossNode(int node) { return node == bossOf(worldOf(node)); }
// みた おはなしの しるし (ばんごうは セーブに のこるので かえない)
inline int arriveBit(int w) { return w < kFirstPart ? w : 13 + w; }
inline int beforeBit(int w) { return w < kFirstPart ? 6 + w : 17 + w; }
constexpr int kOpeningBit = 18, kSecondBit = 27;

// ほしの たね: 第2部の ボスを たおすと たての きに ねづく。もっているだけで きく
struct SeedInfo { const char* name; const char* desc; };
inline constexpr SeedInfo kSeedInfo[4] = {
    {"そよかぜの たね", "A おしっぱなしで ゆっくり おりる"},
    {"いかずちの たね", "ためパルスが かみなりを よぶ"},
    {"つきかげの たね", "ステージで 1かい たちあがる"},
    {"よあかしの たね", "うける ダメージが 3ぶんの 2"},
};

// 銃火器: なまえは ギリシャ神話の 武器から。B で パルスと いっしょに まえへ うつ
struct GunInfo { const char* name; const char* type; const char* desc; int cost; int world; int cool; int power; int rate; int range; };  // power, rate, range は みせの めもり (1〜5)
constexpr int kGuns = 7;
inline constexpr GunInfo kGunInfo[kGuns] = {
    {"なし", "パルスだけ", "はじめの かたち。 パルス いっぽん!", 0, 0, 0, 0, 0, 0},
    {"ハルペー", "ハンドガン", "ペルセウスの かま。 かるくて れんしゃが きく", 25, 0, 14, 1, 5, 3},
    {"トリアイナ", "ショットガン", "ポセイドンの みつまた。 3ぽうこうに ひろがる", 80, 1, 26, 3, 3, 2},
    {"ペリオン", "スナイパー", "アキレウスの やり。 てきも たても つらぬく", 130, 2, 28, 3, 3, 5},
    {"ロパロン", "グレネード", "ヘラクレスの こんぼう。 とんで ばくはつ する", 180, 3, 38, 4, 2, 3},
    {"ヒュドラ", "ミサイル", "ヘラクレスの どくや。 3つの くびが てきを おう", 230, 4, 36, 4, 2, 4},
    {"ケラウノス", "レールガン", "ゼウスの いかずち。 かべも つらぬく いちげき", 300, 4, 54, 5, 1, 5},
};

struct Profile {
    int level = 1, xp = 0, sp = 0, seeds = 0;
    std::array<int, kTree> tree{};       // スキルツリーの だんかい
    int have = 1 << StrawHat;            // もっている そうび (ビット)
    std::array<int, kGear> plus{};       // きょうか +0〜+3
    std::array<int, kSlots> wear{StrawHat, -1, -1};
    int fruit = 0;                       // かった スキルの み
    bool moved = false;                  // まえの セーブから うつした (おしらせ用。セーブしない)
    int bento = 1, charm = 0;
    int leaves = 0;      // もっている 星のは (ビット)
    int leaf = 0;        // えらんでいる は
    int64_t cleared = 0;     // クリアした ノード (ビット)
    std::array<int, kNodes> medals{};
    int64_t seen = 0;        // みた おはなし (ビット)
    int kos = 0;         // たちあがった かいすう
    int beaten = 0;      // たおした てき
    int frames = 0;      // あそんだ じかん
    int ended = 0;
    int guns = 1, gun = 0;  // もっている 銃 (ビット)・つかう 銃
    int at = 0;          // レイが いる ほし

    // スキル
    int tr(int n) const { return branchOf(n) == kEchoBranch && !second() ? 0 : tree[static_cast<size_t>(n)]; }
    bool pair(int i) const { return tr(kPairInfo[i].a) && tr(kPairInfo[i].b); }
    bool unlocked(int n) const {
        const Need q = needOf(n);
        return (branchOf(n) != kEchoBranch || second()) && (q.a < 0 || tr(q.a) || tr(q.b));
    }
    bool learn(int n) {
        int& v = tree[static_cast<size_t>(n)];
        if (!unlocked(n) || v >= kTreeInfo[n].max || sp < kTreeInfo[n].cost) return false;
        sp -= kTreeInfo[n].cost; ++v;
        return true;
    }
    int spent() const { int s = 0; for (int i = 0; i < kTree; ++i) s += tree[static_cast<size_t>(i)] * kTreeInfo[i].cost; return s; }
    void respec() { sp += spent(); tree.fill(0); }
    // そうび
    bool owns(int g) const { return have >> g & 1; }
    bool wears(int g) const { return wear[static_cast<size_t>(g % kSlots)] == g; }
    int setOn() const { return wear[0] >= 0 && wear[1] >= 0 && wear[2] >= 0 && wear[0] / 3 == wear[1] / 3 && wear[0] / 3 == wear[2] / 3 ? wear[0] / 3 : -1; }
    int gearStat(int g) const { return g < 0 ? 0 : kGearInfo[g].stat + plus[static_cast<size_t>(g)] * kPlusStat[g % kSlots]; }
    int upCost(int g) const { return (kGearInfo[g].cost * (plus[static_cast<size_t>(g)] + 1) / 3 + 9) / 10 * 10; }
    static constexpr int kMaxFruit = 20;
    int fruitCost() const { return 80 + fruit * 40; }

    int maxHp() const { return 20 + (level - 1) * 4 + tr(Vigor) * 10 + gearStat(wear[2]); }
    int atk() const { return 5 + (level - 1) * 8 / 5 + gearStat(wear[0]); }
    int guard() const { return tr(Guard) * 2 + gearStat(wear[1]) + level / 6; }
    float maxEn() const { return static_cast<float>(20 + std::min(20, level / 2)); }
    int flaps() const { return 2 + tr(Flaps) + (wears(DaedalusShoes) ? 1 : 0); }
    int xpNext() const { return 14 + 10 * level + level * level; }
    int medalCount() const {
        int n = 0;
        for (int m : medals) n += (m & 1) + (m >> 1 & 1) + (m >> 2 & 1);
        return n;
    }
    bool isCleared(int node) const { return cleared >> node & 1; }
    bool worldOpen(int w) const { return w == 0 || isCleared(bossOf(w - 1)); }
    bool second() const { return worldOpen(kFirstPart); }           // 第2部が ひらいた (エコーが いっしょ)
    bool seed(int i) const { return isCleared(bossOf(kFirstPart + i)); }
    int medalMax() const { return second() ? 66 : 33; }
    void mark(int bit) { seen |= int64_t{1} << bit; }
    bool saw(int bit) const { return seen >> bit & 1; }
    bool nodeOpen(int w, int k) const { return worldOpen(w) && (k == 0 || isCleared(nodeOf(w, k - 1))); }
    // けいけんちを えて、あがった レベルの かずを かえす
    int gain(int amount) {
        int ups = 0;
        if (level >= kMaxLevel) return 0;
        xp += amount;
        while (level < kMaxLevel && xp >= xpNext()) { xp -= xpNext(); ++level; ++sp; ++ups; }
        if (level >= kMaxLevel) xp = 0;
        return ups;
    }

    std::string encode() const {
        std::ostringstream o;
        o << "1 " << level << ' ' << xp << ' ' << sp << ' ' << seeds << " 1 0 " << bento << ' ' << charm << ' '
          << leaves << ' ' << leaf << ' ' << cleared << ' ' << seen << ' ' << kos << ' ' << beaten << ' ' << frames << ' ' << ended;
        for (int i = 0; i < 8; ++i) o << " 0";  // まえの スキルの ばしょ
        for (int i = 0; i < kOldNodes; ++i) o << ' ' << medals[static_cast<size_t>(i)];
        o << ' ' << at << ' ' << guns << ' ' << gun;
        for (int i = kOldNodes; i < kNodes; ++i) o << ' ' << medals[static_cast<size_t>(i)];
        for (int v : tree) o << ' ' << v;
        o << ' ' << have;
        for (int v : plus) o << ' ' << v;
        for (int v : wear) o << ' ' << v;
        o << ' ' << fruit;
        return o.str();
    }
    bool decode(const std::string& text) {
        std::istringstream in(text);
        Profile p;
        int version = 0, gears = 1, gear = 0;
        std::array<int, 8> skill{};
        if (!(in >> version) || version != 1) return false;
        in >> p.level >> p.xp >> p.sp >> p.seeds >> gears >> gear >> p.bento >> p.charm >> p.leaves >> p.leaf >> p.cleared >> p.seen >> p.kos >> p.beaten >> p.frames >> p.ended;
        for (int& v : skill) in >> v;
        for (int i = 0; i < kOldNodes; ++i) in >> p.medals[static_cast<size_t>(i)];
        if (!in) return false;
        if (!(in >> p.at) || p.at < 0 || p.at >= kWorlds || !p.worldOpen(p.at))  // まえの セーブには ない: いちばん さきの ほしに いる
            for (int w = 0; w < kFirstPart; ++w) if (p.worldOpen(w)) p.at = w;
        if (!(in >> p.guns >> p.gun)) { p.guns = 1; p.gun = 0; }
        for (int i = kOldNodes; i < kNodes; ++i) if (!(in >> p.medals[static_cast<size_t>(i)])) p.medals[static_cast<size_t>(i)] = 0;  // 第2部より まえの セーブには ない
        bool grown = static_cast<bool>(in);
        for (int& v : p.tree) grown = grown && in >> v;
        grown = grown && in >> p.have;
        for (int& v : p.plus) grown = grown && in >> v;
        for (int& v : p.wear) grown = grown && in >> v;
        grown = grown && in >> p.fruit;
        if (!grown) {  // まえの セーブ: つかった SPを ぜんぶ かえし、そうびを ひきつぐ
            p.fruit = 0; p.moved = true;
            p.tree.fill(0); p.plus.fill(0); p.have = 1 << StrawHat; p.wear = {StrawHat, -1, -1};
            for (int v : skill) p.sp += std::clamp(v, 0, 7);
            for (int g = 1; g < 10; ++g) if (gears >> g & 1) {
                const int now = kOldGear[g];
                if (now < 0) { p.seeds += 500; continue; }
                p.have |= 1 << now;
                if (g == gear || p.wear[static_cast<size_t>(now % kSlots)] < 0) p.wear[static_cast<size_t>(now % kSlots)] = now;
            }
        }
        p.guns = (p.guns | 1) & ((1 << kGuns) - 1);
        if (p.gun < 0 || p.gun >= kGuns || !(p.guns >> p.gun & 1)) p.gun = 0;
        p.level = std::clamp(p.level, 1, kMaxLevel);
        p.xp = std::max(0, p.xp); p.sp = std::max(0, p.sp);
        p.seeds = std::clamp(p.seeds, 0, 99999);
        p.have = (p.have | 1 << StrawHat) & ((1 << kGear) - 1);
        p.fruit = std::clamp(p.fruit, 0, kMaxFruit);
        for (int& v : p.plus) v = std::clamp(v, 0, kMaxPlus);
        for (int i = 0; i < kSlots; ++i) { int& g = p.wear[static_cast<size_t>(i)]; if (g < 0 || g >= kGear || g % kSlots != i || !p.owns(g)) g = -1; }
        p.bento = std::clamp(p.bento, 0, 5); p.charm = std::clamp(p.charm, 0, 3);
        p.leaves &= 31; p.leaf = std::clamp(p.leaf, 0, 4);
        for (int i = 0; i < kTree; ++i) p.tree[static_cast<size_t>(i)] = std::clamp(p.tree[static_cast<size_t>(i)], 0, kTreeInfo[i].max);
        for (int& v : p.medals) v &= 7;
        *this = p;
        return true;
    }
};

}  // namespace uri::ray
