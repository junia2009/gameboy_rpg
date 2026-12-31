// ステージが ほんとうに クリアできるかを しらべる さがしもの ロボット (テスト用)
#pragma once
#include <cmath>
#include <queue>
#include <unordered_set>

#include "stage.h"

namespace uri::ray {

struct Found { bool ok = false; int frames = 0; int looked = 0; float bestX = 0, bestY = 0; };

// target: -1 = ゴール、0〜2 = きろくメダル
inline Found solve(int node, const Profile& p, int target, int limit = 30000) {
    struct State { Stage s; float score; };
    struct Order { const std::vector<State>& v; bool operator()(int a, int b) const { return v[static_cast<size_t>(a)].score > v[static_cast<size_t>(b)].score; } };
    std::vector<State> pool;
    pool.reserve(4096);
    std::vector<int> spare;
    std::priority_queue<int, std::vector<int>, Order> open(Order{pool});
    std::unordered_set<uint64_t> seen;
    Stage first(node, p);
    first.god = true;
    bool lifts = false;
    std::erase_if(first.ents, [](const Ent& e) { return e.kind < kEnemies || e.kind == Fog; });
    const bool chase = target < 0 && first.flags & kChase;
    for (const auto& e : first.ents) lifts |= e.kind == LiftH || e.kind == LiftV;
    first.medalsGot = 0;
    float gx = first.goal.x, gy = first.goal.y;
    if (target >= 0) for (const auto& m : first.medals) if (m.id == target) { gx = m.x; gy = m.y; }
    const bool tall = first.h > first.w;
    Found out;
    float best = 1e9f;
    auto far = [&](const Stage& s) { return std::fabs(s.pl.x - gx) / 2.2f + std::fabs(s.pl.y - gy) / (tall ? 1.4f : 2.5f); };
    pool.push_back({first, far(first)});
    open.push(0);
    static constexpr struct { uint16_t held; bool tap; } acts[] = {{kRight, false}, {kRight | kA, true}, {kRight | kA, false}, {kLeft, false}, {kLeft | kA, true}, {kLeft | kA, false}, {kA, true}, {0, false}, {kRight | kR, true}, {kLeft | kR, true}};
    while (!open.empty() && out.looked < limit) {
        const int id = open.top();
        open.pop();
        const Stage from = std::move(pool[static_cast<size_t>(id)].s);
        spare.push_back(id);
        ++out.looked;
        for (const auto& a : acts) {
            if ((a.held & kR) && !(p.leaves >> 3 & 1)) continue;
            Stage s = from;
            if (a.held & kR) s.p.leaf = 3;
            s.pl.en = 20;
            bool bad = false;
            for (int i = 0; i < 9 && !bad; ++i) {
                s.step(a.held, i == 0 && a.tap ? a.held & (kA | kR) : 0);
                const int tx = static_cast<int>(s.pl.x) / kT, ty = static_cast<int>(s.pl.y - 2) / kT;
                bad = s.pl.y > s.height() + 10 || s.at(tx, ty) == '^' || s.at(tx, ty) == 'L' || s.pl.y > s.lavaY || (chase && s.pl.x < s.darkX);
                if (target < 0 ? s.phase == Stage::Goal : (s.medalsGot >> target & 1)) { out.ok = true; out.frames = s.time; return out; }
            }
            if (bad || s.phase != Stage::Play) continue;
            const float d = far(s);
            if (d < best) { best = d; out.bestX = s.pl.x / kT; out.bestY = s.pl.y / kT; }
            uint64_t key = static_cast<uint64_t>(s.pl.x / 7) << 40 ^ static_cast<uint64_t>(s.pl.y / 7 + 64) << 20 ^ static_cast<uint64_t>(s.pl.flapsLeft) << 8 ^ static_cast<uint64_t>(s.pl.vy + 8) << 4 ^ (s.pl.ground ? 1u : 0u);
            if (lifts || tall) key ^= static_cast<uint64_t>(s.time / 45 % 8) << 12;
            if (s.beats) key ^= static_cast<uint64_t>(s.time / 24 % 8) << 12;
            if (!seen.insert(key).second) continue;
            State next{std::move(s), 0};
            next.score = static_cast<float>(next.s.time) * .55f + d;
            int slot;
            if (spare.empty()) { slot = static_cast<int>(pool.size()); pool.push_back(std::move(next)); }
            else { slot = spare.back(); spare.pop_back(); pool[static_cast<size_t>(slot)] = std::move(next); }
            open.push(slot);
        }
    }
    return out;
}

// ふつうの うでまえの プレイヤーの まね。ダメージを うけながら すすむ (むずかしさの めやす)
struct Played { bool won = false; int frames = 0, kos = 0, level = 0; float x = 0; int hp = 0; Profile p; };
inline Played playthrough(int node, const Profile& p, uint32_t seed, int limit = 60 * 240) {
    Stage s(node, p, seed);
    uint16_t last = 0;
    uint32_t r = seed * 7919u + 1;
    int hold = 0, stuck = 0, back = 0;
    float mark = 0;
    while (s.time < limit && !s.finished()) {
        r = r * 1664525u + 1013904223u;
        const Player& q = s.pl;
        uint16_t h = 0;
        const int tx = static_cast<int>(q.x) / kT, ty = static_cast<int>(q.y - 2) / kT;
        if (s.boss.on) {
            const float dx = s.boss.x - q.x, top = s.boss.y - s.boss.hh * 2;
            const float want = s.boss.warn ? 90.f : 34.f + s.boss.hw;
            const float side = dx > 0 ? 1.f : -1.f;
            const float goalX = std::clamp(s.boss.x - side * want, 20.f, s.width() - 20);
            if (std::fabs(goalX - q.x) > 10) h |= goalX > q.x ? kRight : kLeft;
            bool danger = std::fabs(dx) < s.boss.hw + 26 && s.boss.y > q.y - 30;
            for (const auto& b : s.bullets) if (b.kind < SunShot && std::fabs(b.x - q.x) < 40 && std::fabs(b.y - q.y + 10) < 30) danger = true;
            if ((danger || top > q.y - 140) && s.time % 34 < 14 && (r >> 9) % 5) h |= kA;
            if (std::fabs(dx) < s.boss.hw + 30 && s.time % 24 == 0) h |= kB;
            for (const auto& b : s.bullets) if (b.kind < SunShot && std::fabs(b.x - q.x) < 32 && std::fabs(b.y - q.y + 10) < 32 && s.time % 24 == 0) h |= kB;
            if (s.p.gun && s.time % 24 == 12 && dx * static_cast<float>(q.dir) > 0 && std::fabs(s.boss.y - s.boss.hh - q.y + 9) < s.boss.hh + 12) h |= kB;
            if (s.p.leaves && s.time % 40 == 7) h |= kR;
        } else {
            const bool tall = s.h > s.w;
            h |= tall ? (s.time / 150 % 2 ? kLeft : kRight) : kRight;
            bool wall = false, pit = true, foe = false;
            for (int d = 1; d <= 2; ++d) for (int u = 0; u < 2; ++u) wall |= Stage::solid(s.at(tx + d, ty - u)) || s.at(tx + d, ty - u) == '^';
            for (int d = 0; d < 6; ++d) { const char c = s.at(tx + 1, ty + d); if (Stage::solid(c) || Stage::oneWay(c)) { pit = false; break; } if (c == 'L') break; }
            for (const auto& e : s.ents) if (!e.dead && e.kind < kEnemies && std::fabs(e.x - q.x) < 44 && std::fabs(e.y - q.y) < 34) foe = true;
            if (hold == 0 && (wall || pit || foe || tall || (s.at(tx, ty) == '~' && q.y > 150)) && (r >> 11) % 6 == 0) hold = 14 + static_cast<int>((r >> 15) % 12);
            if (hold > 0) { --hold; if (hold > 1) h |= kA; }
            if (foe && s.time % 24 == 0) h |= kB;
            if (s.p.gun && s.time % 24 == 12) for (const auto& e : s.ents) if (!e.dead && e.kind < kEnemies && (e.x - q.x) * static_cast<float>(q.dir) > 0 && std::fabs(e.x - q.x) < 120 && std::fabs(e.y - q.y) < 22) h |= kB;
            if (s.p.leaves && foe && s.time % 50 == 7) h |= kR;
            if (std::fabs(q.x - mark) > 20) { mark = q.x; stuck = 0; } else if (++stuck > 150) { back = 50; stuck = 0; }
            if (back > 0) { --back; h = static_cast<uint16_t>((h & ~kRight) | kLeft | (back % 20 > 8 ? kA : 0)); }
        }
        if (q.hp * 3 < s.p.maxHp()) s.useBento();
        s.step(h, static_cast<uint16_t>(h & ~last));
        last = h;
    }
    return {s.finished(), s.time, s.kos, s.p.level, s.pl.x / kT, s.pl.hp, s.p};
}

}  // namespace uri::ray
