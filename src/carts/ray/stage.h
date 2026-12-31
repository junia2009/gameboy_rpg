// ステージの なかの うごき (がめんや おとには さわらない。テストからも そのまま うごかせる)
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "../../core/input.h"
#include "save.h"

namespace uri::ray {

constexpr int kT = 16;                 // マスの 大きさ
constexpr int kViewW = 240, kViewH = 256;  // したの 32 ドットは ステータス

enum StageFlag { kWater = 1, kDark = 2, kMoon = 4, kRising = 8, kIce = 16, kFade = 32, kStorm = 64, kChase = 128 };

struct Level {
    const char* name;
    int flags;
    std::vector<const char*> chunks;       // よこに つなぐ もじの 絵 (levels.h)
    std::vector<const char*> radio;        // '0'〜'9' の ばしょで パウロが しゃべる
};
const Level& levelAt(int node);
const Level& levelBeyond(int node);     // 第2部 (levels2.cpp)

enum Kind : uint8_t { Porun, Pyonta, Hanemushi, Togeuni, Houdai, Tobiuo, Kodama, Tatemushi, Hidane, Koumori,
                      Hanahoki, Kaminari, Tsumuji, Kagebozu, kEnemies,
                      LiftH = 20, LiftV, Press, Fog };
enum Shot : uint8_t { Pellet, BigShot, GroundWave, DarkShot, Crate, FallStar, Beam, Pillar, Bolt, Petal, Blade, Rock, SunShot, Frost, Returned,
                      Harpe, Triaina, Pelion, Ropalon, Hydra, Keraunos, Seedling };  // SunShot から うしろは レイの たま
enum Snd { SJump, SFlap, SStomp, SPulse, SCharge, SHit, SHurt, SSeed, SMedal, SHeart, SBreak, SSpring, SShot, SDash, SBubble, SDawn,
           SLevel, SCheck, SGoal, SKo, SBoss, SBossHit, SBossDown, SBump, SSplash, SFreeze, SSleep, SPlink, SRadio, SSwitch, SNo, SWarn, SGun, SShotgun, SRifle, SLaunch, SBlast, SMissile, SRail, SBeat, SWarp, SGust, SThunder, SEchoStep, kSnds };

struct Ent {
    Kind kind; float x, y, vx = 0, vy = 0; float ox = 0, oy = 0;
    int hp = 1, t = 0, state = 0, dir = -1, flash = 0, frozen = 0;
    bool dead = false, awake = false;
};
struct Bullet { Shot kind; float x, y, vx, vy; int t = 0; int dmg = 0; bool dead = false; int last = -1; };  // last = さいごに あてた てき (つらぬく たま)
struct Drop { int kind; float x, y, vx, vy; int t = 0; bool dead = false; };  // 0=たね 1=ハート 2=EN 3=おべんとう
struct Spark { float x, y, vx, vy; int life; int color; int size; };
struct Popup { float x, y; int t; int value; int kind; };                   // kind 0=ダメージ 1=うけた 2=かいふく 3=XP

struct Player {
    float x = 0, y = 0, vx = 0, vy = 0;
    int dir = 1;
    bool ground = false, swim = false;
    int coyote = 0, buffer = 0, flapsLeft = 0, flapT = 0, run = 0, anim = 0;
    int inv = 0, hurt = 0, pulse = 0, pulseR = 0, cool = 0, charge = 0;
    int bubble = 0, dash = 0, dawn = 0, asleep = 0;
    int shield = 0;                         // シールドが もどるまで (0 = はっている)
    int sun = 0, sunWait = 0;               // サンブレイカー: のこり と つぎまで
    int combo = 0, tapDir = 0, tapT = 0;    // れんぞくふみつけ・エアダッシュの 2かいおし
    bool kick = false, airDashed = false;
    int gunCool = 0, gunT = 0;
    float sleep = 0, en = 20;
    int hp = 20;
    int riding = -1;
};

struct Boss {
    bool on = false;
    int kind = 0;
    float x = 0, y = 0, vx = 0, vy = 0, tx = 0, ty = 0;
    int hp = 0, maxHp = 0, t = 0, state = 0, step = 0, flash = 0, warn = 0, dir = -1, inv = 0, count = 0, gunInv = 0;
    bool rewound = false, hidden = false;   // hidden = すがたを けしている (あたらない)
    int stun = 0;                           // うごけない あいだは 2ばい きく
    int dying = 0;
    float hw = 30, hh = 16;
};

class Stage {
public:
    enum Phase { Play, Ko, Goal, BossDown };

    Stage(int node, const Profile& profile, uint32_t seed = 1);

    void step(uint16_t held, uint16_t pressed);

    int node = 0, world = 0, flags = 0;
    int w = 0, h = 0;
    std::vector<char> tiles;
    std::vector<char> wet;                 // 水の なかの マス (たねや てきの いた ばしょも ふくむ)
    Profile p;
    Player pl;
    Boss boss;
    std::vector<Ent> ents;
    std::vector<Bullet> bullets;
    std::vector<Drop> drops;
    std::vector<Spark> sparks;
    std::vector<Popup> pops;
    std::vector<int> sounds;               // このフレームで ならす おと
    struct Spot { float x, y; int id; };
    std::vector<Spot> medals, checks, radios;
    std::vector<Spot> doors;               // ワープの とびら。2つずつ くみ (0-1, 2-3, ...)
    std::vector<int> doorKind;             // くみごとの いろ
    int warpT = 0;                         // とびらを とおった しるし (えんしゅつ)
    static constexpr int kBeat = 96;       // リズムブロックが いれかわる ながさ
    bool guarded() const { return (p.tr(Shield) || p.tr(Aegis)) && pl.shield == 0; }  // たてを はっている
    int guardT = 0;                        // たてで ふせいだ しるし
    int stop = 0;                          // てきの じかんが とまっている のこり (アイギスの たて)
    int beatT = 0;                         // さいごに いれかわった とき
    bool beats = false;
    // エコー: レイの すこし まえの うごきを なぞり、パルスも まねる
    static constexpr size_t kTrail = 34;
    std::vector<Player> trail;             // からっぽ = いない
    int echoPulse = 0, echoWait = 0; bool echoBig = false;
    struct Foot { float x, y; int t; };
    Foot foot{0, 0, 0};                    // こだまの あしば (t = のこり)
    const Player* echo() const { return trail.empty() ? nullptr : &trail[trailAt_]; }
    float darkX = -1e9f;                   // おいかけてくる よる の はし
    Spot goal{0, 0, 0};
    int medalsGot = 0;
    int checkpoint = -1;
    int radio = -1, radioT = 0;
    int phase = Play, phaseT = 0, time = 0, kos = 0;
    int seedsGot = 0, xpGot = 0, levelUps = 0, levelUpT = 0;
    float camX = 0, camY = 0, look = 0;
    float lavaY = 1e9f;
    float maxX = 0;
    int shake = 0, blackout = 0;
    bool god = false;                      // テスト用: ダメージを うけない

    char at(int tx, int ty) const {
        if (tx < 0 || tx >= w) return '#';
        if (ty < 0 || ty >= h) return ' ';
        return tiles[static_cast<size_t>(ty * w + tx)];
    }
    bool water(int tx, int ty) const { return tx >= 0 && ty >= 0 && tx < w && ty < h && wet[static_cast<size_t>(ty * w + tx)]; }
    static bool solid(char c) { return c == '#' || c == 'H' || c == 'B' || c == '?' || c == '!' || c == 'X' || c == '<' || c == '>' || c == 'S' || c == 'U' || c == 'Y' || c == 'W'; }
    static bool windy(char c) { return c == '|' || c == '{' || c == '}'; }
    static bool oneWay(char c) { return c == '=' || c == '-'; }
    bool isBoss() const { return isBossNode(node); }
    bool useBento();
    bool finished() const { return (phase == Goal || phase == BossDown) && phaseT > 150; }
    int pulseRadius(bool big) const { return big && p.tr(Overload) ? 150 : (big ? 50 : 30) + p.tr(Wide) * 6; }
    int chargeTime() const { return 48 - p.tr(Quick) * 12; }
    int atk() const;                       // そうびの セットこうかも いれた こうげき
    float pauloX = 0, pauloY = 0;          // ついてくる パウロ
    int pauloShot = 0;                     // うった しるし
    float width() const { return static_cast<float>(w * kT); }
    float height() const { return static_cast<float>(h * kT); }
    struct Size { float w, h; };
    static Size sizeOf(Kind k);

    void shootAt(Shot k, float x, float y) { shoot(k, x, y, 0, 0); }  // テスト用
    void gainForTest(int n) { gainXp(n); }

private:
    uint32_t rng_ = 1;
    struct Born { char c; int tx, ty; };
    std::vector<Born> born_;               // てきや しかけの さいしょの ばしょ
    std::vector<int> crumble_;             // くずれる ゆかの タイマー (マスごと)
    std::vector<int> crumbling_;
    float safeX_ = 0, safeY_ = 0, startX_ = 0, startY_ = 0;
    float prevY_ = 0;
    bool downHeld_ = false;
    static constexpr int kLongBubble = 36000;  // あわの ヘルメット: こわれるまで
    size_t trailAt_ = 0;
    bool warpReady_ = true, revived_ = false, phoenix_ = false, rewound_ = false;
    struct Past { float x, y; int hp; };
    static constexpr size_t kPast = 180;
    std::vector<Past> past_;               // まきもどし: 3びょうぶんの いばしょ
    size_t pastAt_ = 0;
    int twinT_ = 0, twinR_ = 0, twinDmg_ = 0; bool twinBig_ = false;
    int gunCount_ = 0, supportT_ = 0, droneT_ = 0, seedPart_ = 0, echoGun_ = 0; bool echoGunBig_ = false;
    enum Cause { ByOther, ByPulse, ByGun, ByChain } cause_ = ByOther;  // なにで たおしたか

    int rnd(int n) { rng_ = rng_ * 1664525u + 1013904223u; return static_cast<int>((rng_ >> 12) % static_cast<uint32_t>(n)); }
    void set(int tx, int ty, char c) { if (tx >= 0 && ty >= 0 && tx < w && ty < h) tiles[static_cast<size_t>(ty * w + tx)] = c; }
    void parse(const Level& lv);
    void spawnAll();
    void spawnBoss();
    void restart();
    void snd(int s) { sounds.push_back(s); }
    void burst(float x, float y, int n, int color, float power = 2.f, int size = 2);
    void pop(float x, float y, int value, int kind) { if (pops.size() < 24) pops.push_back({x, y, 0, value, kind}); }

    void player(uint16_t held, uint16_t pressed);
    void useLeaf();
    void fireGun(bool big);
    void gunShot(float px, float py, int dir, bool big, float scale);
    void rail(float x, float y, float d, int dmg, float half);
    void helpers();
    void chain(const Ent& from, int left, float reach, int dmg, bool bolt);
    void spill(float x, float y, int n);
    void kickLand();
    void shielded();
    void sunrise();
    bool standUp();
    void blast(Bullet& b);
    void movePlayer();
    bool blocked(float x, float y, float hw, float hh) const;
    void bump(int tx, int ty);
    void smash(int tx, int ty);
    void touchTiles();
    void hurt(int dmg, float fromX, bool pit = false);
    void ko();
    void firePulse(bool big);
    void pulseAt(float cx, float cy, float r, int dmg, bool big, bool own);
    void gimmicks(uint16_t pressed);
    void bolt(float x, float y) { shoot(Bolt, x, y, 0, 4.4f); }
    int stompPower();
    void enemies();
    void enemy(Ent& e);
    void moveEnt(Ent& e, float hw, float hh, bool& hitWall, bool& ground);
    void damageEnemy(Ent& e, int dmg, bool freeze = false);
    int enemyAtk() const { return 4 + world * 5 / 2 + (world >= kFirstPart ? 2 : 0); }
    void shots();
    void shoot(Shot k, float x, float y, float vx, float vy, int dmg = 0) { if (bullets.size() < 90) bullets.push_back({k, x, y, vx, vy, 0, dmg ? dmg : enemyAtk()}); }
    void aim(Shot k, float x, float y, float speed, float spread = 0);
    void items();
    void bossStep();
    void damageBoss(int dmg, bool gun = false);
    void styx(); void charon(); void orthros(); void cerberus(); void nyx(); void mirror();
    void acheron(); void talos(); void thanatos(); void erebus();
    void nextStep(int state) { boss.state = state; boss.t = 0; boss.count = 0; }
    bool glide(float x, float y, float speed);
    void camera(bool snap = false);
    bool sheltered(float x, float y) const { for (int ty = static_cast<int>(y - 24) / kT; ty >= 0; --ty) if (const char c = at(static_cast<int>(x) / kT, ty); solid(c) || oneWay(c)) return true; return false; }
    void gainXp(int n);
};

}  // namespace uri::ray
