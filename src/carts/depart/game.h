// よふかしデパートの ルール (がめん・おとは もたない)。1ターンごとに すすみ、
// おきたことを fx (えんしゅつ) と log (メッセージ) に のこす。
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "cast.h"
#include "data.h"
#include "life.h"
#include "nushi.h"

namespace uri::depart {

constexpr int kMap = 36;
enum Tile : uint8_t { Wall, Floor, Shelf, Stairs, Wet, BeltD, BeltU, BeltL, BeltR, Fit, Shock, Spot, Left };  // Spot = うりばの めいぶつ (1かいだけ つかえる) / Left = わすれもの
// むき: 0=した 1=うえ 2=ひだり 3=みぎ
inline constexpr int DX[4] = {0, 0, -1, 1};
inline constexpr int DY[4] = {1, -1, 0, 0};
constexpr uint8_t kHall = 0xFF;  // へやでは ない (つうろ)

struct Rng {
    uint32_t s = 1;
    uint32_t next() {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    int operator()(int n) { return n > 0 ? static_cast<int>((next() >> 3) % static_cast<uint32_t>(n)) : 0; }
    bool pct(int p) { return (*this)(100) < p; }
};

struct Item { int kind = None; int plus = 0; };
struct Drop { int x = 0, y = 0; Item item; };
struct Room { int x = 0, y = 0, w = 0, h = 0, corner = -1; };

enum Stun : int { Awake, Sleep, Dizzy, Dance };
struct Foe {
    int kind = 0, x = 0, y = 0, hp = 1;
    int stun = 0, how = Awake;
    int state = 0;  // しゅるいごとの つかいみち (ころがる ためなど)
    int dir = 0;
    int alert = 0;  // 1 = きづいている
    int shiny = 0;  // きんいろに ひかる めずらしい こ
    Item loot;      // もっている どうぐ (びっくりばこは この どうぐの ふりを する)
    // えんしゅつ用 (セーブしない)
    int ox = 0, oy = 0, lunge = -1, lungeAt = 0;
    bool met = false;  // いちど みかけた (ひとこと さけぶ)
};
// なかま。party の まえ 3たいが いっしょに あるき、のこりは カートに のる
struct Ally {
    int kind = 0, star = 1, shiny = 0, hp = 1, charge = 0, tired = 0, x = -1, y = -1;
    int guest = 0;  // おみせから きた こ (たおれても おみせに もどれる)
    int ox = -1, oy = -1, lunge = -1, lungeAt = 0;
};
// でかける まえの したく (おみせの せつびで きまる)
struct Loadout {
    int cart = 2, hp = 0, perks = 0, pan = 0, food = 0, luck = 0;
    std::vector<Ally> guests;
    uint32_t saved = 0;  // もう おみせに いる しゅるい
    uint32_t lost = 0;    // もう みつけた わすれもの
    uint32_t wishes = 0;  // おねがいを かなえた しゅるい
    int tsugi = 0;        // ツギの おみやげ
};
struct Danger { int x = 0, y = 0, fuse = 0, power = 0; };

enum class Snd : int { Step, Swing, Hit, Hurt, Kill, Pick, Coin, Eat, Throw, Boom, Flash, Warp, Level, Stairs, Alarm, Tick, Tock, Wind, Craft, Miss, Zap, Reveal, Join, StarUp, Shiny, Cutin, Burst };
struct Fx {
    enum Type { Pop, Poof, Shot, Blast, White, Sound, Shake, Fire, Heart } type = Pop;
    int at = 0;  // なんフレームめに はじまるか
    int x = 0, y = 0, x2 = 0, y2 = 0;
    std::string text;
    int tone = 0;  // もじの いろ 0=しろ 1=あか 2=みどり 3=きいろ 4=みずいろ / Shot は どうぐ
    Snd snd = Snd::Step;
};

enum class Phase : int { Play, Dead, Won };

class Game {
public:
    // --- じょうたい ---------------------------------------------------
    Rng rng;
    int level = 0, floor = 1, turns = 0, floorTurns = 0, coins = 0, kills = 0;  // level: 0 から
    int dark = 0, seed = 1, cart = 2, luck = 0, saved = 0, giant = 0, gutsUsed = 0, wishes = 0, lost = 0;  // seed: かいごとの かたちは これと かいの かずだけで きまる
    int event = 0, kid = 0, kidX = -1, kidY = -1;  // event = EventAt / kid: まいご 0=いない 1=まっている 2=てを つないでいる 3=かえった
    int lair = 0, beaten = 0;  // ぬしの ま 0=まだ 1=たたかっている 2=かった / beaten: おわかれの はなしを まだ していない
    int x = 0, y = 0, face = 0, hp = 30, maxHp = 30, exp = 0, might = 0;
    int sleepy = 0;  // 0..1000
    int held = 0, hidden = 0, regen = 0, hand = -1, body = -1;  // hand, body = bag の ばんごう
    int perks[PerkCount] = {};
    int pending = 0;  // えらんでいない とくぎの かず
    int offer[3] = {};
    Phase phase = Phase::Play;
    std::vector<Item> bag;
    std::vector<Ally> party;    // まえ 3たい = いっしょに あるく / のこり = カート
    std::vector<Ally> waiting;  // なかまに なりたがっている こ
    int cutA = -1, cutB = -1, hold = 0;  // カットイン (えんしゅつ用)
    std::string cutName;
    uint32_t bookCombos = 0;
    std::array<uint8_t, kMap * kMap> tile{}, room{}, known{};
    std::vector<Room> rooms;
    std::vector<Foe> foes;
    std::vector<Drop> drops;
    std::vector<Danger> danger;
    std::vector<Item> stock;
    int shopX = -1, shopY = -1, saleRoom = -1;
    uint32_t bookFoes = 0, bookRecipes = 0;  // ずかん (この ぼうけんで みつけた ぶん)
    std::string cause;

    // --- えんしゅつ ---------------------------------------------------
    std::vector<Fx> fx;
    std::vector<std::string> log;
    int ox = 0, oy = 0, lunge = -1;  // うごく まえの ばしょ
    int clock = 0;                   // この ターンの えんしゅつの ながさ
    bool atShop = false;             // ばいてんに はなしかけた
    int found = 0;                   // わすれものを みつけた かい (がめんが おはなしを だす)

    // --- そうさ (true = ターンが すすんだ) ----------------------------
    void start(uint32_t seed, const Loadout& kit = {});
    void enterFloor(int f);
    bool move(int dir);
    bool rest();
    void enterLair();                  // ぬしの まへ はいる
    bool climb(bool darkWay = false);  // エスカレーターに のる
    bool gate() const { return floor == 2 || floor == 4 || floor == 6 || floor == 8 || floor == 9; }  // ひじょうぐちの ある かい
    bool skill(int i);                 // なかまの わざ
    bool combo();                      // がったいわざ
    int findCombo(bool charged) const;
    int comboReady() const { return findCombo(true); }            // だせる がったいわざ (-1 = ない)
    int comboPair() const { return comboReady() >= 0 ? comboReady() : findCombo(false); }             // ちからが たまれば だせる がったいわざ
    void welcome(int replace);         // -1 = くわえる / -2 = またね / 0.. = その こと かわる
    void gather();                     // はなれた なかまを そばに よぶ
    void trade(int a, int b);          // いれかえ
    bool use(int slot, int dir);
    bool toss(int slot, int dir);
    bool put(int slot);
    void discard(int slot) { takeAway(slot); }
    int combine(int a, int b);  // できた レシピの ばんごう。-1 = くっつかない
    void choose(int i);         // とくぎを えらぶ
    bool buy(int i);
    int price(const Item& it) const;
    bool active(size_t i) const { return i < kTeam && i < party.size() && !party[i].tired; }
    bool ready(size_t i) const { return active(i) && party[i].charge >= talents[party[i].kind].turns; }
    int allyMax(const Ally& a) const { return (10 + level * 3 + breeds[a.kind].hp / 4) * (a.star + 1 + a.shiny) / 2; }
    int gift(Trait t) const {  // おねがいを かなえた こが いっしょに いる ときの とくべつな ちから
        int n = 0;
        for (size_t i = 0; i < kTeam; ++i) n += active(i) && (wishes >> party[i].kind & 1) && cast[party[i].kind].gift == t;
        return n;
    }
    bool granted(int kind) const;  // いま その こ の おねがいが かなう
    int force(const Ally& a) const { return (6 + level * 2) * (a.star + 1 + a.shiny) / 2; }
    int room4() const { return kTeam + cart - static_cast<int>(party.size()); }

    // --- しらべる -----------------------------------------------------
    static bool in(int px, int py) { return px >= 0 && py >= 0 && px < kMap && py < kMap; }
    static size_t id(int px, int py) { return static_cast<size_t>(py * kMap + px); }
    Tile at(int px, int py) const { return in(px, py) ? static_cast<Tile>(tile[id(px, py)]) : Wall; }
    int roomAt(int px, int py) const { return in(px, py) ? room[id(px, py)] : kHall; }
    bool open(int px, int py) const {
        const Tile t = at(px, py);
        return t != Wall && t != Shelf && !(px == shopX && py == shopY);
    }
    bool visible(int px, int py) const;
    Foe* foeAt(int px, int py);
    Ally* allyAt(int px, int py);
    const Drop* dropAt(int px, int py) const;
    bool threatened() const;  // みえている てきが いる
    int attack() const;
    int defense() const;
    int capacity() const { return 12; }
    int expNext() const { return 6 + level * 6 + level * level * 2; }
    bool shockOn() const { return turns % 4 == 3; }
    bool shockSoon() const { return turns % 4 == 2; }
    // うえの かいほど つよい。くらい みちは もっと つよい
    int foeMaxHp(const Foe& f) const { return breeds[f.kind].hp * (80 + floor * 20) / 100 * (dark && f.kind < Guard ? 13 : 10) / 10 * (f.shiny ? 7 : 5) / 5; }
    int foeAtk(const Foe& f) const { return f.kind >= Guard ? breeds[f.kind].atk * 15 / 10 : breeds[f.kind].atk * (80 + floor * 22) / 100 * (dark ? 12 : 10) / 10; }
    static std::string label(const Item& it);
    const Foe* boss() const;  // おおどけいか ぬし (ドレスの うつしみは のぞく)
    static bool copy(const Foe& f) { return f.kind == Bride && f.loot.plus; }

    std::string encode() const;
    bool decode(const std::string& text);

private:
    std::vector<Foe> born_;
    std::array<int16_t, kMap * kMap> dist_{};

    void begin();
    void finish();
    void say(std::string s);
    void sound(Snd s, int at) { Fx f; f.type = Fx::Sound; f.at = at; f.snd = s; fx.push_back(f); }
    void pop(int px, int py, std::string t, int tone, int at);
    void effect(Fx::Type t, int px, int py, int at);
    void strike(Foe& f);
    void hurtFoe(Foe& f, int dmg, int at);
    void hurtMe(int dmg, const std::string& by, int at, bool pierce = false);
    void heal(int n);
    void gain(int n);
    void daze(Foe& f, int how, int n);
    void rollOffer();
    void arrive();
    void pick();
    void shove(int dir, int n, const char* by);
    void look();
    void survey(bool all);
    void think(size_t i);
    void bossThink(Foe& f);
    void nushiThink(Foe& f);
    void calm(Foe& f, int at);  // ぬしが おちついた
    void mark(int a, int b, int power);
    void mercy();
    void chase(Foe& f, bool away = false);
    void wander(Foe& f);
    bool foeStep(Foe& f, int nx, int ny);
    void bite(Foe& f, int dmg);
    void warpMe();
    void measure();
    bool free(int px, int py);
    bool line(const Foe& f, int range, int& dir, int& len) const;
    void split(int px, int py, int hpEach);
    Item randomItem();
    Item randomLoot();
    void spawn(int kind, int px, int py, bool asleep);
    int randomBreed();
    int resident(int r);
    Item goodsOf(int corner);
    void enjoy();
    bool randomSpot(int& px, int& py, int avoidRoom);
    bool carve();
    void furnish();
    void arena();
    void blast(int cx, int cy, int dmg, int daze, int at);
    void takeAway(int slot);
    bool flash_ = false;
    void befriend(const Foe& f, int at);
    bool settle(Ally& a);
    void friends();
    void hurtAlly(Ally& a, int dmg, int at);
    Ally* beside(const Foe& f);
    bool biteAlly(Foe& f, int dmg);
    int aim();
    void unleash(int kind, int p);
    void scoop();
    std::vector<Foe*> seen();
    void push(Foe& f, int dir, int n);
    template <class A> void archive(A& a);
    void tidy();  // よみこんだ すうじを ありえる はんいに おさめる
};

}  // namespace uri::depart
