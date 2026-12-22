// やおよろず: ちびがみ (種族・わざ・タイプ相性・のうりょく)
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "../../core/screen.h"

namespace uri::rpg {

// 12 タイプ (docs/chibigami_zukan.md)。Normal = さと、Grass = き
enum class Type : int { Normal = 0, Fire, Water, Grass, Wind, Earth, Thunder, Snow, Metal, Light, Night, Spirit, Count };
std::string_view typeName(Type t);
Color typeColor(Type t);
// こうげき側 → ぼうぎょ側 の ばいりつ (×100: 200 = こうかばつぐん, 50 = いまひとつ)
int effectiveness(Type atk, Type def);

enum class MoveId : int {
    None = -1,
    Tackle = 0, Growl, Leer, Ember, WaterGun, LeafCutter, Peck, Gust, MudSlap, Scratch,
    Curl, Roll, Fireball, WaterPulse, VineWhip,
    Kitsunebi, Homura, Takiotoshi, Mizubashira, Konohamai, MoriNoIbuki, Tsubute, Jinari, Habataki, Mochitsuki,
    Hatsuhi,
    Hotarubi, Hikarinoya, Tsukikage, Yamiuchi, Hyudoro, Tatari, Kazakiri, Tengukaze, Moushin, Bakebake,
    Gorogoro, Inabikari, Raimei,
    Tokinokoe, Doronage, Onimen, Aun, Shishimai, Oideoide,
    Kanazuchi, Tamahagane, Tachikaze, Kagamigaeshi, Hanafubuki, Kaguramai,
    Arare, Yukidama, Tsurara, Fubuki,
    Hoshifuri,
    Goraikou, Ooame,
    Komoriuta, Yumesasoi, Dokukemuri, Shibirekinoko, Biribiri, Uzumibi, Shimobashira,
    Hinatabokko, Izuminomegumi, Omatsurisawagi, Yaibatogi, Hayaashi, Hayate, Idaten, Suiageru, Tamakurai,
    Count
};
// じょうたいへんか (いちどに 1つだけ。バトルの あとも のこる。ねむりは バトルが おわると さめる)
enum class Status : int { None = 0, Poison, Burn, Shock, Sleep, Chill, Count };
std::string_view statusName(Status s);  // "どく" など
Color statusColor(Status s);
bool statusImmune(Type t, Status s);    // タイプで ふせぐ (ひは やけどしない など)

enum class MoveEffect : int { Damage, LowerAtk, LowerDef, RaiseDef, RaiseAtk, RaiseSpd, Status, Heal };
struct MoveDef {
    std::string_view name;
    Type type;
    int power;
    int accuracy;
    MoveEffect effect;
    Status status = Status::None;  // あいてを この じょうたいに する
    int statusChance = 0;          // その かくりつ (%)
    int priority = 0;              // 1 なら かならず さきに うごく
    bool sharp = false;            // いいところに はいりやすい
    bool drain = false;            // あたえた ダメージの はんぶん かいふく
};
// わざの とくちょう (「どく 30%」「かならず せんこう」 など。なければ から)
std::string moveNote(const MoveDef& m);
const MoveDef& moveDef(MoveId m);

// じゅんばんは assets の ドット絵と おなじ (セーブにも はいるので かえない。ふやすときは うしろに)
enum class SpeciesId : int {
    None = -1,
    Honoko = 0, Shizumaru, Mebuki, Koromochi, Chunpi, Donguri, Moguchi,
    Homurako, Ukanobi, Mikumaru, Mizuhame, Kodamaru, Himorogi, Kagamimochi, Toshigami, Fukurasuzu, Kashiwamori,
    Moguradon, Haniyasu,
    Uribo, Inoshin, Gooujishi, Hotarukko, Hikaribotaru, Houhou, Fukurouji, Ponpoko, Haratsuzumi,
    Karasukko, Karasuten, Ootengu, Hitodama, Onibi, Mitama,
    Kawappa, Kawanonushi, Shijimin, Hamagurime, Gorosuke, Raiko, Narukami,
    Inahokko, Kuebiko, Doronko, Dorotabou, Tsururin, Kazurahime, Kuruppo, Yahatabato, Hiyokko, Nagonaki,
    Teruteru, Teruterusama, Kamadon, Hettsui, Chouchibi, Matsuribi, Omenko, Hyottoko, Hannyamen,
    Manekikko, Manekineko, Komakko, Komainu, Aunjishi,
    Chibimagu, Iwahomura, Takeiwa, Hiuchikko, Hikirine, Imibi, Koroishi, Iwakura, Iwanagame, Dondobi,
    Fuigon, Mahitotsu, Biriko, Inazuma, Mikazuchi, Raiten, Raijuu, Kumobiri, Hesotori, Shideppi, Oonusa,
    Takoppi, Yakkodako, Bekokko, Akabeko, Korodaruma, Oodaruma,
    Kogatana, Tachimaru, Futsunomitama, Kagamikko, Masokagami, Kobankko, Senryou, Kabutokko,
    Haniwakko, Haniwahei, Namazun, Oonamazu, Koumorin, Yorunotobari, Chagamaru, Bunbuku,
    Suzurin, Kagurasuzu, Houkikko, Hahakigami, Warashikko, Zashikiwarashi,
    Soyorin, Tsumuji, Shinatobe, Kururin, Kazaguruma, Tsurukko, Sennezuru, Tsubomin, Hanabira, Sakuyahime,
    Takenokko, Takemiko, Odorikko, Uzume,
    Yukinko, Yukiwarashi, Shirayuki, Tsuraran, Hyouka, Yukidarukko, Kamakura, Yukiusa, Shirousagi, Hakutogami, Shimobashira, Yukimushi, Chibimizuchi, Mizuchi, Pokapo, Hinatan, Ohisamaru,
    Tsukiusa, Tsukinousagi, Tsukimidan, Bakukko, Yumekui, Mukaebi, Okuribi, Hoshikuzu, Kiraboshi, Mikaboshi, Karakasakko, Karakasamaru, Hirahira, Ittanmomen, Bakezouri, Nopperan,
    Asahikko, Goraikou, Daikichi, Shitoshito, Zanza, Takaokami, Kamekko, Shiotsuchi, Tsurubekko, Idogami, Matsubokkun, Kadomatsu, Tsuchikoro, Michibata, Sainokami,
    Kagutsuchi, Watatsumi, Kukunochi, Ooyamatsu, Fuuji, Raiji, Shirahime, Kanayama, Amateru, Tsukuyo, Yomotsu, Ookuni,
    Count
};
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
    SpeciesId evolvesTo = SpeciesId::None;  // しんかさき (しない なら None)
    int evolveLevel = 0;                    // この レベルに なったら しんか
};
const SpeciesDef& speciesDef(SpeciesId s);
// ずかんの ばんごう (docs/chibigami_zukan.md の No.、1〜kZukanSize)
constexpr int kZukanSize = 200;
int zukanNo(SpeciesId s);
// その ばんごうの しゅぞく (まだ いない ばんごうは None)
SpeciesId speciesAtZukan(int no);

// せいかく (のうりょくの とくいと にがて。はんのうも かわる)
struct NatureDef {
    const char* name;
    int atk, def, spd;  // % (+10 とくい / -10 にがて)
};
constexpr int kNatureCount = 10;
const NatureDef& natureDef(int n);

// おまもり (1ぴきに 1つ もたせられる)
enum class CharmId : int { None = 0, Suzu, Kawara, Hane, Tsuyu, Obi, Sumi, Himo, Fuda, Kanzashi, Magatama, Koban, Kagami, Count };
constexpr int kCharmCount = static_cast<int>(CharmId::Count);
struct CharmDef {
    const char* name;
    const char* desc;  // 2ぎょうまで
    int price;
};
const CharmDef& charmDef(CharmId id);

// ちびがみ 1 ひき
struct Chibi {
    SpeciesId species = SpeciesId::Koromochi;
    int level = 1;
    int exp = 0;
    int hp = 1;
    std::array<MoveId, 4> moves{MoveId::None, MoveId::None, MoveId::None, MoveId::None};
    Status status = Status::None;
    bool kira = false;   // きらめく (いろが ちがう めずらしい) ちびがみ
    int bond = 20;       // なかよし (bond.h)
    int nature = 0;      // せいかく
    CharmId charm = CharmId::None;
    std::string nick;    // つけた なまえ (からっぽ = しゅぞくの なまえ)
    int mood = 0;        // かまって まんぞく している (あるくと へる。セーブ しない)
    int sleepTurns = 0;  // ねむりが さめるまで (バトル ちゅうだけ)

    const SpeciesDef& def() const { return speciesDef(species); }
    std::string_view name() const { return nick.empty() ? def().name : std::string_view(nick); }
    int maxHp() const;
    int atk() const;
    int defense() const;
    int spd() const;
    int moveCount() const;
    bool fainted() const { return hp <= 0; }
    void heal() { hp = maxHp(); cure(); }
    void cure() { status = Status::None; sleepTurns = 0; }
};

Chibi makeChibi(SpeciesId s, int level);
// しんかできる? (レベルが とどいている)
bool canEvolve(const Chibi& c);
// しんかさせる (HP は へった ぶんを のこす)
void evolve(Chibi& c);
// わざを おぼえる。あいていれば いれる。いっぱいなら いちばん よわい わざと いれかえる (よわいのが なければ おぼえない)
struct LearnResult {
    bool learned = false;
    MoveId forgot = MoveId::None;
};
LearnResult learnMove(Chibi& c, MoveId m);
int expForLevel(int level);  // その レベルに なるのに ひつような けいけんち (合計)
constexpr int kMaxLevel = 100;
constexpr int kPartyMax = 6;
constexpr int kBoxMax = 120;  // おやしろに あずけられる かず

// ドット絵 (32x32)。しょうめん むき。flip = 左右反転。solid = シルエットの色。
// clipBottom より下は かかない (たおれて しずむ アニメ用)
void drawChibi(Screen& s, SpeciesId sp, int x, int y, int scale = 1, bool flip = false, Color solid = kClear,
               int clipBottom = 1 << 20, bool kira = false);
// みかたがわの うしろすがた (あいての ほうを むいている)
void drawChibiBack(Screen& s, SpeciesId sp, int x, int y, int scale = 1, Color solid = kClear, int clipBottom = 1 << 20,
                   bool kira = false);
// つれあるき ようの ちいさい え (16x16)
void drawChibiMini(Screen& s, SpeciesId sp, int x, int y, bool back, bool flip, bool kira);
constexpr int kKiraRate = 80;  // きらめく かくりつ (1/80)

// セーブ用
std::string serializeParty(const std::vector<Chibi>& party);
std::vector<Chibi> deserializeParty(const std::string& s, size_t max = kPartyMax);

}  // namespace uri::rpg
