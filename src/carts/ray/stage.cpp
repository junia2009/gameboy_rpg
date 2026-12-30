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
        case LiftH: case LiftV: return {48, 10};
        case Press: return {30, 32};
        default: return {15, 15};
    }
}

Stage::Stage(int n, const Profile& profile, uint32_t seed) : node(n), world(n / 3), p(profile), rng_(seed * 2654435761u + 7u) {
    const Level& lv = levelAt(n);
    flags = lv.flags;
    parse(lv);
    pl.hp = p.maxHp();
    pl.en = p.maxEn();
    spawnAll();
    camera(true);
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
    for (int tx = 0; tx < w; ++tx) for (int ty = 0; ty < h; ++ty) {
        const char c = at(tx, ty);
        const float x = static_cast<float>(tx * kT + 8), y = static_cast<float>(ty * kT + kT);
        bool taken = true;
        if (c == 'P') { startX_ = safeX_ = pl.x = x; startY_ = safeY_ = pl.y = y; }
        else if (c == '*') medals.push_back({x, y - 8, order++});
        else if (c == 'C') checks.push_back({x, y, static_cast<int>(checks.size())});
        else if (c == 'G') goal = {x, y, 0};
        else if (c >= '0' && c <= '9') radios.push_back({x, y, c - '0'});
        else if ((c >= 'a' && c <= 'n') || c == 'z') born_.push_back({c, tx, ty});
        else taken = false;
        if (taken) set(tx, ty, water(tx, ty) ? '~' : at(tx - 1, ty) == 'L' ? 'L' : ' ');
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
        else if (c == 'm') k = LiftH;
        else if (c == 'n') k = LiftV;
        else if (c == 'k') k = Press;
        else if (c == 'z') k = Fog;
        if (k < 0) continue;
        Ent e{static_cast<Kind>(k), x, y};
        if (k >= LiftH) e.y = y - 4;
        if (k == Press) { e.x += 8; e.y = y; }
        e.ox = e.x; e.oy = e.y;
        static constexpr float tough[kEnemies] = {1.f, 1.2f, .8f, 1.6f, 1.8f, .9f, 1.4f, 1.8f, 1.f, .8f};
        if (k < kEnemies) e.hp = static_cast<int>(tough[k] * static_cast<float>(5 + world * 5));
        ents.push_back(e);
    }
    if (isBoss()) spawnBoss();
    if (flags & kRising) lavaY = std::min(height() + 60.f, pl.y + 170.f);
}

void Stage::spawnBoss() {
    static constexpr int hps[kWorlds] = {100, 230, 380, 600, 760, 1000};
    static constexpr float hw[kWorlds] = {34, 40, 32, 40, 30, 9}, hh[kWorlds] = {15, 17, 14, 26, 22, 22};
    boss = {};
    boss.on = true;
    boss.kind = world;
    boss.hp = boss.maxHp = hps[world];
    boss.hw = hw[world]; boss.hh = hh[world];
    boss.x = width() - 56; boss.y = height() - 150;
    if (world == 5) { boss.x = width() - 48; boss.y = height() - 48; }
    boss.t = -60;
}

void Stage::burst(float x, float y, int n, int color, float power, int size) {
    for (int i = 0; i < n && sparks.size() < 140; ++i) {
        const float a = static_cast<float>(rnd(628)) / 100.f, v = power * static_cast<float>(40 + rnd(60)) / 100.f;
        sparks.push_back({x, y, std::cos(a) * v, std::sin(a) * v - .5f, 14 + rnd(16), color, size});
    }
}

void Stage::gainXp(int n) {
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

    if (phase == Ko) {
        if (++phaseT > 80) restart();
    } else {
        if (phase != Play) { ++phaseT; held = pressed = 0; }
        player(held, pressed);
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
    if (q.barrier > 0) --q.barrier;
    if (q.flapT > 0) --q.flapT;
    q.en = std::min(p.maxEn(), q.en + .028f + .008f * static_cast<float>(p.skill[EnUp]));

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
    const bool ice = q.ground && (flags & kIce) && under == '#';
    const bool boots = p.gear == 4;
    int want = held & kRight ? 1 : held & kLeft ? -1 : 0;
    if (want && want == q.dir) q.run = std::min(60, q.run + 1); else q.run = want ? 0 : std::max(0, q.run - 4);
    if (want) q.dir = want;

    if (q.dash > 0) {
        --q.dash;
        q.vx = static_cast<float>(q.dir) * 5.2f; q.vy = 0; q.inv = std::max(q.inv, 8);
        if (time % 2 == 0) burst(q.x - static_cast<float>(q.dir) * 8, q.y - 10, 2, 2, 1.2f, 3);
        if (q.dash == 0) q.vx *= .4f;
    } else {
        float top = (q.run > 30 ? 2.3f : 1.65f) + (boots ? .35f : 0);
        if (q.swim) top *= .82f;
        const float accel = ice ? .045f : q.ground ? .14f : .11f, brake = ice ? .022f : q.ground ? .22f : .07f;
        if (want) q.vx = approach(q.vx, static_cast<float>(want) * top, (q.vx * static_cast<float>(want) < 0 && !ice) ? .26f : accel);
        else q.vx = approach(q.vx, 0, brake);
    }

    // ジャンプ・はばたき
    if (pressed & kA) q.buffer = 7; else if (q.buffer > 0) --q.buffer;
    if (q.ground) { q.coyote = 6; q.flapsLeft = p.flaps(); } else if (q.coyote > 0) --q.coyote;
    const bool moon = flags & kMoon;
    if (q.buffer > 0 && q.dash == 0) {
        if (q.swim) {
            const bool surface = !water(tileOf(q.x), tileOf(q.y - 22));
            q.vy = surface ? -4.6f : -2.3f; q.buffer = 0; q.flapT = 14; snd(surface ? SJump : SFlap); q.ground = false;
        } else if (q.coyote > 0) {
            q.vy = -5.0f - (boots ? .45f : 0); q.buffer = q.coyote = 0; q.ground = false; q.riding = -1; snd(SJump);
            burst(q.x, q.y, 4, 3, 1.f);
        } else if (q.flapsLeft > 0 && (pressed & kA)) {
            --q.flapsLeft; q.vy = std::min(q.vy, -2.9f); q.buffer = 0; q.flapT = 16; snd(SFlap);
            burst(q.x, q.y - 4, 3, 3, 1.f);
        }
    }
    if (q.dash == 0) {
        float g = q.vy < 0 && (held & kA) ? .20f : .32f;
        float fall = 4.6f;
        if (moon) { g *= .62f; fall = 3.0f; }
        if (q.vy > 0 && p.gear == 5 && (held & kA)) fall = 1.5f;
        if (q.swim) { g = .075f; fall = held & kDown ? 2.2f : 1.15f; }
        q.vy = std::min(fall, q.vy + g);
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
        // うごく ゆか
        for (size_t i = 0; i < ents.size(); ++i) {
            const Ent& e = ents[i];
            if (e.dead || !(e.kind == LiftH || e.kind == LiftV || e.frozen > 0)) continue;
            const Size z = sizeOf(e.kind);
            const float top = e.y - z.h;
            if (std::fabs(q.x - e.x) < z.w / 2 + 4 && q.y <= top + 5 && ny >= top - 3 && top < land) { land = top; q.riding = static_cast<int>(i); }
        }
        if (land < 1e8f) {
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
    for (auto& e : ents) if (e.kind < kEnemies && !e.dead && std::fabs(e.x - x) < 14 && std::fabs(e.y - y) < 4) damageEnemy(e, p.atk());
}

void Stage::smash(int tx, int ty) {
    set(tx, ty, ' ');
    snd(SBreak); shake = std::max(shake, 4);
    burst(static_cast<float>(tx * kT + 8), static_cast<float>(ty * kT + 8), 8, 4, 2.6f, 3);
    if (rnd(3) == 0) drops.push_back({0, static_cast<float>(tx * kT + 8), static_cast<float>(ty * kT + 8), 0, -2});
}

void Stage::touchTiles() {
    Player& q = pl;
    const float pull = p.skill[Magnet] ? 10.f + 14.f * static_cast<float>(p.skill[Magnet]) : 0.f;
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
    if (spike) hurt(p.maxHp() / 6 + world, q.x + static_cast<float>(q.dir));
    if (lava && !god) {
        hurt(p.maxHp() / 5 + world, q.x);
        q.vy = -7.2f; q.flapsLeft = p.flaps(); q.hurt = 0;
        snd(SSpring); burst(q.x, q.y, 10, 2, 3, 3);
    }
    if (flags & kRising) {
        if (phase == Play && time > 120) lavaY -= .34f;
        lavaY = std::min(lavaY, camY + kViewH + 70);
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
    if (!pit && (q.inv > 0 || q.dash > 0)) return;
    if (!pit && q.bubble > 0) { q.bubble = 0; q.inv = 50; snd(SPlink); burst(q.x, q.y - 10, 16, 1, 3); return; }
    if (!pit && p.gear == 6 && q.barrier == 0) { q.barrier = 900; q.inv = 50; snd(SPlink); burst(q.x, q.y - 10, 16, 1, 3); return; }
    dmg = std::max(1, dmg - p.guard());
    q.hp -= dmg;
    q.inv = p.gear == 5 ? 130 : 90; q.hurt = 26; q.charge = 0; q.asleep = 0;
    pop(q.x, q.y - 24, dmg, 1);
    snd(SHurt); shake = 8;
    if (!pit) { q.vx = q.x < fromX ? -2.2f : 2.2f; q.vy = -2.6f; q.ground = false; q.riding = -1; }
    if (q.hp <= 0) ko();
}

void Stage::ko() {
    Player& q = pl;
    if (p.charm > 0) {  // おまもりの は: その場で たちあがる
        --p.charm; ++p.kos;
        q.hp = p.maxHp() / 2; q.inv = 150; snd(SLevel); burst(q.x, q.y - 10, 30, 5, 3.5f);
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
    blackout = 0;
    spawnAll();
    camera(true);
}

void Stage::firePulse(bool big) {
    Player& q = pl;
    q.cool = big ? 30 : 20; q.pulse = 14; q.pulseR = pulseRadius(big);
    snd(SPulse);
    const float cx = q.x, cy = q.y - 10, r = static_cast<float>(q.pulseR);
    const int dmg = (p.atk() + p.skill[PulseUp]) * (big ? 5 : 2) / 2;
    if (big) shake = 6;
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
        if (b.kind == DarkShot || b.kind == FallStar || b.kind == GroundWave) { b.dead = true; burst(b.x, b.y, 4, 1); continue; }
        // はねかえす (ボスが いれば ボスへ)
        float ax = dx, ay = dy;
        if (boss.on && !boss.dying) { ax = boss.x - b.x; ay = boss.y - boss.hh - b.y; }
        const float n = std::max(1.f, std::sqrt(ax * ax + ay * ay));
        const int gain = b.kind == Crate ? 4 : b.kind == BigShot ? 3 : 2;
        b.kind = Returned; b.vx = ax / n * 4.6f; b.vy = ay / n * 4.6f; b.t = 0; b.dmg = p.atk() * gain / 2;
        snd(SPlink);
    }
    if (boss.on && !boss.dying && std::fabs(boss.x - cx) < boss.hw + r && std::fabs(boss.y - boss.hh - cy) < boss.hh + r * .8f) damageBoss(dmg);
}

// 銃: まえへ うつ。ためて はなすと つよい たま
void Stage::fireGun(bool big) {
    Player& q = pl;
    if (!p.gun) return;
    q.gunCool = kGunInfo[p.gun].cool; q.gunT = 12;
    const float d = static_cast<float>(q.dir), x = q.x + d * 16, y = q.y - 9;
    const auto dmg = [&](float k) { return std::max(1, static_cast<int>(static_cast<float>(p.atk()) * k * (big ? 2.5f : 1.f) + .5f)); };
    switch (p.gun) {
        case 1: shoot(Harpe, x, y, d * 6, 0, dmg(.5f)); snd(SGun); break;
        case 2: for (int i = -1; i <= 1; ++i) shoot(Triaina, x, y, d * 5.4f, static_cast<float>(i) * 1.1f, dmg(.5f)); snd(SShotgun); break;
        case 3: shoot(Pelion, x, y, d * 8.5f, 0, dmg(.9f)); snd(SRifle); break;
        case 4: shoot(Ropalon, x, y - 2, d * 3.6f + q.vx * .4f, -1.5f, dmg(1.2f)); snd(SLaunch); break;
        case 5: for (int i = -1; i <= 1; ++i) shoot(Hydra, x, y, d * 2.6f, static_cast<float>(i) * 1.6f, dmg(.5f)); snd(SMissile); break;
        default: {  // ケラウノス: うった しゅんかんに がめんの はしまで とどく
            shoot(Keraunos, x, y, d, 0, dmg(1.7f)); snd(SRail); shake = std::max(shake, 6);
            const float reach = d > 0 ? camX + kViewW + 8 : camX - 8;
            const auto hit = [&](float ex, float half) { return d > 0 ? ex + half > x - 10 && ex - half < reach : ex - half < x + 10 && ex + half > reach; };
            for (auto& e : ents) if (!e.dead && e.kind < kEnemies && hit(e.x, 7) && std::fabs(e.y - 8 - y) < 17) damageEnemy(e, dmg(1.7f));
            if (boss.on && !boss.dying && hit(boss.x, boss.hw) && std::fabs(boss.y - boss.hh - y) < boss.hh + 8) damageBoss(dmg(1.7f), true);
        }
    }
    if (p.gun >= 2 && q.ground) q.vx -= d * .7f;  // はんどう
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
    if (!(p.leaves >> p.leaf & 1) || q.en < cost[p.leaf] || q.dash > 0) { snd(SNo); return; }
    q.en -= cost[p.leaf];
    const float d = static_cast<float>(q.dir);
    switch (p.leaf) {
        case 0: shoot(SunShot, q.x + d * 10, q.y - 10, d * 4.8f, 0, p.atk() * 6 / 5); snd(SShot); break;
        case 1: q.bubble = 420; snd(SBubble); burst(q.x, q.y - 10, 12, 1, 2); break;
        case 2: for (int i = -1; i <= 1; ++i) shoot(Frost, q.x + d * 10, q.y - 10, d * 3.4f, static_cast<float>(i) * .8f, std::max(1, p.atk() / 2)); snd(SFreeze); break;
        case 3: q.dash = 17; q.vy = 0; snd(SDash); shake = 4; break;
        default:
            q.dawn = 40; snd(SDawn); shake = 14;
            for (auto& e : ents) {
                if (e.dead || std::fabs(e.x - camX - 120) > 136 || std::fabs(e.y - camY - 128) > 140) continue;
                if (e.kind < kEnemies) damageEnemy(e, p.atk() * 2);
                if (e.kind == Fog) e.state = 600;
            }
            for (auto& b : bullets) if (b.kind < SunShot) { b.dead = true; burst(b.x, b.y, 2, 0); }
            if (boss.on) damageBoss(p.atk() * 5 / 2);
    }
}

// ------------------------------------------------------------------ てき
void Stage::damageEnemy(Ent& e, int dmg, bool freeze) {
    if (e.dead || e.kind >= kEnemies) return;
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
    static constexpr int worth[kEnemies] = {3, 3, 3, 4, 5, 3, 5, 6, 4, 4};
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
            if (e.kind == Hanemushi || e.kind == Koumori || e.kind == Kodama || e.kind == Tobiuo || e.kind == Hidane) e.vy = 0;  // とぶ てきは くうちゅうで とまる
            bool a, b; moveEnt(e, 7, 14, a, b);
            continue;
        }
        enemy(e);
        if (e.y > height() + 60 && !lift) e.dead = true;
        if (lift || e.dead || phase != Play) continue;

        const Size z = sizeOf(e.kind);
        if (!overlap(pl.x, pl.y, kPw, kPh - 2, e.x, e.y, z.w / 2, z.h)) continue;
        if (pl.dash > 0) { damageEnemy(e, p.atk() * 3 / 2); continue; }
        const bool sharp = e.kind == Togeuni || e.kind == Hidane;
        if (pl.vy > .2f && prevY_ <= e.y - z.h + 8 && !sharp && !pl.asleep) {
            damageEnemy(e, p.atk() * 5 / 4 + p.skill[StompUp] * 3);
            pl.vy = -4.1f; pl.flapsLeft = p.flaps(); pl.y = e.y - z.h; pl.inv = std::max(pl.inv, 8);
            if (!e.dead && e.kind != Houdai) e.vx = 0;
        } else hurt(enemyAtk(), e.x);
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
            if (dx * dx + dy * dy < 52.f * 52.f && pl.asleep == 0 && phase == Play) {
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
        ++b.t;
        if (b.kind == Beam || b.kind == Pillar) {
            const int warn = b.kind == Beam ? 44 : 40, end = warn + 26;
            if (b.t == warn) { snd(b.kind == Beam ? SShot : SDash); shake = 4; }
            if (b.t > warn && b.t < end && std::fabs(pl.x - b.x) < 11 && phase == Play && (b.kind == Beam || pl.y > b.y - 92)) hurt(b.dmg, b.x);
            if (b.t > end) b.dead = true;
            continue;
        }
        if (b.kind == Crate) {
            b.vy = std::min(4.f, b.vy + .16f);
            if (b.vy > 0 && blocked(b.x, b.y + 8 + b.vy, 6, 2)) { b.vy = 0; b.vx = 0; b.y = static_cast<float>(tileOf(b.y + 12) * kT) - 8; if (b.t > 260) b.dead = true; }
        }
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
        const bool hitsWall = b.kind != GroundWave && b.kind != Crate && b.kind != DarkShot && solid(at(tileOf(b.x), tileOf(b.y))) && !(b.kind == Returned && boss.on);
        if (b.kind == GroundWave && solid(at(tileOf(b.x), tileOf(b.y - 6)))) b.dead = true;
        if (hitsWall && b.kind == Ropalon) { blast(b); continue; }
        if (hitsWall) { b.dead = true; burst(b.x, b.y, 4, friendly ? 0 : 3); }
        if (b.t > (b.kind == Frost ? 24 : b.kind == Harpe ? 26 : b.kind == Triaina ? 16 : b.kind == Pelion ? 34 : b.kind == Hydra ? 110 : b.kind == DarkShot ? 300 : 280)) b.dead = true;
        if (b.x < -40 || b.x > width() + 40 || b.y < -60 || b.y > height() + 40) b.dead = true;
        if (b.dead) continue;
        if (friendly) {
            const bool gun = b.kind >= Harpe;
            for (auto& e : ents) {
                const int id = static_cast<int>(&e - ents.data());
                if (id == b.last) continue;
                if (e.dead || e.kind >= kEnemies || std::fabs(e.x - b.x) > 13 || std::fabs(e.y - 8 - b.y) > 14) continue;
                if (b.kind == Ropalon) { blast(b); break; }
                if (e.kind == Tatemushi && (b.kind == SunShot || b.kind == Harpe || b.kind == Triaina || b.kind == Hydra) && !e.frozen && b.vx * static_cast<float>(e.dir) < 0) snd(SPlink);
                else damageEnemy(e, b.dmg, b.kind == Frost);
                burst(b.x, b.y, 5, 0);
                if (b.kind == Pelion) { b.last = id; continue; }
                b.dead = true;
                break;
            }
            if (!b.dead && boss.on && !boss.dying && std::fabs(boss.x - b.x) < boss.hw + 4 && std::fabs(boss.y - boss.hh - b.y) < boss.hh + 4) { if (b.kind == Ropalon) { blast(b); continue; } damageBoss(b.dmg, gun); b.dead = true; burst(b.x, b.y, 8, 0); }
            continue;
        }
        const float r = b.kind == BigShot || b.kind == Crate ? 8.f : b.kind == GroundWave ? 7.f : 4.f;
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
    const float pull = 12.f + 14.f * static_cast<float>(p.skill[Magnet]);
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
            if (d.kind == 0) { const int n = p.gear == 2 && (seedsGot & 1) ? 2 : 1; p.seeds = std::min(99999, p.seeds + n); seedsGot += 1; snd(SSeed); burst(d.x, d.y, 2, 0, 1.f, 1); }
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
    if (!boss.on || boss.dying || boss.t < -1 || (gun ? boss.inv > 10 || boss.gunInv > 0 : boss.inv > 0)) return;
    boss.hp -= dmg; boss.flash = 8; (gun ? boss.gunInv : boss.inv) = gun ? 3 : 10;
    pop(boss.x, boss.y - boss.hh * 2 - 4, dmg, 0);
    snd(SBossHit);
    burst(boss.x, boss.y - boss.hh, 6, 0, 2.6f);
    if (rnd(5) == 0) drops.push_back({rnd(3) == 0 ? 1 : 2, boss.x, boss.y - boss.hh, static_cast<float>(rnd(20) - 10) * .1f, -2.f});
    if (boss.hp > 0) return;
    if (boss.kind == 5 && !boss.rewound) {  // エコー: いちどだけ じかんを まきもどす
        boss.rewound = true; boss.hp = boss.maxHp * 2 / 5; boss.inv = 120; bullets.clear(); shake = 30;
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
        if (boss.kind != 5) boss.y += .25f;
        if (boss.dying == 112) { burst(boss.x, boss.y - boss.hh, 60, 5, 4.5f, 3); boss.on = false; phase = BossDown; phaseT = 0; snd(SGoal); gainXp(40 + world * 45); const int gift = 40 + world * 20; p.seeds = std::min(99999, p.seeds + gift); seedsGot += gift; }
        return;
    }
    if (phase != Play) return;
    ++boss.t;
    if (boss.t < 0) return;
    switch (boss.kind) {
        case 0: styx(); break;
        case 1: charon(); break;
        case 2: orthros(); break;
        case 3: cerberus(); break;
        case 4: nyx(); break;
        default: echo();
    }
    if (phase != Play || boss.dying) return;
    if (std::fabs(pl.x - boss.x) < kPw + boss.hw - 3 && pl.y > boss.y - boss.hh * 2 + 2 && pl.y - kPh < boss.y - 3) {
        if (pl.dash > 0) { damageBoss(p.atk() * 3 / 2); return; }
        if (pl.vy > .2f && prevY_ <= boss.y - boss.hh * 2 + 12 && !pl.asleep) {
            damageBoss(p.atk() * 5 / 4 + p.skill[StompUp] * 3);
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
void Stage::echo() {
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

}  // namespace uri::ray
