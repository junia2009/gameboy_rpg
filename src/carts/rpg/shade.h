// やおよろず: かげの まき ー よこスクロールの アクション (うごきだけ。えは shade_scene.cpp)
//   ちびがみを じぶんに やどす「かみおろし」で、タイプごとの ちからを つかう。
//   ShadeSim は まるごと コピーできるので、テストで「ちからなしでも クリアできるか」を さがせる。
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "creatures.h"

namespace uri::rpg {

// かみおろしの ちから: タイプごとに ぜんぶ ちがう (ならびは Type と おなじ)
//   かけっこ・ひのたま・みずばしら・つるのて・はごろも・いわくだき・らくらい・こおりのいき・くろがね・ひかりのはし・かげぬけ・ひとだま
enum class Boon : int { None = 0, Normal, Fire, Water, Grass, Wind, Earth, Thunder, Snow, Metal, Light, Night, Spirit, Count };
Boon boonOf(Type t);
const char* boonName(Boon b);
const char* boonHelp(Boon b);
Color boonColor(Boon b);

constexpr int kShadeIntroBit = 224;   // かげが ないことに きづいた
constexpr int kShadeStageBit = 225;   // たそがれの しんでんを こえた
constexpr int kShadeShardBit = 226;   // かげの かけら 226〜228
constexpr int kShadeEchoBit = 229;    // エコーに あった
constexpr int kCityStageBit = 230;    // オリュンの みやこを こえた (かげと たたかえる)
constexpr int kCityShardBit = 231;    // 231〜233
constexpr int kShadowBit = 234;       // じぶんの かげに かった
constexpr int kCityIntroBit = 235;
constexpr int kZenosBit = 236;        // ゼノスに かった
constexpr int kTowerShardBit = 237;   // 237〜239
constexpr int kTowerBit = 240;        // くろい おひさまを しずめた
constexpr int kDawnBit = 241;         // ユラと かえってきた (かげの まき おしまい)
constexpr int kTowerIntroBit = 242;
constexpr int kTowerTopBit = 243;     // とうの てっぺんに ついた

struct Foe {
    enum Kind { Amphora, Harpy, Archer, Statue, Gorgon, Orb, Flame, Bark } kind;
    float x, y, vx, vy;   // あしもとの まんなか
    float homeX, homeY;
    int t = 0;
    bool dead = false;
    int ice = 0;          // こおっている じかん (うえに のれる)
    bool stone = false;   // みられて いる せきぞう (うごかない・いたくない・のれる)
};
// らくらいの えんしゅつ・ひかりの はし
struct Flash { float x, y; int t; };
struct Bridge { float x, y; int t; };
struct Lift {
    float x, y, homeX;    // ひだりうえ
    float dx = 0;
    int phase;
    float endX = 0;       // てんまの くるま: のると ここまで はしる
    bool run = false;
    float homeY = 0, dy = 0, wheel = 0;  // wheel > 0: まんなかの まわりを まわる (はんけい)
};
struct Torch { float x, y; bool lit = false; };

struct ShadeSim {
    static constexpr int kRows = 18;
    static constexpr int kLifeMax = 5;
    static constexpr int kHalfW = 5, kTall = 18;
    enum Event { EvJump = 1, EvHurt = 2, EvStomp = 4, EvOlive = 8, EvShard = 16, EvCheck = 32, EvHeal = 64, EvFlame = 128, EvDash = 256,
                 EvBubble = 512, EvBreak = 1024, EvFall = 2048, EvBossHit = 4096, EvBossRoar = 8192, EvBossDown = 16384, EvArena = 32768,
                 EvGust = 1 << 16, EvBolt = 1 << 17, EvIce = 1 << 18, EvBridge = 1 << 19, EvPhase = 1 << 20, EvSoul = 1 << 21, EvVine = 1 << 22, EvClang = 1 << 23,
                 EvEmpty = 1 << 24, EvCart = 1 << 25, EvSlam = 1 << 26, EvTorch = 1 << 27, EvBounce = 1 << 28 };
    static constexpr int kCityBossHp = 4;
    static constexpr int kBridgeW = 64;
    enum class Boss { Off, Idle, Aim, Charge, Stun, Bark, Down };

    explicit ShadeSim(int stage = 0);  // 0 たそがれの しんでん / 1 オリュンの みやこ / 2 あけがたの とう (たて) / 3 かえりみち
    void step(uint16_t held, uint16_t pressed);  // uri::Button
    void setBoon(Boon b, int gaugeMax);
    void respawn(bool full);

    int width() const { return static_cast<int>(rows[0].size()); }
    int height() const { return static_cast<int>(rows.size()); }
    bool tower() const { return stage == 2; }
    char at(int cx, int cy) const;
    bool solidAt(int cx, int cy) const;

    int stage = 0;
    std::vector<std::string> rows;
    std::vector<Foe> foes;
    std::vector<Lift> lifts;
    std::vector<int> crumble;     // くずれる ゆか: ふまれてからの じかん (マスごと)
    // しゅじんこう
    float x = 0, y = 0, vx = 0, vy = 0;
    int dir = 1;
    bool ground = false;
    int coyote = 0, buffer = 0, invul = 0, dash = 0, lift = -1, anim = 0, cast = 0;
    bool bubbled = false, gliding = false;  // bubbled: みずばしら・はごろもは 1かいの ジャンプで 1ど
    bool spring = false;                    // ふきあげられて いる (Aを おさなくても たかく とぶ)
    bool swift = false, iron = false;       // かけっこ・くろがね (おしている あいだ)
    int phase = 0;                          // かげぬけ
    int souls = 0, soulT = 0;               // ひとだまの かず
    int vine = 0, vineLen = 0;              // つるの のこり じかん (vineLen = ぜんたい、0 なら からぶり)
    float vineX = 0, vineY = 0, vineFromX = 0, vineFromY = 0;
    std::vector<Flash> flashes;
    std::vector<Bridge> bridges;
    std::vector<int> frozen;                // かわの こおり (よこの マスごと)
    int life = kLifeMax;
    // かみおろし
    Boon boon = Boon::None;
    float gauge = 0;
    int gaugeMax = 60, rest = 0;
    // すすみぐあい
    float checkX = 0, checkY = 0;
    int olives = 0, shards = 0;   // shards = ビット
    int falls = 0;
    int t = 0;
    unsigned events = 0;
    // ふりかえらずの みち
    int pathA = 0, pathB = 0;     // マス
    float chase = -1000;
    bool chasing() const { return !tower() && x > pathA * 16 && x < pathB * 16; }
    // とう: したから せりあがる かげの なみ (pathA・pathB は ぎょう)
    float tide = 1e6f;
    bool tiding() const { return tower() && y < pathA * 16 && y > pathB * 16; }
    std::vector<Torch> torches;   // せいか: ぜんぶ ともすと おひさまが おちて くる
    int litTorches() const;
    int volley = 0;
    int goal = 0;                 // かえりみちの でぐち (マス)
    // もんばん
    Boss boss = Boss::Off;
    int arena = 0;                // ひだりの はしの マス
    float bx = 0, by = 0, bvx = 0;
    int bt = 0, bhp = 3, bdir = -1;
    bool combo = false;           // きょじんの 2れんぞく
    int bossHp() const { return stage == 1 ? kCityBossHp : 3; }
    // いろの ゆか (1 と 2 が こうたいで あらわれる)。きえる まえは ちかちか する
    bool beatOn(char c) const { return (t + (c == '2' ? 110 : 0)) % 220 < 126; }
    bool beatWarn(char c) const { return (t + (c == '2' ? 110 : 0)) % 220 >= 98; }

private:
    void hurt(int n);
    void moveX(float d);
    void moveY(float d);
    void stepFoes();
    void useBoon(uint16_t held, uint16_t pressed);
    void castVine();
    void hitBoss();                         // めを まわして いる ときだけ きく
    bool blocks(int cx, int cy) const;      // しゅじんこうに とっての かべ (かげぬけ ちゅうは いばらと ひびを とおる)
    bool river(int cx) const { return at(cx, kRows - 1) == '~'; }
    void stepBoss();
    void stepGiant();
    void stepSun();
    void stepTide();
    void resetBoss();
    void touchTiles();
    void breakCell(int cx, int cy, char what);
    bool overlap(float fx, float fy, float hw, float h) const;
};

// えと シーン (shade_scene.cpp)
void drawShadeGate(Screen& s, int x, int y, uint32_t frame);  // むらに たつ いしの もん (x,y は マスの ひだりうえ)
void drawShadeWorld(Screen& s, const ShadeSim& m, float cam, int t, bool actors, float camY = 0);
void drawShadeLand(Screen& s, int t);
void drawKing(Screen& s, int x, int y, int scale);  // おう ゼノス (20x30)
void drawShadeArena(Screen& s, uint32_t t, bool top = false);  // かげとの しょうぶの はいけい
const ShadeSim* shadeLive();           // いま あそんでいる ステージ (テスト用。なければ nullptr)
bool shadeTalking();                   // かいわ などで とまっている (テスト用)
std::vector<std::string> shadeDawnLines();
std::vector<std::string> shadeLines(); // もじの はばの チェック用

const std::vector<std::string>& shadeStage(int stage = 0);

}  // namespace uri::rpg
