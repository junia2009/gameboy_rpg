// レイの そだちぐあい と セーブ
#pragma once
#include <algorithm>
#include <array>
#include <sstream>
#include <string>

namespace uri::ray {

constexpr int kWorlds = 6;
constexpr int kNodes = 17;  // ほし 0〜4 = ステージ2つ + ボス、ほし 5 = ステージ + ボス
constexpr int kMaxLevel = 40;
constexpr const char* kSaveKey = "ray.save";

inline int nodeOf(int world, int k) { return world * 3 + k; }
inline int nodesIn(int world) { return world == 5 ? 2 : 3; }
inline bool isBossNode(int node) { return node == 16 || (node < 15 && node % 3 == 2); }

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
};
constexpr int kGears = 7;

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
    int cleared = 0;     // クリアした ノード (ビット)
    std::array<int, kNodes> medals{};
    int seen = 0;        // みた おはなし (ビット)
    int kos = 0;         // たちあがった かいすう
    int beaten = 0;      // たおした てき
    int frames = 0;      // あそんだ じかん
    int ended = 0;
    int guns = 1, gun = 0;  // もっている 銃 (ビット)・つかう 銃
    int at = 0;          // レイが いる ほし

    int maxHp() const { return 20 + (level - 1) * 4 + skill[HpUp] * 8; }
    int atk() const { return 5 + (level - 1) * 8 / 5 + (gear == 3 ? 4 : 0); }
    int guard() const { return skill[GuardUp] + (gear == 1 ? 2 : 0) + level / 6; }
    float maxEn() const { return static_cast<float>(20 + skill[EnUp] * 6); }
    int flaps() const { return 2 + skill[FlapUp]; }
    int xpNext() const { return 14 + 10 * level + level * level; }
    int medalCount() const {
        int n = 0;
        for (int m : medals) n += (m & 1) + (m >> 1 & 1) + (m >> 2 & 1);
        return n;
    }
    bool isCleared(int node) const { return cleared >> node & 1; }
    bool worldOpen(int w) const { return w == 0 || isCleared(nodeOf(w - 1, 2)); }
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
        for (int v : medals) o << ' ' << v;
        o << ' ' << at << ' ' << guns << ' ' << gun;
        return o.str();
    }
    bool decode(const std::string& text) {
        std::istringstream in(text);
        Profile p;
        int version = 0;
        if (!(in >> version) || version != 1) return false;
        in >> p.level >> p.xp >> p.sp >> p.seeds >> p.gears >> p.gear >> p.bento >> p.charm >> p.leaves >> p.leaf >> p.cleared >> p.seen >> p.kos >> p.beaten >> p.frames >> p.ended;
        for (int& v : p.skill) in >> v;
        for (int& v : p.medals) in >> v;
        if (!in) return false;
        if (!(in >> p.at) || p.at < 0 || p.at >= kWorlds || !p.worldOpen(p.at))  // まえの セーブには ない: いちばん さきの ほしに いる
            for (int w = 0; w < kWorlds; ++w) if (p.worldOpen(w)) p.at = w;
        if (!(in >> p.guns >> p.gun)) { p.guns = 1; p.gun = 0; }
        p.guns = (p.guns | 1) & ((1 << kGuns) - 1);
        if (p.gun < 0 || p.gun >= kGuns || !(p.guns >> p.gun & 1)) p.gun = 0;
        p.level = std::clamp(p.level, 1, kMaxLevel);
        p.xp = std::max(0, p.xp); p.sp = std::max(0, p.sp);
        p.seeds = std::clamp(p.seeds, 0, 99999);
        p.gears |= 1;
        if (p.gear < 0 || p.gear >= kGears || !(p.gears >> p.gear & 1)) p.gear = 0;
        p.bento = std::clamp(p.bento, 0, 5); p.charm = std::clamp(p.charm, 0, 3);
        p.leaves &= 31; p.leaf = std::clamp(p.leaf, 0, 4);
        for (int i = 0; i < kSkills; ++i) p.skill[static_cast<size_t>(i)] = std::clamp(p.skill[static_cast<size_t>(i)], 0, kSkillInfo[i].max);
        for (int& v : p.medals) v &= 7;
        *this = p;
        return true;
    }
};

}  // namespace uri::ray
