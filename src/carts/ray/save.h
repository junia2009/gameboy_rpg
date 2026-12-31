// レイの そだちぐあい と セーブ
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <sstream>
#include <string>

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

enum Skill { FlapUp, PulseUp, StompUp, HpUp, EnUp, GuardUp, Magnet, ChargeUp, kSkills };
struct SkillInfo { const char* name; const char* desc; int max; };
inline constexpr SkillInfo kSkillInfo[kSkills] = {
    {"はばたき", "くうちゅうで はばたける かいすう +1", 3},
    {"パルス", "パルスの ひろさと いりょくが あがる", 4},
    {"ふみつけ", "ふみつけの いりょくが あがる", 4},
    {"げんき", "HPの さいだいが +8", 5},
    {"はっぱの ちから", "ENの さいだい +6 かいふくも はやい", 4},
    {"まもり", "うける ダメージが へる", 4},
    {"たねよせ", "たねや アイテムを ひきよせる", 3},
    {"ためパルス", "B ながおしの ためが はやくなる", 3},
};

struct GearInfo { const char* name; const char* desc; int cost; int world; };
inline constexpr GearInfo kGearInfo[] = {
    {"なし", "みがるが いちばん。", 0, 0},
    {"まもりの スカーフ", "うける ダメージが すこし へる", 90, 0},
    {"たねの わっか", "ひろう たねが 1.5ばい", 120, 1},
    {"パイロットゴーグル", "こうげき +4", 200, 1},
    {"そよかぜブーツ", "はしりと ジャンプが パワーアップ", 280, 2},
    {"よるの マント", "ゆっくり おりて むてきも ながい", 340, 3},
    {"パラスの たて", "15びょうに 1かい こうげきを ふせぐ", 500, 4},
    {"クローリスの はなわ", "すこしずつ HPが かいふくする", 450, 6},
    {"ダイダロスの グローブ", "こうげき +10", 650, 7},
    {"ほしの コート", "ダメージが へって むてきも ながい", 900, 8},
};
constexpr int kGears = 10;
constexpr int kExtraSkill = 2;  // 第2部で のびる スキルの じょうげん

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
    std::array<int, kSkills> skill{};
    int gears = 1, gear = 0;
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

    int maxHp() const { return 20 + (level - 1) * 4 + skill[HpUp] * 8; }
    int atk() const { return 5 + (level - 1) * 8 / 5 + (gear == 3 ? 4 : gear == 8 ? 10 : 0); }
    int guard() const { return skill[GuardUp] + (gear == 1 ? 2 : gear == 9 ? 5 : 0) + level / 6; }
    float maxEn() const { return static_cast<float>(20 + skill[EnUp] * 6); }
    int flaps() const { return 2 + skill[FlapUp]; }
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
    int skillMax(int k) const { return kSkillInfo[k].max + (second() && kSkillInfo[k].max >= 4 ? kExtraSkill : 0); }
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
        o << "1 " << level << ' ' << xp << ' ' << sp << ' ' << seeds << ' ' << gears << ' ' << gear << ' ' << bento << ' ' << charm << ' '
          << leaves << ' ' << leaf << ' ' << cleared << ' ' << seen << ' ' << kos << ' ' << beaten << ' ' << frames << ' ' << ended;
        for (int v : skill) o << ' ' << v;
        for (int i = 0; i < kOldNodes; ++i) o << ' ' << medals[static_cast<size_t>(i)];
        o << ' ' << at << ' ' << guns << ' ' << gun;
        for (int i = kOldNodes; i < kNodes; ++i) o << ' ' << medals[static_cast<size_t>(i)];
        return o.str();
    }
    bool decode(const std::string& text) {
        std::istringstream in(text);
        Profile p;
        int version = 0;
        if (!(in >> version) || version != 1) return false;
        in >> p.level >> p.xp >> p.sp >> p.seeds >> p.gears >> p.gear >> p.bento >> p.charm >> p.leaves >> p.leaf >> p.cleared >> p.seen >> p.kos >> p.beaten >> p.frames >> p.ended;
        for (int& v : p.skill) in >> v;
        for (int i = 0; i < kOldNodes; ++i) in >> p.medals[static_cast<size_t>(i)];
        if (!in) return false;
        if (!(in >> p.at) || p.at < 0 || p.at >= kWorlds || !p.worldOpen(p.at))  // まえの セーブには ない: いちばん さきの ほしに いる
            for (int w = 0; w < kFirstPart; ++w) if (p.worldOpen(w)) p.at = w;
        if (!(in >> p.guns >> p.gun)) { p.guns = 1; p.gun = 0; }
        for (int i = kOldNodes; i < kNodes; ++i) if (!(in >> p.medals[static_cast<size_t>(i)])) p.medals[static_cast<size_t>(i)] = 0;  // 第2部より まえの セーブには ない
        p.guns = (p.guns | 1) & ((1 << kGuns) - 1);
        if (p.gun < 0 || p.gun >= kGuns || !(p.guns >> p.gun & 1)) p.gun = 0;
        p.level = std::clamp(p.level, 1, kMaxLevel);
        p.xp = std::max(0, p.xp); p.sp = std::max(0, p.sp);
        p.seeds = std::clamp(p.seeds, 0, 99999);
        p.gears |= 1;
        if (p.gear < 0 || p.gear >= kGears || !(p.gears >> p.gear & 1)) p.gear = 0;
        p.bento = std::clamp(p.bento, 0, 5); p.charm = std::clamp(p.charm, 0, 3);
        p.leaves &= 31; p.leaf = std::clamp(p.leaf, 0, 4);
        for (int i = 0; i < kSkills; ++i) p.skill[static_cast<size_t>(i)] = std::clamp(p.skill[static_cast<size_t>(i)], 0, p.skillMax(i));
        for (int& v : p.medals) v &= 7;
        *this = p;
        return true;
    }
};

}  // namespace uri::ray
