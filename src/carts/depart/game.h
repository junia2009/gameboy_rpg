// よふかしデパートの ルール (がめん・おとは もたない)。1ターンごとに すすみ、
// おきたことを fx (えんしゅつ) と log (メッセージ) に のこす。
#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "data.h"

namespace uri::depart {

constexpr int kMap = 36;
enum Tile : uint8_t { Wall, Floor, Shelf, Stairs, Wet, BeltD, BeltU, BeltL, BeltR, Fit, Shock };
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
struct Room { int x = 0, y = 0, w = 0, h = 0; };

enum Stun : int { Awake, Sleep, Dizzy, Dance };
struct Foe {
    int kind = 0, x = 0, y = 0, hp = 1;
    int stun = 0, how = Awake;
    int state = 0;  // しゅるいごとの つかいみち (ころがる ためなど)
    int dir = 0;
    int alert = 0;  // 1 = きづいている
    Item loot;      // もっている どうぐ (びっくりばこは この どうぐの ふりを する)
    // えんしゅつ用 (セーブしない)
    int ox = 0, oy = 0, lunge = -1, lungeAt = 0;
};
struct Danger { int x = 0, y = 0, fuse = 0, power = 0; };

enum class Snd : int { Step, Swing, Hit, Hurt, Kill, Pick, Coin, Eat, Throw, Boom, Flash, Warp, Level, Stairs, Alarm, Tick, Tock, Wind, Craft, Miss, Zap, Reveal };
struct Fx {
    enum Type { Pop, Poof, Shot, Blast, White, Sound, Shake } type = Pop;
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
    int hard = 0, daily = 0, seed = 1;  // seed: かいごとの かたちは これと かいの かずだけで きまる
    int x = 0, y = 0, face = 0, hp = 30, maxHp = 30, exp = 0, might = 0;
    int sleepy = 0;  // 0..1000
    int held = 0, hidden = 0, regen = 0, hand = -1, body = -1;  // hand, body = bag の ばんごう
    int perks[PerkCount] = {};
    int pending = 0;  // えらんでいない とくぎの かず
    int offer[3] = {};
    Phase phase = Phase::Play;
    std::vector<Item> bag;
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

    // --- そうさ (true = ターンが すすんだ) ----------------------------
    void start(uint32_t seed, int starter, bool hardMode);
    void enterFloor(int f);
    bool move(int dir);
    bool rest();
    bool climb();  // エスカレーターに のる
    bool use(int slot, int dir);
    bool toss(int slot, int dir);
    bool put(int slot);
    int combine(int a, int b);  // できた レシピの ばんごう。-1 = くっつかない
    void choose(int i);         // とくぎを えらぶ
    bool buy(int i);
    int price(const Item& it) const;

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
    const Drop* dropAt(int px, int py) const;
    bool threatened() const;  // みえている てきが いる
    int attack() const;
    int defense() const;
    int capacity() const { return 12; }
    int expNext() const { return 8 + level * 7 + level * level * 2; }
    bool shockOn() const { return turns % 4 == 3; }
    bool shockSoon() const { return turns % 4 == 2; }
    int foeMaxHp(int kind) const { return hard ? breeds[kind].hp * 7 / 5 : breeds[kind].hp; }
    int foeAtk(int kind) const { return hard ? breeds[kind].atk * 13 / 10 : breeds[kind].atk; }
    static std::string label(const Item& it);
    const Foe* boss() const;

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
    bool randomSpot(int& px, int& py, int avoidRoom);
    bool carve();
    void furnish();
    void arena();
    void blast(int cx, int cy, int dmg, int daze, int at);
    void takeAway(int slot);
    template <class A> void archive(A& a);
};

}  // namespace uri::depart
