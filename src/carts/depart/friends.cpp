// なかまの うごき・わざ・がったいわざ
#include <algorithm>
#include <cstdlib>

#include "game.h"

namespace uri::depart {

Ally* Game::allyAt(int px, int py) {
    for (size_t i = 0; i < party.size(); ++i)
        if (active(i) && party[i].x == px && party[i].y == py) return &party[i];
    return nullptr;
}

// ---------------------------------------------------------------- であい
void Game::befriend(const Foe& f, int at) {
    if (f.kind >= kFriends) return;
    for (auto& a : party) {
        if (a.kind != f.kind) continue;
        // おなじ しゅるいに であうと なかよしの ほしが ふえる
        if (!f.shiny && (a.star >= 3 || !rng.pct(38 + luck * 6 + gift(Trait::Luck) * 20 + perks[Lucky] * 25))) return;
        a.star = std::min(3, a.star + 1), a.shiny |= f.shiny;
        a.hp = allyMax(a), a.charge = talents[a.kind].turns, a.tired = 0;
        if (a.x < 0) settle(a);
        say(std::string(cast[a.kind].name) + "が ★" + std::to_string(a.star) + "に なった!");
        sound(Snd::StarUp, at + 6);
        if (a.x >= 0) pop(a.x, a.y, "★アップ", 3, at + 6);
        return;
    }
    for (auto& w : waiting)
        if (w.kind == f.kind) return;
    const bool fresh = !(static_cast<uint32_t>(saved) >> f.kind & 1);
    if (!f.shiny && !rng.pct((fresh ? 80 : 40) + luck * 8 + gift(Trait::Luck) * 20 + perks[Lucky] * 25)) return;
    Ally a;
    a.kind = f.kind, a.shiny = f.shiny;
    waiting.push_back(a);
}
void Game::welcome(int replace) {
    if (waiting.empty()) return;
    Ally a = waiting.front();
    waiting.erase(waiting.begin());
    if (replace == -2) return;
    a.hp = allyMax(a), a.charge = talents[a.kind].turns / 2;
    const auto k = static_cast<size_t>(std::max(0, replace));
    if (replace >= 0 && k < party.size()) {
        say(std::string(cast[party[k].kind].name) + "は てを ふって みおくった");
        party[k] = a;
    } else if (room4() > 0) {
        party.push_back(a);
    } else {
        return;
    }
    say(std::string(cast[a.kind].name) + "が なかまに なった!");
    gather();
}
void Game::trade(int a, int b) {
    std::swap(party[static_cast<size_t>(a)], party[static_cast<size_t>(b)]);
    for (size_t i = kTeam; i < party.size(); ++i) party[i].x = party[i].y = -1;
    gather();
}
// きみの ちかくの あいている マスに たたせる
bool Game::settle(Ally& a) {
    a.x = a.y = -1;
    int best = 9999, bx = -1, by = -1;
    for (int b = y - 4; b <= y + 4; ++b)
        for (int c = x - 4; c <= x + 4; ++c) {
            if (!in(c, b) || !free(c, b) || dist_[id(c, b)] <= 0 || at(c, b) == Stairs) continue;
            const int v = dist_[id(c, b)] * 4 + (c == x + DX[face] && b == y + DY[face] ? 3 : 0);
            if (v < best) best = v, bx = c, by = b;
        }
    if (bx < 0) return false;
    a.x = a.ox = bx, a.y = a.oy = by, a.lunge = -1;
    return true;
}
void Game::gather() {
    measure();
    for (size_t i = 0; i < party.size(); ++i)
        if (active(i) && party[i].x < 0) settle(party[i]);
}

// ---------------------------------------------------------------- まいターンの うごき
std::vector<Foe*> Game::seen() {
    std::vector<Foe*> v;
    for (auto& f : foes)
        if (f.hp > 0 && visible(f.x, f.y) && !(f.kind == Jack && !f.state)) v.push_back(&f);
    std::sort(v.begin(), v.end(), [&](Foe* a, Foe* b) { return std::abs(a->x - x) + std::abs(a->y - y) < std::abs(b->x - x) + std::abs(b->y - y); });
    return v;
}
void Game::friends() {
    for (size_t i = 0; i < party.size(); ++i) {
        if (!active(i)) continue;
        Ally& a = party[i];
        a.charge = std::min(talents[a.kind].turns, a.charge + 1 + perks[Cheer] + ((wishes >> a.kind & 1) && (cast[a.kind].gift == Trait::Quick || turns % 3 == 0)));
        if (turns % 6 == 0) a.hp = std::min(allyMax(a), a.hp + 1 + level / 4);
        if (a.x < 0 || dist_[id(a.x, a.y)] < 0 || dist_[id(a.x, a.y)] > 7) {
            settle(a);
            continue;
        }
        bool fought = false;
        for (int n = 0; n < 1 + perks[Echo]; ++n)
            for (int d = 0; d < 4; ++d) {
                Foe* f = foeAt(a.x + DX[d], a.y + DY[d]);
                if (!f || f->hp <= 0 || (f->kind == Jack && !f->state) || (f->kind == Guard && !f->alert) || (f->how == Sleep && !f->alert)) continue;
                a.lunge = d, a.lungeAt = clock;
                hurtFoe(*f, force(a) * (45 + rng(20)) / 100 - breeds[f->kind].def / 2, clock + 4);
                fought = true;
                break;
            }
        if (fought) {
            clock += 4;
            continue;
        }
        // ちかくの あいてに むかう。いなければ きみに ついていく
        Foe* goal = nullptr;
        for (Foe* f : seen())
            if (f->alert && f->how == Awake && std::abs(f->x - a.x) + std::abs(f->y - a.y) <= 4 && dist_[id(a.x, a.y)] <= 4) { goal = f; break; }
        auto cost = [&](int px, int py) { return goal ? std::abs(goal->x - px) + std::abs(goal->y - py) : static_cast<int>(dist_[id(px, py)]); };
        int best = cost(a.x, a.y), pickD = -1;
        if (!goal && best <= 1) continue;
        for (int d = 0; d < 4; ++d) {
            const int px = a.x + DX[d], py = a.y + DY[d];
            if (!free(px, py) || dist_[id(px, py)] < 0 || at(px, py) == Shock) continue;
            if (cost(px, py) < best) best = cost(px, py), pickD = d;
        }
        if (pickD >= 0) a.x += DX[pickD], a.y += DY[pickD];
    }
}
void Game::hurtAlly(Ally& a, int dmg, int at) {
    dmg = std::max(1, dmg);
    a.hp -= dmg;
    pop(a.x, a.y, std::to_string(dmg), 1, at);
    sound(Snd::Hit, at);
    if (a.hp > 0) return;
    a.hp = 0, a.tired = 1;
    effect(Fx::Poof, a.x, a.y, at + 4);
    a.x = a.y = -1;
    say(std::string(cast[a.kind].name) + "は へとへと… つぎの かいまで やすむ");
}
Ally* Game::beside(const Foe& f) {
    for (int d = 0; d < 4; ++d)
        if (Ally* a = allyAt(f.x + DX[d], f.y + DY[d])) return a;
    return nullptr;
}
bool Game::biteAlly(Foe& f, int dmg) {
    Ally* a = beside(f);
    if (!a) return false;
    for (int d = 0; d < 4; ++d)
        if (f.x + DX[d] == a->x && f.y + DY[d] == a->y) f.dir = d;
    f.lunge = f.dir, f.lungeAt = clock;
    hurtAlly(*a, dmg * (70 + rng(25)) / 100, clock + 4);
    clock += 6;
    return true;
}

// ---------------------------------------------------------------- わざ
// いちばん たくさん あいてが ならんでいる むき
int Game::aim() {
    int best = 0, pickD = face;
    for (int k = 0; k < 4; ++k) {
        const int d = (face + k) % 4;
        int n = 0;
        for (int i = 1; i <= 9 && open(x + DX[d] * i, y + DY[d] * i); ++i)
            if (Foe* f = foeAt(x + DX[d] * i, y + DY[d] * i); f && !(f->kind == Jack && !f->state)) n += 10 - i;
        if (n > best) best = n, pickD = d;
    }
    return pickD;
}
void Game::push(Foe& f, int dir, int n) {
    if (f.kind == Boss) return;
    while (n-- > 0 && free(f.x + DX[dir], f.y + DY[dir])) f.x += DX[dir], f.y += DY[dir];
}
// あしもとに あつめた どうぐを もてるだけ ひろう
void Game::scoop() {
    size_t left = drops.size() + 1;
    while (drops.size() < left && dropAt(x, y)) left = drops.size(), pick();
    // のこりは まわりに ならべる
    for (auto& d : drops) {
        if (d.x != x || d.y != y) continue;
        for (int k = 0; k < 49; ++k) {
            const int a = x + k % 7 - 3, b = y + k / 7 - 3;
            if (open(a, b) && at(a, b) != Stairs && !dropAt(a, b)) { d.x = a, d.y = b; break; }
        }
    }
}
void Game::unleash(int kind, int p) {
    const int t = clock;
    auto all = seen();
    auto line = [&](int d, int wide, auto fn) {
        for (int i = 1; i <= 14; ++i) {
            if (!open(x + DX[d] * i, y + DY[d] * i)) break;
            for (int w = -wide; w <= wide; ++w) {
                const int a = x + DX[d] * i + DY[d] * w, b = y + DY[d] * i + DX[d] * w;
                if (!open(a, b)) continue;
                effect(Fx::Fire, a, b, t + i * 2);
                if (Foe* f = foeAt(a, b)) fn(*f, t + i * 2);
            }
        }
    };
    switch (kind) {
        case Shrimp: {
            const int d = aim();
            face = d;
            line(d, 0, [&](Foe& f, int at) { hurtFoe(f, p * 17 / 10, at); });
            sound(Snd::Swing, t);
            break;
        }
        case Melon: {
            const int d = aim();
            face = d;
            std::vector<Foe*> hit;
            line(d, 0, [&](Foe& f, int at) { hurtFoe(f, p * 2, at); hit.push_back(&f); });
            for (size_t i = hit.size(); i-- > 0;)
                if (hit[i]->hp > 0) push(*hit[i], d, 5), daze(*hit[i], Dizzy, 3);
            sound(Snd::Boom, t + 4);
            break;
        }
        case Mochi:
            heal(maxHp * 25 / 100);
            for (Foe* f : all) daze(*f, Dizzy, 5), effect(Fx::Heart, f->x, f->y, t);
            break;
        case Robot:
            if (!all.empty()) {
                Foe& f = *all[0];
                Fx s;
                s.type = Fx::Shot, s.x = x, s.y = y, s.x2 = f.x, s.y2 = f.y, s.at = t, s.tone = Club;
                fx.push_back(s);
                effect(Fx::Blast, f.x, f.y, t + 10), effect(Fx::Shake, x, y, t + 10), sound(Snd::Boom, t + 10);
                hurtFoe(f, p * 4, t + 12);
            }
            break;
        case Jack:
            for (Foe* f : all) hurtFoe(*f, p * 6 / 10, t), f->hp > 0 ? daze(*f, Dizzy, 5) : void();
            sound(Snd::Reveal, t), effect(Fx::White, x, y, t);
            break;
        case Bear:
            heal(maxHp * 2 / 5);
            for (size_t i = 0; i < party.size(); ++i)
                if (active(i)) party[i].hp = allyMax(party[i]), effect(Fx::Heart, party[i].x, party[i].y, t);
            effect(Fx::Heart, x, y, t), sound(Snd::Join, t);
            break;
        case Mannequin: hidden = 11, sound(Snd::Warp, t); break;
        case Hanger: {
            if (!all.empty()) hurtFoe(*all[0], p * 2, t), effect(Fx::Poof, all[0]->x, all[0]->y, t);
            const Item it = randomItem();
            if (static_cast<int>(bag.size()) < capacity()) bag.push_back(it), say("ハンガーが " + label(it) + "を もってきた!"), sound(Snd::Pick, t + 6);
            else coins += 40, say("40コイン もってきた!"), sound(Snd::Coin, t + 6);
            break;
        }
        case Heel:
            for (int i = 0; i < 5; ++i) {
                std::vector<Foe*> v;
                for (Foe* f : all)
                    if (f->hp > 0) v.push_back(f);
                if (v.empty()) break;
                Foe& f = *v[static_cast<size_t>(i) % v.size()];
                hurtFoe(f, p * 11 / 10, t + i * 6), effect(Fx::Blast, f.x, f.y, t + i * 6), sound(Snd::Hit, t + i * 6);
            }
            break;
        case Vacuum: {
            measure();
            for (Foe* f : all) {
                if (f->kind == Boss) continue;
                int best = dist_[id(f->x, f->y)], bx = f->x, by = f->y;
                for (int b = y - 3; b <= y + 3; ++b)
                    for (int a = x - 3; a <= x + 3; ++a)
                        if (in(a, b) && free(a, b) && dist_[id(a, b)] > 0 && dist_[id(a, b)] < best) best = dist_[id(a, b)], bx = a, by = b;
                f->x = bx, f->y = by;
                hurtFoe(*f, p, t + 6);
                if (f->hp > 0) daze(*f, Dizzy, 3);
            }
            for (auto& d : drops)
                if (visible(d.x, d.y)) d.x = x, d.y = y;
            scoop();
            sound(Snd::Wind, t);
            break;
        }
        case Fan:
            for (size_t i = all.size(); i-- > 0;) {
                Foe& f = *all[i];
                const int vx = f.x - x, vy = f.y - y;
                push(f, std::abs(vx) > std::abs(vy) ? (vx > 0 ? 3 : 2) : (vy > 0 ? 0 : 1), 9);
                hurtFoe(f, p * 14 / 10, t + 8);
                if (f.hp > 0) daze(f, Dizzy, 2);
            }
            sound(Snd::Wind, t), effect(Fx::Shake, x, y, t);
            break;
        case Tv:
            for (Foe* f : all) daze(*f, Dance, 8);
            sound(Snd::Zap, t);
            break;
        case Armor: {
            const int d = aim();
            face = d;
            line(d, 1, [&](Foe& f, int at) { hurtFoe(f, p * 3, at); });
            sound(Snd::Swing, t), effect(Fx::Shake, x, y, t + 4);
            break;
        }
        case Guard:
            for (Foe* f : all) daze(*f, Dizzy, 12);
            sound(Snd::Alarm, t);
            break;
        default: break;
    }
}
bool Game::skill(int i) {
    const auto k = static_cast<size_t>(i);
    if (!ready(k)) return false;
    begin();
    Ally& a = party[k];
    a.charge = 0;
    cutA = a.kind, cutB = -1, cutName = talents[a.kind].skill, hold = 26;
    sound(Snd::Swing, 0);
    clock = hold;
    say(std::string(cast[a.kind].name) + "の " + talents[a.kind].skill + "!");
    unleash(a.kind, force(a));
    clock += 20;
    finish();
    return true;
}
// charged = ちからが たまっている ふたりだけ。いくつも できる ときは まだ みていない わざを さきに
int Game::findCombo(bool charged) const {
    int found = -1;
    for (int i = 0; i < kCombos; ++i) {
        int have = 0;
        for (size_t k = 0; k < kTeam; ++k)
            if ((charged ? ready(k) : active(k)) && (party[k].kind == combos[i].a || party[k].kind == combos[i].b)) ++have;
        if (have < 2) continue;
        if (!(bookCombos >> i & 1)) return i;
        if (found < 0) found = i;
    }
    return found;
}
bool Game::combo() {
    const int c = comboReady();
    if (c < 0) return false;
    begin();
    int p = 0;
    for (auto& a : party)
        if (a.kind == combos[c].a || a.kind == combos[c].b) p += force(a), a.charge = 0;
    cutA = combos[c].a, cutB = combos[c].b, cutName = combos[c].name, hold = 64;
    bookCombos |= 1u << c;
    sound(Snd::Cutin, 0);
    clock = hold;
    const int t = clock;
    say(std::string("がったいわざ! ") + combos[c].name);
    sound(Snd::Burst, t), effect(Fx::White, x, y, t), effect(Fx::Shake, x, y, t);
    auto all = seen();
    auto everyone = [&] {
        hp = maxHp, pop(x, y, "まんたん", 2, t);
        for (size_t i = 0; i < party.size(); ++i)
            if (active(i)) party[i].hp = allyMax(party[i]), effect(Fx::Heart, party[i].x, party[i].y, t + 4);
    };
    switch (c) {
        case 0:
            for (int b = y - 6; b <= y + 6; ++b)
                for (int a = x - 7; a <= x + 7; ++a)
                    if (visible(a, b) && open(a, b)) effect(Fx::Fire, a, b, t + (std::abs(a - x) + std::abs(b - y)) * 2);
            for (Foe* f : all) hurtFoe(*f, p * 5 / 2, t + 12);
            break;
        case 1: {
            const int d = aim();
            face = d;
            for (int i = 1; i <= 16; ++i)
                for (int w = -1; w <= 1; ++w) {
                    const int a = x + DX[d] * i + DY[d] * w, b = y + DY[d] * i + DX[d] * w;
                    if (!in(a, b) || at(a, b) == Wall) continue;
                    if (at(a, b) == Shelf) tile[id(a, b)] = Floor;  // たなごと ふきとばす
                    effect(Fx::Blast, a, b, t + i * 2);
                    if (Foe* f = foeAt(a, b)) {
                        hurtFoe(*f, p * 7 / 2, t + i * 2);
                        if (f->hp > 0) daze(*f, Dizzy, 4);
                    }
                }
            break;
        }
        case 2:
            everyone();
            for (Foe* f : all) daze(*f, Sleep, 20);
            break;
        case 3: giant = 13; break;
        case 4:
            for (auto& f : foes)
                if (f.hp > 0) hurtFoe(f, p, t + 6), f.hp > 0 ? daze(f, Dizzy, 14) : void();
            break;
        case 5:
            for (Foe* f : all) daze(*f, Dance, 14);
            hidden = 15;
            break;
        case 6: {
            for (auto& d : drops) d.x = x, d.y = y;
            scoop();
            coins += 60, sound(Snd::Coin, t + 10), pop(x, y, "ごっそり!", 3, t);
            break;
        }
        case 7:
            everyone();
            sleepy = 0;
            // じぶんたちまで ためると いつまでも つづけられるので、もう ひとりだけ
            for (auto& a : party)
                if (a.kind != Shrimp && a.kind != Mochi) a.charge = talents[a.kind].turns;
            break;
        case 8:
            for (int i = 0; i < 12; ++i) {
                std::vector<Foe*> v;
                for (Foe* f : all)
                    if (f->hp > 0) v.push_back(f);
                if (v.empty()) break;
                Foe& f = *v[static_cast<size_t>(rng(static_cast<int>(v.size())))];
                hurtFoe(f, p * 3 / 4, t + i * 5), effect(Fx::Blast, f.x, f.y, t + i * 5), sound(Snd::Hit, t + i * 5);
            }
            break;
        case 9:
            if (!all.empty()) {
                const int cx = all[0]->x, cy = all[0]->y;
                for (int b = cy - 2; b <= cy + 2; ++b)
                    for (int a = cx - 2; a <= cx + 2; ++a) {
                        if (open(a, b)) effect(Fx::Fire, a, b, t + (std::abs(a - cx) + std::abs(b - cy)) * 3);
                        if (Foe* f = foeAt(a, b)) hurtFoe(*f, p * 3, t + 8);
                    }
            }
            break;
    }
    clock += 40;
    finish();
    return true;
}

}  // namespace uri::depart
