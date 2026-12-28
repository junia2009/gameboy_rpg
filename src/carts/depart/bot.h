// テスト用の じどう プレイヤー。バランスと とまらないことを たしかめる ために つかう
#pragma once
#include <algorithm>
#include <climits>
#include <functional>
#include <cstdlib>

#include "game.h"

namespace uri::depart {

class Bot {
public:
    // 1 かい こうどうする
    static void act(Game& g) {
        while (g.pending) {
            static constexpr int like[PerkCount] = {2, 7, 8, 9, 6, 10, 4, 3, 6, 5, 1, 8};
            int best = 0;
            for (int i = 1; i < 3; ++i)
                if (like[g.offer[i]] > like[g.offer[best]]) best = i;
            g.choose(best);
        }
        while (!g.waiting.empty()) g.welcome(g.room4() > 0 ? -1 : -2);
        const int t = g.turns;
        if (manage(g)) return;
        const bool danger = g.threatened();
        int near = 0;
        for (auto& f : g.foes)
            if (g.visible(f.x, f.y) && f.how == Awake && f.alert) ++near;
        const bool hurt = g.hp * 100 < g.maxHp * 42;
        if (g.sleepy > 850 && eat(g, {Coffee, Morning, Stirfry})) return;
        if (hurt && eat(g, {BigPan, Morning, Stirfry, Anpan})) return;
        const bool boss = g.floor == kRoof || g.lair == 1;
        if (danger && (near >= 3 || (hurt && near))) {
            if (eat(g, {Rocket, Rock, Strobe, Camera, Radio})) return;
            if (hurt && !boss && eat(g, {Ninja, Cloth, Ticket})) return;
        }
        // なかまの わざ
        int close = 0;
        for (auto& f : g.foes)
            if (g.visible(f.x, f.y) && f.alert && std::abs(f.x - g.x) + std::abs(f.y - g.y) <= 5) ++close;
        if (close) {
            if (g.comboReady() >= 0 && (close >= 2 || boss) && g.combo()) return;
            for (int i = 0; i < kTeam; ++i) {
                if (!g.ready(static_cast<size_t>(i))) continue;
                const int k = g.party[static_cast<size_t>(i)].kind;
                const bool mend = k == Mochi || k == Bear || k == Mannequin;
                if (mend ? g.hp * 100 < g.maxHp * 55 : (close >= 2 || boss || g.hp * 2 < g.maxHp)) { g.skill(i); return; }
            }
        }
        if (boss && near && eat(g, {Rocket, Rock})) return;
        // なげる
        for (int d = 0; d < 4; ++d)
            for (int i = 2; i <= 7; ++i) {
                const int a = g.x + DX[d] * i, b = g.y + DY[d] * i;
                if (!g.open(a, b)) break;
                const Foe* f = g.foeAt(a, b);
                if (!f) continue;
                if (f->how != Awake || (f->kind == Jack && !f->state) || !g.visible(a, b)) break;
                if (hurt || boss || near >= 2)
                    for (int k : {Cracker, Firework, Marbles})
                        for (size_t s = 0; s < g.bag.size(); ++s)
                            if (g.bag[s].kind == k) { g.toss(static_cast<int>(s), d); return; }
                break;
            }
        // あかい ゆかから にげる
        auto hot = [&](int a, int b) { return std::any_of(g.danger.begin(), g.danger.end(), [&](auto& q) { return q.x == a && q.y == b; }); };
        if (hot(g.x, g.y))
            for (int d = 0; d < 4; ++d)
                if (const int a = g.x + DX[d], b = g.y + DY[d]; g.open(a, b) && !hot(a, b) && !g.foeAt(a, b)) { g.move(d); return; }
        for (int d = 0; d < 4; ++d)
            if (Foe* f = g.foeAt(g.x + DX[d], g.y + DY[d]); f && !(f->kind == Jack && !f->state) && f->kind != Guard) { g.move(d); return; }
        const bool leave = g.floorTurns > 380 || g.sleepy > 800;
        if (g.at(g.x, g.y) == Stairs && (leave || !goal(g, leave, true))) {
            if (g.gate() && !g.lair) g.enterLair();
            else g.climb();
            return;
        }
        // からだが よわって いたら やすむ
        if (!danger && g.hp * 100 < g.maxHp * 60 && g.sleepy < 600 && g.floorTurns < 330) { g.rest(); return; }
        if (!goal(g, leave, false)) g.rest();
        if (g.turns == t && g.phase == Phase::Play) g.rest();
    }

private:
    static bool eat(Game& g, std::initializer_list<int> kinds) {
        for (int k : kinds)
            for (size_t i = 0; i < g.bag.size(); ++i)
                if (g.bag[i].kind == k && g.use(static_cast<int>(i), 0)) return true;
        return false;
    }
    static bool manage(Game& g) {
        for (size_t i = 0; i < g.bag.size(); ++i) {
            const Item it = g.bag[i];
            const Class c = stuff[it.kind].cls;
            const int e = c == Hand ? g.hand : c == Body ? g.body : -2;
            if (e == -2 || e == static_cast<int>(i)) continue;
            const int now = e < 0 ? 0 : stuff[g.bag[static_cast<size_t>(e)].kind].power + g.bag[static_cast<size_t>(e)].plus;
            if (stuff[it.kind].power + it.plus > now) return g.use(static_cast<int>(i), 0);
        }
        if (g.threatened()) return false;
        for (size_t a = 0; a < g.bag.size(); ++a)
            for (size_t b = a + 1; b < g.bag.size(); ++b)
                if (recipeOf(g.bag[a].kind, g.bag[b].kind) >= 0 && g.combine(static_cast<int>(a), static_cast<int>(b)) >= 0) return true;
        if (g.bag.size() >= 11) {
            if ((g.hand >= 0 || g.body >= 0) && eat(g, {Tape})) return true;
            if (eat(g, {Torch})) return true;
            for (size_t i = 0; i < g.bag.size(); ++i)
                if ((stuff[g.bag[i].kind].cls >= Part) && static_cast<int>(i) != g.hand && static_cast<int>(i) != g.body) { g.toss(static_cast<int>(i), g.face); return true; }
        }
        return false;
    }
    // どうぐ → かいだん の じゅんに ちかい ところへ 1ぽ
    static bool goal(Game& g, bool leave, bool onlyItems) {
        std::vector<int> cost(kMap * kMap, INT_MAX), from(kMap * kMap, -1);
        std::vector<std::pair<int, int>> heap{{0, g.y * kMap + g.x}};
        cost[static_cast<size_t>(heap[0].second)] = 0;
        int item = -1, stair = -1, foe = -1;
        while (!heap.empty()) {
            std::pop_heap(heap.begin(), heap.end(), std::greater<>());
            const auto [c, p] = heap.back();
            heap.pop_back();
            if (c > cost[static_cast<size_t>(p)]) continue;
            const int px = p % kMap, py = p / kMap;
            if (g.dropAt(px, py) && item < 0 && (g.bag.size() < 12 || g.dropAt(px, py)->item.kind == Coin)) item = p;
            if (g.at(px, py) == Stairs) stair = p;
            if (const Foe* f = g.foeAt(px, py); f && foe < 0 && f->kind != Guard) foe = p;
            for (int d = 0; d < 4; ++d) {
                const int a = px + DX[d], b = py + DY[d];
                if (!g.open(a, b)) continue;
                const int n = b * kMap + a, t = g.at(a, b);
                const int w = c + 1 + (t == Floor || t == Stairs ? 0 : 12) + (g.foeAt(a, b) ? 6 : 0);
                if (w < cost[static_cast<size_t>(n)]) {
                    cost[static_cast<size_t>(n)] = w, from[static_cast<size_t>(n)] = p;
                    heap.push_back({w, n});
                    std::push_heap(heap.begin(), heap.end(), std::greater<>());
                }
            }
        }
        const int me = g.y * kMap + g.x;
        int to = !leave && item >= 0 ? item : stair;
        if (onlyItems) return !leave && item >= 0 && item != me;
        if ((g.floor == kRoof || g.lair == 1) && item < 0) to = foe;
        if (to < 0 || to == me) return false;
        while (from[static_cast<size_t>(to)] != me) to = from[static_cast<size_t>(to)];
        for (int d = 0; d < 4; ++d)
            if ((g.y + DY[d]) * kMap + g.x + DX[d] == to) { g.move(d); return true; }
        return false;
    }
};

}  // namespace uri::depart
