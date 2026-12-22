#include "creatures.h"

#include <cstdio>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace uri::rpg {

// ---------------------------------------------------------------- タイプ
std::string_view typeName(Type t) {
    switch (t) {
        case Type::Normal: return "さと";
        case Type::Fire: return "ひ";
        case Type::Water: return "みず";
        case Type::Grass: return "き";
        case Type::Wind: return "かぜ";
        case Type::Earth: return "つち";
        case Type::Thunder: return "いかずち";
        case Type::Snow: return "ゆき";
        case Type::Metal: return "かね";
        case Type::Light: return "ひかり";
        case Type::Night: return "よる";
        case Type::Spirit: return "たま";
        case Type::Count: break;
    }
    return "？";
}

Color typeColor(Type t) {
    switch (t) {
        case Type::Normal: return hex(0xB09070);
        case Type::Fire: return hex(0xF06030);
        case Type::Water: return hex(0x4890F0);
        case Type::Grass: return hex(0x50B040);
        case Type::Wind: return hex(0x58B8C8);
        case Type::Earth: return hex(0xB08040);
        case Type::Thunder: return hex(0xE0B020);
        case Type::Snow: return hex(0x80C8E8);
        case Type::Metal: return hex(0x8890A8);
        case Type::Light: return hex(0xE8A830);
        case Type::Night: return hex(0x5850A0);
        case Type::Spirit: return hex(0xA060C0);
        case Type::Count: break;
    }
    return 0;
}

namespace {
// こうかばつぐんの あいて (docs/chibigami_zukan.md の ひょう)
bool strongAgainst(Type a, Type d) {
    using T = Type;
    switch (a) {
        case T::Fire: return d == T::Grass || d == T::Metal || d == T::Snow;
        case T::Water: return d == T::Fire || d == T::Earth;
        case T::Grass: return d == T::Water || d == T::Earth;
        case T::Earth: return d == T::Fire || d == T::Thunder || d == T::Metal;
        case T::Wind: return d == T::Grass || d == T::Earth;
        case T::Thunder: return d == T::Water || d == T::Wind || d == T::Metal;
        case T::Snow: return d == T::Grass || d == T::Wind || d == T::Earth;
        case T::Metal: return d == T::Grass || d == T::Snow;
        case T::Light: return d == T::Night || d == T::Spirit;
        case T::Night: return d == T::Light || d == T::Normal;
        case T::Spirit: return d == T::Normal || d == T::Spirit;
        case T::Normal: return d == T::Spirit;
        case T::Count: break;
    }
    return false;
}
}  // namespace

// ばつぐん → 200。おなじ タイプ・あいてが こちらに ばつぐん → 50
int effectiveness(Type a, Type d) {
    if (strongAgainst(a, d)) return 200;
    if (a == d && a != Type::Normal) return 50;
    if (strongAgainst(d, a)) return 50;
    return 100;
}

// ---------------------------------------------------------------- じょうたいへんか
std::string_view statusName(Status s) {
    switch (s) {
        case Status::Poison: return "どく";
        case Status::Burn: return "やけど";
        case Status::Shock: return "しびれ";
        case Status::Sleep: return "ねむり";
        case Status::Chill: return "こごえ";
        default: return "";
    }
}
Color statusColor(Status s) {
    switch (s) {
        case Status::Poison: return hex(0xA050B8);
        case Status::Burn: return hex(0xE06030);
        case Status::Shock: return hex(0xC09010);
        case Status::Sleep: return hex(0x7880A0);
        case Status::Chill: return hex(0x4098C8);
        default: return hex(0x808080);
    }
}
bool statusImmune(Type t, Status s) {
    switch (s) {
        case Status::Poison: return t == Type::Metal || t == Type::Spirit;
        case Status::Burn: return t == Type::Fire;
        case Status::Shock: return t == Type::Thunder;
        case Status::Sleep: return t == Type::Light;
        case Status::Chill: return t == Type::Snow;
        default: return false;
    }
}
std::string moveNote(const MoveDef& m) {
    if (m.status != Status::None)
        return std::string(statusName(m.status)) + (m.effect == MoveEffect::Damage ? std::to_string(m.statusChance) + "%" : "");
    if (m.priority > 0) return "せんこう";
    if (m.sharp) return "きゅうしょ";
    if (m.drain) return "すいとる";
    switch (m.effect) {
        case MoveEffect::LowerAtk: return "こうげき↓";
        case MoveEffect::LowerDef: return "ぼうぎょ↓";
        case MoveEffect::RaiseDef: return "ぼうぎょ↑";
        case MoveEffect::RaiseAtk: return "こうげき↑";
        case MoveEffect::RaiseSpd: return "すばやさ↑";
        case MoveEffect::Heal: return "かいふく";
        default: return "";
    }
}

// ---------------------------------------------------------------- わざ
const MoveDef& moveDef(MoveId m) {
    using E = MoveEffect;
    using St = Status;
    static const MoveDef moves[] = {
        {"ごっつん", Type::Normal, 40, 100, E::Damage},
        {"なだめうた", Type::Normal, 0, 100, E::LowerAtk},
        {"あっかんべー", Type::Normal, 0, 100, E::LowerDef},
        {"いろりび", Type::Fire, 40, 100, E::Damage, St::Burn, 10},
        {"あまつぶ", Type::Water, 40, 100, E::Damage},
        {"ささのは", Type::Grass, 45, 95, E::Damage, St::None, 0, 0, true},
        {"ちょんちょん", Type::Wind, 35, 100, E::Damage},
        {"つむじかぜ", Type::Wind, 40, 100, E::Damage},
        {"どろだんご", Type::Earth, 30, 100, E::Damage},
        {"つめあと", Type::Normal, 40, 100, E::Damage},
        {"かくれんぼ", Type::Normal, 0, 100, E::RaiseDef},
        {"でんぐりがえし", Type::Earth, 35, 90, E::Damage},
        {"かがりび", Type::Fire, 60, 95, E::Damage, St::Burn, 10},
        {"せせらぎ", Type::Water, 60, 100, E::Damage},
        {"ふじづる", Type::Grass, 55, 100, E::Damage},
        {"きつねび", Type::Fire, 75, 95, E::Damage, St::Burn, 20},
        {"ほむら", Type::Fire, 95, 85, E::Damage, St::Burn, 20},
        {"たきおとし", Type::Water, 75, 95, E::Damage},
        {"みずばしら", Type::Water, 95, 85, E::Damage},
        {"このはまい", Type::Grass, 75, 95, E::Damage},
        {"もりのいぶき", Type::Grass, 95, 85, E::Damage},
        {"つちつぶて", Type::Earth, 60, 95, E::Damage},
        {"じなり", Type::Earth, 90, 85, E::Damage},
        {"はばたき", Type::Wind, 60, 100, E::Damage},
        {"もちつき", Type::Normal, 70, 95, E::Damage},
        {"はつひ", Type::Light, 85, 90, E::Damage},
        {"ほたるび", Type::Light, 45, 100, E::Damage},
        {"ひかりのや", Type::Light, 75, 95, E::Damage},
        {"つきかげ", Type::Night, 45, 100, E::Damage},
        {"やみうち", Type::Night, 75, 95, E::Damage, St::None, 0, 0, true},
        {"ひゅーどろ", Type::Spirit, 45, 100, E::Damage},
        {"たたり", Type::Spirit, 80, 90, E::Damage, St::Poison, 20},
        {"かざきり", Type::Wind, 75, 95, E::Damage, St::None, 0, 0, true},
        {"てんぐかぜ", Type::Wind, 95, 85, E::Damage},
        {"もうしん", Type::Earth, 70, 95, E::Damage},
        {"ばけばけ", Type::Night, 0, 100, E::LowerAtk},
        {"ごろごろ", Type::Thunder, 40, 100, E::Damage, St::Shock, 10},
        {"いなびかり", Type::Thunder, 70, 95, E::Damage, St::Shock, 20},
        {"らいめい", Type::Thunder, 95, 85, E::Damage, St::Shock, 30},
        {"ときのこえ", Type::Light, 60, 100, E::Damage},
        {"どろなげ", Type::Earth, 55, 95, E::Damage, St::Poison, 10},
        {"おにのめん", Type::Spirit, 65, 95, E::Damage, St::Poison, 10},
        {"あうん", Type::Normal, 0, 100, E::RaiseDef},
        {"ししまい", Type::Normal, 85, 90, E::Damage},
        {"おいでおいで", Type::Normal, 0, 100, E::LowerAtk},
        {"かなづち", Type::Metal, 50, 100, E::Damage},
        {"たまはがね", Type::Metal, 85, 90, E::Damage},
        {"たちかぜ", Type::Metal, 70, 95, E::Damage, St::None, 0, 0, true},
        {"かがみがえし", Type::Metal, 0, 100, E::RaiseDef},
        {"はなふぶき", Type::Grass, 80, 95, E::Damage},
        {"かぐらまい", Type::Light, 80, 95, E::Damage},
        {"あられ", Type::Snow, 40, 100, E::Damage, St::Chill, 10},
        {"ゆきだま", Type::Snow, 55, 100, E::Damage},
        {"つららおとし", Type::Snow, 75, 95, E::Damage, St::Chill, 20},
        {"ふぶき", Type::Snow, 95, 85, E::Damage, St::Chill, 20},
        {"ほしふり", Type::Night, 90, 85, E::Damage},
        {"ごらいこう", Type::Light, 95, 85, E::Damage},
        {"おおあめ", Type::Water, 70, 95, E::Damage},
        {"こもりうた", Type::Normal, 0, 75, E::Status, St::Sleep, 100},
        {"ゆめさそい", Type::Night, 0, 75, E::Status, St::Sleep, 100},
        {"どくけむり", Type::Grass, 0, 90, E::Status, St::Poison, 100},
        {"しびれきのこ", Type::Grass, 0, 85, E::Status, St::Shock, 100},
        {"びりびり", Type::Thunder, 0, 90, E::Status, St::Shock, 100},
        {"うずみび", Type::Fire, 0, 85, E::Status, St::Burn, 100},
        {"しもばしら", Type::Snow, 0, 90, E::Status, St::Chill, 100},
        {"ひなたぼっこ", Type::Light, 0, 100, E::Heal},
        {"いずみのめぐみ", Type::Water, 0, 100, E::Heal},
        {"おまつりさわぎ", Type::Normal, 0, 100, E::RaiseAtk},
        {"やいばとぎ", Type::Metal, 0, 100, E::RaiseAtk},
        {"はやあし", Type::Wind, 0, 100, E::RaiseSpd},
        {"はやて", Type::Wind, 45, 100, E::Damage, St::None, 0, 1},
        {"いだてん", Type::Normal, 45, 100, E::Damage, St::None, 0, 1},
        {"すいあげる", Type::Grass, 60, 100, E::Damage, St::None, 0, 0, false, true},
        {"たまくらい", Type::Spirit, 60, 100, E::Damage, St::None, 0, 0, false, true},
    };
    static_assert(std::size(moves) == static_cast<size_t>(MoveId::Count));
    return moves[static_cast<int>(m)];
}

// ---------------------------------------------------------------- しゅぞく
// しんかした すがたは まえの すがたの わざも おぼえている (やせいで でてきた とき用)
namespace {
// じょうたいへんか などの わざは タイプごとに きめて、みんなの おぼえる わざに たす。
// しんかの かぞく (いちばん まえの すがた) ごとに 2とおり あって、おなじ タイプでも すこし ちがう
void addTacticalMoves(std::vector<SpeciesDef>& v) {
    using M = MoveId;
    static const std::vector<LearnEntry> table[static_cast<size_t>(Type::Count)][2] = {
        {{{12, M::Komoriuta}, {26, M::Idaten}}, {{15, M::Omatsurisawagi}, {28, M::Komoriuta}}},      // さと
        {{{13, M::Uzumibi}, {30, M::Omatsurisawagi}}, {{17, M::Uzumibi}, {27, M::Hayaashi}}},        // ひ
        {{{15, M::Izuminomegumi}}, {{18, M::Izuminomegumi}, {27, M::Omatsurisawagi}}},               // みず
        {{{13, M::Shibirekinoko}, {26, M::Suiageru}}, {{13, M::Dokukemuri}, {26, M::Suiageru}}},     // き
        {{{12, M::Hayate}, {25, M::Hayaashi}}, {{14, M::Hayaashi}, {24, M::Hayate}}},                // かぜ
        {{{17, M::Omatsurisawagi}}, {{18, M::Dokukemuri}}},                                          // つち
        {{{14, M::Biribiri}, {28, M::Hayaashi}}, {{18, M::Biribiri}, {28, M::Idaten}}},              // いかずち
        {{{14, M::Shimobashira}, {29, M::Izuminomegumi}}, {{18, M::Shimobashira}, {30, M::Komoriuta}}}, // ゆき
        {{{16, M::Yaibatogi}}, {{19, M::Yaibatogi}, {29, M::Idaten}}},                               // かね
        {{{15, M::Hinatabokko}}, {{18, M::Hinatabokko}, {27, M::Hayaashi}}},                         // ひかり
        {{{14, M::Yumesasoi}, {29, M::Hayate}}, {{18, M::Dokukemuri}, {30, M::Yumesasoi}}},          // よる
        {{{15, M::Tamakurai}, {28, M::Yumesasoi}}, {{17, M::Tamakurai}, {27, M::Uzumibi}}},          // たま
    };
    std::vector<size_t> root(v.size());
    for (size_t i = 0; i < v.size(); ++i) root[i] = i;
    for (int pass = 0; pass < 3; ++pass)
        for (size_t i = 0; i < v.size(); ++i)
            if (v[i].evolvesTo != SpeciesId::None) root[static_cast<size_t>(v[i].evolvesTo)] = root[i];
    int count[static_cast<size_t>(Type::Count)] = {};
    std::vector<int> pick(v.size(), 0);
    for (size_t i = 0; i < v.size(); ++i)
        if (root[i] == i) pick[i] = count[static_cast<size_t>(v[i].type)]++ % 2;
    for (size_t i = 0; i < v.size(); ++i) {
        auto& learn = v[i].learn;
        for (LearnEntry e : table[static_cast<size_t>(v[i].type)][pick[root[i]]]) {
            auto taken = [&](int lv) { return std::any_of(learn.begin(), learn.end(), [&](const LearnEntry& o) { return o.level == lv; }); };
            while (taken(e.level)) ++e.level;
            learn.push_back(e);
        }
        std::stable_sort(learn.begin(), learn.end(), [](const LearnEntry& a, const LearnEntry& b) { return a.level < b.level; });
    }
}
}  // namespace

const SpeciesDef& speciesDef(SpeciesId s) {
    using M = MoveId;
    using S = SpeciesId;
    static const SpeciesDef defs[] = {
        {"ほのこ", Type::Fire, 41, 55, 40, 62, 62, "しっぽの ほのおで みんなを\nあたためる げんきな ちびがみ。",
         {{1, M::Scratch}, {1, M::Growl}, {5, M::Ember}, {10, M::Fireball}}, S::Homurako, 16},
        {"しずまる", Type::Water, 48, 45, 60, 40, 62, "あさつゆから うまれた ちびがみ。\nおっとりして がまんづよい。",
         {{1, M::Tackle}, {1, M::Curl}, {5, M::WaterGun}, {10, M::WaterPulse}}, S::Mikumaru, 16},
        {"めぶき", Type::Grass, 46, 51, 50, 44, 62, "あたまの ふたばで おひさまを\nあびるのが だいすき。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::LeafCutter}, {10, M::VineWhip}}, S::Kodamaru, 16},
        {"ころもち", Type::Normal, 50, 40, 45, 35, 45, "おもちに やどった ちびがみ。\nさわると もちもち している。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Roll}, {14, M::Mochitsuki}}, S::Kagamimochi, 20},
        {"ちゅんぴ", Type::Wind, 35, 45, 35, 56, 50, "たんぼの うえを とびまわる\nにぎやかな ちびがみ。",
         {{1, M::Peck}, {1, M::Growl}, {7, M::Gust}, {15, M::Habataki}}, S::Fukurasuzu, 18},
        {"どんぐりん", Type::Grass, 40, 42, 55, 30, 50, "ぼうしを とられると\nおこって ころがりだす。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::LeafCutter}, {16, M::VineWhip}}, S::Kashiwamori, 24},
        {"もぐっち", Type::Earth, 45, 50, 45, 35, 55, "はたけの つちを ふかふかに\nしてくれる はたらきもの。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::MudSlap}, {14, M::Tsubute}}, S::Moguradon, 20},

        {"ほむらこ", Type::Fire, 58, 72, 55, 80, 142, "ほのおの しっぽが 2ほんに ふえた。\nいたずらずきで すばしっこい。",
         {{1, M::Scratch}, {1, M::Growl}, {5, M::Ember}, {10, M::Fireball}, {20, M::Kitsunebi}}, S::Ukanobi, 36},
        {"うかのび", Type::Fire, 78, 96, 72, 100, 240, "みのりの ひを ともす いなりの かみ。\nかれが いる たは よく みのる。",
         {{1, M::Ember}, {1, M::Fireball}, {20, M::Kitsunebi}, {40, M::Homura}}},
        {"みくまる", Type::Water, 66, 60, 78, 55, 142, "やまの みずを たんぼに\nくばって まわる ちびがみ。",
         {{1, M::Tackle}, {1, M::Curl}, {5, M::WaterGun}, {10, M::WaterPulse}, {20, M::Takiotoshi}}, S::Mizuhame, 36},
        {"みずはめ", Type::Water, 90, 80, 100, 70, 240, "ひとふりで かれた いどに\nみずを わかせる みずの かみ。",
         {{1, M::WaterGun}, {1, M::WaterPulse}, {20, M::Takiotoshi}, {40, M::Mizubashira}}},
        {"こだまる", Type::Grass, 62, 68, 66, 58, 142, "もりで よぶと こえを まねして\nかえしてくる こだまの ちびがみ。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::LeafCutter}, {10, M::VineWhip}, {20, M::Konohamai}}, S::Himorogi, 36},
        {"ひもろぎ", Type::Grass, 86, 90, 88, 72, 240, "せなかの ごしんぼくに\nちいさな かみさまが あつまる。",
         {{1, M::LeafCutter}, {1, M::VineWhip}, {20, M::Konohamai}, {40, M::MoriNoIbuki}}},
        {"かがみもち", Type::Normal, 76, 58, 66, 45, 140, "おしょうがつに としがみさまを\nまっている めでたい ちびがみ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Roll}, {14, M::Mochitsuki}}, S::Toshigami, 38},
        {"としがみ", Type::Normal, 100, 80, 92, 60, 230, "1ねんの しあわせを はこんでくる\nおしょうがつの かみさま。",
         {{1, M::Roll}, {1, M::Mochitsuki}, {38, M::Hatsuhi}}},
        {"ふくらすず", Type::Wind, 62, 68, 56, 84, 135, "ふゆに まんまるく ふくらんで\nあたたまる すずめの ちびがみ。",
         {{1, M::Peck}, {1, M::Growl}, {7, M::Gust}, {15, M::Habataki}}},
        {"かしわもり", Type::Grass, 70, 66, 86, 42, 140, "おおきな かしわの はっぱで\nみんなを つつみこむ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::LeafCutter}, {16, M::VineWhip}, {28, M::Konohamai}}},
        {"もぐらどん", Type::Earth, 68, 76, 66, 48, 140, "じめんの したに まちを つくる\nはちまきの おやかた。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::MudSlap}, {14, M::Tsubute}}, S::Haniyasu, 40},
        {"はにやす", Type::Earth, 92, 98, 88, 56, 230, "ねんどを こねて なんでも つくる\nつちの かみさま。",
         {{1, M::MudSlap}, {1, M::Tsubute}, {42, M::Jinari}}},

        // ---- もりの ちびがみ
        {"うりぼー", Type::Earth, 44, 56, 42, 52, 58, "しまもようの せなかで\nまっすぐ はしる いのししの こ。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::MudSlap}, {12, M::Moushin}}, S::Inoshin, 20},
        {"いのしん", Type::Earth, 64, 78, 58, 70, 145, "いちど はしりだしたら\nだれにも とめられない。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::MudSlap}, {12, M::Moushin}, {26, M::Tsubute}}, S::Gooujishi, 38},
        {"ごおうじし", Type::Earth, 88, 100, 80, 90, 235, "けがを なおす ちからを もつ\nこがねの たてがみの いのしし。",
         {{1, M::Moushin}, {1, M::Tsubute}, {40, M::Jinari}}},
        {"ほたるっこ", Type::Light, 38, 40, 38, 60, 55, "きれいな かわの そばで\nぽわっと ひかる。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Hotarubi}, {14, M::Curl}}, S::Hikaribotaru, 22},
        {"ひかりぼたる", Type::Light, 62, 62, 58, 90, 150, "なかまと いっしょに\nひかりの かわを つくる。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Hotarubi}, {14, M::Curl}, {24, M::Hikarinoya}}},
        {"ほうほう", Type::Night, 45, 45, 45, 50, 56, "ほうほうと ないて\nよるが きたことを しらせる。",
         {{1, M::Peck}, {1, M::Growl}, {6, M::Tsukikage}, {14, M::Gust}}, S::Fukurouji, 24},
        {"ふくろうじ", Type::Night, 75, 70, 68, 62, 150, "よるの もりの ものしり。\nめがねは じぶんで つくった。",
         {{1, M::Peck}, {1, M::Growl}, {6, M::Tsukikage}, {14, M::Gust}, {26, M::Yamiuchi}}},
        {"ぽんぽこ", Type::Night, 50, 48, 48, 44, 56, "あたまに はっぱを のせると\nなにかに ばけられる…らしい。",
         {{1, M::Tackle}, {1, M::Bakebake}, {7, M::Tsukikage}, {15, M::Roll}}, S::Haratsuzumi, 28},
        {"はらつづみ", Type::Night, 82, 74, 72, 60, 155, "つきよに おなかを たたくと\nもりじゅうが おどりだす。",
         {{1, M::Tackle}, {1, M::Bakebake}, {7, M::Tsukikage}, {15, M::Roll}, {30, M::Yamiuchi}}},
        {"からすっこ", Type::Wind, 38, 52, 36, 58, 54, "ひかる ものを みつけると\nあつめずには いられない。",
         {{1, M::Peck}, {1, M::Leer}, {7, M::Gust}, {13, M::Habataki}}, S::Karasuten, 24},
        {"からすてん", Type::Wind, 60, 74, 54, 82, 145, "やまで しゅぎょうする\nはやわざの めいじん。",
         {{1, M::Peck}, {1, M::Leer}, {7, M::Gust}, {13, M::Habataki}, {26, M::Kazakiri}}, S::Ootengu, 42},
        {"おおてんぐ", Type::Wind, 84, 98, 76, 100, 240, "やつでの うちわ ひとふりで\nおおかぜを おこす やまの かみ。",
         {{1, M::Habataki}, {1, M::Kazakiri}, {44, M::Tengukaze}}},
        {"ひとだま", Type::Spirit, 36, 48, 36, 56, 55, "ふわふわ ただよう\nちいさな たましいの ひかり。",
         {{1, M::Leer}, {1, M::Hyudoro}, {10, M::Bakebake}, {15, M::Ember}}, S::Onibi, 20},
        {"おにび", Type::Spirit, 58, 70, 54, 76, 145, "あおい ひで よみちを てらす。\nこわがりの ひとが すき。",
         {{1, M::Leer}, {1, M::Hyudoro}, {10, M::Bakebake}, {15, M::Ember}, {24, M::Tatari}}, S::Mitama, 40},
        {"みたま", Type::Spirit, 82, 94, 76, 96, 235, "まつられて しずかに\nみんなを みまもる たましい。",
         {{1, M::Hyudoro}, {1, M::Tatari}, {42, M::Kitsunebi}}},

        // ---- かわせの さと
        {"かわっぱ", Type::Water, 50, 55, 50, 45, 58, "きゅうりが だいこうぶつ。\nおさらが かわくと げんきが なくなる。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::WaterGun}, {14, M::WaterPulse}}, S::Kawanonushi, 30},
        {"かわのぬし", Type::Water, 85, 88, 80, 58, 160, "おおきな かわを おさめる。\nすもうを とらせたら むてき。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::WaterGun}, {14, M::WaterPulse}, {32, M::Takiotoshi}}},
        {"しじみん", Type::Water, 40, 40, 65, 30, 52, "からを ぱくぱく あけて\nあいさつ する。",
         {{1, M::Tackle}, {1, M::Curl}, {7, M::WaterGun}, {15, M::WaterPulse}}, S::Hamagurime, 26},
        {"はまぐりめ", Type::Water, 70, 62, 95, 40, 150, "いきを はくと うみの うえに\nまぼろしの まちが うかぶ。",
         {{1, M::Tackle}, {1, M::Curl}, {7, M::WaterGun}, {15, M::WaterPulse}, {28, M::Takiotoshi}}},
        {"ごろすけ", Type::Thunder, 40, 50, 38, 60, 56, "たいこを たたくと\nゴロゴロ かみなりが なる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Gorogoro}, {16, M::Roll}}, S::Raiko, 22},
        {"らいこ", Type::Thunder, 60, 70, 55, 80, 145, "くもに のって\nそらの うえで かけっこ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Gorogoro}, {16, M::Roll}, {24, M::Inabikari}}, S::Narukami, 44},
        {"なるかみ", Type::Thunder, 82, 98, 72, 104, 240, "なりひびく かみなりで\nなつの おとずれを つげる。",
         {{1, M::Gorogoro}, {1, M::Inabikari}, {46, M::Raimei}}},

        // ---- いなほの あぜみち
        {"いなほっこ", Type::Grass, 45, 45, 45, 40, 50, "たんぼで ゆれる ちいさな いなほ。\nみのると おもくて うつむく。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::LeafCutter}, {13, M::VineWhip}, {22, M::Konohamai}}, S::Kuebiko, 30},
        {"くえびこ", Type::Grass, 80, 70, 85, 45, 155, "あるけないが せかいの ことを\nなんでも しっている かかしの かみ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::LeafCutter}, {13, M::VineWhip}, {22, M::Konohamai}, {34, M::MoriNoIbuki}}},
        {"どろんこ", Type::Earth, 50, 50, 45, 30, 50, "どろあそびが だいすき。\nあめの ひは とっても げんき。",
         {{1, M::Tackle}, {1, M::MudSlap}, {8, M::Roll}, {14, M::Doronage}, {22, M::Tsubute}}, S::Dorotabou, 26},
        {"どろたぼう", Type::Earth, 90, 85, 75, 40, 150, "「たを かえせ〜」と さけぶ。\nたんぼを だいじに しないと おこる。",
         {{1, M::Tackle}, {1, M::MudSlap}, {8, M::Roll}, {14, M::Doronage}, {22, M::Tsubute}, {30, M::Jinari}}},
        {"つるりん", Type::Grass, 40, 45, 45, 50, 48, "なんにでも くるくる まきつく。\nほどくのが にがて。",
         {{1, M::Tackle}, {1, M::Leer}, {5, M::VineWhip}, {12, M::LeafCutter}, {20, M::Konohamai}}, S::Kazurahime, 26},
        {"かずらひめ", Type::Grass, 70, 80, 70, 80, 150, "つるで やまの みちを\nつないで まわる ひめ。",
         {{1, M::Tackle}, {1, M::Leer}, {5, M::VineWhip}, {12, M::LeafCutter}, {20, M::Konohamai}, {32, M::MoriNoIbuki}}},
        {"くるっぽ", Type::Wind, 40, 45, 40, 56, 48, "くるっぽー と ないて あいさつ。\nむねの にじいろが じまん。",
         {{1, M::Peck}, {1, M::Growl}, {6, M::Gust}, {14, M::Habataki}}, S::Yahatabato, 28},
        {"やはたばと", Type::Wind, 70, 75, 65, 90, 150, "やしろの つかいの はと。\nへいわの しるしを とどける。",
         {{1, M::Peck}, {1, M::Growl}, {6, M::Gust}, {14, M::Habataki}, {30, M::Kazakiri}}},
        {"ひよっこ", Type::Light, 35, 40, 35, 50, 45, "あさ いちばんに おきる。\nみんなを おこして まわる。",
         {{1, M::Peck}, {1, M::Growl}, {7, M::Hotarubi}, {15, M::Tokinokoe}}, S::Nagonaki, 30},
        {"ながなき", Type::Light, 70, 80, 60, 85, 155, "ながく なく こえで\nおひさまを よびだす にわとり。",
         {{1, M::Peck}, {1, M::Growl}, {7, M::Hotarubi}, {15, M::Tokinokoe}, {32, M::Hikarinoya}, {44, M::Hatsuhi}}},
        {"てるてる", Type::Light, 40, 35, 45, 45, 45, "あしたは はれに なあれ。\nのきさきで ゆらゆら。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Hotarubi}, {14, M::Tokinokoe}}, S::Teruterusama, 24},
        {"てるてるさま", Type::Light, 70, 60, 80, 70, 145, "ねがうと あまぐもを\nおいはらって くれる。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Hotarubi}, {14, M::Tokinokoe}, {26, M::Hikarinoya}}},
        {"かまどん", Type::Fire, 45, 50, 50, 35, 52, "ごはんを たく ひが だいすき。\nおなかの なかは いつも ぽかぽか。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Ember}, {14, M::Fireball}, {22, M::Kitsunebi}}, S::Hettsui, 28},
        {"へっつい", Type::Fire, 80, 90, 85, 45, 155, "いえの かまどを まもる かみ。\nおこると とっても あつい。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Ember}, {14, M::Fireball}, {22, M::Kitsunebi}, {32, M::Homura}}},
        {"ちょうちび", Type::Fire, 40, 45, 40, 50, 50, "ぼんやり ゆれる ちょうちんの こ。\nくらい みちを てらして くれる。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Ember}, {12, M::Fireball}, {20, M::Kitsunebi}}, S::Matsuribi, 26},
        {"まつりび", Type::Fire, 70, 80, 65, 85, 150, "なつまつりの よるに\nどこからか あらわれる。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Ember}, {12, M::Fireball}, {20, M::Kitsunebi}, {30, M::Homura}}},
        {"おめんこ", Type::Spirit, 40, 45, 40, 45, 50, "おまつりの おめんに\nこころが やどった。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::Hyudoro}, {12, M::Bakebake}}, S::Hyottoko, 18},
        {"ひょっとこ", Type::Spirit, 60, 65, 55, 60, 110, "くちを とがらせて ひを ふく。\nおどりが じょうず。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::Hyudoro}, {12, M::Bakebake}, {18, M::Ember}, {24, M::Onimen}}, S::Hannyamen, 38},
        {"はんにゃめん", Type::Spirit, 80, 100, 70, 80, 210, "つよい おもいを うつした\nこわい おめん。 ほんとうは やさしい。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::Hyudoro}, {12, M::Bakebake}, {18, M::Ember}, {24, M::Onimen}, {40, M::Tatari}}},
        {"まねきっこ", Type::Normal, 45, 40, 40, 55, 50, "かたてを あげて\nおきゃくを よぶ。",
         {{1, M::Scratch}, {1, M::Growl}, {8, M::Oideoide}, {15, M::Mochitsuki}}, S::Manekineko, 24},
        {"まねきねこ", Type::Normal, 75, 65, 65, 85, 150, "りょうてを あげると\nふくが どっさり やってくる。",
         {{1, M::Scratch}, {1, M::Growl}, {8, M::Oideoide}, {15, M::Mochitsuki}, {30, M::Shishimai}}},
        {"こまっこ", Type::Normal, 45, 50, 45, 45, 50, "じんじゃの いりぐちで\nしゅぎょう ちゅうの こいぬ。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Aun}, {13, M::Scratch}, {17, M::Mochitsuki}}, S::Komainu, 20},
        {"こまいぬ", Type::Normal, 65, 70, 70, 60, 120, "あ と うん の ふたりで\nやしろを まもる。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Aun}, {13, M::Scratch}, {17, M::Mochitsuki}, {28, M::Tsubute}}, S::Aunjishi, 38},
        {"あうんじし", Type::Normal, 90, 95, 90, 75, 215, "やしろに わるい ものを\nけっして いれない しし。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Aun}, {13, M::Scratch}, {17, M::Mochitsuki}, {28, M::Tsubute}, {40, M::Shishimai}}},

        // ---- ほのおの やま
        {"ちびまぐ", Type::Fire, 45, 50, 60, 25, 52, "あつい いしの なかで\nすやすや ねむっている。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Ember}, {12, M::MudSlap}, {18, M::Fireball}}, S::Iwahomura, 25},
        {"いわほむら", Type::Fire, 70, 75, 85, 35, 135, "ゆっくり ながれて\nあたらしい みちを つくる。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Ember}, {12, M::MudSlap}, {18, M::Fireball}, {25, M::Tsubute}, {32, M::Kitsunebi}},
         S::Takeiwa, 45},
        {"たけいわ", Type::Fire, 95, 105, 110, 45, 230, "ひの やまを しずめる\nちからもちの かみ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Ember}, {12, M::MudSlap}, {18, M::Fireball}, {25, M::Tsubute}, {32, M::Kitsunebi},
          {45, M::Jinari}, {50, M::Homura}}},
        {"ひうちっこ", Type::Fire, 40, 50, 50, 45, 50, "ぶつかると カチッと\nひばなが でる。",
         {{1, M::Tackle}, {1, M::Leer}, {5, M::Ember}, {11, M::Roll}, {17, M::Fireball}}, S::Hikirine, 22},
        {"ひきりね", Type::Fire, 60, 70, 60, 65, 125, "きを こすって\nきよらかな ひを おこす。",
         {{1, M::Tackle}, {1, M::Leer}, {5, M::Ember}, {11, M::Roll}, {17, M::Fireball}, {24, M::Kitsunebi}}, S::Imibi, 40},
        {"いみび", Type::Fire, 80, 95, 75, 95, 220, "けがれを もやす\nまっしろな ほのお。",
         {{1, M::Tackle}, {1, M::Leer}, {5, M::Ember}, {11, M::Roll}, {17, M::Fireball}, {24, M::Kitsunebi}, {42, M::Homura}}},
        {"ころいし", Type::Earth, 45, 45, 65, 25, 48, "かわらで ころころ。\nけっこう がんこ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::MudSlap}, {12, M::Roll}, {18, M::Tsubute}}, S::Iwakura, 22},
        {"いわくら", Type::Earth, 70, 70, 95, 30, 130, "かみが やどる おおいわ。\nしめなわが じまん。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::MudSlap}, {12, M::Roll}, {18, M::Tsubute}, {26, M::Aun}, {34, M::Moushin}},
         S::Iwanagame, 42},
        {"いわながめ", Type::Earth, 100, 80, 125, 40, 225, "どんな こうげきにも\nびくとも しない いわの ひめ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::MudSlap}, {12, M::Roll}, {18, M::Tsubute}, {26, M::Aun}, {34, M::Moushin}, {44, M::Jinari}}},
        {"どんどび", Type::Fire, 65, 80, 60, 70, 150, "おしょうがつの かざりを もやして\nいちねんの ぶじを いのる。",
         {{1, M::Ember}, {1, M::Growl}, {10, M::Fireball}, {20, M::Kitsunebi}, {30, M::Tokinokoe}, {38, M::Homura}}},
        {"ふいごん", Type::Metal, 45, 50, 50, 40, 52, "ふーふー かぜを おくって\nひを つよく する。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Kanazuchi}, {14, M::Ember}, {22, M::Fireball}}, S::Mahitotsu, 34},
        {"まひとつ", Type::Metal, 85, 100, 90, 55, 170, "ひとつめで てつの いろを\nみきわめる かじの かみ。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Kanazuchi}, {14, M::Ember}, {22, M::Fireball}, {36, M::Tamahagane}}},

        // ---- かみなり とうげ
        {"びりっこ", Type::Thunder, 35, 40, 35, 60, 48, "さわると ぴりっ。\nふゆは とくに げんき。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Gorogoro}, {12, M::Peck}, {18, M::Inabikari}}, S::Inazuma, 20},
        {"いなずま", Type::Thunder, 55, 65, 50, 85, 120, "いねを みのらせる\nひかりと いわれる。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Gorogoro}, {12, M::Peck}, {18, M::Inabikari}, {30, M::Kazakiri}}, S::Mikazuchi, 42},
        {"みかづち", Type::Thunder, 85, 105, 80, 100, 230, "つるぎの うえに すわる\nつよい いかずちの かみ。",
         {{1, M::Tackle}, {1, M::Growl}, {5, M::Gorogoro}, {12, M::Peck}, {18, M::Inabikari}, {30, M::Kazakiri}, {44, M::Raimei}}},
        {"らいてん", Type::Thunder, 45, 50, 40, 60, 52, "かみなりの ひに\nそらから おちてきた。",
         {{1, M::Scratch}, {1, M::Growl}, {6, M::Gorogoro}, {14, M::Roll}, {20, M::Inabikari}}, S::Raijuu, 28},
        {"らいじゅう", Type::Thunder, 75, 85, 65, 95, 160, "いなずまと いっしょに\nそらを かけまわる。",
         {{1, M::Scratch}, {1, M::Growl}, {6, M::Gorogoro}, {14, M::Roll}, {20, M::Inabikari}, {32, M::Raimei}}},
        {"くもびり", Type::Thunder, 60, 65, 60, 55, 140, "もくもく ふくらむと\nたまに ぴかっと ひかる。",
         {{1, M::Gust}, {1, M::Gorogoro}, {12, M::WaterGun}, {20, M::Inabikari}, {30, M::Habataki}, {40, M::Raimei}}},
        {"へそとり", Type::Thunder, 55, 75, 55, 75, 140, "おなかを だして ねていると\nやってくる。 ごようじん。",
         {{1, M::Scratch}, {1, M::Leer}, {10, M::Gorogoro}, {18, M::Mochitsuki}, {26, M::Inabikari}, {36, M::Yamiuchi}}},
        {"しでっぴ", Type::Thunder, 40, 45, 45, 50, 50, "いなずまの かたちの かみ。\nしめなわで ゆれている。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::Gorogoro}, {13, M::Hotarubi}, {20, M::Inabikari}}, S::Oonusa, 30},
        {"おおぬさ", Type::Thunder, 70, 80, 75, 80, 160, "ひと ふりで\nけがれを はらう。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::Gorogoro}, {13, M::Hotarubi}, {20, M::Inabikari}, {32, M::Hikarinoya}, {40, M::Raimei}}},
        {"たこっぴ", Type::Wind, 40, 45, 40, 55, 48, "かぜが ふくと\nうれしくて あがる。",
         {{1, M::Tackle}, {1, M::Gust}, {8, M::Peck}, {14, M::Habataki}}, S::Yakkodako, 25},
        {"やっこだこ", Type::Wind, 65, 75, 65, 85, 140, "りょうてを ひろげて\nそらを まもる。",
         {{1, M::Tackle}, {1, M::Gust}, {8, M::Peck}, {14, M::Habataki}, {27, M::Kazakiri}}},

        // ---- なるかみの さと
        {"べこっこ", Type::Normal, 50, 45, 50, 40, 50, "くびを ゆらゆら。\nうなずくのが とくい。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Curl}, {13, M::Mochitsuki}}, S::Akabeko, 22},
        {"あかべこ", Type::Normal, 85, 70, 80, 55, 145, "わざわいを せおって\nはこんで くれる あかい うし。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Curl}, {13, M::Mochitsuki}, {30, M::Shishimai}}},
        {"ころだるま", Type::Normal, 50, 45, 55, 30, 50, "なんど たおされても\nおきあがる。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Roll}, {15, M::Aun}, {20, M::Mochitsuki}}, S::Oodaruma, 30},
        {"おおだるま", Type::Normal, 95, 80, 90, 35, 160, "ねがいが かなうと\nもう かたほうの めが はいる。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Roll}, {15, M::Aun}, {20, M::Mochitsuki}, {32, M::Shishimai}}},

        // ---- くろがね こうざん
        {"こがたな", Type::Metal, 40, 60, 45, 55, 52, "とがった ものを みると\nきりたくなる。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::Kanazuchi}, {13, M::Peck}, {19, M::Tachikaze}}, S::Tachimaru, 22},
        {"たちまる", Type::Metal, 60, 85, 65, 70, 135, "まっすぐな こころの\nちいさな さむらい。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::Kanazuchi}, {13, M::Peck}, {19, M::Tachikaze}, {30, M::Kazakiri}},
         S::Futsunomitama, 42},
        {"ふつのみたま", Type::Metal, 80, 115, 85, 95, 235, "ひと ふりで\nわざわいを たちきる かみの つるぎ。",
         {{1, M::Scratch}, {1, M::Leer}, {6, M::Kanazuchi}, {13, M::Peck}, {19, M::Tachikaze}, {30, M::Kazakiri},
          {44, M::Tamahagane}}},
        {"かがみっこ", Type::Metal, 50, 40, 60, 45, 55, "ぴかぴかに みがくと\nよろこぶ。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Kagamigaeshi}, {20, M::Kanazuchi}}, S::Masokagami, 32},
        {"まそかがみ", Type::Metal, 80, 70, 95, 70, 160, "こころの なかまで\nうつしだす。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Kagamigaeshi}, {20, M::Kanazuchi}, {33, M::Hikarinoya},
          {40, M::Tamahagane}}},
        {"こばんっこ", Type::Metal, 45, 45, 55, 65, 60, "ちゃりんと ころがる。\nみつけると いい ことが ある。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Roll}, {15, M::Kanazuchi}}, S::Senryou, 30},
        {"せんりょう", Type::Metal, 85, 70, 100, 50, 165, "あけると しあわせに\nなれる という。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Roll}, {15, M::Kanazuchi}, {30, M::Kagamigaeshi}, {38, M::Tamahagane}}},
        {"かぶとっこ", Type::Metal, 65, 75, 90, 45, 150, "こどもの ひに かざられて\nみんなを まもる。",
         {{1, M::Tackle}, {1, M::Leer}, {9, M::Kanazuchi}, {16, M::Kagamigaeshi}, {24, M::Tachikaze}, {34, M::Tamahagane}}},
        {"はにわっこ", Type::Earth, 50, 45, 60, 35, 54, "ぽっかり あいた くちで\nうたう。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::MudSlap}, {13, M::Curl}, {19, M::Tsubute}}, S::Haniwahei, 30},
        {"はにわへい", Type::Earth, 80, 85, 95, 45, 160, "むかしの おうさまを\nいまも まもっている。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::MudSlap}, {13, M::Curl}, {19, M::Tsubute}, {30, M::Kanazuchi}, {38, M::Moushin}}},
        {"なまずん", Type::Earth, 60, 50, 50, 40, 56, "ひげで じめんの ゆれを\nかんじとる。",
         {{1, M::Tackle}, {1, M::WaterGun}, {7, M::MudSlap}, {14, M::WaterPulse}, {21, M::Tsubute}}, S::Oonamazu, 30},
        {"おおなまず", Type::Earth, 100, 85, 75, 45, 165, "かなめいしで おさえられている\nあばれもの。",
         {{1, M::Tackle}, {1, M::WaterGun}, {7, M::MudSlap}, {14, M::WaterPulse}, {21, M::Tsubute}, {32, M::Jinari}}},
        {"こうもりん", Type::Night, 40, 45, 35, 65, 50, "さかさまで ねる。\nくらい ところが すき。",
         {{1, M::Peck}, {1, M::Leer}, {6, M::Tsukikage}, {13, M::Gust}, {20, M::Bakebake}}, S::Yorunotobari, 26},
        {"よるのとばり", Type::Night, 70, 75, 60, 95, 150, "つばさを ひろげると\nよるに なる。",
         {{1, M::Peck}, {1, M::Leer}, {6, M::Tsukikage}, {13, M::Gust}, {20, M::Bakebake}, {27, M::Yamiuchi}, {36, M::Habataki}}},

        // ---- たたらの まち
        {"ちゃがまる", Type::Metal, 55, 45, 60, 35, 55, "ゆが わくと\nしっぽが でる。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Ember}, {14, M::Kanazuchi}, {20, M::Bakebake}}, S::Bunbuku, 28},
        {"ぶんぶく", Type::Metal, 85, 70, 85, 60, 160, "つなわたりが とくい。\nふくを わけて くれる。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Ember}, {14, M::Kanazuchi}, {20, M::Bakebake}, {29, M::Shishimai},
          {36, M::Tamahagane}}},
        {"すずりん", Type::Metal, 45, 40, 50, 60, 52, "ちりんと なって\nかみさまを よぶ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Hotarubi}, {13, M::Kanazuchi}}, S::Kagurasuzu, 24},
        {"かぐらすず", Type::Metal, 70, 70, 70, 85, 145, "おどると しゃらしゃら\nおとが ふりそそぐ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Hotarubi}, {13, M::Kanazuchi}, {25, M::Tokinokoe}, {33, M::Hikarinoya}}},
        {"ほうきっこ", Type::Normal, 45, 45, 45, 55, 50, "おそうじ だいすき。\nほこりを みると はしゃぐ。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Scratch}, {14, M::Habataki}}, S::Hahakigami, 24},
        {"ははきがみ", Type::Normal, 75, 70, 70, 80, 145, "わるい ものを はきだし\nあかちゃんを まもる。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Scratch}, {14, M::Habataki}, {25, M::Mochitsuki}, {34, M::Kazakiri}}},
        {"わらしっこ", Type::Normal, 45, 45, 40, 60, 52, "いつのまにか あそびの わに\nまざっている。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Curl}, {14, M::Hyudoro}}, S::Zashikiwarashi, 28},
        {"ざしきわらし", Type::Normal, 75, 70, 65, 90, 160, "すみついた いえは\nさかえる という。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Curl}, {14, M::Hyudoro}, {28, M::Mochitsuki}, {36, M::Tatari}}},

        // ---- かざはやの はら
        {"そよりん", Type::Wind, 40, 40, 40, 65, 50, "ほっぺを なでて いく\nやさしい かぜ。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Growl}, {13, M::Habataki}}, S::Tsumuji, 20},
        {"つむじ", Type::Wind, 60, 65, 55, 90, 125, "くるくる まわって\nおちばを まきあげる。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Growl}, {13, M::Habataki}, {24, M::Kazakiri}}, S::Shinatobe, 40},
        {"しなとべ", Type::Wind, 85, 90, 75, 115, 230, "あさの きりを ふきはらう\nかぜの めがみ。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Growl}, {13, M::Habataki}, {24, M::Kazakiri}, {42, M::Tengukaze}}},
        {"くるりん", Type::Wind, 40, 45, 45, 60, 52, "かぜを うけると\nくるくる まわる。",
         {{1, M::Tackle}, {1, M::Gust}, {8, M::Roll}, {14, M::Habataki}}, S::Kazaguruma, 22},
        {"かざぐるま", Type::Wind, 70, 75, 75, 80, 150, "まわると まわりの かぜを\nあやつる おおきな ふうしゃ。",
         {{1, M::Tackle}, {1, M::Gust}, {8, M::Roll}, {14, M::Habataki}, {26, M::Kazakiri}, {38, M::Tengukaze}}},
        {"つるっこ", Type::Wind, 45, 45, 40, 55, 54, "ほそい あしで\nちょこちょこ あるく。",
         {{1, M::Peck}, {1, M::Growl}, {8, M::Gust}, {15, M::Habataki}, {22, M::Tokinokoe}}, S::Sennezuru, 34},
        {"せんねづる", Type::Wind, 85, 85, 75, 95, 175, "せんねん いきると いわれる\nめでたい つる。",
         {{1, M::Peck}, {1, M::Growl}, {8, M::Gust}, {15, M::Habataki}, {22, M::Tokinokoe}, {35, M::Kazakiri},
          {42, M::Tengukaze}}},
        {"つぼみん", Type::Grass, 45, 40, 45, 45, 50, "あたたかく なるのを\nまっている さくらの つぼみ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::LeafCutter}, {12, M::VineWhip}}, S::Hanabira, 18},
        {"はなびら", Type::Grass, 60, 60, 55, 75, 120, "ひらひら まいながら\nたたかう。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::LeafCutter}, {12, M::VineWhip}, {20, M::Konohamai}, {30, M::Hanafubuki}},
         S::Sakuyahime, 38},
        {"さくやひめ", Type::Grass, 85, 90, 80, 100, 230, "ひと まいで やまじゅうに\nさくらを さかせる めがみ。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::LeafCutter}, {12, M::VineWhip}, {20, M::Konohamai}, {30, M::Hanafubuki},
          {44, M::MoriNoIbuki}}},
        {"たけのっこ", Type::Grass, 50, 55, 60, 40, 54, "ひとばんで ぐんぐん\nのびる。",
         {{1, M::Tackle}, {1, M::Curl}, {7, M::LeafCutter}, {14, M::Roll}, {20, M::VineWhip}}, S::Takemiko, 30},
        {"たけみこ", Type::Grass, 75, 80, 80, 75, 160, "たけの なかで ひかって いた\nふしぎな こ。",
         {{1, M::Tackle}, {1, M::Curl}, {7, M::LeafCutter}, {14, M::Roll}, {20, M::VineWhip}, {31, M::Hotarubi},
          {38, M::Hanafubuki}}},
        {"おどりっこ", Type::Light, 50, 50, 45, 65, 56, "たのしいと\nおどりだす。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Roll}, {21, M::Tokinokoe}}, S::Uzume, 30},
        {"うずめ", Type::Light, 85, 85, 75, 100, 190, "おどりで みんなを わらわせ\nひかりを とりもどす めがみ。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Roll}, {21, M::Tokinokoe}, {32, M::Kaguramai},
          {42, M::Hatsuhi}}},

        // ---- しらゆき やま
        {"ゆきんこ", Type::Snow, 40, 45, 40, 55, 52, "ゆきの よるに\nあそびに くる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {13, M::Curl}, {18, M::Yukidama}}, S::Yukiwarashi, 20},
        {"ゆきわらし", Type::Snow, 60, 65, 55, 75, 130, "ゆきあそびの あいてを\nさがしている。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {13, M::Curl}, {18, M::Yukidama}, {28, M::Tsurara}},
         S::Shirayuki, 40},
        {"しらゆき", Type::Snow, 85, 95, 75, 100, 230, "ふれた ものを\nまっしろに こおらせる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {13, M::Curl}, {18, M::Yukidama}, {28, M::Tsurara}, {42, M::Fubuki}}},
        {"つららん", Type::Snow, 40, 60, 45, 50, 54, "のきさきで ぶらさがって\nねる。",
         {{1, M::Peck}, {1, M::Leer}, {7, M::Arare}, {14, M::Tsurara}}, S::Hyouka, 26},
        {"ひょうか", Type::Snow, 65, 85, 65, 75, 150, "ふゆの あさだけ さく\nこおりの はな。",
         {{1, M::Peck}, {1, M::Leer}, {7, M::Arare}, {14, M::Tsurara}, {27, M::Hanafubuki}, {36, M::Fubuki}}},
        {"ゆきだるっこ", Type::Snow, 60, 45, 60, 30, 55, "とけないように\nひかげが すき。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Yukidama}, {15, M::Roll}}, S::Kamakura, 30},
        {"かまくら", Type::Snow, 95, 70, 100, 35, 165, "なかに はいると ふしぎと\nあたたかい。",
         {{1, M::Tackle}, {1, M::Curl}, {8, M::Yukidama}, {15, M::Roll}, {30, M::Aun}, {36, M::Tsurara}, {44, M::Fubuki}}},
        {"ゆきうさ", Type::Snow, 40, 40, 40, 60, 50, "おぼんの うえの\nゆきうさぎが うごきだした。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {12, M::Roll}}, S::Shirousagi, 18},
        {"しろうさぎ", Type::Snow, 60, 60, 55, 85, 120, "まっしろな けで\nゆきに かくれる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {12, M::Roll}, {20, M::Yukidama}, {28, M::Mochitsuki}},
         S::Hakutogami, 36},
        {"はくとがみ", Type::Snow, 85, 80, 80, 105, 225, "えんむすびの かみさま。\nとても やさしい。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Arare}, {12, M::Roll}, {20, M::Yukidama}, {28, M::Mochitsuki},
          {38, M::Fubuki}}},
        {"しもばしら", Type::Snow, 65, 70, 85, 40, 150, "ふむと しゃくしゃく\nおとが する。",
         {{1, M::Tackle}, {1, M::Leer}, {9, M::Arare}, {17, M::MudSlap}, {25, M::Tsurara}, {35, M::Jinari}}},
        {"ゆきむし", Type::Snow, 55, 60, 50, 85, 145, "ゆきの ちかい ことを\nしらせる しろい むし。",
         {{1, M::Peck}, {1, M::Gust}, {9, M::Arare}, {17, M::Habataki}, {26, M::Tsurara}, {36, M::Fubuki}}},
        // ---- ゆきみの ゆ
        {"ちびみずち", Type::Water, 45, 50, 45, 55, 55, "ぬまで うまれた\nちいさな みずの へび。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::WaterGun}, {13, M::WaterPulse}, {20, M::Takiotoshi}}, S::Mizuchi, 30},
        {"みずち", Type::Water, 80, 90, 75, 80, 170, "かわの ふかい ところに すむ\nみずの ぬし。",
         {{1, M::Tackle}, {1, M::Leer}, {6, M::WaterGun}, {13, M::WaterPulse}, {20, M::Takiotoshi}, {32, M::Arare},
          {40, M::Mizubashira}}},
        {"ぽかぽ", Type::Light, 50, 40, 45, 40, 52, "ひなたで ぽかぽか\nねている。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Hotarubi}, {12, M::Curl}}, S::Hinatan, 20},
        {"ひなたん", Type::Light, 70, 60, 65, 60, 130, "いると まわりが\nあたたかく なる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Hotarubi}, {12, M::Curl}, {20, M::Ember}, {28, M::Hikarinoya}},
         S::Ohisamaru, 40},
        {"おひさまる", Type::Light, 95, 85, 85, 70, 230, "まるい ひかりで\nたはたを そだてる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Hotarubi}, {12, M::Curl}, {20, M::Ember}, {28, M::Hikarinoya},
          {42, M::Hatsuhi}}},

        // ---- つきみの さと
        {"つきうさ", Type::Night, 50, 50, 45, 65, 56, "まんげつの よるに\nそらから おりてくる。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Tsukikage}, {14, M::Roll}, {21, M::Mochitsuki}}, S::Tsukinousagi, 32},
        {"つきのうさぎ", Type::Night, 80, 90, 75, 95, 170, "きねを もって\nもちを つく。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Tsukikage}, {14, M::Roll}, {21, M::Mochitsuki}, {33, M::Yamiuchi},
          {42, M::Hoshifuri}}},
        {"つきみだん", Type::Normal, 75, 65, 80, 45, 150, "おつきみの よるに だけ\nあらわれる。",
         {{1, M::Tackle}, {1, M::Curl}, {10, M::Mochitsuki}, {20, M::Tsukikage}, {30, M::Aun}, {40, M::Shishimai}}},
        {"ばくっこ", Type::Night, 60, 45, 55, 35, 56, "わるい ゆめを\nたべて くれる。",
         {{1, M::Tackle}, {1, M::Bakebake}, {8, M::Tsukikage}, {15, M::Curl}, {22, M::Hyudoro}}, S::Yumekui, 30},
        {"ゆめくい", Type::Night, 95, 75, 85, 50, 170, "いい ゆめだけを\nのこして くれる。",
         {{1, M::Tackle}, {1, M::Bakebake}, {8, M::Tsukikage}, {15, M::Curl}, {22, M::Hyudoro}, {31, M::Yamiuchi},
          {40, M::Tatari}}},
        {"むかえび", Type::Fire, 40, 50, 40, 55, 54, "おぼんに ごせんぞさまを\nむかえる ちいさな ひ。",
         {{1, M::Ember}, {1, M::Growl}, {7, M::Hyudoro}, {14, M::Fireball}, {21, M::Kitsunebi}}, S::Okuribi, 30},
        {"おくりび", Type::Fire, 70, 90, 65, 85, 165, "やまに おおきな ひの じを\nえがいて みおくる。",
         {{1, M::Ember}, {1, M::Growl}, {7, M::Hyudoro}, {14, M::Fireball}, {21, M::Kitsunebi}, {32, M::Tatari},
          {40, M::Homura}}},
        // ---- つくよの みずうみ
        {"ほしくず", Type::Night, 35, 40, 35, 60, 50, "そらから こぼれた\nちいさな ほし。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Tsukikage}, {12, M::Hotarubi}}, S::Kiraboshi, 20},
        {"きらぼし", Type::Night, 55, 65, 50, 85, 125, "ゆうがたに いちばんに\nひかる。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Tsukikage}, {12, M::Hotarubi}, {20, M::Hikarinoya}, {28, M::Yamiuchi}},
         S::Mikaboshi, 40},
        {"みかぼし", Type::Night, 80, 105, 75, 110, 235, "だれにも したがわない\nまよなかの ほし。",
         {{1, M::Tackle}, {1, M::Growl}, {6, M::Tsukikage}, {12, M::Hotarubi}, {20, M::Hikarinoya}, {28, M::Yamiuchi},
          {42, M::Hoshifuri}}},
        {"からかさっこ", Type::Spirit, 45, 55, 45, 60, 54, "ひゃくねん つかわれた かさに\nこころが やどった。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Hyudoro}, {14, M::Roll}, {20, M::Onimen}}, S::Karakasamaru, 24},
        {"からかさまる", Type::Spirit, 70, 80, 65, 85, 150, "ひとつめで ぴょんぴょん\nはねる。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::Hyudoro}, {14, M::Roll}, {20, M::Onimen}, {30, M::Tatari}, {38, M::Habataki}}},
        {"ひらひら", Type::Spirit, 40, 45, 40, 65, 52, "かぜも ないのに\nひらひら。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Hyudoro}, {14, M::Habataki}}, S::Ittanmomen, 28},
        {"いったんもめん", Type::Spirit, 70, 75, 60, 100, 160, "そらを とんで\nどこへでも はこんで くれる。",
         {{1, M::Tackle}, {1, M::Gust}, {7, M::Hyudoro}, {14, M::Habataki}, {28, M::Tatari}, {36, M::Kazakiri}}},
        // ---- よみの さか
        {"ばけぞうり", Type::Spirit, 60, 75, 70, 70, 150, "すてられても\nかえってくる。",
         {{1, M::Tackle}, {1, M::Leer}, {10, M::Hyudoro}, {18, M::Roll}, {26, M::Onimen}, {36, M::Tatari}}},
        {"のっぺらん", Type::Spirit, 75, 70, 70, 75, 155, "かおが ないので いつも\nほほえんで みえる。",
         {{1, M::Tackle}, {1, M::Bakebake}, {10, M::Hyudoro}, {18, M::Curl}, {26, M::Onimen}, {36, M::Tatari}}},

        // ---- あさひの みや
        {"あさひっこ", Type::Light, 50, 55, 50, 60, 58, "やまの あいだから\nかおを だす。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Ember}, {21, M::Tokinokoe}}, S::Goraikou, 32},
        {"ごらいこう", Type::Light, 85, 95, 80, 90, 180, "やまの てっぺんで みる\nあさひの ちから。",
         {{1, M::Tackle}, {1, M::Growl}, {7, M::Hotarubi}, {14, M::Ember}, {21, M::Tokinokoe}, {33, M::Hikarinoya},
          {42, M::Goraikou}}},
        {"だいきち", Type::Light, 70, 70, 70, 90, 160, "ひくと だいたい\nだいきちが でる。",
         {{1, M::Tackle}, {1, M::Oideoide}, {10, M::Hotarubi}, {20, M::Tokinokoe}, {30, M::Hikarinoya}, {40, M::Hatsuhi}}},
        // ---- かわせの さと (のこり)
        {"しとしと", Type::Water, 35, 35, 40, 50, 48, "こまかい あまつぶの\nあつまり。",
         {{1, M::WaterGun}, {1, M::Growl}, {6, M::Gust}, {12, M::WaterPulse}}, S::Zanza, 20},
        {"ざんざ", Type::Water, 55, 60, 55, 75, 120, "ごきげんが わるいと\nどしゃぶりに なる。",
         {{1, M::WaterGun}, {1, M::Growl}, {6, M::Gust}, {12, M::WaterPulse}, {20, M::Gorogoro}, {28, M::Ooame}},
         S::Takaokami, 40},
        {"たかおかみ", Type::Water, 85, 95, 80, 100, 230, "あまごいに こたえて\nあめを ふらせる りゅう。",
         {{1, M::WaterGun}, {1, M::Growl}, {6, M::Gust}, {12, M::WaterPulse}, {20, M::Gorogoro}, {28, M::Ooame},
          {42, M::Mizubashira}}},
        {"かめっこ", Type::Water, 50, 40, 65, 30, 52, "なみに のって\nぷかぷか。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::WaterGun}, {13, M::Roll}, {20, M::WaterPulse}}, S::Shiotsuchi, 32},
        {"しおつち", Type::Water, 90, 70, 100, 45, 170, "しおの みちひを しっている\nうみの みちあんない。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::WaterGun}, {13, M::Roll}, {20, M::WaterPulse}, {33, M::Ooame},
          {40, M::Takiotoshi}}},
        {"つるべっこ", Type::Water, 45, 45, 50, 40, 50, "いどを のぞくと\nこっちを みている。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::WaterGun}, {13, M::Hyudoro}}, S::Idogami, 24},
        {"いどがみ", Type::Water, 75, 65, 80, 50, 150, "いどの みずを\nきれいに たもつ。",
         {{1, M::Tackle}, {1, M::Leer}, {7, M::WaterGun}, {13, M::Hyudoro}, {24, M::WaterPulse}, {32, M::Takiotoshi}}},
        // ---- ちびがみの もり (のこり)
        {"まつぼっくん", Type::Grass, 40, 45, 55, 35, 50, "からからと おとを たてて\nころがる。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::LeafCutter}, {12, M::Roll}}, S::Kadomatsu, 25},
        {"かどまつ", Type::Grass, 70, 65, 85, 45, 150, "おしょうがつに かみさまを\nまねきいれる めじるし。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::LeafCutter}, {12, M::Roll}, {25, M::VineWhip}, {33, M::Konohamai}}},
        // ---- ささやきの こみち (のこり)
        {"つちころ", Type::Earth, 40, 40, 45, 30, 45, "まるまって ころがる\nつちの かたまり。",
         {{1, M::Tackle}, {1, M::Curl}, {5, M::MudSlap}, {11, M::Roll}, {18, M::Tsubute}}},
        {"みちばた", Type::Normal, 40, 35, 55, 30, 48, "まよった ひとに\nみちを おしえる。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Leer}, {12, M::Roll}, {18, M::Aun}}, S::Sainokami, 30},
        {"さえのかみ", Type::Normal, 80, 65, 95, 45, 160, "むらの いりぐちで\nわるい ものを ふせぐ。",
         {{1, M::Tackle}, {1, M::Curl}, {6, M::Leer}, {12, M::Roll}, {18, M::Aun}, {30, M::Tsubute}, {38, M::Shishimai}}},

        // ---- でんせつの かみさま
        {"かぐつち", Type::Fire, 105, 120, 90, 100, 320, "すべての ひの はじまり。\nふれる ものを みな もやす。",
         {{1, M::Ember}, {1, M::Leer}, {20, M::Fireball}, {40, M::Kitsunebi}, {55, M::Homura}, {65, M::Tatari}}},
        {"わたつみ", Type::Water, 115, 95, 110, 90, 320, "うみの すべてを おさめる。\nしずかな めで しおを よむ。",
         {{1, M::WaterGun}, {1, M::Curl}, {20, M::WaterPulse}, {40, M::Ooame}, {55, M::Mizubashira}, {65, M::Takiotoshi}}},
        {"くくのち", Type::Grass, 120, 95, 115, 80, 320, "すべての きの おや。\nいきが もりを そだてる。",
         {{1, M::LeafCutter}, {1, M::Growl}, {20, M::VineWhip}, {40, M::Konohamai}, {55, M::MoriNoIbuki}, {65, M::Hanafubuki}}},
        {"おおやまつ", Type::Earth, 130, 110, 120, 60, 330, "やま そのもの。\nねがえりで ちずが かわる。",
         {{1, M::MudSlap}, {1, M::Curl}, {20, M::Tsubute}, {40, M::Roll}, {55, M::Jinari}, {65, M::Shishimai}}},
        {"ふうじ", Type::Wind, 95, 110, 85, 125, 320, "かたの ふくろから\nおおかぜを だす。",
         {{1, M::Gust}, {1, M::Leer}, {20, M::Habataki}, {40, M::Kazakiri}, {55, M::Tengukaze}, {65, M::Moushin}}},
        {"らいじ", Type::Thunder, 95, 120, 85, 115, 320, "たいこを たたいて\nかみなりを よぶ。",
         {{1, M::Gorogoro}, {1, M::Leer}, {20, M::Inabikari}, {40, M::Habataki}, {55, M::Raimei}, {65, M::Moushin}}},
        {"しらひめ", Type::Snow, 105, 100, 100, 105, 320, "ふゆを つれてくる。\nこころは あたたかい。",
         {{1, M::Yukidama}, {1, M::Growl}, {20, M::Arare}, {40, M::Tsurara}, {55, M::Fubuki}, {65, M::Kaguramai}}},
        {"かなやま", Type::Metal, 110, 115, 125, 65, 320, "ちの そこの てつや きんを\nそだてる。",
         {{1, M::Kanazuchi}, {1, M::Curl}, {20, M::Tachikaze}, {40, M::Kagamigaeshi}, {55, M::Tamahagane}, {65, M::Jinari}}},
        {"あまてる", Type::Light, 115, 120, 105, 110, 360, "おひさまの かみ。\nかくれると せかいが よるに。",
         {{1, M::Hotarubi}, {1, M::Growl}, {20, M::Hikarinoya}, {40, M::Hatsuhi}, {55, M::Kaguramai}, {65, M::Goraikou}}},
        {"つくよ", Type::Night, 105, 115, 95, 120, 340, "よると こよみを\nつかさどる。",
         {{1, M::Tsukikage}, {1, M::Leer}, {20, M::Yamiuchi}, {40, M::Mochitsuki}, {55, M::Hoshifuri}, {65, M::Tatari}}},
        {"よもつ", Type::Spirit, 110, 120, 100, 100, 340, "あのよと このよの\nさかいを まもる。",
         {{1, M::Hyudoro}, {1, M::Leer}, {20, M::Onimen}, {40, M::Bakebake}, {55, M::Tatari}, {65, M::Yamiuchi}}},
        {"おおくに", Type::Normal, 125, 110, 110, 100, 360, "ひとと ちびがみの えんを\nむすぶ。 うさぎに やさしい。",
         {{1, M::Tackle}, {1, M::Oideoide}, {20, M::Aun}, {40, M::Mochitsuki}, {55, M::Shishimai}, {65, M::Hatsuhi}}},
    };
    static_assert(std::size(defs) == static_cast<size_t>(SpeciesId::Count));
    static const std::vector<SpeciesDef> all = [] {
        std::vector<SpeciesDef> v(std::begin(defs), std::end(defs));
        addTacticalMoves(v);
        return v;
    }();
    return all[static_cast<size_t>(s)];
}

// ---------------------------------------------------------------- のうりょく
namespace {
int statOf(int base, int level) { return (2 * base + 8) * level / 100 + 5; }
}  // namespace

int Chibi::maxHp() const { return (2 * def().hp + 8) * level / 100 + level + 10; }
namespace {
int tuned(int v, int nature, bool charm) { return v * (100 + nature) / 100 * (charm ? 110 : 100) / 100; }
}  // namespace
int Chibi::atk() const { return tuned(statOf(def().atk, level), natureDef(nature).atk, charm == CharmId::Suzu); }
int Chibi::defense() const { return tuned(statOf(def().def, level), natureDef(nature).def, charm == CharmId::Kawara); }
int Chibi::spd() const { return tuned(statOf(def().spd, level), natureDef(nature).spd, charm == CharmId::Hane); }

const NatureDef& natureDef(int n) {
    static const NatureDef d[kNatureCount] = {{"まいぺーす", 0, 0, 0},     {"まけずぎらい", 10, -10, 0}, {"ごうかい", 10, 0, -10}, {"どっしり", 0, 10, -10},
                                              {"おひとよし", -10, 10, 0},  {"あわてんぼう", 0, -10, 10}, {"おてんば", -10, 0, 10},  {"くいしんぼう", 0, 0, 0},
                                              {"はずかしがり", 0, 0, 0}, {"いたずらずき", 0, 0, 0}};
    return d[n >= 0 && n < kNatureCount ? n : 0];
}

const CharmDef& charmDef(CharmId id) {
    static const CharmDef d[] = {
        {"なし", "おまもりを もっていない。", 0},
        {"ちからの すず", "もつと こうげきが\nすこし あがる。", 1500},
        {"まもりの かわら", "もつと ぼうぎょが\nすこし あがる。", 1500},
        {"はやての はね", "もつと すばやさが\nすこし あがる。", 1500},
        {"いやしの つゆ", "たたかいで まいターン\nHPが すこし かいふく。", 2500},
        {"ふんばりの おび", "HPまんたんなら いちどだけ\nたおれずに ふんばる。", 3000},
        {"まなびの すみ", "もらえる けいけんちが\n1.5ばいに なる。", 4000},
        {"なかよしの ひも", "なかよく なる はやさが\n2ばいに なる。", 1000},
        {"まよけの ふだ", "どくや ねむりなどを\nはんぶん ふせぐ。", 2500},
        {"ひらめきの かんざし", "いいところに はいる\nかくりつが あがる。", 3500},
        {"たましいの まがたま", "じぶんと おなじ タイプの\nわざが つよく なる。", 5000},
        {"ふくの こばん", "うでくらべで もらえる\nおかねが 1.5ばい。", 4000},
        {"きらめきの かがみ", "せんとうに いると きらめく\nちびがみに あいやすい。", 9000},
    };
    static_assert(std::size(d) == static_cast<size_t>(kCharmCount));
    return d[static_cast<int>(id)];
}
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

int zukanNo(SpeciesId s) {
    // SpeciesId の じゅんばん
    static const int no[] = {1,   4,   7,   159, 65,  36,  49,  2,   3,   5,   6,   8,   9,   160, 161, 66,  37,
                             50,  51,  59,  60,  61,  119, 120, 135, 136, 137, 138, 67,  68,  69,  147, 148, 149,
                             23,  24,  34,  35,  81,  82,  83,
                             38,  39,  57,  58,  45,  46,  75,  76,  121, 122, 127, 128, 10,  11,  12,  13,  156, 157, 158,
                             162, 163, 168, 169, 170,
                             19,  20,  21,  16,  17,  18,  54,  55,  56,  22,  116, 117, 88,  89,  90,  84,  85,  91,  92,
                             86,  87,  73,  74,  175, 176, 171, 172,
                             105, 106, 107, 108, 109, 114, 115, 118, 52,  53,  62,  63,  143, 144, 112, 113, 110, 111,
                             173, 174, 164, 165, 70,  71,  72,  77,  78,  79,  80,  40,  41,  42,  43,  44,  125, 126,
                             93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 30, 31, 129, 130, 131,
                             133, 134, 139, 145, 146, 14, 15, 140, 141, 142, 150, 151, 153, 154, 152, 155,
                             123, 124, 132, 25, 26, 27, 28, 29, 32, 33, 47, 48, 64, 166, 167,
                             177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188};
    static_assert(std::size(no) == static_cast<size_t>(SpeciesId::Count));
    return no[static_cast<int>(s)];
}

SpeciesId speciesAtZukan(int n) {
    for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i)
        if (zukanNo(static_cast<SpeciesId>(i)) == n) return static_cast<SpeciesId>(i);
    return SpeciesId::None;
}

bool canEvolve(const Chibi& c) {
    const auto& d = c.def();
    return d.evolvesTo != SpeciesId::None && c.level >= d.evolveLevel;
}

void evolve(Chibi& c) {
    if (c.def().evolvesTo == SpeciesId::None) return;
    const int lost = c.maxHp() - c.hp;
    c.species = c.def().evolvesTo;
    c.hp = std::max(c.hp > 0 ? 1 : 0, c.maxHp() - lost);
}

LearnResult learnMove(Chibi& c, MoveId m) {
    LearnResult r;
    for (auto slot : c.moves)
        if (slot == m) return r;
    for (auto& slot : c.moves) {
        if (slot == MoveId::None) {
            slot = m;
            r.learned = true;
            return r;
        }
    }
    // いちばん よわい わざ (こうげきしない わざも ふくむ) と いれかえる
    int weakest = -1;
    for (int i = 0; i < 4; ++i) {
        const int p = moveDef(c.moves[static_cast<size_t>(i)]).power;
        if (p < moveDef(m).power && (weakest < 0 || p < moveDef(c.moves[static_cast<size_t>(weakest)]).power)) weakest = i;
    }
    if (weakest < 0) return r;
    r.forgot = c.moves[static_cast<size_t>(weakest)];
    c.moves[static_cast<size_t>(weakest)] = m;
    r.learned = true;
    return r;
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

// きらめく いろ: いろあいを ぐるっと まわす。いろの ない ところ (しろ・はいいろ) は ほんのり こがねいろ に
Color kiraColor(Color c, float turn) {
    if (c & kClear) return c;
    float r = static_cast<float>((c >> 10) & 31) / 31.f, g = static_cast<float>((c >> 5) & 31) / 31.f, b = static_cast<float>(c & 31) / 31.f;
    if (hex(0xFF0000) == 31) std::swap(r, b);  // ならびが BGR の とき
    const float mn = std::min({r, g, b}), top = std::max({r, g, b}), d = top - mn;
    float mx = top;
    auto out = [](float x, float y, float z) {
        auto u = [](float v) { return static_cast<uint32_t>(std::clamp(v, 0.f, 1.f) * 255.f); };
        return hex((u(x) << 16) | (u(y) << 8) | u(z));
    };
    if (mx < 0.2f) return c;  // りんかく
    if (d < 0.2f) {  // しろ・はいいろ・ちゃいろがかった いろ: こがね / さくら / みずいろ / わかば に そめる
        static const float tint[4][3] = {{1.05f, 0.86f, 0.45f}, {1.05f, 0.68f, 0.82f}, {0.62f, 0.88f, 1.08f}, {0.70f, 1.02f, 0.66f}};
        const float* k = tint[static_cast<int>(turn * 20) % 4];
        const float up = mx < 0.42f ? 1.9f : 1.f;  // くらい いろは あかるくして から
        return out(r * up * k[0], g * up * k[1], b * up * k[2]);
    }
    if (mx < 0.42f) mx *= 1.7f;
    float h = top == r ? (g - b) / d : top == g ? 2 + (b - r) / d : 4 + (r - g) / d;
    h = std::fmod(h + turn + 6.f, 6.f);
    const float sat = std::min(1.f, d / top * 1.1f);
    const int i = static_cast<int>(h);
    const float f = h - static_cast<float>(i), p = mx * (1 - sat), q = mx * (1 - sat * f), t = mx * (1 - sat * (1 - f));
    switch (i % 6) {
        case 0: return out(mx, t, p);
        case 1: return out(q, mx, p);
        case 2: return out(p, mx, t);
        case 3: return out(p, q, mx);
        case 4: return out(t, p, mx);
        default: return out(mx, p, q);
    }
}

std::vector<Sprite> buildKira(const std::vector<Sprite>& src) {
    std::vector<Sprite> out = src;
    for (size_t k = 0; k < out.size(); ++k)
        for (auto& c : out[k].px) c = kiraColor(c, 1.6f + static_cast<float>(k * 7 % 5) * 0.55f);
    return out;
}

const Sprite& sprite(SpeciesId s, bool back, bool kira) {
    static const auto front = buildSprites(kArts, std::size(kArts));
    static const auto rear = buildSprites(kBackArts, std::size(kBackArts));
    if (kira) {
        static const auto kFront = buildKira(front);
        static const auto kRear = buildKira(rear);
        return (back ? kRear : kFront)[static_cast<size_t>(s)];
    }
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

void drawChibi(Screen& s, SpeciesId sp, int x, int y, int scale, bool flip, Color solid, int clipBottom, bool kira) {
    drawSprite(s, sprite(sp, false, kira), x, y, scale, flip, solid, clipBottom);
}

void drawChibiBack(Screen& s, SpeciesId sp, int x, int y, int scale, Color solid, int clipBottom, bool kira) {
    drawSprite(s, sprite(sp, true, kira), x, y, scale, false, solid, clipBottom);
}

namespace {
// 2x2 ドットを 1ドットに: いちばん おおい いろ (おなじ なら りんかくを のこす)
Sprite shrink(const Sprite& src) {
    Sprite out;
    out.w = out.h = 16;
    out.px.assign(16 * 16, kClear);
    for (int j = 0; j < 16; ++j)
        for (int i = 0; i < 16; ++i) {
            Color c[4];
            int n = 0;
            for (int k = 0; k < 4; ++k) {
                const Color v = src.at(i * 2 + k % 2, j * 2 + k / 2);
                if (!(v & kClear)) c[n++] = v;
            }
            if (n < 2) continue;
            int best = -1;
            for (int a = 0; a < n; ++a) {
                int w = ((c[a] & 31) + ((c[a] >> 5) & 31) + ((c[a] >> 10) & 31)) < 30 ? 4 : 0;
                for (int b = 0; b < n; ++b) w += c[a] == c[b] ? 10 : 0;
                if (w > best) {
                    best = w;
                    out.px[static_cast<size_t>(j * 16 + i)] = c[a];
                }
            }
        }
    return out;
}
}  // namespace

void drawChibiMini(Screen& s, SpeciesId sp, int x, int y, bool back, bool flip, bool kira) {
    static std::vector<Sprite> cache[4];
    auto& v = cache[(back ? 1 : 0) + (kira ? 2 : 0)];
    if (v.empty()) v.resize(static_cast<size_t>(SpeciesId::Count));
    Sprite& m = v[static_cast<size_t>(sp)];
    if (m.px.empty()) m = shrink(sprite(sp, back, kira));
    s.blit(m, x, y, {.flipX = flip});
}

// ---------------------------------------------------------------- セーブ
// 1 ぴき = "しゅぞく.レベル.けいけんち.HP.わざ1.わざ2.わざ3.わざ4.じょうたい.きらめき.なかよし.せいかく.おまもり.なまえ" (じょうたい からは あとから ふえた)、なかまは ',' でつなぐ
std::string serializeParty(const std::vector<Chibi>& party) {
    std::string out;
    for (const auto& c : party) {
        char buf[128];
        std::snprintf(buf, sizeof buf, "%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.%d.", static_cast<int>(c.species), c.level, c.exp, c.hp,
                      static_cast<int>(c.moves[0]), static_cast<int>(c.moves[1]), static_cast<int>(c.moves[2]),
                      static_cast<int>(c.moves[3]), static_cast<int>(c.status), c.kira ? 1 : 0, c.bond, c.nature, static_cast<int>(c.charm));
        if (!out.empty()) out += ',';
        out += buf + c.nick;
    }
    return out;
}

std::vector<Chibi> deserializeParty(const std::string& s, size_t max) {
    std::vector<Chibi> out;
    size_t i = 0;
    while (i < s.size() && out.size() < max) {
        size_t end = s.find(',', i);
        if (end == std::string::npos) end = s.size();
        const std::string one = s.substr(i, end - i);
        int v[13] = {};
        std::string nick;
        int n = 0;
        size_t j = 0;
        while (j <= one.size() && n < 13) {
            size_t dot = one.find('.', j);
            if (dot == std::string::npos) dot = one.size();
            v[n++] = std::atoi(one.substr(j, dot - j).c_str());
            j = dot + 1;
        }
        if (n == 13 && j < one.size()) nick = one.substr(j);
        if (n >= 8 && v[0] >= 0 && v[0] < static_cast<int>(SpeciesId::Count) && v[1] >= 1 && v[1] <= kMaxLevel) {
            Chibi c;
            c.species = static_cast<SpeciesId>(v[0]);
            c.level = v[1];
            c.exp = v[2];
            c.kira = v[9] == 1;
            if (n >= 13) {
                c.bond = std::clamp(v[10], 0, 255);
                c.nature = v[11] >= 0 && v[11] < kNatureCount ? v[11] : 0;
                c.charm = v[12] >= 0 && v[12] < kCharmCount ? static_cast<CharmId>(v[12]) : CharmId::None;
                c.nick = nick.size() <= 20 ? nick : std::string();
            } else {  // まえからの なかま: もう すこし なかよし。せいかくは その こ らしく きまる
                c.bond = 60;
                c.nature = (v[0] * 7 + v[2] + v[4] * 3 + v[5]) % kNatureCount;
            }
            for (int k = 0; k < 4; ++k) {
                const int m = v[4 + k];
                c.moves[static_cast<size_t>(k)] =
                    (m >= 0 && m < static_cast<int>(MoveId::Count)) ? static_cast<MoveId>(m) : MoveId::None;
            }
            c.hp = std::max(0, std::min(v[3], c.maxHp()));
            if (c.hp > 0 && v[8] > 0 && v[8] < static_cast<int>(Status::Count)) c.status = static_cast<Status>(v[8]);
            out.push_back(c);
        }
        i = end + 1;
    }
    return out;
}

}  // namespace uri::rpg
