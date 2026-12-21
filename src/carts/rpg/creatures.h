// やおよろず: ちびがみ (種族・わざ・タイプ相性・のうりょく)
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../../core/screen.h"

namespace uri::rpg {

enum class Type : int { Normal = 0, Fire, Water, Grass, Wind, Earth, Count };
std::string_view typeName(Type t);
Color typeColor(Type t);
// こうげき側 → ぼうぎょ側 の ばいりつ (×100: 200 = こうかばつぐん, 50 = いまひとつ)
int effectiveness(Type atk, Type def);

enum class MoveId : int {
    None = -1,
    Tackle = 0, Growl, Leer, Ember, WaterGun, LeafCutter, Peck, Gust, MudSlap, Scratch,
    Curl, Roll, Fireball, WaterPulse, VineWhip,
    Count
};
enum class MoveEffect : int { Damage, LowerAtk, LowerDef, RaiseDef };
struct MoveDef {
    std::string_view name;
    Type type;
    int power;
    int accuracy;
    MoveEffect effect;
};
const MoveDef& moveDef(MoveId m);

enum class SpeciesId : int { Honoko = 0, Shizumaru, Mebuki, Koromochi, Chunpi, Donguri, Moguchi, Count };
struct LearnEntry {
    int level;
    MoveId move;
};
struct SpeciesDef {
    std::string_view name;
    Type type;
    int hp, atk, def, spd;  // しゅぞくの つよさ
    int baseExp;
    std::string_view about;  // せつめい (2 行まで)
    std::vector<LearnEntry> learn;
};
const SpeciesDef& speciesDef(SpeciesId s);

// ちびがみ 1 ひき
struct Chibi {
    SpeciesId species = SpeciesId::Koromochi;
    int level = 1;
    int exp = 0;
    int hp = 1;
    std::array<MoveId, 4> moves{MoveId::None, MoveId::None, MoveId::None, MoveId::None};

    const SpeciesDef& def() const { return speciesDef(species); }
    std::string_view name() const { return def().name; }
    int maxHp() const;
    int atk() const;
    int defense() const;
    int spd() const;
    int moveCount() const;
    bool fainted() const { return hp <= 0; }
    void heal() { hp = maxHp(); }
};

Chibi makeChibi(SpeciesId s, int level);
int expForLevel(int level);  // その レベルに なるのに ひつような けいけんち (合計)
constexpr int kMaxLevel = 100;
constexpr int kPartyMax = 6;

// ドット絵 (32x32)。しょうめん むき。flip = 左右反転。solid = シルエットの色。
// clipBottom より下は かかない (たおれて しずむ アニメ用)
void drawChibi(Screen& s, SpeciesId sp, int x, int y, int scale = 1, bool flip = false, Color solid = kClear,
               int clipBottom = 1 << 20);
// みかたがわの うしろすがた (あいての ほうを むいている)
void drawChibiBack(Screen& s, SpeciesId sp, int x, int y, int scale = 1, Color solid = kClear, int clipBottom = 1 << 20);

// セーブ用
std::string serializeParty(const std::vector<Chibi>& party);
std::vector<Chibi> deserializeParty(const std::string& s);

}  // namespace uri::rpg
