// うりばの ぬし: ぬしの まの つくりと、5つの たたかいかた
#include <algorithm>
#include <cstdlib>

#include "game.h"

namespace uri::depart {

void Game::enterLair() {
    const int n = nushiOn(floor);
    if (n < 0) return;
    const Nushi& q = nushis[n];
    fx.clear(), foes.clear(), born_.clear(), drops.clear(), danger.clear(), stock.clear(), waiting.clear();
    shopX = shopY = saleRoom = -1, event = Calm, kid = 0, kidX = kidY = -1, found = 0;
    lair = 1, beaten = 0, held = hidden = 0, clock = 0, floorTurns = 0;
    tile.fill(Wall), room.fill(kHall), known.fill(0);
    const Room r{(kMap - q.w) / 2, (kMap - q.h) / 2, q.w, q.h, layout[floor][0]};
    rooms = {r};
    for (int b = r.y; b < r.y + r.h; ++b)
        for (int a = r.x; a < r.x + r.w; ++a) tile[id(a, b)] = Floor, room[id(a, b)] = 0;
    // はしらに なる だい。きしゃと もくばの まは はしりまわれる ように なにも おかない
    if (n != 1 && n != 4)
        for (int a : {2, r.w - 3})
            for (int b : {3, r.h - 4}) tile[id(r.x + a, r.y + b)] = Shelf;
    x = ox = r.x + r.w / 2, y = oy = r.y + 6, face = 1, lunge = -1;
    for (auto& a : party) a.x = a.y = -1;
    spawn(Cake + n, r.x + r.w / 2, r.y + 2, false);
    foes.back().alert = 1;
    gather();
    look();
    say(std::string(breeds[Cake + n].name) + "が まちうけて いる!");
}

void Game::calm(Foe& f, int at) {
    const Nushi& q = nushis[f.kind - Cake];
    const Room r = rooms[0];
    lair = 2, beaten = 1;
    danger.clear(), born_.clear();
    for (auto& o : foes)
        if (o.hp > 0) o.hp = 0, effect(Fx::Poof, o.x, o.y, at + 8);
    effect(Fx::White, f.x, f.y, at + 6), effect(Fx::Shake, f.x, f.y, at);
    say(std::string(breeds[f.kind].name) + "は しずかに なった…");
    // ひといき つける ように みんな げんきに なる
    hp = std::min(maxHp, hp + maxHp / 2), sleepy = std::max(0, sleepy - 200);
    for (auto& a : party) a.tired = 0, a.hp = std::max(a.hp, allyMax(a) * 2 / 3);
    gather();
    tile[id(r.x + r.w / 2, r.y)] = Stairs;
    const Item prize[] = {{q.gift, 0}, {Coin, 40 + floor * 12}, goodsOf(layout[floor][rng(3)])};
    for (int i = 0; i < 3; ++i) {
        const int a = r.x + r.w / 2 - 1 + i, b = r.y + 1;
        std::erase_if(drops, [&](auto& d) { return d.x == a && d.y == b; });
        drops.push_back({a, b, prize[i]});
    }
    gain(breeds[f.kind].exp);
}

void Game::mark(int a, int b, int power) {
    if (open(a, b) && std::none_of(danger.begin(), danger.end(), [&](auto& q) { return q.x == a && q.y == b && q.fuse == 2; })) danger.push_back({a, b, 2, power});
}

// あしもとが あかい ときは、かならず となりに 1つは にげみちを のこす
void Game::mercy() {
    auto hot = [&](int a, int b) { return std::any_of(danger.begin(), danger.end(), [&](auto& q) { return q.x == a && q.y == b; }); };
    if (!hot(x, y)) return;
    std::vector<int> ways;
    for (int d = 0; d < 4; ++d) {
        const int a = x + DX[d], b = y + DY[d];
        if (!open(a, b) || foeAt(a, b)) continue;  // なかまとは ばしょを かわれる
        if (!hot(a, b)) return;
        ways.push_back(d);
    }
    if (ways.empty()) {  // すっかり かこまれて いたら あしもとを あける
        std::erase_if(danger, [&](auto& q) { return q.x == x && q.y == y; });
        return;
    }
    const int d = ways[static_cast<size_t>(rng(static_cast<int>(ways.size())))];
    std::erase_if(danger, [&](auto& q) { return q.x == x + DX[d] && q.y == y + DY[d]; });
}

// あかい ゆかは つぎの ターンに はじける。どの わざも 1ぽ うごけば (りょうりばんぐみは うごかなければ) よけられる
void Game::nushiThink(Foe& f) {
    if (hidden || lair != 1) return;
    const Room r = rooms[0];
    const int most = foeMaxHp(f), power = foeAtk(f);
    const bool rage = f.hp * 2 < most;
    int dir = 0, len = 0;
    auto cue = [&](Snd s) { sound(s, clock), clock += 4; };
    auto row = [&](int b) { for (int a = r.x; a < r.x + r.w; ++a) mark(a, b, power); };
    auto column = [&](int a) { for (int b = r.y; b < r.y + r.h; ++b) mark(a, b, power); };
    auto close = [&](int dmg) {  // となりなら たたく。とおければ ちかづく
        const bool next = line(f, 1, dir, len);
        if ((!next || rng.pct(35)) && biteAlly(f, dmg)) return;
        if (next) f.dir = dir, bite(f, dmg);
        else chase(f);
    };
    auto call = [&](int kind) {
        int a, b;
        if (foes.size() + born_.size() >= 4 || !randomSpot(a, b, -1)) return;
        Foe o;
        o.kind = kind, o.x = o.ox = a, o.y = o.oy = b, o.hp = foeMaxHp(o), o.alert = 1;
        born_.push_back(o);
        effect(Fx::Poof, a, b, clock);
    };
    switch (f.kind) {
        case Cake: {
            const int tier = std::clamp((f.hp * 5 + most - 1) / most, 1, 5);
            if (!f.loot.plus) f.loot.plus = 5;
            if (tier < f.loot.plus) {  // だんが おちる: たべものに なるが、においに つられて だれか くる
                f.loot.plus = tier;
                int a, b;
                if (randomSpot(a, b, -1)) drops.push_back({a, b, {tier % 2 ? Coffee : Anpan, 0}});
                if (tier == 3 || tier == 1) call(Shrimp);
                say("ケーキが 1だん くずれて おちた!");
                pop(f.x, f.y, "グラッ", 3, clock), effect(Fx::Shake, f.x, f.y, clock), cue(Snd::Tock);
                return;
            }
            const int t = f.state++, beat = t % 4;
            if (beat == 0) {
                cue(Snd::Tick);
                if (t % 12 == 8)  // まわりに ひを ちらす
                    for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) mark(f.x + a, f.y + b, power);
                else if (t % 8 == 0) { row(y); if (rage) row(y + 2), row(y - 2); }
                else { column(x); if (rage) column(x + 2), column(x - 2); }
            } else if (beat >= 2) {
                close(power);
            }
            return;
        }
        case Train: {
            if (f.state % 10) {  // はしる! ひかった せんろの はしまで
                const int d = f.dir, run = f.state / 10;
                f.state = 0;
                int ex = f.x, ey = f.y;
                for (int a = f.x + DX[d], b = f.y + DY[d]; open(a, b); a += DX[d], b += DY[d])
                    if (free(a, b)) ex = a, ey = b;
                f.x = ex, f.y = ey;
                cue(Snd::Wind);
                if (rage && !run) f.state = 10;  // よわると つづけて もう 1ぽん
                else f.how = Dizzy, f.stun = 5, effect(Fx::Shake, ex, ey, clock), pop(ex, ey, "ドカン", 3, clock), sound(Snd::Boom, clock);
                return;
            }
            if (!line(f, 13, dir, len)) {
                chase(f), chase(f);
                if (!line(f, 13, dir, len)) return;
            }
            if (!f.state && rng.pct(25)) return chase(f);  // ときどき まを ずらす
            f.dir = dir, f.state += 1;
            for (int a = f.x + DX[dir], b = f.y + DY[dir]; open(a, b); a += DX[dir], b += DY[dir]) mark(a, b, power);
            pop(f.x, f.y, "ポッポー!", 3, clock), cue(Snd::Alarm);
            return;
        }
        case Bride: {
            if (f.loot.plus) return close(power / 2);  // うつしみ
            const int t = f.state++ % (rage ? 8 : 10);
            if (t == 0) {  // かがみから うつしみを だして いりまじる
                for (auto& o : foes) if (copy(o)) o.hp = 0;
                const int many = rage ? 4 : 3, real = rng(many);
                std::vector<std::pair<int, int>> at;
                for (int i = 0; i < 80 && static_cast<int>(at.size()) < many; ++i) {
                    const int a = r.x + rng(r.w), b = r.y + rng(r.h), d = std::abs(a - x) + std::abs(b - y);
                    if (d < 2 || d > 5 || !free(a, b) || std::find(at.begin(), at.end(), std::pair{a, b}) != at.end()) continue;
                    at.push_back({a, b});
                }
                for (int i = 0; i < static_cast<int>(at.size()); ++i) {
                    effect(Fx::Poof, at[static_cast<size_t>(i)].first, at[static_cast<size_t>(i)].second, clock);
                    if (i == std::min(real, static_cast<int>(at.size()) - 1)) { f.x = f.ox = at[static_cast<size_t>(i)].first, f.y = f.oy = at[static_cast<size_t>(i)].second; continue; }
                    Foe o;
                    o.kind = Bride, o.x = o.ox = at[static_cast<size_t>(i)].first, o.y = o.oy = at[static_cast<size_t>(i)].second, o.hp = 1, o.alert = 1, o.loot.plus = 1;
                    born_.push_back(o);
                }
                say("ドレスが かがみの なかで いりまじった"), cue(Snd::Warp);
            } else if (t % 4 == 3) {  // リボン: ほんものだけが ななめに なげる
                for (int k = 0; k < 4; ++k)
                    for (int i = 1; i <= 12; ++i) mark(f.x + (k % 2 ? i : -i), f.y + (k / 2 ? i : -i), power);
                if (rage) mark(x, y, power);
                cue(Snd::Tick);
            } else if (t % 4 != 0) {
                close(power);
            }
            return;
        }
        case Vision: {
            const int beat = f.state++ % (rage ? 3 : 4);
            if (beat == 1) return;
            if (beat) return close(power);
            const int show = f.loot.plus = rng(4);  // がめんの いろも かわる
            if (show == 0) {
                say("「てんきよほう! カミナリに ごちゅうい」"), cue(Snd::Zap);
                mark(x, y, power);
                for (int i = 0; i < (rage ? 34 : 22); ++i) mark(r.x + rng(r.w), r.y + rng(r.h), power);
            } else if (show == 1) {
                say("「りょうりばんぐみ! うごかず じっくり にこみます」"), cue(Snd::Eat);
                for (int b = -2; b <= 2; ++b) for (int a = -2; a <= 2; ++a) if (a || b) mark(x + a, y + b, power * 3 / 2);
            } else if (show == 2) {
                say("「しんやほうそう… ザーッ」 まぶたが おもく なる"), cue(Snd::Zap);
                sleepy = std::min(990, sleepy + 60);
                row(y);
                if (rage) row(y - 2), row(y + 2);
            } else {
                say("「つうしんはんばい! いま とりに くれば ただ!」"), cue(Snd::Coin);
                int a, b;
                if (randomSpot(a, b, -1)) {
                    drops.push_back({a, b, randomItem()});
                    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) mark(a + i, b + j, power);
                }
            }
            return;
        }
        case Pony: {
            // わが そとへ ひろがる。きえた ところへ はいれば あたらない
            const int wave = rage ? 6 : 8, t = f.state++ % (wave + 1);
            if (t < wave - 1) {
                const int ring = t + 1;
                if (!t) say("メリーゴーランドが まわりだす…"), pop(f.x, f.y, "♪", 3, clock);
                for (int b = -ring; b <= ring; ++b) {
                    const int a = ring - std::abs(b);
                    mark(f.x + a, f.y + b, power), mark(f.x - a, f.y + b, power);
                }
                cue(Snd::Tick);
                if (line(f, 1, dir, len) && rng.pct(40)) f.dir = dir, bite(f, power * 2 / 3);
                return;
            }
            if (t == wave - 1) return;
            // ケイマとびで そばへ
            std::vector<std::pair<int, int>> at;
            for (int a = -2; a <= 2; ++a)
                for (int b = -2; b <= 2; ++b)
                    if (std::abs(a * b) == 2 && free(x + a, y + b)) at.push_back({x + a, y + b});
            if (at.empty()) return;
            const auto [a, b] = at[static_cast<size_t>(rng(static_cast<int>(at.size())))];
            effect(Fx::Poof, f.x, f.y, clock), f.x = a, f.y = b;
            pop(a, b, "ヒヒーン!", 3, clock), cue(Snd::Warp);
            return;
        }
        default: return;
    }
}

}  // namespace uri::depart
