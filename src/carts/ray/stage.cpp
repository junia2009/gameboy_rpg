#include "stage.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace uri::ray {

namespace {
int tileOf(float v) { return static_cast<int>(std::floor(v / static_cast<float>(kT))); }
bool overlap(float ax, float ay, float ahw, float ah, float bx, float by, float bhw, float bh) {  // どちらも あしもと きじゅん
    return std::fabs(ax - bx) < ahw + bhw && ay > by - bh && ay - ah < by;
}
float approach(float v, float to, float d) { return v < to ? std::min(to, v + d) : std::max(to, v - d); }
constexpr float kPw = 6, kPh = 20;  // レイの あたり (よこ半分・たかさ)
constexpr float kPi = 3.14159265f;
}  // namespace

Stage::Size Stage::sizeOf(Kind k) {
    switch (k) {
        case Hanemushi: case Koumori: return {14, 12};
        case Tobiuo: return {16, 12};
        case Hidane: return {12, 16};
        case Hanahoki: return {18, 20};
        case Kaminari: return {20, 14};
        case LiftH: case LiftV: return {48, 10};
        case Press: return {30, 32};
        default: return {15, 15};
    }
}

Stage::Stage(int n, const Profile& profile, uint32_t seed) : node(n), world(worldOf(n)), p(profile), rng_(seed * 2654435761u + 7u) {
    const Level& lv = levelAt(n);
    flags = lv.flags;
    parse(lv);
    pl.hp = p.maxHp();
    pl.en = p.maxEn();
    if (p.wears(BubbleHelm)) pl.bubble = kLongBubble;
    pauloX = pl.x - 20; pauloY = pl.y - 34;
    spawnAll();
    camera(true);
    if (p.second()) trail.assign(kTrail, pl);
    beats = std::any_of(tiles.begin(), tiles.end(), [](char c) { return c == 'Y' || c == 'w'; });
}

void Stage::parse(const Level& lv) {
    struct Block { std::vector<std::string_view> rows; int w = 0; };
    std::vector<Block> blocks;
    h = 16;
    for (const char* c : lv.chunks) {
        Block b;
        std::string_view s = c;
        if (!s.empty() && s[0] == '\n') s.remove_prefix(1);
        while (!s.empty()) {
            const size_t e = s.find('\n');
            b.rows.push_back(s.substr(0, e));
            b.w = std::max(b.w, static_cast<int>(b.rows.back().size()));
            if (e == std::string_view::npos) break;
            s.remove_prefix(e + 1);
        }
        if (b.rows.back().empty()) b.rows.pop_back();
        h = std::max(h, static_cast<int>(b.rows.size()));
        w += b.w;
        blocks.push_back(std::move(b));
    }
    tiles.assign(static_cast<size_t>(w * h), ' ');
    int left = 0;
    for (const auto& b : blocks) {
        const int top = h - static_cast<int>(b.rows.size());
        for (size_t r = 0; r < b.rows.size(); ++r)
            for (size_t c = 0; c < b.rows[r].size(); ++c) set(left + static_cast<int>(c), top + static_cast<int>(r), b.rows[r][c]);
        left += b.w;
    }
    // 水は よこに つながった もの (たね・てき) の マスにも ひろげる
    wet.assign(tiles.size(), 0);
    auto carry = [&](int tx, int ty) { const char c = at(tx, ty); return c != ' ' && !solid(c) && !oneWay(c) && c != 'L'; };
    for (int ty = 0; ty < h; ++ty) {
        for (int tx = 0; tx < w; ++tx) wet[static_cast<size_t>(ty * w + tx)] = at(tx, ty) == '~' || (carry(tx, ty) && water(tx - 1, ty));
        for (int tx = w - 1; tx >= 0; --tx) if (carry(tx, ty) && water(tx + 1, ty)) wet[static_cast<size_t>(ty * w + tx)] = 1;
    }
    // しるしの マスを とりだす
    int order = 0;
    std::vector<Spot> gates;
    for (int tx = 0; tx < w; ++tx) for (int ty = 0; ty < h; ++ty) {
        const char c = at(tx, ty);
        const float x = static_cast<float>(tx * kT + 8), y = static_cast<float>(ty * kT + kT);
        bool taken = true;
        if (c == 'P') { startX_ = safeX_ = pl.x = x; startY_ = safeY_ = pl.y = y; }
        else if (c == '*') medals.push_back({x, y - 8, order++});
        else if (c == 'C') checks.push_back({x, y, static_cast<int>(checks.size())});
        else if (constexpr std::string_view marks = "()[]/%"; marks.find(c) != std::string_view::npos) gates.push_back({x, y, static_cast<int>(marks.find(c))});
        else if (c == 'G') goal = {x, y, 0};
        else if (c >= '0' && c <= '9') radios.push_back({x, y, c - '0'});
        else if ((c >= 'a' && c <= 'n') || c == 'z' || c == 'p' || (c >= 'r' && c <= 't')) born_.push_back({c, tx, ty});
        else taken = false;
        if (taken) set(tx, ty, water(tx, ty) ? '~' : at(tx - 1, ty) == 'L' ? 'L' : windy(at(tx - 1, ty)) ? at(tx - 1, ty) : ' ');
    }
    for (int k = 0; k < 6; k += 2) {  // おなじ きごうを ひだりから じゅんに くみに する
        std::vector<Spot> a, b;
        for (const auto& g : gates) { if (g.id == k) a.push_back(g); if (g.id == k + 1) b.push_back(g); }
        for (size_t i = 0; i < std::min(a.size(), b.size()); ++i) for (Spot d : {a[i], b[i]}) { d.id = static_cast<int>(doors.size()); doors.push_back(d); doorKind.push_back(k / 2); }
    }
    medalsGot = p.medals[static_cast<size_t>(node)];
    crumble_.assign(tiles.size(), 0);
}

void Stage::spawnAll() {
    ents.clear(); bullets.clear(); drops.clear();
    for (const auto& [c, tx, ty] : born_) {
        const float x = static_cast<float>(tx * kT + 8), y = static_cast<float>(ty * kT + kT);
        int k = -1;
        if (c >= 'a' && c <= 'j') k = c - 'a';
        else if (c == 'p') k = Hanahoki;
        else if (c >= 'r' && c <= 't') k = Kaminari + (c - 'r');
        else if (c == 'm') k = LiftH;
        else if (c == 'n') k = LiftV;
        else if (c == 'k') k = Press;
        else if (c == 'z') k = Fog;
        if (k < 0) continue;
        Ent e{static_cast<Kind>(k), x, y};
        if (k >= LiftH) e.y = y - 4;
        if (k == Press) { e.x += 8; e.y = y; }
        e.ox = e.x; e.oy = e.y;
        static constexpr float tough[kEnemies] = {1.f, 1.2f, .8f, 1.6f, 1.8f, .9f, 1.4f, 1.8f, 1.f, .8f, 1.5f, 1.3f, 1.6f, 1.4f};
        if (k < kEnemies) e.hp = static_cast<int>(tough[k] * static_cast<float>(5 + world * 5));
        ents.push_back(e);
    }
    if (isBoss()) spawnBoss();
    if (flags & kChase) darkX = pl.x - 190;
    if (flags & kRising) lavaY = std::min(height() + 60.f, pl.y + 170.f);
}

void Stage::spawnBoss() {
    static constexpr int hps[kWorlds] = {100, 240, 440, 720, 940, 1250, 1900, 2700, 3500, 4000};
    static constexpr float hw[kWorlds] = {34, 40, 32, 40, 30, 9, 38, 24, 38, 17}, hh[kWorlds] = {15, 17, 14, 26, 22, 22, 16, 34, 20, 54};
    boss = {};
    boss.on = true;
    boss.kind = world;
    boss.hp = boss.maxHp = hps[world];
    boss.hw = hw[world]; boss.hh = hh[world];
    boss.x = width() - 56; boss.y = height() - 150;
    if (world == 5) { boss.x = width() - 48; boss.y = height() - 48; }
    if (world == 7) { boss.x = width() - 60; boss.y = height() - 48; }
    if (world == 9) { boss.x = width() - 26; boss.y = height() - 48; }
    boss.t = -60;
}

void Stage::burst(float x, float y, int n, int color, float power, int size) {
    for (int i = 0; i < n && sparks.size() < 140; ++i) {
        const float a = static_cast<float>(rnd(628)) / 100.f, v = power * static_cast<float>(40 + rnd(60)) / 100.f;
        sparks.push_back({x, y, std::cos(a) * v, std::sin(a) * v - .5f, 14 + rnd(16), color, size});
    }
}

void Stage::gainXp(int n) {
    if (p.setOn() == 1) n = n * 13 / 10;
    xpGot += n;
    const int ups = p.gain(n);
    if (ups) { levelUps += ups; levelUpT = 150; pl.hp = p.maxHp(); pl.en = p.maxEn(); snd(SLevel); burst(pl.x, pl.y - 10, 24, 0, 3); }
}

bool Stage::useBento() {
    if (!p.bento || pl.hp >= p.maxHp() || phase != Play) return false;
    --p.bento;
    const int heal = p.maxHp() / 2;
    pl.hp = std::min(p.maxHp(), pl.hp + heal);
    pop(pl.x, pl.y - 26, heal, 2);
    snd(SHeart);
    return true;
}

// ------------------------------------------------------------------ 1フレーム
void Stage::step(uint16_t held, uint16_t pressed) {
    sounds.clear();
    ++time; ++p.frames;
    if (radioT > 0) --radioT;
    if (levelUpT > 0) --levelUpT;
    if (shake > 0) --shake;
    if (blackout > 0) --blackout;
    if (warpT > 0) --warpT;
    if (guardT > 0) --guardT;

    if (phase == Ko) {
        if (++phaseT > 80) restart();
    } else {
        if (phase != Play) { ++phaseT; held = pressed = 0; }
        if (phase == Play) gimmicks(pressed);
        downHeld_ = held & kDown;
        player(held, pressed);
        pauloX += (pl.x - static_cast<float>(pl.dir) * 24 - pauloX) * .07f; pauloY += (pl.y - 34 - pauloY) * .07f;
        if (std::fabs(pauloX - pl.x) > 200 || std::fabs(pauloY - pl.y) > 260) { pauloX = pl.x - 20; pauloY = pl.y - 34; }
        if (phase == Play) helpers();
        if (stop > 0) --stop;
        enemies();
        if (boss.on) bossStep();
        shots();
        items();
    }
    for (auto& s : sparks) { s.x += s.vx; s.y += s.vy; s.vy += .06f; --s.life; }
    std::erase_if(sparks, [](const Spark& s) { return s.life <= 0; });
    for (auto& q : pops) { ++q.t; q.y -= q.t < 12 ? 1.f : .2f; }
    std::erase_if(pops, [](const Popup& q) { return q.t > 40; });
    camera();
}

void Stage::camera(bool snap) {
    look = approach(look, static_cast<float>(pl.dir) * 26.f, .9f);
    float cx = pl.x + look;
    if (boss.on) cx = std::clamp((pl.x + boss.x) / 2, pl.x - 96, pl.x + 96);  // ボスせんは ふたりとも うつす
    const float tx = std::clamp(cx - kViewW / 2.f, 0.f, std::max(0.f, width() - kViewW));
    float ty = camY;
    const float up = flags & kRising ? 130.f : 110.f;
    if (pl.y - camY < up) ty = pl.y - up;
    if (pl.y - camY > 190) ty = pl.y - 190;
    if (pl.ground || snap) ty = pl.y - 176;
    ty = std::clamp(ty, 0.f, std::max(0.f, height() - kViewH));
    camX = snap ? tx : camX + (tx - camX) * .16f;
    camY = snap ? ty : camY + (ty - camY) * .12f;
    maxX = std::max(maxX, pl.x);
}

// ------------------------------------------------------------------ レイ
bool Stage::blocked(float x, float y, float hw, float hh) const {
    for (int ty = tileOf(y - hh); ty <= tileOf(y - .01f); ++ty)
        for (int tx = tileOf(x - hw); tx <= tileOf(x + hw - .01f); ++tx)
            if (solid(at(tx, ty))) return true;
    return false;
}

void Stage::player(uint16_t held, uint16_t pressed) {
    Player& q = pl;
    if (q.inv > 0) --q.inv;
    if (q.hurt > 0) --q.hurt;
    if (q.cool > 0) --q.cool;
    if (q.gunCool > 0) --q.gunCool;
    if (q.gunT > 0) --q.gunT;
    if (q.pulse > 0) --q.pulse;
    if (q.bubble > 0) --q.bubble;
    if (q.dawn > 0) --q.dawn;
    if (q.shield > 0 && --q.shield == 0) { snd(SCheck); burst(q.x, q.y - 10, 10, 1, 2); }
    if (q.sunWait > 0) --q.sunWait;
    if (q.sun > 0) { --q.sun; if (time % 3 == 0) burst(q.x, q.y - 10, 1, 2, 1.6f, 3); }
    if (q.tapT > 0) --q.tapT;
    if (p.wears(FlowerCrown) && time % 150 == 0 && q.hp > 0 && q.hp < p.maxHp()) q.hp = std::min(p.maxHp(), q.hp + std::max(1, p.maxHp() / 60));
    if (q.flapT > 0) --q.flapT;
    q.en = std::min(p.maxEn(), q.en + (.028f + .0009f * static_cast<float>(p.level)) * (p.wears(ScaleCape) ? 1.6f : 1.f));

    // ねむけ
    if (q.asleep > 0) {
        if (--q.asleep == 0) { q.inv = 60; q.sleep = 0; }
        held = pressed = 0;
    }
    if (q.hurt > 14) held = pressed = 0;

    const bool wasSwim = q.swim;
    q.swim = water(tileOf(q.x), tileOf(q.y - 9));
    if (q.swim != wasSwim) { snd(SSplash); burst(q.x, q.y - 12, 8, 1, 2); }

    const char under = at(tileOf(q.x), tileOf(q.y + 1));
    const bool ice = !p.wears(SnowShoes) && q.ground && (flags & kIce) && under == '#';
    const bool boots = p.wears(Boots);
    int want = held & kRight ? 1 : held & kLeft ? -1 : 0;
    if (want && want == q.dir) q.run = std::min(60, q.run + 1); else q.run = want ? 0 : std::max(0, q.run - 4);
    if (want) q.dir = want;

    // エアダッシュ: くうちゅうで おなじ むきを 2かい
    if (pressed & (kLeft | kRight)) {
        const int d = pressed & kRight ? 1 : -1;
        if (p.tr(AirDash) && !q.ground && !q.swim && !q.airDashed && q.dash == 0 && q.tapT > 0 && q.tapDir == d) {
            q.dash = 12; q.dir = d; q.airDashed = true; q.kick = false; q.tapT = 0; snd(SDash);
            sunrise();
        } else { q.tapDir = d; q.tapT = 13; }
    }
    if (q.dash > 0) {
        --q.dash;
        q.vx = static_cast<float>(q.dir) * 5.2f; q.vy = 0; q.inv = std::max(q.inv, 8);
        if (time % 2 == 0) burst(q.x - static_cast<float>(q.dir) * 8, q.y - 10, 2, 2, 1.2f, 3);
        if (q.dash == 0) q.vx *= .4f;
    } else {
        float top = (q.run > 30 ? 2.3f : 1.65f) + (boots || p.wears(DaedalusShoes) ? .35f : 0);
        if (q.swim) top *= .82f;
        const float accel = ice ? .045f : q.ground ? .14f : .11f, brake = ice ? .022f : q.ground ? .22f : .07f;
        if (want) q.vx = approach(q.vx, static_cast<float>(want) * top, (q.vx * static_cast<float>(want) < 0 && !ice) ? .26f : accel);
        else q.vx = approach(q.vx, 0, brake);
    }

    // ジャンプ・はばたき
    if (pressed & kA) q.buffer = 7; else if (q.buffer > 0) --q.buffer;
    if (q.ground || q.swim) { q.airDashed = false; q.combo = 0; }
    if (q.swim) q.kick = false;
    if (q.ground) { q.coyote = 6; q.flapsLeft = p.flaps(); } else if (q.coyote > 0) --q.coyote;
    const bool moon = flags & kMoon;
    if (q.buffer > 0 && q.dash == 0) {
        if (q.swim) {
            const bool surface = !water(tileOf(q.x), tileOf(q.y - 22));
            q.vy = surface ? -4.6f : -2.3f; q.buffer = 0; q.flapT = 14; snd(surface ? SJump : SFlap); q.ground = false;
        } else if (q.coyote > 0) {
            q.vy = -5.0f - (boots ? .45f : 0); q.buffer = q.coyote = 0; q.ground = false; q.riding = -1; snd(SJump);
            burst(q.x, q.y, 4, 3, 1.f);
        } else if (p.tr(Kick) && (held & kDown) && (pressed & kA)) {  // りゅうせいキック
            q.buffer = 0;
            if (!q.kick) { q.kick = true; q.vy = 7; q.vx *= .4f; snd(SDash); burst(q.x, q.y - 14, 8, 2, 2, 3); sunrise(); }
        } else if (q.flapsLeft > 0 && (pressed & kA)) {
            q.kick = false;
            if (p.tr(Ghost)) q.inv = std::max(q.inv, 8 + 8 * p.tr(Ghost));
            --q.flapsLeft; q.vy = std::min(q.vy, -2.9f); q.buffer = 0; q.flapT = 16; snd(SFlap);
            burst(q.x, q.y - 4, 3, 3, 1.f);
        }
    }
    if (q.dash == 0) {
        float g = q.vy < 0 && (held & kA) ? .20f : .32f;
        float fall = 4.6f;
        if (moon) { g *= .62f; fall = 3.0f; }
        if (q.vy > 0 && (p.wears(Sandals) || p.seed(0)) && (held & kA)) fall = p.wears(Sandals) ? 1.5f : 1.9f;
        if (q.swim) { g = .075f; fall = held & kDown ? 2.2f : 1.15f; }
        q.vy = std::min(fall, q.vy + g);
        if (q.kick) { q.vy = 7; if (time % 2 == 0) burst(q.x, q.y - 16, 1, 2, 1, 3); }
        const char air = at(tileOf(q.x), tileOf(q.y - 9));
        if (air == '|' && !(held & kDown)) {  // ふきあげる かぜ (↓で おりられる)
            q.vy = std::max(-3.3f, std::min(q.vy, 2.4f) - .62f); q.flapsLeft = p.flaps(); q.ground = false; q.riding = -1;
            if (time % 40 == 0) snd(SGust);
        }
    }

    movePlayer();
    if (phase != Play) return;

    // パルス: B で すぐ、ながおしで ため
    if (held & kB) { if (++q.charge == chargeTime()) { snd(SCharge); burst(q.x, q.y - 10, 10, 1, 2); } }
    if (pressed & kB) { if (q.cool == 0) firePulse(false); if (q.gunCool == 0) fireGun(false); }
    if (!(held & kB)) {
        if (q.charge >= chargeTime()) { firePulse(true); fireGun(true); }
        q.charge = 0;
    }
    if (pressed & kL) {
        for (int i = 1; i <= 5; ++i) if (p.leaves >> ((p.leaf + i) % 5) & 1) { p.leaf = (p.leaf + i) % 5; snd(SSwitch); break; }
    }
    if (pressed & kR) useLeaf();

    touchTiles();
    for (auto& r : radios) if (r.id >= 0 && q.x >= r.x && std::fabs(q.x - r.x) < 40 && std::fabs(q.y - r.y) < 130) { radio = r.id; radioT = 270; r.id = -1; snd(SRadio); }
    ++q.anim;
}

void Stage::movePlayer() {
    Player& q = pl;
    // リフトや こおった てきに のっている
    if (q.riding >= 0 && q.riding < static_cast<int>(ents.size())) {
        const Ent& e = ents[static_cast<size_t>(q.riding)];
        const Size z = sizeOf(e.kind);
        if (!e.dead && std::fabs(q.x - e.x) < z.w / 2 + 5 && q.vy >= 0) {
            if (!blocked(q.x + e.vx, e.y - z.h - .1f, kPw, kPh)) q.x += e.vx;
            q.y = e.y - z.h;
        } else q.riding = -1;
    } else q.riding = -1;

    float vx = q.vx;
    const char under = q.ground ? at(tileOf(q.x), tileOf(q.y + 1)) : ' ';
    if (under == '>') vx += 1.f;
    if (under == '<') vx -= 1.f;
    if (const char air = at(tileOf(q.x), tileOf(q.y - 9)); air == '}' || air == '{') vx += air == '}' ? 1.15f : -1.15f;
    const float nx = q.x + vx;
    if (blocked(nx, q.y, kPw, kPh)) {
        // かべ。ほのおダッシュは ひびわれた 岩を こわす
        const int side = vx > 0 ? 1 : -1;
        const int tx = tileOf(nx + static_cast<float>(side) * kPw);
        bool broke = false;
        if (q.dash > 0) for (int ty = tileOf(q.y - kPh); ty <= tileOf(q.y - .01f); ++ty) if (at(tx, ty) == 'X' || at(tx, ty) == 'B') { smash(tx, ty); broke = true; }
        if (!broke) {
            q.x = vx > 0 ? static_cast<float>(tx * kT) - kPw - .01f : static_cast<float>(tx * kT + kT) + kPw + .01f;
            if (blocked(q.x, q.y, kPw, kPh)) q.x = nx - vx;
            q.vx = 0; q.run = 0;
        }
    } else q.x = nx;
    if (boss.on) q.x = std::clamp(q.x, 8.f, width() - 8);

    prevY_ = q.y;
    const float ny = q.y + q.vy;
    q.ground = false;
    if (q.vy < 0) {
        const int ty = tileOf(ny - kPh);
        bool hit = false;
        for (int tx = tileOf(q.x - kPw); tx <= tileOf(q.x + kPw - .01f); ++tx) if (solid(at(tx, ty))) hit = true;
        if (hit) {
            int tx = tileOf(q.x);
            if (!solid(at(tx, ty))) tx = solid(at(tileOf(q.x - kPw), ty)) ? tileOf(q.x - kPw) : tileOf(q.x + kPw - .01f);
            bump(tx, ty);
            q.y = static_cast<float>(ty * kT + kT) + kPh;
            q.vy = 0;
        } else q.y = ny;
    } else {
        const int from = tileOf(q.y - .01f) + 1, to = tileOf(ny);
        float land = 1e9f;
        for (int ty = from; ty <= to && land > 1e8f; ++ty)
            for (int tx = tileOf(q.x - kPw + 1); tx <= tileOf(q.x + kPw - 1.01f); ++tx) {
                const char c = at(tx, ty);
                if (solid(c) || (oneWay(c) && q.y <= static_cast<float>(ty * kT) + .1f)) {
                    land = static_cast<float>(ty * kT);
                    if (c == '-') { auto& n = crumble_[static_cast<size_t>(ty * w + tx)]; if (!n) { n = 1; crumbling_.push_back(ty * w + tx); } }
                }
            }
        if (foot.t > 0 && std::fabs(q.x - foot.x) < 24 && q.y <= foot.y + 1 && ny >= foot.y && foot.y < land) land = foot.y;
        // うごく ゆか
        for (size_t i = 0; i < ents.size(); ++i) {
            const Ent& e = ents[i];
            if (e.dead || !(e.kind == LiftH || e.kind == LiftV || e.frozen > 0)) continue;
            const Size z = sizeOf(e.kind);
            const float top = e.y - z.h;
            if (std::fabs(q.x - e.x) < z.w / 2 + 4 && q.y <= top + 5 && ny >= top - 3 && top < land) { land = top; q.riding = static_cast<int>(i); }
        }
        bool springy = false;
        if (land < 1e8f && foot.t > 0 && land == foot.y && p.tr(Spring) && !downHeld_ && !q.kick && q.vy > .3f) springy = true;
        if (land < 1e8f && q.kick) {  // キック: レンガは つきぬける
            bool broke = false;
            const int ty = tileOf(land + 1);
            for (int tx = tileOf(q.x - kPw + 1); tx <= tileOf(q.x + kPw - 1.01f); ++tx) if (at(tx, ty) == 'B') { smash(tx, ty); broke = true; }
            q.kick = false; q.y = land; kickLand();
            if (broke) q.vy = -2;
        }
        if (springy) { q.y = land; q.vy = -7.f; q.flapsLeft = p.flaps(); q.airDashed = false; snd(SSpring); burst(q.x, q.y, 8, 1, 2); }
        else if (land < 1e8f) {
            q.y = land; q.ground = true;
            const char c = at(tileOf(q.x), tileOf(q.y + 1));
            if (c == 'S' && q.vy > .3f) { q.vy = -7.4f; q.ground = false; q.flapsLeft = p.flaps(); snd(SSpring); burst(q.x, q.y, 8, 0, 2); }
            else {
                q.vy = 0;
                if (c == '#' && at(tileOf(q.x - 14), tileOf(q.y + 1)) == '#' && at(tileOf(q.x + 14), tileOf(q.y + 1)) == '#') { safeX_ = q.x; safeY_ = q.y; }
            }
        } else q.y = ny;
    }
    // くずれる ゆか
    for (int& i : crumbling_) {
        auto& n = crumble_[static_cast<size_t>(i)];
        if (++n == 28) { tiles[static_cast<size_t>(i)] = ' '; snd(SBreak); burst(static_cast<float>(i % w * kT + 8), static_cast<float>(i / w * kT + 8), 5, 4); }
        else if (n > 240) { tiles[static_cast<size_t>(i)] = '-'; n = 0; i = -1; }
    }
    std::erase(crumbling_, -1);
}

void Stage::bump(int tx, int ty) {
    const char c = at(tx, ty);
    const float x = static_cast<float>(tx * kT + 8), y = static_cast<float>(ty * kT);
    if (c == '?') { set(tx, ty, 'U'); for (int i = 0; i < 5; ++i) drops.push_back({0, x, y, static_cast<float>(i - 2) * .5f, -3.4f}); snd(SBreak); }
    else if (c == '!') { set(tx, ty, 'U'); drops.push_back({1, x, y, .3f, -3.2f}); snd(SBreak); }
    else if (c == 'B') smash(tx, ty);
    else snd(SBump);
    // うえに いる てきも おどろく
    for (auto& e : ents) if (e.kind < kEnemies && !e.dead && std::fabs(e.x - x) < 14 && std::fabs(e.y - y) < 4) damageEnemy(e, atk());
}

void Stage::smash(int tx, int ty) {
    set(tx, ty, ' ');
    snd(SBreak); shake = std::max(shake, 4);
    burst(static_cast<float>(tx * kT + 8), static_cast<float>(ty * kT + 8), 8, 4, 2.6f, 3);
    if (rnd(3) == 0) drops.push_back({0, static_cast<float>(tx * kT + 8), static_cast<float>(ty * kT + 8), 0, -2});
}

void Stage::touchTiles() {
    Player& q = pl;
    const float pull = p.tr(Treasure) ? 10.f + 20.f * static_cast<float>(p.tr(Treasure)) : 0.f;
    const int reach = 1 + static_cast<int>(pull) / kT;
    for (int ty = tileOf(q.y - kPh) - reach; ty <= tileOf(q.y) + reach; ++ty) for (int tx = tileOf(q.x) - reach - 1; tx <= tileOf(q.x) + reach + 1; ++tx) {
        const char c = at(tx, ty);
        if (c != 'o' && c != 'q' && c != 'u') continue;
        const float x = static_cast<float>(tx * kT + 8), y = static_cast<float>(ty * kT + 8);
        if (std::fabs(x - q.x) > 14 + pull || std::fabs(y - (q.y - 10)) > 17 + pull) continue;
        set(tx, ty, water(tx, ty) ? '~' : ' ');
        drops.push_back({c == 'o' ? 0 : c == 'q' ? 1 : 2, x, y + 4, 0, 0, 100});
    }
    for (auto& m : medals) if (!(medalsGot >> m.id & 1) && std::fabs(m.x - q.x) < 16 && std::fabs(m.y - (q.y - 10)) < 20) {
        medalsGot |= 1 << m.id;
        snd(SMedal); burst(m.x, m.y, 18, 0, 3); gainXp(8 + world * 6);
    }
    for (auto& c : checks) if (c.id > checkpoint && std::fabs(c.x - q.x) < 14 && std::fabs(c.y - q.y) < 40) {
        checkpoint = c.id; snd(SCheck); burst(c.x, c.y - 26, 16, 5, 2.4f);
        const int heal = std::min(p.maxHp() - q.hp, p.maxHp() / 3);
        if (heal > 0) { q.hp += heal; pop(q.x, q.y - 26, heal, 2); }
        if (p.wears(BubbleHelm)) q.bubble = kLongBubble;
    }
    if (!isBoss() && std::fabs(goal.x - q.x) < 14 && std::fabs(goal.y - q.y) < 44) {
        phase = Goal; phaseT = 0; snd(SGoal); burst(goal.x, goal.y - 30, 40, 5, 3.4f);
        for (auto& e : ents) if (e.kind < kEnemies && !e.dead) { e.dead = true; burst(e.x, e.y - 8, 5, 3); }
        bullets.clear();
        return;
    }
    // とげ・ようがん
    const int x0 = tileOf(q.x - kPw + 2), x1 = tileOf(q.x + kPw - 2);
    bool spike = false, lava = q.y > lavaY + 3;
    for (int tx = x0; tx <= x1; ++tx) {
        for (int ty = tileOf(q.y - kPh + 2); ty <= tileOf(q.y - 1); ++ty) {
            const char c = at(tx, ty);
            if ((c == '^' && q.y > static_cast<float>(ty * kT + 7)) || (c == 'v' && q.y - kPh < static_cast<float>(ty * kT + 9))) spike = true;
            if (c == 'L' && q.y > static_cast<float>(ty * kT + 5)) lava = true;
        }
    }
    if (spike) hurt((p.maxHp() / 6 + world) / (p.wears(SnowShoes) ? 2 : 1), q.x + static_cast<float>(q.dir));
    if (lava && !god) {
        hurt((p.maxHp() / 5 + world) / (p.wears(HeatCoat) ? 2 : 1), q.x);
        q.kick = false; q.vy = -7.2f; q.flapsLeft = p.flaps(); q.hurt = 0;
        snd(SSpring); burst(q.x, q.y, 10, 2, 3, 3);
    }
    if (flags & kRising) {
        if (phase == Play && time > 120) lavaY -= .34f;
        lavaY = std::min(lavaY, camY + kViewH + 70);
    }
    if ((flags & kChase) && phase == Play) {  // よるが せまる
        if (time > 90) darkX = std::max(darkX + 1.02f, q.x - 230);
        if (q.x < darkX && !god) {
            hurt(p.maxHp() / 6 + world, q.x - 10); darkX = q.x - 110;
            if (phase != Play) return;
            q.vx = 2.6f; q.run = 40;
        }
    }
    if (q.y > height() + 30) {
        hurt(p.maxHp() / 5 + world, q.x, true);
        if (phase != Play) return;
        q.x = safeX_; q.y = safeY_; q.vx = q.vy = 0; q.inv = 100; q.riding = -1;
        snd(SSplash);
    }
}

void Stage::hurt(int dmg, float fromX, bool pit) {
    Player& q = pl;
    if (god || phase != Play) return;
    if (!pit && (q.inv > 0 || q.dash > 0 || q.sun > 0)) return;
    if (!pit && guarded()) { q.shield = p.tr(Aegis) ? 720 : 1200; guardT = 26; shielded(); return; }
    if (!pit && q.bubble > 0) { q.bubble = 0; shielded(); return; }
    dmg = std::max(1, dmg - p.guard());
    if (p.seed(3)) dmg = std::max(1, dmg * 2 / 3);
    if (p.wears(StarCoat)) dmg = std::max(1, dmg * 3 / 4);

    q.hp -= dmg;
    q.inv = p.tr(Impact) ? 140 : 90; q.hurt = p.wears(Jacket) ? 12 : 26; q.kick = false; q.charge = 0; q.asleep = 0;
    pop(q.x, q.y - 24, dmg, 1);
    snd(SHurt); shake = 8;
    if (!pit && !p.wears(Jacket)) { q.vx = q.x < fromX ? -2.2f : 2.2f; q.vy = -2.6f; q.ground = false; q.riding = -1; }
    if (!pit && p.tr(Impact)) {  // まわりを ふきとばす
        q.pulse = 14; q.pulseR = 56; snd(SBlast);
        pulseAt(q.x, q.y - 10, 56, atk() * 2, true, false);
    }
    if (q.hp <= 0) ko();
}

// シールドや あわで ふせいだ
void Stage::shielded() {
    Player& q = pl;
    q.inv = 50; snd(SPlink); burst(q.x, q.y - 10, 16, 1, 3);
    if (!p.tr(Aegis)) return;
    stop = 150; q.pulse = 14; q.pulseR = 130; snd(SDawn); shake = std::max(shake, 12);
    pulseAt(q.x, q.y - 10, 130, atk() * 3, true, false);
}

int Stage::atk() const {
    float k = 1;
    const int set = p.setOn();
    if (set == 0 && !pl.ground) k *= 1.3f;
    if (set == 4 && pl.hp >= p.maxHp()) k *= 1.4f;
    return static_cast<int>(static_cast<float>(p.atk()) * k + .5f);
}

// サンブレイカー: 10びょうに 1かい、3びょうだけ たいように なる
void Stage::sunrise() {
    if (!p.tr(SunBreaker) || pl.sunWait > 0) return;
    pl.sun = 180; pl.sunWait = 600; snd(SDawn); burst(pl.x, pl.y - 10, 24, 0, 3, 3);
}

void Stage::kickLand() {
    Player& q = pl;
    shake = std::max(shake, 5); snd(SBlast);
    const bool meteor = p.pair(MeteorPulse);
    const float r = meteor ? static_cast<float>(pulseRadius(true)) : 40.f;
    q.pulse = 14; q.pulseR = static_cast<int>(r);
    cause_ = ByPulse;
    pulseAt(q.x, q.y - 6, r, atk() * (meteor ? 5 : 3) / 2, true, true);
    cause_ = ByOther;
}

// from の ちかくの てきへ (いなずま・ばくはつ)
void Stage::chain(const Ent& from, int left, float reach, int dmg, bool bolt) {
    const float x = from.x, y = from.y;
    const Cause was = cause_;
    cause_ = ByChain;
    for (auto& e : ents) {
        if (left <= 0) break;
        if (e.dead || e.kind >= kEnemies || std::hypot(e.x - x, e.y - y) > reach) continue;
        --left;
        if (bolt) sparks.push_back({e.x, e.y - 8, 0, 0, 12, 100, 1});
        damageEnemy(e, dmg);
    }
    cause_ = was;
}
void Stage::spill(float x, float y, int n) { while (n-- > 0) drops.push_back({0, x, y, static_cast<float>(rnd(20) - 10) * .1f, -2.6f}); }

// スキルで たちあがる
bool Stage::standUp() {
    Player& q = pl;
    if (p.tr(Rewind) && !rewound_ && past_.size() == kPast) {
        const Past a = past_[pastAt_];
        rewound_ = true; ++p.kos;
        q.x = safeX_ = a.x; q.y = safeY_ = a.y; q.vx = q.vy = 0; q.riding = -1; q.dash = 0; q.asleep = 0;
        q.hp = std::clamp(a.hp, p.maxHp() / 2, p.maxHp()); q.inv = 150; stop = 90;
        darkX = std::min(darkX, q.x - 190); lavaY = std::max(lavaY, q.y + 120);
        std::erase_if(bullets, [](const Bullet& b) { return b.kind < SunShot; });
        snd(SDawn); warpT = 18; burst(q.x, q.y - 10, 30, 1, 3.5f); camera(true);
        return true;
    }
    if (p.tr(Phoenix) && !phoenix_) {
        phoenix_ = true; ++p.kos;
        q.hp = p.maxHp() / 2; q.inv = 180; snd(SLevel); shake = 8; burst(q.x, q.y - 10, 40, 2, 4.f, 3);
        return true;
    }
    return false;
}

void Stage::ko() {
    Player& q = pl;
    if (standUp()) return;
    if (p.charm > 0) {  // おまもりの は: その場で たちあがる
        --p.charm; ++p.kos;
        q.hp = p.maxHp() / 2; q.inv = 150; snd(SLevel); burst(q.x, q.y - 10, 30, 5, 3.5f);
        return;
    }
    if (p.seed(2) && !revived_) {  // つきかげの たね: ステージで 1かい
        revived_ = true; ++p.kos;
        q.hp = p.maxHp() / 3; q.inv = 150; snd(SLevel); burst(q.x, q.y - 10, 30, 1, 3.5f);
        return;
    }
    q.hp = 0; phase = Ko; phaseT = 0; ++kos; ++p.kos;
    p.seeds -= p.seeds / 20;
    snd(SKo); burst(q.x, q.y - 10, 20, 3, 3);
}

void Stage::restart() {
    phase = Play; phaseT = 0;
    const int hpWas = p.maxHp();
    float x = startX_, y = startY_;
    if (checkpoint >= 0) { x = checks[static_cast<size_t>(checkpoint)].x; y = checks[static_cast<size_t>(checkpoint)].y; }
    pl = {};
    pl.x = safeX_ = x; pl.y = safeY_ = y; pl.hp = hpWas; pl.en = p.maxEn(); pl.inv = 90;
    for (int i : crumbling_) { tiles[static_cast<size_t>(i)] = '-'; crumble_[static_cast<size_t>(i)] = 0; }
    crumbling_.clear();
    blackout = 0; warpReady_ = true; revived_ = phoenix_ = rewound_ = false; past_.clear(); pastAt_ = 0; stop = twinT_ = echoGun_ = 0;
    if (p.wears(BubbleHelm)) pl.bubble = kLongBubble;
    foot.t = 0; echoPulse = echoWait = 0;
    if (!trail.empty()) trail.assign(kTrail, pl);
    spawnAll();
    camera(true);
}

void Stage::firePulse(bool big) {
    Player& q = pl;
    q.cool = big ? 30 : 20; q.pulse = 14; q.pulseR = pulseRadius(big);
    snd(SPulse);
    if (big) shake = 6;
    const int dmg = (atk() + p.tr(Wide) * 2) * (big ? 5 : 2) / 2;
    cause_ = ByPulse;
    pulseAt(q.x, q.y - 10, static_cast<float>(q.pulseR), dmg, big, true);
    cause_ = ByOther;
    if (big && p.pair(BarrierPulse)) q.inv = std::max(q.inv, 45);
    if (p.tr(Twin)) { twinT_ = 13; twinBig_ = big; twinR_ = q.pulseR + 8; twinDmg_ = std::max(1, dmg * 2 / 3); }
    if (!trail.empty()) { echoWait = static_cast<int>(kTrail) - 2; echoBig = big; }
    if (big && p.seed(1)) {  // いかずちの たね
        snd(SThunder); shake = 10;
        int n = 0;
        for (auto& e : ents) if (!e.dead && e.kind < kEnemies && std::fabs(e.x - q.x) < 124 && std::fabs(e.y - q.y) < 130 && n < 4) { ++n; sparks.push_back({e.x, e.y - 8, 0, 0, 12, 100, 1}); damageEnemy(e, atk() * 3 / 2); }
        if (boss.on && !boss.dying && !boss.hidden) { sparks.push_back({boss.x, boss.y - boss.hh, 0, 0, 12, 100, 1}); damageBoss(atk(), true); }
    }
}

// パルスの あたり。own = レイの (エコーの まねは ひかえめ)
void Stage::pulseAt(float cx, float cy, float r, int dmg, bool big, bool own) {
    for (auto& e : ents) {
        if (e.dead) continue;
        const float dx = e.x - cx, dy = e.y - 8 - cy, d = std::sqrt(dx * dx + dy * dy);
        if (e.kind == Fog) { if (d < r + 70) e.state = 360; continue; }
        if (e.kind >= kEnemies || d > r + 7) continue;
        if (e.kind == Tatemushi && !big && !e.frozen && dx * static_cast<float>(e.dir) < 0) { snd(SPlink); e.vx = static_cast<float>(-e.dir) * 1.5f; burst(e.x, e.y - 8, 4, 3); continue; }  // たてで ふせぐ
        damageEnemy(e, dmg);
        e.vx = dx > 0 ? 1.6f : -1.6f;
    }
    for (auto& b : bullets) {
        if (b.dead || b.kind >= SunShot || b.kind == Beam || b.kind == Pillar) continue;
        const float dx = b.x - cx, dy = b.y - cy, d = std::sqrt(dx * dx + dy * dy);
        if (d > r + 8) continue;
        if (b.kind == DarkShot || b.kind == FallStar || b.kind == GroundWave || b.kind == Bolt || b.kind == Blade) { b.dead = true; burst(b.x, b.y, 4, 1); continue; }
        // はねかえす (ボスが いれば ボスへ)
        float ax = dx, ay = dy;
        if (boss.on && !boss.dying) { ax = boss.x - b.x; ay = boss.y - boss.hh - b.y; }
        const float n = std::max(1.f, std::sqrt(ax * ax + ay * ay));
        const int gain = b.kind == Crate || b.kind == Rock ? 4 : b.kind == BigShot ? 3 : 2;
        b.kind = Returned; b.vx = ax / n * 4.6f; b.vy = ay / n * 4.6f; b.t = 0; b.dmg = atk() * gain / 2;
        if (p.tr(Counter)) { b.dmg *= 2; pl.en = std::min(p.maxEn(), pl.en + 2); }
        snd(SPlink);
    }
    if (boss.on && !boss.dying && std::fabs(boss.x - cx) < boss.hw + r && std::fabs(boss.y - boss.hh - cy) < boss.hh + r * .8f) damageBoss(dmg, !own);
}

// 銃: まえへ うつ。ためて はなすと つよい たま
void Stage::fireGun(bool big) {
    Player& q = pl;
    if (!p.gun) return;
    q.gunCool = kGunInfo[p.gun].cool * (20 - p.tr(Reload) * 3) / 20; q.gunT = 12;
    gunShot(q.x, q.y - 9, q.dir, big, 1);
    if (p.gun >= 2 && q.ground) q.vx -= static_cast<float>(q.dir) * .7f;  // はんどう
    if (p.tr(Burst) && ++gunCount_ >= 6) {
        gunCount_ = 0; snd(SRail); shake = std::max(shake, 8);
        rail(q.x + static_cast<float>(q.dir) * 16, q.y - 9, static_cast<float>(q.dir), atk() * 3, 24);
    }
    if (!trail.empty() && p.tr(Duet)) { echoGun_ = static_cast<int>(kTrail) - 2; echoGunBig_ = big; }
}
// がめんの はしまで いっしゅんで とどく
void Stage::rail(float x, float y, float d, int dmg, float half) {
    shoot(Keraunos, x, y, d, 0, dmg);
    const float reach = d > 0 ? camX + kViewW + 8 : camX - 8;
    const auto hit = [&](float ex, float hw) { return d > 0 ? ex + hw > x - 10 && ex - hw < reach : ex - hw < x + 10 && ex + hw > reach; };
    cause_ = ByGun;
    for (auto& e : ents) if (!e.dead && e.kind < kEnemies && hit(e.x, 7) && std::fabs(e.y - 8 - y) < half) damageEnemy(e, dmg);
    cause_ = ByOther;
    if (boss.on && !boss.dying && hit(boss.x, boss.hw) && std::fabs(boss.y - boss.hh - y) < boss.hh + half - 9) damageBoss(dmg, true);
}
void Stage::gunShot(float px, float py, int dir, bool big, float scale) {
    const float d = static_cast<float>(dir), x = px + d * 16, y = py;
    if (p.wears(Goggles)) scale *= 1.2f;
    const auto dmg = [&](float k) { return std::max(1, static_cast<int>(static_cast<float>(atk()) * k * scale * (big ? 2.5f : 1.f) + .5f)); };
    switch (p.gun) {
        case 1: shoot(Harpe, x, y, d * 6, 0, dmg(.5f)); snd(SGun); break;
        case 2: for (int i = -1; i <= 1; ++i) shoot(Triaina, x, y, d * 5.4f, static_cast<float>(i) * 1.1f, dmg(.5f)); snd(SShotgun); break;
        case 3: shoot(Pelion, x, y, d * 8.5f, 0, dmg(.9f)); snd(SRifle); break;
        case 4: shoot(Ropalon, x, y - 2, d * 3.6f + pl.vx * .4f, -1.5f, dmg(1.2f)); snd(SLaunch); break;
        case 5: for (int i = -1; i <= 1; ++i) shoot(Hydra, x, y, d * 2.6f, static_cast<float>(i) * 1.6f, dmg(.5f)); snd(SMissile); break;
        default: snd(SRail); shake = std::max(shake, 6); rail(x, y, d, dmg(1.7f), 17);  // ケラウノス
    }
}
// じぶんで うごく スキル: ツインパルス・パウロの えんご・しゅうり・まきもどしの きろく
void Stage::helpers() {
    Player& q = pl;
    if (twinT_ > 0 && --twinT_ == 0) {
        q.pulse = 14; q.pulseR = twinR_; snd(SPulse);
        cause_ = ByPulse;
        pulseAt(q.x, q.y - 10, static_cast<float>(twinR_), twinDmg_, twinBig_, true);
        cause_ = ByOther;
    }
    if (p.tr(Rewind)) {
        const Past now{q.x, q.y, q.hp};
        if (past_.size() < kPast) past_.push_back(now); else { past_[pastAt_] = now; pastAt_ = (pastAt_ + 1) % kPast; }
    }
    if (p.tr(Drone) && q.hp > 0 && q.hp < p.maxHp() && ++droneT_ >= 600) {
        droneT_ = 0;
        const int heal = std::min(p.maxHp() - q.hp, std::max(3, p.maxHp() / 12));
        q.hp += heal; pop(q.x, q.y - 26, heal, 2); snd(SHeart); pauloShot = 12;
    }
    if (pauloShot > 0) --pauloShot;
    if (p.tr(Support) && ++supportT_ >= (p.tr(Support) > 1 ? 42 : 70)) {
        float best = 125, tx = 0, ty = 0;
        for (const auto& e : ents) if (!e.dead && e.kind < kEnemies && !(e.kind == Kagebozu && e.state == 1)) if (const float d = std::hypot(e.x - pauloX, e.y - 8 - pauloY); d < best) { best = d; tx = e.x; ty = e.y - 8; }
        if (boss.on && !boss.dying && !boss.hidden && boss.t >= 0 && best >= 125) { tx = boss.x; ty = boss.y - boss.hh; best = 0; }
        if (best < 125) {
            const float dx = tx - pauloX, dy = ty - pauloY, n = std::max(1.f, std::hypot(dx, dy));
            supportT_ = 0; pauloShot = 12; snd(SGun);
            shoot(Seedling, pauloX, pauloY, dx / n * 5, dy / n * 5, std::max(1, atk() * 2 / 5));
        }
    }
}
// ロパロンの ばくはつ
void Stage::blast(Bullet& b) {
    b.dead = true; snd(SBlast); shake = std::max(shake, 5);
    burst(b.x, b.y, 16, 2, 3.2f, 3); burst(b.x, b.y, 8, 0, 2.f, 3);
    for (auto& e : ents) if (!e.dead && e.kind < kEnemies && std::hypot(e.x - b.x, e.y - 8 - b.y) < 38) damageEnemy(e, b.dmg);
    if (boss.on && !boss.dying && std::fabs(boss.x - b.x) < boss.hw + 24 && std::fabs(boss.y - boss.hh - b.y) < boss.hh + 24) damageBoss(b.dmg, true);
}

void Stage::useLeaf() {
    Player& q = pl;
    static constexpr float cost[5] = {3, 7, 4, 5, 14};
    const float thrift = p.setOn() == 2 ? .5f : 1.f;  // しんかい セット
    if (!(p.leaves >> p.leaf & 1) || q.en < cost[p.leaf] * thrift || q.dash > 0) { snd(SNo); return; }
    q.en -= cost[p.leaf] * thrift;
    const float d = static_cast<float>(q.dir);
    switch (p.leaf) {
        case 0: shoot(SunShot, q.x + d * 10, q.y - 10, d * 4.8f, 0, atk() * 6 / 5); snd(SShot); break;
        case 1: q.bubble = std::max(q.bubble, 420); snd(SBubble); burst(q.x, q.y - 10, 12, 1, 2); break;
        case 2: for (int i = -1; i <= 1; ++i) shoot(Frost, q.x + d * 10, q.y - 10, d * 3.4f, static_cast<float>(i) * .8f, std::max(1, atk() / 2)); snd(SFreeze); break;
        case 3: q.dash = 17; q.vy = 0; q.kick = false; snd(SDash); shake = 4; sunrise(); break;
        default:
            q.dawn = 40; snd(SDawn); shake = 14;
            for (auto& e : ents) {
                if (e.dead || std::fabs(e.x - camX - 120) > 136 || std::fabs(e.y - camY - 128) > 140) continue;
                if (e.kind < kEnemies) damageEnemy(e, atk() * 2);
                if (e.kind == Fog) e.state = 600;
            }
            for (auto& b : bullets) if (b.kind < SunShot) { b.dead = true; burst(b.x, b.y, 2, 0); }
            if (boss.on) damageBoss(atk() * 5 / 2);
    }
}

// ------------------------------------------------------------------ てき
void Stage::damageEnemy(Ent& e, int dmg, bool freeze) {
    if (e.dead || e.kind >= kEnemies || (e.kind == Kagebozu && e.state == 1)) return;
    if (e.frozen > 0 && !freeze) dmg = dmg * 3 / 2;
    e.hp -= dmg; e.flash = 8;
    pop(e.x, e.y - 18, dmg, 0);
    if (e.hp > 0) {
        snd(freeze ? SFreeze : SHit);
        if (freeze) { e.frozen = 260; e.vx = e.vy = 0; }
        return;
    }
    e.dead = true; ++p.beaten;
    snd(SStomp);
    burst(e.x, e.y - 8, 12, e.frozen ? 1 : 3, 2.6f, 3);
    static constexpr int worth[kEnemies] = {3, 3, 3, 4, 5, 3, 5, 6, 4, 4, 5, 5, 6, 6};
    // たおした あとの スキル
    if (cause_ == ByPulse && p.tr(Storm)) { snd(SThunder); chain(e, 2, 110, atk() * 3 / 2, true); }
    if (cause_ == ByGun && p.pair(TreasureHunt)) spill(e.x, e.y - 8, 2);
    if (cause_ != ByChain && p.setOn() == 3) { snd(SBlast); burst(e.x, e.y - 8, 16, 2, 3.4f, 3); chain(e, 9, 46, atk(), false); }
    const int gain = worth[e.kind] * (2 + world * 2) / 2 + world;
    gainXp(gain);
    pop(e.x, e.y - 28, gain, 3);
    const int roll = rnd(12);
    if (roll < 6) for (int i = 0; i < 2 + world / 2; ++i) drops.push_back({0, e.x, e.y - 8, static_cast<float>(rnd(20) - 10) * .1f, -2.6f});
    else if (roll < 8) drops.push_back({1, e.x, e.y - 8, 0, -2.6f});
    else if (roll < 10) drops.push_back({2, e.x, e.y - 8, 0, -2.6f});
}

void Stage::moveEnt(Ent& e, float hw, float hh, bool& hitWall, bool& ground) {
    hitWall = ground = false;
    if (blocked(e.x + e.vx, e.y, hw, hh)) hitWall = true; else e.x += e.vx;
    const float ny = e.y + e.vy;
    if (e.vy >= 0) {
        const int from = tileOf(e.y - .01f) + 1, to = tileOf(ny);
        for (int ty = from; ty <= to; ++ty) {
            const char l = at(tileOf(e.x - hw + 1), ty), r = at(tileOf(e.x + hw - 1), ty);
            if (solid(l) || solid(r) || oneWay(l) || oneWay(r)) { e.y = static_cast<float>(ty * kT); e.vy = 0; ground = true; return; }
        }
        e.y = ny;
    } else if (blocked(e.x, ny, hw, hh)) e.vy = 0;
    else e.y = ny;
}

int Stage::stompPower() {
    ++pl.combo;
    float k = p.wears(IronShoes) ? 1.5f : 1.f;
    if (p.tr(Combo)) k *= std::min(3.f, .5f + .5f * static_cast<float>(pl.combo));
    if (pl.kick) k *= 1.6f;
    return static_cast<int>(static_cast<float>(atk()) * 1.25f * k);
}

void Stage::enemies() {
    for (size_t i = 0; i < ents.size(); ++i) {
        Ent& e = ents[i];
        if (e.dead) continue;
        const bool lift = e.kind >= LiftH;
        if (!lift && !e.awake) {
            if (std::fabs(e.x - pl.x) > 176 || std::fabs(e.y - pl.y) > 210) continue;
            e.awake = true; e.dir = pl.x < e.x ? -1 : 1;
        }
        if (e.flash > 0) --e.flash;
        ++e.t;
        if (e.frozen > 0) {
            --e.frozen;
            e.vx = 0; e.vy = std::min(4.f, e.vy + .25f);
            if (e.kind == Hanemushi || e.kind == Koumori || e.kind == Kodama || e.kind == Tobiuo || e.kind == Hidane || e.kind == Kaminari || e.kind == Kagebozu) e.vy = 0;  // とぶ てきは くうちゅうで とまる
            bool a, b; moveEnt(e, 7, 14, a, b);
            continue;
        }
        if (stop == 0 || lift) enemy(e);
        if (e.y > height() + 60 && !lift) e.dead = true;
        if (lift || e.dead || phase != Play) continue;

        const Size z = sizeOf(e.kind);
        if (e.kind == Kagebozu && e.state == 1) continue;  // きえている
        if (!overlap(pl.x, pl.y, kPw, kPh - 2, e.x, e.y, z.w / 2, z.h)) continue;
        if (pl.dash > 0) { damageEnemy(e, atk() * 3 / 2); continue; }
        if (pl.sun > 0) { if (e.flash == 0) damageEnemy(e, atk() * 3 / 2); continue; }
        const bool sharp = !pl.kick && !p.wears(IronShoes) && (e.kind == Togeuni || e.kind == Hidane || e.kind == Kaminari);
        if (pl.vy > .2f && prevY_ <= e.y - z.h + 8 && !sharp && !pl.asleep) {
            const bool kicked = pl.kick;
            damageEnemy(e, stompPower());
            if (p.tr(Combo) && pl.combo > 1) spill(e.x, e.y - 12, 1);
            pl.kick = false; pl.airDashed = false;
            if (kicked) kickLand();
            pl.vy = -4.1f; pl.flapsLeft = p.flaps(); pl.y = e.y - z.h; pl.inv = std::max(pl.inv, 8);
            if (!e.dead && e.kind != Houdai && e.kind != Hanahoki) e.vx = 0;
        } else if (stop == 0) hurt(enemyAtk(), e.x);
    }
    std::erase_if(ents, [](const Ent& e) { return e.dead && e.kind == kEnemies; });
}

void Stage::aim(Shot k, float x, float y, float speed, float spread) {
    const float a = std::atan2(pl.y - 10 - y, pl.x - x) + spread;
    shoot(k, x, y, std::cos(a) * speed, std::sin(a) * speed);
}

void Stage::enemy(Ent& e) {
    const float px = pl.x, py = pl.y;
    bool wall = false, ground = false;
    const float quick = 1.f + static_cast<float>(world) * .08f;
    switch (e.kind) {
        case Porun: case Togeuni: case Tatemushi: {
            const float v = (e.kind == Porun ? .55f : e.kind == Togeuni ? .4f : .5f) * quick;
            if (e.kind == Tatemushi && e.t % 70 == 0) e.dir = px < e.x ? -1 : 1;
            if (std::fabs(e.vx) > v + .1f) e.vx *= .9f; else e.vx = static_cast<float>(e.dir) * v;
            e.vy = std::min(4.f, e.vy + .3f);
            moveEnt(e, 7, 14, wall, ground);
            const char ahead = at(tileOf(e.x + static_cast<float>(e.dir) * 9), tileOf(e.y + 2));
            if (wall || (ground && !solid(ahead) && !oneWay(ahead))) { e.dir = -e.dir; e.vx = 0; }
            break;
        }
        case Pyonta:
            e.vy = std::min(4.f, e.vy + .2f);
            moveEnt(e, 7, 14, wall, ground);
            if (wall) { e.dir = -e.dir; e.vx = -e.vx; }
            if (ground) {
                e.vx = 0;
                if (++e.state > 48) { e.state = 0; e.dir = px < e.x ? -1 : 1; e.vy = -4.f; e.vx = static_cast<float>(e.dir) * 1.1f * quick; }
            }
            break;
        case Hanemushi:
            e.x += static_cast<float>(e.dir) * .7f * quick;
            e.y = e.oy + std::sin(static_cast<float>(e.t) * .06f) * 18.f;
            if (std::fabs(e.x - e.ox) > 72) e.dir = e.x > e.ox ? -1 : 1;
            break;
        case Houdai:
            e.dir = px < e.x ? -1 : 1;
            e.vy = std::min(4.f, e.vy + .3f); e.vx = 0;
            moveEnt(e, 7, 14, wall, ground);
            e.state = e.t % 110;
            if (e.state == 90 && std::fabs(px - e.x) < 170) {
                shoot(Pellet, e.x + static_cast<float>(e.dir) * 10, e.y - 12, static_cast<float>(e.dir) * 1.8f * quick, world >= 3 ? -.6f : 0.f);
                if (world >= 3) shoot(Pellet, e.x + static_cast<float>(e.dir) * 10, e.y - 12, static_cast<float>(e.dir) * 1.8f * quick, .3f);
                snd(SShot);
            }
            break;
        case Tobiuo: {
            const bool deep = water(tileOf(e.ox), tileOf(e.oy - 24));
            if (deep || (flags & kWater)) {  // すいちゅうを およぐ
                e.x += static_cast<float>(e.dir) * .9f * quick;
                e.y = e.oy + std::sin(static_cast<float>(e.t) * .05f) * 10.f;
                if (std::fabs(e.x - e.ox) > 80 || solid(at(tileOf(e.x + static_cast<float>(e.dir) * 10), tileOf(e.y - 6)))) e.dir = -e.dir;
            } else {                       // すいめんから とびだす
                const int c = e.t % 130;
                if (c == 1) { e.y = e.oy + 10; e.vy = -5.6f; snd(SSplash); }
                e.dir = px < e.x ? -1 : 1;
                e.vy += .12f;
                e.y = std::min(e.oy + 12, e.y + e.vy);
            }
            break;
        }
        case Kodama: {
            const float dx = px - e.x, dy = py - 4 - e.y, d = std::max(1.f, std::sqrt(dx * dx + dy * dy));
            // みつめられると てれて とまる
            const bool watched = static_cast<float>(pl.dir) * (e.x - px) > 0;
            const float v = watched ? .12f : .85f * quick;
            e.dir = dx < 0 ? -1 : 1;
            e.state = watched;
            e.vx = approach(e.vx, dx / d * v, .04f); e.vy = approach(e.vy, dy / d * v, .04f);
            e.x += e.vx; e.y += e.vy;
            break;
        }
        case Hidane: {
            const int c = e.t % 120;
            if (c == 1) { e.y = e.oy + 8; e.vy = -6.f; }
            e.vy += .13f;
            e.y = std::min(e.oy + 14, e.y + e.vy);
            break;
        }
        case Koumori:
            if (e.state == 0) {
                if (std::fabs(px - e.x) < 74 && py > e.y - 10) { e.state = 1; e.vy = 2.3f; e.dir = px < e.x ? -1 : 1; }
            } else {
                e.vx = static_cast<float>(e.dir) * 1.35f * quick;
                e.vy = approach(e.vy, e.y > py - 14 ? -.9f : .6f, .06f);
                e.x += e.vx; e.y += e.vy;
                if (std::fabs(e.x - px) > 150) e.dir = px < e.x ? -1 : 1;
            }
            break;
        case Hanahoki:  // たねを やまなりに ふく
            e.dir = px < e.x ? -1 : 1;
            e.vy = std::min(4.f, e.vy + .3f); e.vx = 0;
            moveEnt(e, 7, 18, wall, ground);
            e.state = e.t % 130;
            if (e.state == 100 && std::fabs(px - e.x) < 180) { for (int i = -1; i <= 1; ++i) shoot(Petal, e.x, e.y - 20, static_cast<float>(e.dir) * .9f + static_cast<float>(i) * .7f, -2.7f); snd(SShot); }
            break;
        case Kaminari: {  // うえに きて かみなりを おとす
            const int c = e.t % 150;
            if (c < 96) e.x += std::clamp(px - e.x, -1.f, 1.f) * .75f * quick * (std::fabs(px - e.ox) < 130 ? 1.f : 0.f);
            e.x = std::clamp(e.x, e.ox - 110, e.ox + 110);
            e.y = e.oy + std::sin(static_cast<float>(e.t) * .05f) * 5.f;
            e.state = c >= 96;
            if (c == 126 && std::fabs(px - e.x) < 150) { bolt(e.x, e.y); snd(SThunder); }
            break;
        }
        case Tsumuji: {  // みつけると いきおいよく まわって つっこむ
            e.vy = std::min(4.f, e.vy + .3f);
            const bool near = std::fabs(px - e.x) < 120 && std::fabs(py - e.y) < 50;
            if (e.state == 0) { e.vx *= .9f; if (near) { e.state = 1; e.dir = px < e.x ? -1 : 1; } }
            else if (e.state < 34) { ++e.state; e.vx = 0; }
            else { e.vx = approach(e.vx, static_cast<float>(e.dir) * 2.7f, .16f); if (++e.state > 150) e.state = 0; }
            moveEnt(e, 7, 14, wall, ground);
            const char ahead = at(tileOf(e.x + static_cast<float>(e.dir) * 9), tileOf(e.y + 2));
            if (wall || (ground && !solid(ahead) && !oneWay(ahead))) { e.dir = -e.dir; e.vx = 0; }
            break;
        }
        case Kagebozu: {  // きえて レイの うしろへ。みえている あいだだけ さわれる
            const int c = e.t % 210;
            e.state = c < 60 || c > 196;
            if (c == 58) { e.x = px - static_cast<float>(pl.dir) * 52; e.y = py - 4; burst(e.x, e.y - 8, 8, 1, 1.6f); }
            const float dx = px - e.x, dy = py - 2 - e.y, d = std::max(1.f, std::sqrt(dx * dx + dy * dy));
            const float v = e.state || c < 86 ? 0.f : 1.05f * quick;
            e.dir = dx < 0 ? -1 : 1;
            e.vx = approach(e.vx, dx / d * v, .06f); e.vy = approach(e.vy, dy / d * v, .06f);
            e.x += e.vx; e.y += e.vy;
            break;
        }
        case LiftH: case LiftV: {
            const float a = static_cast<float>(e.t) * .018f;
            const float nx = e.kind == LiftH ? e.ox + std::sin(a) * 44.f : e.ox, ny = e.kind == LiftV ? e.oy + std::sin(a) * 44.f : e.oy;
            e.vx = nx - e.x; e.vy = ny - e.y; e.x = nx; e.y = ny;
            break;
        }
        case Press: {
            // state 0=まつ 1=ふるえる 2=おちる 3=ゆかに いる 4=あがる
            if (e.state == 0 && std::fabs(px - e.x) < 44 && py > e.y) { e.state = 1; e.vy = 0; e.t = 0; }
            else if (e.state == 1 && e.t > 22) e.state = 2;
            else if (e.state == 2) {
                e.vy = std::min(6.f, e.vy + .45f);
                bool a, b; e.vx = 0; moveEnt(e, 14, 30, a, b);
                if (b) { e.state = 3; e.t = 0; shake = 8; snd(SBreak); burst(e.x, e.y, 10, 3); }
            } else if (e.state == 3 && e.t > 50) e.state = 4;
            else if (e.state == 4) { e.y -= .9f; if (e.y <= e.oy) { e.y = e.oy; e.state = 0; } }
            if (phase == Play && overlap(px, py, kPw, kPh - 2, e.x, e.y, 14, 30)) {
                hurt(enemyAtk() + 2, e.x);
                if (pl.ground || e.state != 2) pl.x += px < e.x ? -1.5f : 1.5f;
                if (blocked(pl.x, pl.y, kPw, kPh)) pl.x = px;
            }
            break;
        }
        case Fog: {
            if (e.state > 0) { --e.state; break; }
            const float dx = px - e.x, dy = py - 10 - e.y;
            if (dx * dx + dy * dy < 52.f * 52.f && pl.asleep == 0 && phase == Play && !p.wears(NightCape)) {
                pl.sleep += 1.8f;
                if (pl.sleep >= 240 && !god) { pl.sleep = 0; pl.asleep = 110; snd(SSleep); }
            }
            break;
        }
        default: break;
    }
}

// ------------------------------------------------------------------ たま・アイテム
void Stage::shots() {
    if (pl.sleep > 0) pl.sleep = std::max(0.f, pl.sleep - .45f);
    for (size_t i = 0; i < bullets.size(); ++i) {
        Bullet& b = bullets[i];
        if (stop > 0 && b.kind < SunShot) continue;  // じかんが とまっている
        ++b.t;
        if (b.kind == Beam || b.kind == Pillar) {
            const int warn = b.kind == Beam ? 44 : 40, end = warn + 26;
            if (b.t == warn) { snd(b.kind == Beam ? SShot : SDash); shake = 4; }
            if (b.t > warn && b.t < end && std::fabs(pl.x - b.x) < 11 && phase == Play && (b.kind == Beam || pl.y > b.y - 92) && !(b.kind == Beam && (flags & kStorm) && !isBoss() && sheltered(pl.x, pl.y))) hurt(b.dmg / (p.wears(HeatCoat) ? 2 : 1), b.x);
            if (b.t > end) b.dead = true;
            continue;
        }
        if (b.kind == Crate) {
            b.vy = std::min(4.f, b.vy + .16f);
            if (b.vy > 0 && blocked(b.x, b.y + 8 + b.vy, 6, 2)) { b.vy = 0; b.vx = 0; b.y = static_cast<float>(tileOf(b.y + 12) * kT) - 8; if (b.t > 260) b.dead = true; }
        }
        if (b.kind == Rock) b.vy = std::min(4.6f, b.vy + .13f);
        if (b.kind == Petal) { b.vy = std::min(.95f, b.vy + .07f); b.vx += std::sin(static_cast<float>(b.t) * .1f) * .05f; }
        if (b.kind == DarkShot && b.t < 170) {
            const float dx = pl.x - b.x, dy = pl.y - 10 - b.y, d = std::max(1.f, std::sqrt(dx * dx + dy * dy));
            b.vx = approach(b.vx, dx / d * 1.5f, .03f); b.vy = approach(b.vy, dy / d * 1.5f, .03f);
        }
        if (b.kind == Keraunos) { if (b.t > 14) b.dead = true; continue; }
        if (b.kind == Ropalon) b.vy = std::min(4.5f, b.vy + .17f);
        if (b.kind == Hydra && b.t > 8) {  // いちばん ちかい てきを おう
            float best = 170, tx = 0, ty = 0;
            for (const auto& e : ents) if (!e.dead && e.kind < kEnemies) if (const float d = std::hypot(e.x - b.x, e.y - 8 - b.y); d < best) { best = d; tx = e.x; ty = e.y - 8; }
            if (boss.on && !boss.dying) if (const float d = std::hypot(boss.x - b.x, boss.y - boss.hh - b.y) - boss.hw; d < best + 100) { best = std::max(0.f, d); tx = boss.x; ty = boss.y - boss.hh; }
            if (best < 170 || (boss.on && !boss.dying)) { const float dx = tx - b.x, dy = ty - b.y, n = std::max(1.f, std::hypot(dx, dy)); b.vx = approach(b.vx, dx / n * 4.2f, .34f); b.vy = approach(b.vy, dy / n * 4.2f, .34f); }
        }
        b.x += b.vx; b.y += b.vy;
        const bool friendly = b.kind >= SunShot;
        const bool hitsWall = b.kind != GroundWave && b.kind != Crate && b.kind != DarkShot && b.kind != Blade && solid(at(tileOf(b.x), tileOf(b.y))) && !(b.kind == Returned && boss.on);
        if (b.kind == GroundWave && solid(at(tileOf(b.x), tileOf(b.y - 6)))) b.dead = true;
        if (hitsWall && b.kind == Ropalon) { blast(b); continue; }
        if (hitsWall && b.kind == Bolt) { shoot(GroundWave, b.x - 8, b.y - 7, -1.7f, 0, b.dmg); shoot(GroundWave, b.x + 8, b.y - 7, 1.7f, 0, b.dmg); shake = std::max(shake, 3); }
        if (hitsWall && b.kind == Rock) { snd(SBreak); shake = std::max(shake, 5); burst(b.x, b.y, 10, 4, 2.6f, 3); }
        if (hitsWall) { b.dead = true; burst(b.x, b.y, 4, friendly ? 0 : 3); }
        if (b.t > (b.kind == Frost ? 24 : b.kind == Harpe ? 26 : b.kind == Triaina ? 16 : b.kind == Pelion ? 34 : b.kind == Hydra ? 110 : b.kind == GroundWave && !isBoss() ? 46 : b.kind == DarkShot ? 300 : 280)) b.dead = true;
        if (b.x < -40 || b.x > width() + 40 || b.y < -60 || b.y > height() + 40) b.dead = true;
        if (b.dead) continue;
        if (friendly) {
            const bool gun = b.kind >= Harpe, pierce = gun && b.kind != Seedling && p.tr(Pierce);
            if (gun) cause_ = ByGun;
            for (auto& e : ents) {
                const int id = static_cast<int>(&e - ents.data());
                if (id == b.last) continue;
                if (e.dead || e.kind >= kEnemies || std::fabs(e.x - b.x) > 13 || std::fabs(e.y - 8 - b.y) > 14) continue;
                if (b.kind == Ropalon) { blast(b); break; }
                if (e.kind == Tatemushi && !pierce && (b.kind == SunShot || b.kind == Harpe || b.kind == Triaina || b.kind == Hydra || b.kind == Seedling) && !e.frozen && b.vx * static_cast<float>(e.dir) < 0) snd(SPlink);
                else damageEnemy(e, b.dmg, b.kind == Frost);
                burst(b.x, b.y, 5, 0);
                if (b.kind == Pelion || (pierce && b.last < 0)) { b.last = id; continue; }
                b.dead = true;
                break;
            }
            if (!b.dead && boss.on && !boss.dying && !boss.hidden && std::fabs(boss.x - b.x) < boss.hw + 4 && std::fabs(boss.y - boss.hh - b.y) < boss.hh + 4) { if (b.kind == Ropalon) { blast(b); continue; } damageBoss(b.dmg, gun); b.dead = true; burst(b.x, b.y, 8, 0); }
            cause_ = ByOther;
            continue;
        }
        if (const Player* e = echo(); e && p.tr(Cover) && b.kind != Crate && std::fabs(e->x - b.x) < 14 && std::fabs(e->y - 10 - b.y) < 16) { b.dead = true; snd(SPlink); burst(b.x, b.y, 6, 1); continue; }
        const float r = b.kind == BigShot || b.kind == Crate || b.kind == Rock ? 8.f : b.kind == Blade ? 7.f : b.kind == GroundWave ? 7.f : 4.f;
        if (phase == Play && std::fabs(pl.x - b.x) < kPw - 1 + r && std::fabs(pl.y - 10 - b.y) < 8 + r) {
            if (b.kind == Crate && b.vy == 0) continue;
            const bool was = pl.inv > 0;
            hurt(b.dmg, b.x);
            if (!was && b.kind != GroundWave) b.dead = true;
        }
    }
    std::erase_if(bullets, [](const Bullet& b) { return b.dead; });
}

void Stage::items() {
    const float pull = 12.f + 20.f * static_cast<float>(p.tr(Treasure));
    for (auto& d : drops) {
        ++d.t;
        const float dx = pl.x - d.x, dy = pl.y - 10 - d.y, dist = std::sqrt(dx * dx + dy * dy);
        const bool chase = phase == Play && d.t > 24 && dist < pull + 18;
        if (chase) { d.vx = dx / std::max(1.f, dist) * 3.4f; d.vy = dy / std::max(1.f, dist) * 3.4f; d.x += d.vx; d.y += d.vy; }
        else {
            d.vy = std::min(3.f, d.vy + .15f);
            if (solid(at(tileOf(d.x + d.vx), tileOf(d.y)))) d.vx = -d.vx;
            d.x += d.vx;
            const char c = at(tileOf(d.x), tileOf(d.y + 6 + d.vy));
            if (d.vy > 0 && (solid(c) || oneWay(c))) { d.vy = -d.vy * .4f; d.vx *= .7f; if (d.vy > -.4f) d.vy = 0; } else d.y += d.vy;
        }
        if (d.t > 10 && phase == Play && std::fabs(dx) < 13 && std::fabs(dy) < 17) {
            d.dead = true;
            if (d.kind == 0) { seedPart_ += 100 + (p.wears(StrawHat) ? 50 : 0) + p.tr(Treasure) * 25; const int n = seedPart_ / 100; seedPart_ %= 100; p.seeds = std::min(99999, p.seeds + n); seedsGot += n; snd(SSeed); burst(d.x, d.y, 2, 0, 1.f, 1); }
            else if (d.kind == 1) { const int heal = std::max(6, p.maxHp() / 4); pl.hp = std::min(p.maxHp(), pl.hp + heal); pop(pl.x, pl.y - 26, heal, 2); snd(SHeart); }
            else { pl.en = std::min(p.maxEn(), pl.en + 8); snd(SHeart); burst(d.x, d.y, 8, 1); }
        }
        if (d.t > 700 || d.y > height() + 40) d.dead = true;
    }
    std::erase_if(drops, [](const Drop& d) { return d.dead; });
}

// ------------------------------------------------------------------ ボス
bool Stage::glide(float x, float y, float speed) {
    const float dx = x - boss.x, dy = y - boss.y, d = std::sqrt(dx * dx + dy * dy);
    if (d <= speed) { boss.x = x; boss.y = y; return true; }
    boss.x += dx / d * speed; boss.y += dy / d * speed;
    return false;
}

void Stage::damageBoss(int dmg, bool gun) {
    // 銃は パルスと べつに かぞえる (いっしょに うっても パルスが むだに ならない)
    if (!boss.on || boss.dying || boss.hidden || boss.t < -1 || (gun ? boss.inv > 10 || boss.gunInv > 0 : boss.inv > 0)) return;
    if (boss.stun > 0) dmg *= 2;
    if (p.wears(RockHelm)) dmg = dmg * 6 / 5;
    if (boss.kind == 9 && !boss.rewound && boss.stun == 0) dmg = std::max(1, dmg * 2 / 3);  // とじた たて
    boss.hp -= dmg; boss.flash = 8; (gun ? boss.gunInv : boss.inv) = gun ? 3 : 10;
    pop(boss.x, boss.y - boss.hh * 2 - 4, dmg, 0);
    snd(SBossHit);
    burst(boss.x, boss.y - boss.hh, 6, 0, 2.6f);
    if (rnd(5) == 0) drops.push_back({rnd(3) == 0 ? 1 : 2, boss.x, boss.y - boss.hh, static_cast<float>(rnd(20) - 10) * .1f, -2.f});
    if (boss.hp > 0) return;
    if ((boss.kind == 5 || boss.kind == 9) && !boss.rewound) {  // エコー: いちどだけ じかんを まきもどす。エレボス: めを ひらく
        boss.rewound = true; boss.hp = boss.maxHp * (boss.kind == 9 ? 3 : 2) / 5; boss.stun = 0; boss.inv = 120; bullets.clear(); shake = 30;
        nextStep(9); snd(SDawn);
        return;
    }
    boss.hp = 0; boss.dying = 1; bullets.clear(); snd(SBossDown); shake = 40;
}

void Stage::bossStep() {
    if (boss.flash > 0) --boss.flash;
    if (boss.gunInv > 0) --boss.gunInv;
    if (boss.inv > 0) --boss.inv;
    if (boss.warn > 0) --boss.warn;
    if (boss.dying) {
        ++boss.dying;
        if (boss.dying % 7 == 0 && boss.dying < 110) {
            burst(boss.x + static_cast<float>(rnd(70) - 35), boss.y - boss.hh + static_cast<float>(rnd(40) - 20), 10, rnd(2) ? 0 : 5, 3, 3);
            snd(SHit); shake = 6;
        }
        if (boss.kind != 5 && boss.kind != 7 && boss.kind != 9) boss.y += .25f;
        if (boss.dying == 112) { burst(boss.x, boss.y - boss.hh, 60, 5, 4.5f, 3); boss.on = false; phase = BossDown; phaseT = 0; snd(SGoal); gainXp(40 + world * 45); const int gift = 40 + world * 20; p.seeds = std::min(99999, p.seeds + gift); seedsGot += gift; }
        return;
    }
    if (phase != Play) return;
    if (stop > 0) return;  // じかんが とまっている
    ++boss.t;
    if (boss.t < 0) return;
    switch (boss.kind) {
        case 0: styx(); break;
        case 1: charon(); break;
        case 2: orthros(); break;
        case 3: cerberus(); break;
        case 4: nyx(); break;
        case 5: mirror(); break;
        case 6: acheron(); break;
        case 7: talos(); break;
        case 8: thanatos(); break;
        default: erebus();
    }
    if (boss.stun > 0) --boss.stun;
    if (phase != Play || boss.dying || boss.hidden || boss.stun > 0) return;
    if (std::fabs(pl.x - boss.x) < kPw + boss.hw - 3 && pl.y > boss.y - boss.hh * 2 + 2 && pl.y - kPh < boss.y - 3) {
        if (pl.dash > 0) { damageBoss(atk() * 3 / 2); return; }
        if (pl.sun > 0) { if (boss.inv == 0) { damageBoss(atk() * 3 / 2); boss.inv = std::max(boss.inv, 30); } return; }
        if (pl.vy > .2f && prevY_ <= boss.y - boss.hh * 2 + 12 && !pl.asleep) {
            const bool kicked = pl.kick;
            damageBoss(stompPower());
            pl.kick = false; pl.airDashed = false;
            if (kicked) kickLand();
            pl.vy = -4.6f; pl.flapsLeft = p.flaps(); pl.y = boss.y - boss.hh * 2; pl.inv = std::max(pl.inv, 24);
        } else hurt(enemyAtk() + 1, boss.x);
    }
}

// こだまの ステュクス: 力まかせの とっしんと のしかかり
void Stage::styx() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48, home = boss.dir < 0 ? width() - 52 : 52;
    const int t = boss.t;
    switch (boss.state) {
        case 0:
            glide(home, floor - 96 + std::sin(static_cast<float>(time) * .05f) * 8, 1.8f);
            if (t > (angry ? 45 : 75)) { static constexpr int plan[] = {1, 2, 3, 2, 1, 3}; nextStep(plan[boss.step++ % 6]); }
            break;
        case 1:  // とっしん
            if (t < 50) { glide(home, floor, 3); boss.warn = 2; if (t == 1) snd(SWarn); }
            else {
                boss.x += static_cast<float>(boss.dir) * (angry ? 5.f : 4.1f);
                if (t % 4 == 0) burst(boss.x - static_cast<float>(boss.dir) * 36, floor - 10, 2, 2);
                if (boss.dir < 0 ? boss.x < 52 : boss.x > width() - 52) { boss.dir = -boss.dir; shake = 10; snd(SBreak); nextStep(0); }
            }
            break;
        case 2:  // のしかかり
            if (t < 50) glide(std::clamp(pl.x, 40.f, width() - 40), floor - 128, 2.6f);
            else if (t < 74) { boss.warn = 2; boss.vy = 0; if (t == 50) snd(SWarn); }
            else if (boss.count == 0) {
                boss.vy = std::min(7.f, boss.vy + .6f); boss.y += boss.vy;
                if (boss.y >= floor) {
                    boss.y = floor; boss.count = t; shake = 16; snd(SBreak); burst(boss.x, floor, 20, 3, 3);
                    shoot(GroundWave, boss.x - 30, floor - 7, -2.3f, 0); shoot(GroundWave, boss.x + 30, floor - 7, 2.3f, 0);
                }
            } else if (t > boss.count + (angry ? 60 : 90)) { boss.dir = pl.x < boss.x ? -1 : 1; nextStep(0); }
            break;
        default:  // おうぎの たま
            glide(home, floor - 50, 2);
            if (t == 30 || (angry && t == 70)) { for (int i = -2; i <= 2; ++i) aim(Pellet, boss.x + static_cast<float>(boss.dir) * 30, boss.y - 14, 1.7f, static_cast<float>(i) * .3f); snd(SShot); }
            if (t == 95) { aim(BigShot, boss.x + static_cast<float>(boss.dir) * 30, boss.y - 14, 1.5f); snd(SShot); }
            if (t > 130) nextStep(0);
    }
}

// こだまの カロン: 荷を おとし、ランタンで てらす 渡し守
void Stage::charon() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48;
    const int t = boss.t;
    switch (boss.state) {
        case 0:  // うえを ただよい 荷を おとす (はねかえすと 大ダメージ)
            boss.y += (floor - 122 + std::sin(static_cast<float>(time) * .04f) * 6 - boss.y) * .04f;
            boss.x += static_cast<float>(boss.dir) * 1.1f;
            if (boss.x < 48) boss.dir = 1;
            if (boss.x > width() - 48) boss.dir = -1;
            if (t % (angry ? 44 : 62) == 30) { shoot(Crate, boss.x, boss.y + 4, static_cast<float>(rnd(20) - 10) * .05f, 0); snd(SShot); }
            if (t > 260) nextStep(boss.step++ % 2 ? 2 : 1);
            break;
        case 1:  // ランタンの ひかり
            glide(width() / 2, floor - 120, 1.6f);
            if (t % (angry ? 34 : 46) == 10 && boss.count < (angry ? 6 : 4)) { ++boss.count; shoot(Beam, std::clamp(pl.x + pl.vx * 14, 10.f, width() - 10), floor, 0, 0); snd(SWarn); }
            if (t > 290) nextStep(3);
            break;
        case 2:  // ひくい わたし
            if (t < 80) { glide(boss.dir < 0 ? width() - 46 : 46, floor + 2, 2.4f); boss.warn = t > 40 ? 2 : 0; if (t == 40) snd(SWarn); }
            else {
                boss.x += static_cast<float>(boss.dir) * (angry ? 2.6f : 2.f);
                if (boss.dir < 0 ? boss.x < 46 : boss.x > width() - 46) { boss.dir = -boss.dir; nextStep(0); }
            }
            break;
        default:  // ゆうれいび
            if (t == 20 || t == 60 || (angry && t == 100)) { for (int i = -1; i <= 1; ++i) aim(BigShot, boss.x, boss.y - 10, 1.4f, static_cast<float>(i) * .45f); snd(SShot); }
            if (t > 150) nextStep(0);
    }
}

// こだまの オルトロス: こおりの うえを はしる 双頭の りょうけん
void Stage::orthros() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48;
    const int t = boss.t;
    switch (boss.state) {
        case 0:
            boss.dir = pl.x < boss.x ? -1 : 1;
            boss.y = std::min(floor, boss.y + 3);
            if (t > (angry ? 32 : 54)) { static constexpr int plan[] = {1, 2, 3, 1, 3, 2}; nextStep(plan[boss.step++ % 6]); boss.vy = 0; }
            break;
        case 1:  // 3かい とびかかる
            if (t % 58 < 16) { boss.warn = 2; boss.y = floor; if (t % 58 == 1) { snd(SWarn); boss.dir = pl.x < boss.x ? -1 : 1; } boss.vy = -5.4f; boss.vx = std::clamp((pl.x - boss.x) / 46.f, -3.6f, 3.6f); }
            else if (boss.y < floor || boss.vy < 0) {
                boss.vy += .24f; boss.x = std::clamp(boss.x + boss.vx, 34.f, width() - 34); boss.y = std::min(floor, boss.y + boss.vy);
                if (boss.y >= floor) { boss.vy = 0; shake = 6; snd(SBreak); if (angry) { shoot(GroundWave, boss.x - 26, floor - 7, -2, 0); shoot(GroundWave, boss.x + 26, floor - 7, 2, 0); } }
            }
            if (t >= 58 * 3) nextStep(0);
            break;
        case 2:  // はしりぬける ×2
            if (boss.count == 0) { glide(boss.dir < 0 ? width() - 34 : 34, floor, 3); if (t > 46) { boss.count = 1; } else { boss.warn = 2; if (t == 1) snd(SWarn); } }
            else {
                boss.x += static_cast<float>(boss.dir) * (angry ? 5.2f : 4.4f);
                if (boss.dir < 0 ? boss.x < 34 : boss.x > width() - 34) { boss.dir = -boss.dir; shake = 6; if (++boss.count > 2) nextStep(0); }
            }
            break;
        default:  // ふたつの 首から こうごに うつ
            if (t % 24 == 12) { const bool high = (t / 24) % 2; shoot(Pellet, boss.x + static_cast<float>(boss.dir) * 34, floor - (high ? 34.f : 9.f), static_cast<float>(boss.dir) * 2.5f, 0); snd(SShot); }
            if (t == 100) { aim(BigShot, boss.x + static_cast<float>(boss.dir) * 34, floor - 20, 1.7f); }
            if (t > (angry ? 170 : 130)) nextStep(0);
    }
}

// こだまの ケルベロス: ほのお・こおり・やみの 三つ首
void Stage::cerberus() {
    const int heads = boss.hp * 3 > boss.maxHp * 2 ? 0 : boss.hp * 3 > boss.maxHp ? 1 : 2;
    const float floor = height() - 48;
    const int t = boss.t;
    boss.dir = -1;
    const float hx = boss.x - 40, hy = boss.y - 34;
    switch (boss.state) {
        case 0:
            glide(width() - 58, floor - 34 + std::sin(static_cast<float>(time) * .04f) * 10, 1.6f);
            if (t > 60 - heads * 12) { static constexpr int plan[] = {1, 4, 2, 5, 3, 4}; int s = plan[boss.step++ % 6]; if (s == 3 && heads == 0) s = 1; nextStep(s); }
            break;
        case 1:  // ほのおの首
            if (t % 40 == 20) { for (int i = -1; i <= 1 + heads; ++i) aim(Pellet, hx, hy, 2.f, static_cast<float>(i) * .28f); snd(SShot); }
            if (t > 125) nextStep(0);
            break;
        case 2:  // こおりの首: すきまの ある かべ
            if (t % 70 == 24) { const int gap = rnd(3); for (int i = 0; i < 7; ++i) if (i != gap * 2 && i != gap * 2 + 1) shoot(Pellet, hx, floor - 8 - static_cast<float>(i) * 17, -1.8f, 0); snd(SShot); boss.warn = 0; }
            if (t % 70 < 24) boss.warn = 2;
            if (t > (heads == 2 ? 200 : 135)) nextStep(0);
            break;
        case 3:  // やみの首: パルスで けせる おいかけ弾
            if (t % 50 == 20) { shoot(DarkShot, hx, hy, -1.4f, -1.f); snd(SShot); }
            if (t > 150) nextStep(0);
            break;
        case 4:  // かみつき
            if (t < 46) { glide(width() - 50, floor + 2, 2.4f); boss.warn = 2; if (t == 1) snd(SWarn); }
            else if (t < 78) boss.x = std::max(74.f, boss.x - 5.2f);
            else if (t < 120) { if (t == 80) { shake = 10; snd(SBreak); } }
            else if (glide(width() - 58, floor - 30, 2.4f)) nextStep(0);
            break;
        default:  // ひばしら
            if (t % (30 - heads * 4) == 6 && boss.count < 4 + heads * 2) { ++boss.count; shoot(Pillar, std::clamp(pl.x + static_cast<float>(rnd(30) - 15), 12.f, width() - 12), floor, 0, 0); snd(SWarn); }
            if (t > 190) nextStep(0);
    }
}

// こだまの ニュクス: 星を ふらせ、よるを ふかくする
void Stage::nyx() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48, f = static_cast<float>(time);
    const int t = boss.t;
    boss.dir = pl.x < boss.x ? -1 : 1;
    if (boss.state != 3) {
        const float tx = width() / 2 + std::sin(f * .013f) * (width() / 2 - 46), ty = floor - 78 + std::sin(f * .031f) * 22;
        boss.x += (tx - boss.x) * .03f; boss.y += (ty - boss.y) * .03f;
    }
    switch (boss.state) {
        case 0:
            if (t > (angry ? 50 : 80)) { static constexpr int plan[] = {1, 3, 2, 3, 4}; nextStep(plan[boss.step++ % 5]); }
            break;
        case 1:  // ほしふり
            if (t % (angry ? 9 : 13) == 0) shoot(FallStar, camX + static_cast<float>(8 + rnd(224)), height() - 250, -.5f, 2.f);
            if (t % 40 == 1) snd(SShot);
            if (t > 160) nextStep(0);
            break;
        case 2:  // つきの わ
            if (t % 60 == 30) {
                const int gap = rnd(16);
                for (int i = 0; i < 16; ++i) { const int d = (i - gap + 16) % 16; if (d < 3) continue; const float a = static_cast<float>(i) * kPi / 8; shoot(Pellet, boss.x, boss.y - 22, std::cos(a) * 1.5f, std::sin(a) * 1.5f); }
                snd(SShot);
            }
            if (t > (angry ? 190 : 130)) nextStep(0);
            break;
        case 3:  // まいおりる
            if (t < 40) { boss.warn = 2; if (t == 1) { snd(SWarn); boss.tx = pl.x; boss.vx = pl.x < boss.x ? -1.f : 1.f; } glide(boss.x, floor - 108, 2); boss.tx = t < 34 ? pl.x : boss.tx; }
            else {
                const float a = static_cast<float>(t - 40) / 70.f;
                boss.x = std::clamp(boss.x + (boss.tx - boss.x) * .05f + boss.vx * 1.2f, 34.f, width() - 34);
                boss.y = floor - 108 + std::sin(std::min(1.f, a) * kPi) * 108;
                if (a >= 1) nextStep(0);
            }
            break;
        default:  // よるを ふかく
            if (t == 10) { blackout = 330; snd(SSleep); }
            if (t == 50 || t == 100) { shoot(DarkShot, boss.x - 20, boss.y - 20, -1, -1); shoot(DarkShot, boss.x + 20, boss.y - 20, 1, -1); snd(SShot); }
            if (t > 140) nextStep(0);
    }
}

// エコー: 10ねんまえの レイの かたち。レイの わざを ぜんぶ つかう
void Stage::mirror() {
    const int form = boss.rewound ? 2 : boss.hp * 2 < boss.maxHp ? 1 : 0;
    const float floor = height() - 48;
    const int t = boss.t;
    const float dx = pl.x - boss.x;
    auto fall = [&] {
        boss.vy = std::min(4.6f, boss.vy + .24f);
        boss.y += boss.vy;
        if (boss.y >= floor) { boss.y = floor; boss.vy = 0; }
    };
    switch (boss.state) {
        case 0: {  // はしって ちかづく
            boss.dir = dx < 0 ? -1 : 1;
            boss.vx = approach(boss.vx, static_cast<float>(boss.dir) * (1.4f + static_cast<float>(form) * .25f), .1f);
            boss.x = std::clamp(boss.x + boss.vx, 12.f, width() - 12);
            if (boss.y >= floor && pl.y < boss.y - 40 && t % 30 == 10) { boss.vy = -5.6f; snd(SJump); }
            fall();
            if (std::fabs(dx) < 44 && t > 26) { nextStep(1); break; }
            if (t > 80 - form * 14) { static constexpr int plan[] = {2, 3, 4, 3, 5, 2, 4}; int s = plan[boss.step++ % 7]; if (s == 5 && form == 0) s = 2; nextStep(s); }
            break;
        }
        case 1:  // パルス
            boss.vx = 0; fall();
            if (t < 26) boss.warn = 2;
            if (t == 26) {
                snd(SPulse); boss.count = 14;
                if (std::sqrt(dx * dx + (pl.y - boss.y) * (pl.y - boss.y)) < 52) hurt(enemyAtk() + 1, boss.x);
            }
            if (boss.count > 0) --boss.count;
            if (t > 56) nextStep(0);
            break;
        case 2:  // ひだまり
            fall(); boss.dir = dx < 0 ? -1 : 1;
            if (t % 18 == 14) { aim(form ? BigShot : Pellet, boss.x + static_cast<float>(boss.dir) * 10, boss.y - 12, 2.5f); snd(SShot); }
            if (t > 56 + form * 18) nextStep(0);
            break;
        case 3:  // ほむら ダッシュ
            if (t < 26) { boss.warn = 2; boss.dir = dx < 0 ? -1 : 1; if (t == 1) { snd(SWarn); boss.ty = std::clamp(pl.y, floor - 96, floor); } glide(boss.x, boss.ty, 4); }
            else {
                boss.x += static_cast<float>(boss.dir) * 5.6f;
                burst(boss.x, boss.y - 10, 1, 5, 1.2f, 3);
                if (boss.x < 12 || boss.x > width() - 12 || t > 62) {
                    boss.x = std::clamp(boss.x, 12.f, width() - 12);
                    if (form > boss.count) { const int n = boss.count + 1; nextStep(3); boss.count = n; } else { boss.vy = 0; nextStep(0); }
                }
            }
            break;
        case 4:  // とびあがって こなゆき
            if (t == 1) { boss.vy = -6.2f; snd(SJump); }
            if (boss.vy < 0 || t > 90) fall();
            if (t > 26 && t < 90 && t % 20 == 8) { for (int i = -2; i <= 2; ++i) aim(Pellet, boss.x, boss.y - 10, 1.8f, static_cast<float>(i) * .34f); snd(SFreeze); }
            if (t > 90 && boss.y >= floor) nextStep(0);
            break;
        case 5:  // よあけ: ほしふり
            glide(width() / 2, floor - 96, 3);
            if (t > 30 && t % 8 == 0) shoot(FallStar, camX + static_cast<float>(8 + rnd(224)), height() - 250, 0, 2.3f);
            if (t == 60 || t == 110) { shoot(Beam, pl.x, floor, 0, 0); snd(SWarn); }
            if (t > 160) { boss.vy = 0; nextStep(0); }
            break;
        default:  // まきもどし
            glide(width() / 2, floor - 60, 2);
            if (t > 120) { boss.vy = 0; nextStep(0); }
    }
}

// ------------------------------------------------------------------ 第2部の しかけ
void Stage::gimmicks(uint16_t pressed) {
    Player& q = pl;
    // リズムブロック: いれかわる。レイが なかに いる マスは あとまわし
    if (beats) {
        const bool on = time / kBeat % 2 == 0;
        if (time % kBeat == 0) { beatT = time; snd(SBeat); }
        const int bx = tileOf(q.x), by = tileOf(q.y);
        for (int ty = std::max(0, by - 18); ty < std::min(h, by + 18); ++ty) for (int tx = std::max(0, bx - 18); tx < std::min(w, bx + 18); ++tx) {
            const char c = at(tx, ty);
            if (c != 'Y' && c != 'y' && c != 'W' && c != 'w') continue;
            const bool a = c == 'Y' || c == 'y', want = a == on;
            const char next = a ? (want ? 'Y' : 'y') : (want ? 'W' : 'w');
            if (next == c) continue;
            const float l = static_cast<float>(tx * kT), t = static_cast<float>(ty * kT);
            if (want && q.x + kPw > l && q.x - kPw < l + kT && q.y > t && q.y - kPh < t + kT) continue;
            set(tx, ty, next);
        }
    }
    // ワープの とびら
    int touching = -1;
    for (const auto& d : doors) if (std::fabs(d.x - q.x) < 9 && std::fabs(d.y - q.y) < 22) touching = d.id;
    if (touching < 0) warpReady_ = true;
    else if (warpReady_ && (touching ^ 1) < static_cast<int>(doors.size())) {
        const Spot& to = doors[static_cast<size_t>(touching ^ 1)];
        burst(q.x, q.y - 10, 14, 1, 2.6f);
        q.x = to.x; q.y = to.y; q.vy = 0; q.vx *= .4f; q.riding = -1; q.inv = std::max(q.inv, 30);
        safeX_ = q.x; safeY_ = q.y;
        warpReady_ = false; warpT = 18; snd(SWarp); burst(q.x, q.y - 10, 14, 1, 2.6f);
        camera(true);
    }
    // かみなりの そら
    if ((flags & kStorm) && time % 230 == 150) { shoot(Beam, std::clamp(q.x + q.vx * 24, 10.f, width() - 10), q.y, 0, 0); snd(SWarn); }
    // エコー
    if (foot.t > 0) --foot.t;
    if (trail.empty()) return;
    trail[trailAt_] = q;
    trailAt_ = (trailAt_ + 1) % trail.size();
    if (echoPulse > 0) --echoPulse;
    if (echoWait > 0 && --echoWait == 0) {
        const Player& e = trail[trailAt_];
        echoPulse = 14;
        if (p.pair(Resonance)) cause_ = ByPulse;
        pulseAt(e.x, e.y - 10, static_cast<float>(std::min(pulseRadius(echoBig), 100) + p.tr(Voice) * 6), std::max(1, atk() * (echoBig ? 5 : 2) * (2 + p.tr(Voice)) / 10), echoBig, false);
        cause_ = ByOther;
    }
    if (echoGun_ > 0 && --echoGun_ == 0 && p.gun) { const Player& e = trail[trailAt_]; gunShot(e.x, e.y - 9, e.dir, echoGunBig_, .6f); }
    if (pressed & kSelect) {  // こだまの あしば
        const float cost = 5 - static_cast<float>(p.tr(Step));
        if (q.en < cost || q.asleep > 0) { snd(SNo); return; }
        q.en -= cost; foot = {q.x, q.y + 3, 260 + p.tr(Step) * 160}; q.kick = false; q.vy = std::min(q.vy, 0.f);
        snd(SEchoStep); burst(q.x, q.y + 2, 10, 3, 1.6f);
    }
}

// アケロン: うつくしく、つめたく。きえて、うしろから きりつける
void Stage::acheron() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48;
    const int t = boss.t;
    const float side = boss.dir < 0 ? width() - 50 : 50;
    switch (boss.state) {
        case 0:
            boss.hidden = false;
            boss.x += (side - boss.x) * .05f; boss.y += (floor - 92 + std::sin(static_cast<float>(time) * .045f) * 14 - boss.y) * .06f;
            if (t > (angry ? 38 : 62)) { static constexpr int plan[] = {1, 2, 4, 1, 3, 2, 4}; nextStep(plan[boss.step++ % 7]); }
            break;
        case 1:  // すれちがいざまに きる
            if (t < 40) { glide(side, std::clamp(boss.ty = t < 28 ? pl.y : boss.ty, floor - 100, floor), 4); boss.warn = 2; if (t == 1) snd(SWarn); }
            else {
                boss.x += static_cast<float>(boss.dir) * (angry ? 6.f : 5.f);
                if (t % 9 == 0) shoot(Petal, boss.x, boss.y - 14, 0, -1.4f);
                if (boss.dir < 0 ? boss.x < 44 : boss.x > width() - 44) { boss.dir = -boss.dir; nextStep(0); }
            }
            break;
        case 2:  // みかづきの やいば
            if (t % (angry ? 26 : 34) == 20) { aim(Blade, boss.x + static_cast<float>(boss.dir) * 36, boss.y - 16, 2.7f); if (angry) { aim(Blade, boss.x, boss.y - 16, 2.4f, .45f); aim(Blade, boss.x, boss.y - 16, 2.4f, -.45f); } snd(SShot); }
            if (t > 118) nextStep(0);
            break;
        case 3:  // はなふぶき
            glide(width() / 2, floor - 130, 3);
            if (t > 30 && t % (angry ? 5 : 7) == 0) { const float a = static_cast<float>(t) * .23f; shoot(Petal, boss.x, boss.y - 16, std::cos(a) * 1.9f, -1.2f - std::fabs(std::sin(a)) * 1.5f); if (t % 21 == 0) snd(SShot); }
            if (t > 170) nextStep(0);
            break;
        default:  // きえて うしろに まわる
            if (t == 1) { boss.hidden = true; snd(SSleep); burst(boss.x, boss.y - 16, 24, 1, 3); }
            if (t == 46) { boss.dir = pl.dir; boss.x = std::clamp(pl.x - static_cast<float>(pl.dir) * 92, 44.f, width() - 44); boss.dir = pl.x < boss.x ? -1 : 1; boss.y = std::clamp(pl.y, floor - 90, floor); boss.hidden = false; snd(SWarn); burst(boss.x, boss.y - 16, 24, 1, 3); }
            if (t >= 46 && t < 74) boss.warn = 2;
            if (t >= 74 && t < 92) boss.x = std::clamp(boss.x + static_cast<float>(boss.dir) * 6.4f, 40.f, width() - 40);
            if (t == 74) snd(SDash);
            if (t > (angry ? 104 : 124)) { boss.dir = boss.x > width() / 2 ? -1 : 1; if (angry && boss.count++ == 0) { const int n = boss.count; nextStep(4); boss.count = n; } else nextStep(0); }
    }
}

// タロス: せいどうの きょじん。のしかかった あとは ひざを ついて すきだらけ
void Stage::talos() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48;
    const int t = boss.t;
    switch (boss.state) {
        case 0:  // のっしのっし
            boss.dir = pl.x < boss.x ? -1 : 1; boss.y = floor;
            boss.x = std::clamp(boss.x + static_cast<float>(boss.dir) * (angry ? .85f : .6f), 30.f, width() - 30);
            if (t % 28 == 14) { shake = std::max(shake, 3); snd(SBump); }
            if (t > (angry ? 60 : 90)) { static constexpr int plan[] = {1, 2, 3, 1, 4, 2}; nextStep(plan[boss.step++ % 6]); }
            break;
        case 1:  // おおジャンプ → ひざを つく
            if (t < 34) { boss.warn = 2; if (t == 1) snd(SWarn); boss.vy = -7.2f; boss.vx = std::clamp((pl.x - boss.x) / 50.f, -3.4f, 3.4f); }
            else if (boss.count == 0) {
                boss.vy += .28f; boss.x = std::clamp(boss.x + boss.vx, 30.f, width() - 30); boss.y = std::min(floor, boss.y + boss.vy);
                if (boss.y >= floor && boss.vy > 0) {
                    boss.count = t; boss.stun = angry ? 84 : 112; shake = 18; snd(SBlast); burst(boss.x, floor, 24, 3, 3.2f);
                    for (int d = -1; d <= 1; d += 2) { shoot(GroundWave, boss.x + static_cast<float>(d) * 28, floor - 7, static_cast<float>(d) * 2.4f, 0); if (angry) shoot(GroundWave, boss.x + static_cast<float>(d) * 28, floor - 7, static_cast<float>(d) * 1.5f, 0); }
                }
            } else if (boss.stun == 0) nextStep(0);
            break;
        case 2:  // いわなげ (はねかえせる)
            boss.dir = pl.x < boss.x ? -1 : 1;
            if (t % 40 < 20) boss.warn = t % 40 > 8 ? 2 : 0;
            if (t % 40 == 24) { const float dx = pl.x - boss.x; shoot(Rock, boss.x, boss.y - 76, std::clamp(dx / 58.f, -3.2f, 3.2f), -3.1f); if (angry) shoot(Rock, boss.x, boss.y - 76, std::clamp(dx / 58.f, -3.2f, 3.2f) * .55f, -3.8f); snd(SLaunch); }
            if (t > (angry ? 158 : 118)) nextStep(0);
            break;
        case 3:  // かみなりを よぶ
            if (t == 1) snd(SWarn);
            if (t > 20 && t % (angry ? 22 : 30) == 0 && boss.count < (angry ? 7 : 5)) { ++boss.count; shoot(Beam, std::clamp(pl.x + pl.vx * 12, 10.f, width() - 10), floor, 0, 0); snd(SThunder); }
            if (t > 210) nextStep(0);
            break;
        default:  // うでを のばして とっしん
            if (t < 40) { boss.warn = 2; boss.dir = pl.x < boss.x ? -1 : 1; if (t == 1) snd(SWarn); }
            else {
                boss.x += static_cast<float>(boss.dir) * (angry ? 4.4f : 3.6f);
                if (t % 8 == 0) { shake = std::max(shake, 4); burst(boss.x, floor, 3, 3); }
                if (boss.x < 30 || boss.x > width() - 30) { boss.x = std::clamp(boss.x, 30.f, width() - 30); boss.stun = angry ? 50 : 72; shake = 14; snd(SBreak); nextStep(5); }
            }
            break;
        case 5: if (boss.stun == 0) nextStep(0);
    }
}

// タナトス: くちかずの すくない もんばん。おおがまと はね
void Stage::thanatos() {
    const bool angry = boss.hp * 2 < boss.maxHp;
    const float floor = height() - 48;
    const int t = boss.t;
    switch (boss.state) {
        case 0:
            boss.hidden = false; boss.dir = pl.x < boss.x ? -1 : 1;
            boss.x += (width() / 2 + std::sin(static_cast<float>(time) * .016f) * (width() / 2 - 50) - boss.x) * .035f;
            boss.y += (floor - 86 + std::sin(static_cast<float>(time) * .05f) * 12 - boss.y) * .05f;
            if (t > (angry ? 40 : 64)) { static constexpr int plan[] = {1, 3, 2, 4, 3, 5}; nextStep(plan[boss.step++ % 6]); }
            break;
        case 1:  // おおがま: うえ・したを こうごに なぐ
            glide(boss.dir < 0 ? width() - 46 : 46, floor - 40, 4);
            if (t > 30 && t % (angry ? 24 : 34) == 0) { const bool high = boss.count++ % 2; const float y = high ? floor - 44 : floor - 9; for (int i = 0; i < (angry ? 2 : 1); ++i) shoot(Blade, boss.x, y - static_cast<float>(i) * 22, static_cast<float>(boss.dir) * 3.1f, 0); snd(SShot); }
            if (t > 160) nextStep(0);
            break;
        case 2: {  // はねの あめ: すきまを さがす
            glide(width() / 2, floor - 132, 3);
            if (t % 56 == 36) { const int gap = rnd(static_cast<int>(width()) / 24 - 3) + 1; for (int i = 0; i < static_cast<int>(width()) / 24; ++i) if (i < gap || i > gap + 1) shoot(FallStar, static_cast<float>(i * 24 + 12), height() - 252, 0, 2.5f); snd(SShot); }
            if (t > (angry ? 230 : 175)) nextStep(0);
            break;
        }
        case 3:  // きえて まうえから おちる
            if (t == 1) { boss.hidden = true; snd(SSleep); burst(boss.x, boss.y - 20, 24, 3, 3); }
            if (t == 40) { boss.hidden = false; boss.x = std::clamp(pl.x, 44.f, width() - 44); boss.y = floor - 112; boss.vy = 0; snd(SWarn); }
            if (t > 40 && t < 66) { boss.warn = 2; }
            if (t >= 66 && boss.count == 0) {
                boss.vy = std::min(7.5f, boss.vy + .7f); boss.y += boss.vy;
                if (boss.y >= floor) { boss.y = floor; boss.count = t; shake = 12; snd(SBreak); shoot(GroundWave, boss.x - 30, floor - 7, -2.5f, 0); shoot(GroundWave, boss.x + 30, floor - 7, 2.5f, 0); }
            }
            if (boss.count && t > boss.count + (angry ? 34 : 56)) nextStep(0);
            break;
        case 4:  // じめんの さいごつうこく: はしから じゅんに ひばしら
            if (t % 14 == 0 && boss.count < 13) { const float x = 14 + static_cast<float>(boss.count) * (width() - 28) / 12; shoot(Pillar, boss.step % 2 ? x : width() - x, floor, 0, 0); ++boss.count; if (boss.count % 3 == 1) snd(SWarn); }
            if (t > 250) nextStep(0);
            break;
        default:  // やみの たま
            if (t % 44 == 20) { for (int i = 0; i < (angry ? 3 : 2); ++i) shoot(DarkShot, boss.x, boss.y - 20, static_cast<float>(i) * 1.4f - 1.4f, -1.2f); snd(SShot); }
            if (t > 130) nextStep(0);
    }
}

// エレボス: よるの たて。とじた あいだは かたい。2だんかいめは めを ひらいて うごきだす
void Stage::erebus() {
    const bool open = boss.rewound;
    const int form = open ? 2 : boss.hp * 2 < boss.maxHp ? 1 : 0;
    const float floor = height() - 48, home = width() - 26;
    const int t = boss.t;
    boss.y = floor; boss.dir = pl.x < boss.x ? -1 : 1;
    switch (boss.state) {
        case 0:
            boss.x = approach(boss.x, open ? (boss.step % 4 < 2 ? home : 26.f) : home, 1.6f);
            if (t > 64 - form * 12) { static constexpr int plan[] = {1, 2, 3, 4, 1, 5, 3}; int s = plan[boss.step++ % 7]; if (s == 5 && form == 0) s = 2; nextStep(s); }
            break;
        case 1:  // とげの かべ: すきまを くぐる
            if (t % 64 == 1) boss.tx = static_cast<float>(rnd(4));
            if (t % 64 < 34) boss.warn = 2;
            if (t % 64 == 34) { const int gap = static_cast<int>(boss.tx); for (int i = 0; i < 8; ++i) if (i != gap && i != gap + 1 && i != gap + 2) shoot(Pellet, boss.x + static_cast<float>(boss.dir) * 18, floor - 7 - static_cast<float>(i) * 15, static_cast<float>(boss.dir) * (1.9f + static_cast<float>(form) * .15f), 0); snd(SShot); }
            if (t > 128 + form * 64) nextStep(0);
            break;
        case 2:  // すいこむ
            if (t == 1) snd(SGust);
            if (t > 20 && t < 170) {
                const float pull = (boss.x > pl.x ? 1.f : -1.f) * (.75f + static_cast<float>(form) * .16f);
                if (!blocked(pl.x + pull, pl.y, kPw, kPh)) pl.x += pull;
                if (t % 4 == 0) sparks.push_back({boss.x + static_cast<float>(boss.dir) * static_cast<float>(60 + rnd(120)), floor - static_cast<float>(rnd(110)), static_cast<float>(-boss.dir) * 4.f, 0, 18, 1, 2});
                if (t % (46 - form * 8) == 30) { shoot(DarkShot, boss.x, floor - static_cast<float>(30 + rnd(70)), static_cast<float>(boss.dir) * 1.5f, -.6f); snd(SShot); }
            }
            if (t > 190) nextStep(0);
            break;
        case 3:  // よるの はしら
            if (t % (24 - form * 3) == 6 && boss.count < 5 + form * 2) { ++boss.count; shoot(boss.count % 3 == 0 ? Beam : Pillar, std::clamp(pl.x + pl.vx * 10, 12.f, width() - 12), floor, 0, 0); snd(SWarn); }
            if (t > 200) nextStep(0);
            break;
        case 4:  // めが つかれて ひらく: いまが チャンス
            if (t == 1) { boss.stun = 110 - form * 10; snd(SBubble); }
            if (boss.stun == 0) nextStep(0);
            break;
        case 5:  // かべが せまる
            if (t < 50) { boss.warn = 2; if (t == 1) snd(SWarn); boss.vx = static_cast<float>(boss.dir); }
            else if (boss.count == 0) { boss.x += boss.vx * (2.6f + static_cast<float>(form) * .4f); if (t % 7 == 0) shake = std::max(shake, 4); if (std::fabs(boss.x - (boss.vx < 0 ? home : 26.f)) > width() * .5f) { boss.count = t; shake = 14; snd(SBreak); } }
            else if (t > boss.count + 30) nextStep(0);
            break;
        default:  // めを ひらく
            if (t == 1) blackout = 200;
            if (t > 120) nextStep(0);
    }
}

}  // namespace uri::ray
