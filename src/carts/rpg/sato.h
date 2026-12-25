// やおよろず: さとづくり (あかりの きえた さと)
//   sato.cpp       さとの きろく・じかんが すすむ しくみ・ものがたり
//   sato_life.cpp  さとの ひとと ちびがみの くらし (あるく・はたらく・しゃべる) と え
//   sato_menu.cpp  さとの ちょうめん (いまの こと・すむ こ・たてもの・にっき)
// マップは まいにち すこしずつ かわるので、たてものや おきものは MapDef ではなく ここで きめる。
#pragma once

#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

#include "battle.h"
#include "sato_state.h"
#include "world.h"

namespace uri::rpg {

int satoDate(const std::tm& t);              // 1970ねんからの にっすう
bool satoOpen(const GameState& g);    // にしの みちが ひらいている (みずの しるし)
std::string satoGoal(const GameState& g);  // いま する こと
std::string satoNoteText(const GameState& g, const SatoNote& n);
void satoNote(GameState& g, int id, const std::string& a = "", const std::string& b = "");
// ときが すすむ (よるを すごした・るすに していた)。away = るすに していた にっすう。あさの ことばを かえす
Lines satoTick(GameState& g, int away = 1);
bool satoCanBuild(const GameState& g, int kind);
const char* satoJob(Type t);
// ことばを 18もじ・2ぎょうずつに わける。{N} しゅじんこう {S} さと
Lines satoSay(const GameState& g, const std::vector<std::string>& pages);

// ---------------------------------------------------------------- ばしょ
struct SatoPos { int x, y; };
constexpr int kSatoW = 28, kSatoH = 28;
constexpr int kDigX = 2, kDigY = 5, kDigW = 6, kDigH = 10;
constexpr SatoPos kSatoHokora{14, 3}, kSatoLamp{16, 14}, kSatoBoard{13, 14}, kSatoTree{20, 22};
extern const SatoPos kSatoPlotPos[kSatoPlots];
int satoDigMax(const GameState& g);           // ほれる かず
int satoDigCount(uint64_t dig);
uint64_t satoWet(const GameState& g);         // みずの きている みぞ
bool satoWatered(const GameState& g, int* ume = nullptr);  // たんぼと 3ぼんの うめに とどいた
char satoTile(const GameState& g, int x, int y);           // さとの じめん
bool satoRain(const GameState& g);                         // きょうの さとは あめ
Talk satoObaba(GameState& g);                              // やしろの おばば (にっきを みせる)
MapDef makeSato();

// ---------------------------------------------------------------- フィールドへの へんじ
struct SatoOut {
    Lines lines;
    bool ask = false;
    std::string yes = "はい", no = "いいえ";
    int code = 0;  // とじた あとに answer へ
    enum Do { None, Menu, Name, Night, Fight, Fest } act = None;  // とじた あとに する こと
    int arg = 0;   // Menu: ページ・あきち
    enum Sound { Talk, Get, Bump, Cry } sound = Talk;
    SpeciesId cry = SpeciesId::None;
    bool any() const { return !lines.empty() || act != None; }
};

const char* satoRelicName(int i);

class SatoLife {
public:
    void enter(const GameState& g, MapId m, uint32_t seed);
    bool on() const { return on_; }
    // まいフレーム。free = じゆうに あるける とき
    void update(GameState& g, int px, int py, bool free, uint32_t frame);
    // しぜんに おこる こと (あらしの おわり など)
    SatoOut poll(GameState& g);
    bool solid(const GameState& g, int x, int y, bool player) const;
    void push() { pushT_ = 24; }  // ぶつかりつづけると とおして くれる
    SatoOut use(GameState& g, int x, int y, Dir dir);
    SatoOut answer(GameState& g, int code, bool yes);
    std::vector<BuildingDef> buildings(const GameState& g) const;
    BattleSetup fight(const GameState& g) const;

    void drawGround(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const;
    struct Item { int baseY, kind, index; };
    std::vector<Item> items(const GameState& g) const;
    void drawItem(Screen& s, const GameState& g, const Item& it, int camX, int camY, uint32_t f) const;
    void drawHouses(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const;  // のれん・けむり
    void lights(const GameState& g, std::vector<Light>& v, int camX, int camY) const;
    void drawOver(Screen& s, const GameState& g, int camX, int camY, uint32_t f) const;  // あめ・あらし・ふきだし
    Tod tod(const GameState& g) const { return fest_ > 0 ? Tod::Night : storm_ > 0 ? (g.tod == Tod::Night ? Tod::Night : Tod::Evening) : g.tod; }

    bool storming() const { return storm_ > 0; }
    bool festing() const { return fest_ > 0; }
    void setHour(int h) { hour_ = h; }  // ほんたいの とけい。19〜21じは まだ みんな おきている
    void startFest(const GameState& g);
    void startStorm(GameState& g);

    struct Folk {
        bool person = false;
        int id = 0;               // SatoWho / mates の ばんごう
        int x = 0, y = 0, remain = 0;
        Dir dir = Dir::Down;
        bool parity = false, hidden = false, chat = false;
        int act = 0, actT = 0, partner = -1;
        SatoPos goal{0, 0};
        Dir goalDir = Dir::Down;
        std::vector<SatoPos> path;
        int px() const { return x * kTile - (dir == Dir::Left ? -1 : dir == Dir::Right ? 1 : 0) * remain; }
        int py() const { return y * kTile - (dir == Dir::Up ? -1 : dir == Dir::Down ? 1 : 0) * remain; }
    };
    const std::vector<Folk>& folk() const { return folk_; }

private:
    struct Thing { int x, y, kind, arg; bool solid; };
    std::vector<Thing> things(const GameState& g) const;
    void populate(const GameState& g, bool walkIn);
    void plan(const GameState& g, Folk& f);
    std::vector<SatoPos> route(const GameState& g, SatoPos a, SatoPos b) const;
    bool pass(const GameState& g, int x, int y) const;
    SatoOut talkPerson(GameState& g, Folk& f);
    SatoOut talkMate(GameState& g, Folk& f);
    SatoOut story(GameState& g, int who);
    SatoOut useThing(GameState& g, const Thing& t);
    Lines chatter(const GameState& g, const Folk& a, const Folk& b);
    Lines smallTalk(const GameState& g, int who, int act);
    void liveOn(GameState& g);  // できごとが ひとつ おわった
    uint32_t rnd();

    Tod life(const GameState& g) const { return g.tod == Tod::Night && hour_ >= 19 && hour_ < 22 ? Tod::Evening : g.tod; }

    bool on_ = false;
    int hour_ = 12;
    std::vector<Folk> folk_;
    uint32_t rng_ = 1;
    int px_ = 0, py_ = 0, pushT_ = 0, key_ = -1;
    int storm_ = 0;           // のこり フレーム
    int stormHit_[6] = {};
    bool stormEnd_ = false;
    int fest_ = 0;
    bool festEnd_ = false;
    int said_[kSatoPeople] = {}, mateSaid_[kSatoMates] = {};
};
constexpr int kStormTime = 60 * 70, kStormNeed = 5;
constexpr int kFestTime = 60 * 9;
extern const SatoPos kStormPos[6];
extern const char* const kStormName[6];

// テストよう: いまの ようす
struct SatoProbe {
    SatoState st;
    std::vector<SatoLife::Folk> folk;
    int x = 0, y = 0;
    bool walk = false, storm = false, fest = false;
};
SatoProbe& satoProbe();

// ---------------------------------------------------------------- さとの ちょうめん
class SatoMenu {
public:
    enum Page { Now, Mates, Build, Diary };
    void open(int page, int plot);  // plot >= 0: その あきちに たてる
    bool update(Console& c, GameState& g);  // とじたら true
    void draw(Screen& s, const GameState& g, uint32_t frame) const;
    bool changed = false;  // すむ こ・たてものが かわった

private:
    void say(Console& c, const std::string& t, bool good);
    std::vector<std::pair<bool, int>> pickList(const GameState& g) const;
    int page_ = 0, plot_ = -1, sel_ = 0, top_ = 0, noteT_ = 0;
    bool pick_ = false, back_ = false;
    std::string note_;
};

}  // namespace uri::rpg
