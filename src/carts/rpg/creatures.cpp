#include "creatures.h"

#include <cstdio>
#include <algorithm>
#include <cstdlib>

namespace uri::rpg {

// ---------------------------------------------------------------- タイプ
std::string_view typeName(Type t) {
    switch (t) {
        case Type::Normal: return "ふつう";
        case Type::Fire: return "ひ";
        case Type::Water: return "みず";
        case Type::Grass: return "くさ";
        case Type::Wind: return "かぜ";
        case Type::Earth: return "つち";
        case Type::Count: break;
    }
    return "？";
}

Color typeColor(Type t) {
    switch (t) {
        case Type::Normal: return hex(0xA8A090);
        case Type::Fire: return hex(0xF06030);
        case Type::Water: return hex(0x4890F0);
        case Type::Grass: return hex(0x50B040);
        case Type::Wind: return hex(0x70C8D8);
        case Type::Earth: return hex(0xB08040);
        case Type::Count: break;
    }
    return 0;
}

int effectiveness(Type a, Type d) {
    using T = Type;
    switch (a) {
        case T::Fire:
            if (d == T::Grass) return 200;
            if (d == T::Water || d == T::Fire || d == T::Earth) return 50;
            break;
        case T::Water:
            if (d == T::Fire || d == T::Earth) return 200;
            if (d == T::Grass || d == T::Water) return 50;
            break;
        case T::Grass:
            if (d == T::Water || d == T::Earth) return 200;
            if (d == T::Fire || d == T::Grass || d == T::Wind) return 50;
            break;
        case T::Wind:
            if (d == T::Grass) return 200;
            if (d == T::Earth) return 50;
            break;
        case T::Earth:
            if (d == T::Fire) return 200;
            if (d == T::Grass || d == T::Wind) return 50;
            break;
        default: break;
    }
    return 100;
}

// ---------------------------------------------------------------- わざ
const MoveDef& moveDef(MoveId m) {
    using E = MoveEffect;
    static const MoveDef moves[] = {
        {"ごっつん", Type::Normal, 40, 100, E::Damage},
        {"なだめうた", Type::Normal, 0, 100, E::LowerAtk},
        {"あっかんべー", Type::Normal, 0, 100, E::LowerDef},
        {"いろりび", Type::Fire, 40, 100, E::Damage},
        {"あまつぶ", Type::Water, 40, 100, E::Damage},
        {"ささのは", Type::Grass, 45, 95, E::Damage},
        {"ちょんちょん", Type::Wind, 35, 100, E::Damage},
        {"つむじかぜ", Type::Wind, 40, 100, E::Damage},
        {"どろだんご", Type::Earth, 30, 100, E::Damage},
        {"つめあと", Type::Normal, 40, 100, E::Damage},
        {"かくれんぼ", Type::Normal, 0, 100, E::RaiseDef},
        {"でんぐりがえし", Type::Earth, 35, 90, E::Damage},
        {"かがりび", Type::Fire, 60, 95, E::Damage},
        {"せせらぎ", Type::Water, 60, 100, E::Damage},
        {"ふじづる", Type::Grass, 55, 100, E::Damage},
    };
    return moves[static_cast<int>(m)];
}

// ---------------------------------------------------------------- しゅぞく
const SpeciesDef& speciesDef(SpeciesId s) {
    using M = MoveId;
    static const SpeciesDef defs[] = {
        {"ほのこ", Type::Fire, 41, 55, 40, 62, 62, "しっぽの ほのおで みんなを\nあたためる げんきな ちびがみ。",
         {{1, M::Scratch}, {1, M::Growl}, {5, M::Ember}, {10, M::Fireball}}},
        {"しずまる", Type::Water, 48, 45, 60, 40, 62, "あさつゆから うまれた ちびがみ。\nおっとりして がまんづよい。",
         {{1, M::Tackle}, {1, M::Curl}, {5, M::WaterGun}, {10, M::WaterPulse}}},
        {"めぶき", Type::Grass, 46, 51, 50, 44, 62, "あたまの ふたばで おひさまを\nあびるのが だいすき。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::LeafCutter}, {10, M::VineWhip}}},
        {"ころもち", Type::Normal, 50, 40, 45, 35, 45, "おもちに やどった ちびがみ。\nさわると もちもち している。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Roll}}},
        {"ちゅんぴ", Type::Wind, 35, 45, 35, 56, 50, "たんぼの うえを とびまわる\nにぎやかな ちびがみ。",
         {{1, M::Peck}, {1, M::Growl}, {7, M::Gust}}},
        {"どんぐりん", Type::Grass, 40, 42, 55, 30, 50, "ぼうしを とられると\nおこって ころがりだす。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::LeafCutter}}},
        {"もぐっち", Type::Earth, 45, 50, 45, 35, 55, "はたけの つちを ふかふかに\nしてくれる はたらきもの。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::MudSlap}}},
    };
    return defs[static_cast<int>(s)];
}

// ---------------------------------------------------------------- のうりょく
namespace {
int statOf(int base, int level) { return (2 * base + 8) * level / 100 + 5; }
}  // namespace

int Chibi::maxHp() const { return (2 * def().hp + 8) * level / 100 + level + 10; }
int Chibi::atk() const { return statOf(def().atk, level); }
int Chibi::defense() const { return statOf(def().def, level); }
int Chibi::spd() const { return statOf(def().spd, level); }
int Chibi::moveCount() const {
    int n = 0;
    for (auto m : moves)
        if (m != MoveId::None) ++n;
    return n;
}

int expForLevel(int level) { return level <= 1 ? 0 : level * level * level; }

Chibi makeChibi(SpeciesId s, int level) {
    Chibi c;
    c.species = s;
    c.level = level;
    c.exp = expForLevel(level);
    // そのレベルまでに おぼえる わざの うち 新しい 4 つ
    std::vector<MoveId> learned;
    for (const auto& l : c.def().learn)
        if (l.level <= level) learned.push_back(l.move);
    const size_t start = learned.size() > 4 ? learned.size() - 4 : 0;
    for (size_t i = start; i < learned.size(); ++i) c.moves[i - start] = learned[i];
    c.heal();
    return c;
}

// ---------------------------------------------------------------- ドット絵
namespace {
struct Art {
    Pal pal;
    std::array<const char*, 32> rows;
};
const Art kArts[] = {
#include "chibigami_art.inc"
};
// うしろすがた (みかたがわ。あいてを みている)
const Art kBackArts[] = {
#include "chibigami_back.inc"
};

std::vector<Sprite> buildSprites(const Art* arts, size_t n) {
        std::vector<Sprite> out;
        for (size_t k = 0; k < n; ++k) {
            const Art& a = arts[k];
            Sprite sp;
            sp.w = sp.h = 32;
            sp.px.assign(32 * 32, kClear);
            for (int y = 0; y < 32; ++y)
                for (int x = 0; x < 32; ++x) {
                    const char ch = a.rows[static_cast<size_t>(y)][x];
                    int idx = -1;
                    if (ch >= '0' && ch <= '9') idx = ch - '0';
                    else if (ch >= 'a' && ch <= 'f') idx = ch - 'a' + 10;
                    if (idx >= 0) sp.px[static_cast<size_t>(y * 32 + x)] = a.pal[static_cast<size_t>(idx)];
                }
            out.push_back(std::move(sp));
        }
        return out;
}

const Sprite& sprite(SpeciesId s, bool back) {
    static const auto front = buildSprites(kArts, std::size(kArts));
    static const auto rear = buildSprites(kBackArts, std::size(kBackArts));
    return (back ? rear : front)[static_cast<size_t>(s)];
}

void drawSprite(Screen& s, const Sprite& spr, int x, int y, int scale, bool flip, Color solid, int clipBottom) {
    for (int j = 0; j < 32; ++j) {
        const int py = y + j * scale;
        if (py >= clipBottom) break;
        for (int i = 0; i < 32; ++i) {
            Color c = spr.at(flip ? 31 - i : i, j);
            if (c & kClear) continue;
            if (!(solid & kClear)) c = solid;
            s.fillRect(x + i * scale, py, scale, std::min(scale, clipBottom - py), c);
        }
    }
}
}  // namespace

void drawChibi(Screen& s, SpeciesId sp, int x, int y, int scale, bool flip, Color solid, int clipBottom) {
    drawSprite(s, sprite(sp, false), x, y, scale, flip, solid, clipBottom);
}

void drawChibiBack(Screen& s, SpeciesId sp, int x, int y, int scale, Color solid, int clipBottom) {
    drawSprite(s, sprite(sp, true), x, y, scale, false, solid, clipBottom);
}

// ---------------------------------------------------------------- セーブ
// 1 ぴき = "しゅぞく.レベル.けいけんち.HP.わざ1.わざ2.わざ3.わざ4"、なかまは ',' でつなぐ
std::string serializeParty(const std::vector<Chibi>& party) {
    std::string out;
    for (const auto& c : party) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "%d.%d.%d.%d.%d.%d.%d.%d", static_cast<int>(c.species), c.level, c.exp, c.hp,
                      static_cast<int>(c.moves[0]), static_cast<int>(c.moves[1]), static_cast<int>(c.moves[2]),
                      static_cast<int>(c.moves[3]));
        if (!out.empty()) out += ',';
        out += buf;
    }
    return out;
}

std::vector<Chibi> deserializeParty(const std::string& s) {
    std::vector<Chibi> out;
    size_t i = 0;
    while (i < s.size() && out.size() < kPartyMax) {
        size_t end = s.find(',', i);
        if (end == std::string::npos) end = s.size();
        const std::string one = s.substr(i, end - i);
        int v[8] = {};
        int n = 0;
        size_t j = 0;
        while (j <= one.size() && n < 8) {
            size_t dot = one.find('.', j);
            if (dot == std::string::npos) dot = one.size();
            v[n++] = std::atoi(one.substr(j, dot - j).c_str());
            j = dot + 1;
        }
        if (n == 8 && v[0] >= 0 && v[0] < static_cast<int>(SpeciesId::Count) && v[1] >= 1 && v[1] <= kMaxLevel) {
            Chibi c;
            c.species = static_cast<SpeciesId>(v[0]);
            c.level = v[1];
            c.exp = v[2];
            for (int k = 0; k < 4; ++k) {
                const int m = v[4 + k];
                c.moves[static_cast<size_t>(k)] =
                    (m >= 0 && m < static_cast<int>(MoveId::Count)) ? static_cast<MoveId>(m) : MoveId::None;
            }
            c.hp = std::max(0, std::min(v[3], c.maxHp()));
            out.push_back(c);
        }
        i = end + 1;
    }
    return out;
}

}  // namespace uri::rpg
