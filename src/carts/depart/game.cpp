#include "game.h"

#include <algorithm>
#include <cmath>
#include <sstream>
#include <cstdlib>

namespace uri::depart {

// ---------------------------------------------------------------- こまごま
std::string Game::label(const Item& it) {
    std::string s = stuff[it.kind].name;
    if (it.plus > 0 && it.kind != Coin) s += "+" + std::to_string(it.plus);
    return s;
}
void Game::say(std::string s) {
    log.push_back(std::move(s));
    if (log.size() > 40) log.erase(log.begin());
}
void Game::pop(int px, int py, std::string t, int tone, int at) {
    Fx f;
    f.type = Fx::Pop, f.x = px, f.y = py, f.text = std::move(t), f.tone = tone, f.at = at;
    fx.push_back(f);
}
void Game::effect(Fx::Type t, int px, int py, int at) {
    Fx f;
    f.type = t, f.x = px, f.y = py, f.at = at;
    fx.push_back(f);
}
bool Game::visible(int px, int py) const {
    if (!in(px, py)) return false;
    if (std::abs(px - x) <= 1 && std::abs(py - y) <= 1) return true;
    const int r = roomAt(x, y);
    if (r == kHall) return false;
    if (event == Blackout && std::abs(px - x) + std::abs(py - y) > 3) return false;  // ていでん: てもとしか みえない
    const Room& q = rooms[static_cast<size_t>(r)];
    return px >= q.x - 1 && py >= q.y - 1 && px <= q.x + q.w && py <= q.y + q.h;
}
Foe* Game::foeAt(int px, int py) {
    for (auto& f : foes)
        if (f.hp > 0 && f.x == px && f.y == py) return &f;
    for (auto& f : born_)
        if (f.x == px && f.y == py) return &f;
    return nullptr;
}
const Drop* Game::dropAt(int px, int py) const {
    for (auto& d : drops)
        if (d.x == px && d.y == py) return &d;
    return nullptr;
}
const Foe* Game::boss() const {
    for (auto& f : foes)
        if (huge(f.kind) && !copy(f)) return &f;
    return nullptr;
}
bool Game::threatened() const {
    if (!danger.empty()) return true;
    for (auto& f : foes)
        if (f.hp > 0 && visible(f.x, f.y) && !(f.kind == Jack && !f.state) && f.how != Sleep) return true;
    return false;
}
int Game::attack() const {
    int a = 4 + level + might + gift(Trait::Might) * 3;
    if (hand >= 0) a += stuff[bag[static_cast<size_t>(hand)].kind].power + bag[static_cast<size_t>(hand)].plus;
    return giant ? a * 3 : a;
}
int Game::defense() const {
    return gift(Trait::Armor) * 2 + (body < 0 ? 0 : stuff[bag[static_cast<size_t>(body)].kind].power + bag[static_cast<size_t>(body)].plus);
}
bool Game::free(int px, int py) { return open(px, py) && !(px == x && py == y) && !foeAt(px, py) && !allyAt(px, py); }

// ---------------------------------------------------------------- フロアを つくる
bool Game::carve() {
    tile.fill(Wall);
    room.fill(kHall);
    known.fill(0);
    rooms.clear();
    const int cols = floor <= 6 ? 2 : 3, rows = 3;
    const int cw = kMap / cols, ch = kMap / rows;
    struct Node { int x, y; };
    std::vector<Node> node(static_cast<size_t>(cols * rows));
    std::vector<int> owner(static_cast<size_t>(cols * rows), -1);
    for (int i = 0; i < cols * rows; ++i) {
        const int cx = i % cols * cw, cy = i / cols * ch;
        auto& n = node[static_cast<size_t>(i)];
        if (rng.pct(84)) {
            Room r;
            r.w = 5 + rng(std::min(cw - 8, 6)), r.h = 5 + rng(ch - 8);
            r.x = cx + 2 + rng(cw - r.w - 3), r.y = cy + 2 + rng(ch - r.h - 3);
            for (int b = r.y; b < r.y + r.h; ++b)
                for (int a = r.x; a < r.x + r.w; ++a) {
                    tile[id(a, b)] = Floor;
                    room[id(a, b)] = static_cast<uint8_t>(rooms.size());
                }
            owner[static_cast<size_t>(i)] = static_cast<int>(rooms.size());
            rooms.push_back(r);
            n = {r.x + 1 + rng(r.w - 2), r.y + 1 + rng(r.h - 2)};
        } else {
            n = {cx + 3 + rng(cw - 6), cy + 3 + rng(ch - 6)};
            tile[id(n.x, n.y)] = Floor;
        }
    }
    if (rooms.size() < 4) return false;
    // となりの くかくと つなぐ (まず ぜんぶ つながる ように、そのあと よぶんな みちを すこし)
    auto dig = [&](int px, int py) {
        if (at(px, py) == Wall) tile[id(px, py)] = Floor;
    };
    auto join = [&](int a, int b) {
        Node p = node[static_cast<size_t>(a)], q = node[static_cast<size_t>(b)];
        const bool side = b == a + 1;
        const int mid = side ? b % cols * cw : b / cols * ch;
        if (side) {
            for (int i = p.x; i <= mid; ++i) dig(i, p.y);
            for (int i = std::min(p.y, q.y); i <= std::max(p.y, q.y); ++i) dig(mid, i);
            for (int i = mid; i <= q.x; ++i) dig(i, q.y);
        } else {
            for (int i = p.y; i <= mid; ++i) dig(p.x, i);
            for (int i = std::min(p.x, q.x); i <= std::max(p.x, q.x); ++i) dig(i, mid);
            for (int i = mid; i <= q.y; ++i) dig(q.x, i);
        }
    };
    std::vector<std::pair<int, int>> edges;
    for (int i = 0; i < cols * rows; ++i) {
        if (i % cols < cols - 1) edges.push_back({i, i + 1});
        if (i / cols < rows - 1) edges.push_back({i, i + cols});
    }
    for (size_t i = edges.size() - 1; i > 0; --i) std::swap(edges[i], edges[static_cast<size_t>(rng(static_cast<int>(i) + 1))]);
    std::vector<int> group(static_cast<size_t>(cols * rows));
    for (size_t i = 0; i < group.size(); ++i) group[i] = static_cast<int>(i);
    for (auto& e : edges) {
        const int a = group[static_cast<size_t>(e.first)], b = group[static_cast<size_t>(e.second)];
        if (a != b)
            for (auto& g : group) g = g == b ? a : g;
        else if (!rng.pct(35)) continue;
        join(e.first, e.second);
    }
    return true;
}

// たなと しかけ。へやの はしの 1マスは あけておくので、みちは ふさがらない
void Game::furnish() {
    const int zone = (floor - 1) / 2;
    std::vector<std::pair<int, int>> booths;
    // ばいてんと セールの へやには なにも おかない
    auto plain = [&](size_t k) { return static_cast<int>(k) == saleRoom || (shopX >= 0 && static_cast<int>(k) == roomAt(shopX, shopY)); };
    for (size_t k = 0; k < rooms.size(); ++k) {
        const Room& r = rooms[k];
        if (plain(k)) continue;
        const int iw = r.w - 2, ih = r.h - 2;
        const bool staff = r.corner == StaffRoom;
        const int style = staff ? 9 : zone == 4 ? 4 + rng(5) : rng(10);
        auto set = [&](int a, int b, Tile t) {
            if (a > r.x && b > r.y && a < r.x + r.w - 1 && b < r.y + r.h - 1 && at(a, b) == Floor) tile[id(a, b)] = t;
        };
        const int gim = zone;
        if (style < 4) {  // しかけの へや
            if (gim == 0) {
                for (int b = 1; b <= ih; ++b)
                    for (int a = 1; a <= iw; ++a)
                        if (!rng.pct(22)) set(r.x + a, r.y + b, Wet);
            } else if (gim == 1) {
                const bool flat = iw >= ih;
                for (int i = 1; i <= (flat ? ih : iw); i += 2) {
                    const Tile t = flat ? (rng.pct(50) ? BeltL : BeltR) : (rng.pct(50) ? BeltU : BeltD);
                    for (int j = 1; j <= (flat ? iw : ih); ++j) set(r.x + (flat ? j : i), r.y + (flat ? i : j), t);
                }
            } else if (gim == 2) {
                booths.push_back({r.x + r.w / 2, r.y + r.h / 2});
            } else {
                for (int b = 1; b <= ih; ++b)
                    for (int a = 1; a <= iw; ++a)
                        if ((a + b) % 2 && !rng.pct(15)) set(r.x + a, r.y + b, Shock);
            }
        } else if (style < 8) {  // しょうひんだなの れつ
            const bool flat = rng.pct(60) || ih < 3;
            const int gap = 1 + rng(flat ? iw : ih);
            for (int i = 1; i <= (flat ? ih : iw); i += 2)
                for (int j = 1; j <= (flat ? iw : ih); ++j)
                    if (j != gap || iw < 4) set(r.x + (flat ? j : i), r.y + (flat ? i : j), Shelf);
        } else if (staff) {  // ロッカーが かべぎわに
            for (int a = 1; a <= iw; a += 2) set(r.x + a, r.y + 1, Shelf);
        } else if (style == 8) {
            for (int b = 1; b <= ih; b += 2)
                for (int a = 1; a <= iw; a += 2) set(r.x + a, r.y + b, Shelf);
        }
    }
    if (zone == 2 && booths.size() < 2)  // しちゃくしつは 2つ そろって はじめて つかえる
        for (size_t k = 0; k < rooms.size() && booths.size() < 2; ++k) {
            const Room& r = rooms[k];
            const std::pair<int, int> p{r.x + r.w / 2, r.y + r.h / 2};
            if (!plain(k) && (booths.empty() || booths[0] != p)) booths.push_back(p);
        }
    if (booths.size() >= 2)
        for (size_t i = 0; i < 2; ++i) tile[id(booths[i].first, booths[i].second)] = Fit;
}

bool Game::randomSpot(int& px, int& py, int avoidRoom) {
    for (int t = 0; t < 400; ++t) {
        const int k = rng(static_cast<int>(rooms.size()));
        if (k == avoidRoom) continue;
        const Room& r = rooms[static_cast<size_t>(k)];
        px = r.x + rng(r.w), py = r.y + rng(r.h);
        if (at(px, py) == Floor && free(px, py) && !dropAt(px, py)) return true;
    }
    return false;
}
// その コーナーの しなもの
Item Game::goodsOf(int corner) {
    Item it{corners[corner].goods[rng(3)], 0};
    if (stuff[it.kind].cls >= Hand && rng.pct(25)) it.plus = 1 + rng(2);
    return it;
}
// この かいで うっている もの
Item Game::randomItem() {
    if (floor >= kRoof || rng.pct(15)) return goodsOf(StaffRoom);
    return goodsOf(layout[floor][rng(3)]);
}
Item Game::randomLoot() {
    if (rng.pct(28)) return {Coin, 15 + rng(12) + floor * 6};
    return randomItem();
}
int Game::randomBreed() {
    if (floor >= kRoof) return rng(Bear + 1);  // おおどけいが よぶのは みんなの ざんぞう
    return corners[layout[floor][rng(3)]].foe;
}
// へやに いるのは だいたい その コーナーの こ
int Game::resident(int r) {
    const int c = r == kHall ? -1 : rooms[static_cast<size_t>(r)].corner;
    return c < 0 || c == StaffRoom || rng.pct(15) ? randomBreed() : corners[c].foe;
}
void Game::spawn(int kind, int px, int py, bool asleep) {
    Foe f;
    f.kind = kind, f.x = f.ox = px, f.y = f.oy = py;
    if (kind < Guard) f.shiny = rng.pct((3 + std::max(0, luck - 1) * 3 + (dark ? 7 : 0)) * (perks[Lucky] ? 3 : 1));
    f.hp = foeMaxHp(f);
    if (asleep) f.how = Sleep, f.stun = 999;
    foes.push_back(f);
}

void Game::arena() {
    tile.fill(Wall);
    room.fill(kHall);
    rooms = {{11, 9, 13, 14}};
    const Room r = rooms[0];
    for (int b = r.y; b < r.y + r.h; ++b)
        for (int a = r.x; a < r.x + r.w; ++a) tile[id(a, b)] = Floor, room[id(a, b)] = 0;
    for (int a : {3, 9})
        for (int b : {4, 9}) tile[id(r.x + a, r.y + b)] = Shelf;
    x = r.x + 6, y = r.y + 12;
    spawn(Boss, r.x + 6, r.y + 4, false);
    foes.back().alert = 1;
    drops.push_back({x - 2, y, {Morning, 0}});
    drops.push_back({x + 2, y, {Strobe, 0}});
    drops.push_back({x, y + 1, {BigPan, 0}});
}

void Game::enterFloor(int f) {
    floor = f, floorTurns = 0, held = 0, hidden = 0, giant = 0, gutsUsed = 0;
    waiting.clear();
    for (auto& a : party) a.x = a.y = -1;
    foes.clear(), born_.clear(), drops.clear(), danger.clear(), stock.clear(), fx.clear();
    shopX = shopY = saleRoom = -1;
    event = Calm, kid = 0, kidX = kidY = -1, found = 0, lair = beaten = 0;
    known.fill(0);
    rng.s = static_cast<uint32_t>(seed) * 2654435761u + static_cast<uint32_t>(floor) * 2246822519u;
    if (!rng.s) rng.s = 1;
    for (int i = 0; i < 8; ++i) rng.next();
    if (floor == kRoof) {
        arena();
    } else {
        for (;;) {
            shopX = shopY = saleRoom = -1;
            if (!carve()) continue;
            const int start = rng(static_cast<int>(rooms.size()));
            const bool shop = floor % 3 == 0;
            int shopRoom = -1;
            if (shop) {
                do shopRoom = rng(static_cast<int>(rooms.size()));
                while (shopRoom == start);
                const Room& r = rooms[static_cast<size_t>(shopRoom)];
                shopX = r.x + r.w / 2, shopY = r.y + r.h / 2;
            } else if (floor > 1 && rng.pct(30)) {
                do saleRoom = rng(static_cast<int>(rooms.size()));
                while (saleRoom == start);
            }
            // コーナーの わりふり。きゅうけいしつは はじまりでも ばいてんでも ない へや
            int staff = -1;
            {
                std::vector<int> order;
                for (int i = 0; i < static_cast<int>(rooms.size()); ++i) order.push_back(i);
                for (size_t i = order.size() - 1; i > 0; --i) std::swap(order[i], order[static_cast<size_t>(rng(static_cast<int>(i) + 1))]);
                int n = rng(3);
                for (int k : order) {
                    if (staff < 0 && k != start && k != shopRoom && k != saleRoom) staff = k, rooms[static_cast<size_t>(k)].corner = StaffRoom;
                    else if (k != shopRoom) rooms[static_cast<size_t>(k)].corner = layout[floor][n++ % 3];
                }
            }
            furnish();
            const Room& s = rooms[static_cast<size_t>(start)];
            x = s.x + rng(s.w), y = s.y;
            // かいだんは さいしょの へやから とおい ところ
            int bx = -1, by = -1, far = -1;
            for (int i = 0; i < 12; ++i) {
                int a, b;
                if (!randomSpot(a, b, start) || roomAt(a, b) == shopRoom) continue;
                const int d = std::abs(a - x) + std::abs(b - y);
                if (d > far) far = d, bx = a, by = b;
            }
            if (bx < 0) continue;
            tile[id(bx, by)] = Stairs;
            // しかけを ふまなくても ぜんぶの ゆかに いけるか たしかめる
            std::vector<int> q{static_cast<int>(id(x, y))};
            std::array<uint8_t, kMap * kMap> seen{};
            seen[id(x, y)] = 1;
            for (size_t i = 0; i < q.size(); ++i)
                for (int d = 0; d < 4; ++d) {
                    const int a = q[i] % kMap + DX[d], b = q[i] / kMap + DY[d];
                    if (!open(a, b) || seen[id(a, b)] || (at(a, b) != Floor && at(a, b) != Stairs)) continue;
                    seen[id(a, b)] = 1;
                    q.push_back(static_cast<int>(id(a, b)));
                }
            if (!seen[id(bx, by)]) continue;
            // みずたまりの なかの はなれこじまは すべって とおりすぎて しまうので みずに する。
            // (でんきの ゆかや うごくほどうは ふめば わたれるので そのまま)
            for (int i = 0; i < kMap * kMap; ++i) {
                const int a = i % kMap, b = i / kMap;
                if (at(a, b) != Floor || seen[static_cast<size_t>(i)] || (a == shopX && b == shopY)) continue;
                for (int d = 0; d < 4; ++d)
                    if (at(a + DX[d], b + DY[d]) == Wet) tile[static_cast<size_t>(i)] = Wet;
            }
            int a, b;
            auto inside = [&](size_t k) {
                const Room& q = rooms[k];
                for (int i = 0; i < 40; ++i) {
                    a = q.x + rng(q.w), b = q.y + rng(q.h);
                    if (at(a, b) == Floor && free(a, b) && !dropAt(a, b)) return true;
                }
                return false;
            };
            // どうぐは コーナーの しなもの。たべものは どの かいでも きゅうけいしつに ある
            for (size_t k = 0; k < rooms.size(); ++k) {
                const int c = rooms[k].corner;
                if (c == StaffRoom) {
                    for (Item it : {Item{Anpan, 0}, Item{Coffee, 0}, rng.pct(50) ? Item{Battery, 0} : goodsOf(StaffRoom)})
                        if (inside(k)) drops.push_back({a, b, it});
                } else if (c >= 0 && inside(k)) {
                    drops.push_back({a, b, goodsOf(c)});
                }
            }
            if (floor <= 2 && randomSpot(a, b, -1)) drops.push_back({a, b, randomItem()});
            for (int i = 0; i < 2 + rng(2); ++i)
                if (randomSpot(a, b, -1)) drops.push_back({a, b, {Coin, 12 + rng(14) + floor * 6}});
            for (int i = 0; i < 20; ++i)  // めいぶつ
                if (randomSpot(a, b, start) && roomAt(a, b) != shopRoom && roomAt(a, b) != staff && !(a == x && b == y)) {
                    tile[id(a, b)] = Spot;
                    break;
                }
            const int n = 5 + floor * 2 / 3 + rng(3);
            for (int i = 0; i < n; ++i)
                if (randomSpot(a, b, start) && roomAt(a, b) != shopRoom && roomAt(a, b) != staff) spawn(resident(roomAt(a, b)), a, b, rng.pct(45));
            if (zoneOf(floor) == 1)  // びっくりばこは おもちゃうりばに だけ いる
                for (int i = 0; i < 1 + rng(2); ++i)
                    if (randomSpot(a, b, start) && roomAt(a, b) != shopRoom && roomAt(a, b) != staff) {
                        spawn(Jack, a, b, false);
                        do foes.back().loot = randomItem();
                        while (foes.back().loot.kind == None);
                    }
            if (saleRoom >= 0) {  // タイムセール: どうぐも しょうひんも いっぱい
                const Room& r = rooms[static_cast<size_t>(saleRoom)];
                for (int i = 0; i < 40; ++i) {
                    a = r.x + rng(r.w), b = r.y + rng(r.h);
                    if (at(a, b) != Floor || !free(a, b) || dropAt(a, b)) continue;
                    if (i < 9) drops.push_back({a, b, rng.pct(25) ? randomLoot() : goodsOf(r.corner)});
                    else if (i < 15) spawn(resident(saleRoom), a, b, true);
                }
            }
            if (shop) {
                stock = {{rng.pct(50) ? Anpan : BigPan, 0}, {Coffee, 0}, {Tape, 0}};
                while (stock.size() < 6) {
                    Item it = randomItem();
                    if (rng.pct(35)) it = goodsOf(rng(StaffRoom));  // うりぼうは ほかの かいの ものも しいれてくる
                    if (it.kind != Anpan && it.kind != Coffee) stock.push_back(it);
                }
            }
            // わすれものと かんない ほうそうの できごと
            auto quiet = [&] {  // はじまり・ばいてん・きゅうけいしつ いがいの ゆか
                for (int i = 0; i < 60; ++i)
                    if (randomSpot(a, b, start) && roomAt(a, b) != shopRoom && roomAt(a, b) != staff && roomAt(a, b) != saleRoom && !dropAt(a, b) && seen[id(a, b)]) return true;
                return false;
            };
            if (!(lost >> (floor - 1) & 1) && quiet()) tile[id(a, b)] = Left;
            if (saleRoom >= 0) event = Sale;
            else if (floor > 1 && rng.pct(22)) event = Blackout;
            else if ((floor > 1 || saved) && rng.pct(35) && quiet()) event = Stray, kid = 1, kidX = a, kidY = b;
            if (event == Blackout) {  // くらい ぶん ねている こも おとしものも おおい
                for (auto& f : foes)
                    if (f.kind != Jack && rng.pct(60)) f.how = Sleep, f.stun = 999;
                for (int i = 0; i < 3; ++i)
                    if (quiet()) drops.push_back({a, b, i ? goodsOf(rooms[static_cast<size_t>(roomAt(a, b))].corner) : Item{Coin, 30 + floor * 10}});
            }
            break;
        }
    }
    ox = x, oy = y, face = 0, lunge = -1;
    if (floor == kRoof) face = 1;
    for (auto& a : party) {
        if (a.tired) a.tired = 0, a.hp = allyMax(a) / 2;
        a.hp = std::min(allyMax(a), a.hp + allyMax(a) / 2);
    }
    gather();
    look();
    say(std::string(floor == kRoof ? "R" : std::to_string(floor)) + "かい " + floorNames[floor] + " に ついた");
    if (gate()) say("エスカレーターの まえに おおきな けはいが ある…");
}

void Game::start(uint32_t runSeed, const Loadout& kit) {
    *this = Game{};
    seed = static_cast<int>(runSeed);
    rng.s = runSeed * 2654435761u + 99u;
    if (!rng.s) rng.s = 1;
    cart = kit.cart, luck = kit.luck, saved = static_cast<int>(kit.saved);
    maxHp += kit.hp, hp = maxHp;
    bag = {{kit.pan ? Pan : Umbrella, 0}, {Anpan, 0}, {Coffee, 0}};
    hand = 0;
    if (kit.food >= 1) bag.push_back({Anpan, 0});
    if (kit.food >= 2) bag.push_back({Morning, 0});
    if (kit.food >= 3) bag.push_back({Stirfry, 0});
    if (kit.tsugi) bag.push_back({goodsOf(rng(StaffRoom)).kind, 0});
    party = kit.guests;
    wishes = static_cast<int>(kit.wishes), lost = static_cast<int>(kit.lost);
    for (auto& a : party) a.guest = 1, a.hp = allyMax(a), a.charge = talents[a.kind].turns / 2;
    enterFloor(1);
    if (kit.perks) pending = kit.perks, rollOffer();
}

// ---------------------------------------------------------------- ターン
void Game::begin() {
    fx.clear();
    clock = 0;
    ox = x, oy = y, lunge = -1;
    for (auto& f : foes) f.ox = f.x, f.oy = f.y, f.lunge = -1;
    for (auto& a : party) a.ox = a.x, a.oy = a.y, a.lunge = -1;
    hold = 0, cutA = cutB = -1, flash_ = false;
}

void Game::measure() {
    dist_.fill(-1);
    std::vector<int> q{static_cast<int>(id(x, y))};
    dist_[id(x, y)] = 0;
    for (size_t i = 0; i < q.size(); ++i)
        for (int d = 0; d < 4; ++d) {
            const int a = q[i] % kMap + DX[d], b = q[i] / kMap + DY[d];
            if (!open(a, b) || dist_[id(a, b)] >= 0) continue;
            dist_[id(a, b)] = static_cast<int16_t>(dist_[static_cast<size_t>(q[i])] + 1);
            q.push_back(static_cast<int>(id(a, b)));
        }
}

void Game::finish() {
    if (phase == Phase::Won) return;
    // うごくほどう
    if (const Tile t = at(x, y); t >= BeltD && t <= BeltR) {
        const int d = t - BeltD;
        if (free(x + DX[d], y + DY[d])) x += DX[d], y += DY[d], arrive();
    }
    for (auto& f : foes)
        if (const Tile t = at(f.x, f.y); f.hp > 0 && f.kind != Jack && t >= BeltD && t <= BeltR) {
            const int d = t - BeltD;
            if (free(f.x + DX[d], f.y + DY[d])) f.x += DX[d], f.y += DY[d];
        }
    for (size_t i = 0; i < party.size(); ++i)
        if (active(i) && party[i].x >= 0)
            if (const Tile t = at(party[i].x, party[i].y); t >= BeltD && t <= BeltR && free(party[i].x + DX[t - BeltD], party[i].y + DY[t - BeltD]))
                party[i].x += DX[t - BeltD], party[i].y += DY[t - BeltD];
    if (x != ox || y != oy) clock = std::max(clock, 8);
    measure();
    friends();
    if (phase == Phase::Won) return;
    if (!flash_)
    for (size_t i = 0; i < foes.size() && phase == Phase::Play; ++i)
        if (foes[i].hp > 0) think(i);
    // おおどけいの はりが さした ゆか
    for (auto& d : danger)
        if (--d.fuse == 0) {
            effect(Fx::Blast, d.x, d.y, clock);
            if (d.x == x && d.y == y && phase == Phase::Play) hurtMe(d.power, lair ? breeds[Cake + nushiOn(floor)].name : "おおどけいの はり", clock + 3);
            else if (Ally* a = allyAt(d.x, d.y)) hurtAlly(*a, d.power / 2, clock + 3);
        }
    if (std::any_of(danger.begin(), danger.end(), [](auto& d) { return d.fuse <= 0; })) sound(Snd::Tock, clock), clock += 10;
    std::erase_if(danger, [](auto& d) { return d.fuse <= 0; });
    ++turns, ++floorTurns;
    // でんきの ゆか
    if (shockOn()) {
        bool any = false;
        if (at(x, y) == Shock && phase == Phase::Play) hurtMe(6 + floor, "でんきの ゆか", clock + 2, true), any = true;
        for (auto& f : foes)
            if (f.hp > 0 && at(f.x, f.y) == Shock) hurtFoe(f, 8 + floor, clock + 2), any = any || visible(f.x, f.y);
        if (any) sound(Snd::Zap, clock), clock += 8;
    }
    for (auto& f : foes)
        if (f.hp > 0 && f.stun > 0) {
            if (f.how == Dance) hurtFoe(f, 3, clock + 2);
            if (f.how != Sleep || f.stun < 900) --f.stun;
            if (f.stun <= 0) f.how = Awake, f.stun = 0;
        }
    std::erase_if(foes, [](auto& f) { return f.hp <= 0; });
    foes.insert(foes.end(), born_.begin(), born_.end());
    born_.clear();
    if (phase != Phase::Play) return;
    // ねむけと たいりょく
    if (held > 0) --held;
    if (giant > 0 && --giant == 0) say("ロボむしゃは もとの すがたに もどった");
    if (hidden > 0 && --hidden == 0) say("ふろしきが はらりと おちた");
    const int before = sleepy;
    sleepy = std::min(1000, sleepy + (gift(Trait::Awake) ? 1 : 2) +
                                (body >= 0 && bag[static_cast<size_t>(body)].kind == Jacket && turns % 4 == 0 ? 1 : 0));
    if (before < 700 && sleepy >= 700) say("ふわぁ… ねむく なってきた");
    if (before < 900 && sleepy >= 900) say("まぶたが おもい… なにか のまないと");
    if (sleepy >= 1000) {
        if (before < 1000) say("ねむくて たっているのも やっとだ!");
        if (turns % 2 == 0) hurtMe(1, "ねむけ", clock, true);
    } else {
        regen += maxHp * (1 + gift(Trait::Heal));
        while (regen >= 380) regen -= 380, hp = std::min(maxHp, hp + 1);
    }
    if (phase != Phase::Play) return;
    // あたらしい しょうひんが やってくる
    if (floor < kRoof && !lair) {
        int a, b;
        if (floorTurns % 45 == 0 && foes.size() < static_cast<size_t>(8 + floor / 2) && randomSpot(a, b, roomAt(x, y)) && !visible(a, b))
            spawn(randomBreed(), a, b, false);
        if (floorTurns == 420) say("コツ… コツ… だれかの あしおとが する"), sound(Snd::Alarm, clock);
        if (floorTurns == 500) {
            for (int i = 0; i < 20; ++i)
                if (randomSpot(a, b, roomAt(x, y)) && !visible(a, b)) {
                    spawn(Guard, a, b, false);
                    foes.back().alert = 1;
                    say("よまわりさんが きた! かいだんへ いそげ!");
                    sound(Snd::Alarm, clock);
                    break;
                }
        }
    }
    look();
    clock = std::max(clock, 1);
}

void Game::look() {
    for (int b = 0; b < kMap; ++b)
        for (int a = 0; a < kMap; ++a)
            if (visible(a, b)) known[id(a, b)] = 1;
    for (auto& f : foes)
        if (visible(f.x, f.y) && !(f.kind == Jack && !f.state)) bookFoes |= 1u << f.kind;
}
// all = つくりを ぜんぶ / そうでなければ どうぐの ある ところだけ
void Game::survey(bool all) {
    for (int b = 0; b < kMap; ++b)
        for (int a = 0; a < kMap; ++a) {
            if (all) {
                bool edge = false;
                for (int d = 0; d < 4; ++d) edge = edge || open(a + DX[d], b + DY[d]);
                if (open(a, b) || edge) known[id(a, b)] = 1;
            } else if (dropAt(a, b)) known[id(a, b)] = 1;
        }
}

// ---------------------------------------------------------------- たたかい
void Game::daze(Foe& f, int how, int n) {
    if (huge(f.kind)) n = std::max(1, n / 3), how = Dizzy;
    if (f.kind == Guard) n = (n + 1) / 2;
    f.how = how, f.stun = n;
    f.state = f.kind == Jack ? 1 : 0;
}
void Game::split(int px, int py, int hpEach) {
    for (int d = 0; d < 4; ++d) {
        const int a = px + DX[d], b = py + DY[d];
        if (!free(a, b)) continue;
        Foe f;
        f.kind = Mochi, f.x = a, f.y = b, f.ox = px, f.oy = py, f.hp = hpEach, f.alert = 1;
        born_.push_back(f);
        say("おもちが ちぎれて ふえた!");
        return;
    }
}
void Game::hurtFoe(Foe& f, int dmg, int at) {
    if (f.hp <= 0) return;
    if (f.kind == Jack && !f.state) f.state = 1, sound(Snd::Reveal, at);
    dmg = std::max(1, dmg);
    f.hp -= dmg, f.alert = 1;
    if (f.how == Sleep) f.how = Awake, f.stun = 0;
    const bool seen = visible(f.x, f.y);
    if (seen) pop(f.x, f.y, std::to_string(dmg), 0, at);
    if (f.hp > 0) return;
    f.hp = 0;
    ++kills;
    if (seen) effect(Fx::Poof, f.x, f.y, at + 4), sound(Snd::Kill, at + 4);
    if (f.kind == Boss) {
        phase = Phase::Won;
        danger.clear();
        effect(Fx::White, f.x, f.y, at + 6);
        say("おおどけいの はりが とまった…");
        return;
    }
    if (copy(f)) return say("かがみの なかの ドレスだった!");
    if (f.kind >= Cake) return calm(f, at);
    if (seen) say(std::string(breeds[f.kind].name) + "の ざんぞうは ほっと きえた");
    gain(breeds[f.kind].exp * (f.shiny ? 2 : 1));
    befriend(f, at);
    if (perks[Sweet]) hp = std::min(maxHp, hp + 2 + maxHp / 25);
    if (perks[Chain] && seen) {
        sound(Snd::Boom, at + 4);
        for (int b = f.y - 1; b <= f.y + 1; ++b)
            for (int a = f.x - 1; a <= f.x + 1; ++a) {
                if (open(a, b)) effect(Fx::Fire, a, b, at + 5);
                if (Foe* o = foeAt(a, b); o && !(o->kind == Jack && !o->state)) hurtFoe(*o, 8 + level * 2, at + 7);
            }
    }
    Item drop = f.loot;
    if (drop.kind == None && rng.pct(14)) drop = randomLoot();
    if (drop.kind != None && floor < kRoof) {
        for (int i = 0; i < 9; ++i) {
            const int a = f.x + (i % 3 == 0 ? 0 : i % 3 == 1 ? 1 : -1), b = f.y + (i / 3 == 0 ? 0 : i / 3 == 1 ? 1 : -1);
            if (open(a, b) && !dropAt(a, b) && this->at(a, b) != Stairs) {
                drops.push_back({a, b, drop});
                break;
            }
        }
    }
}
void Game::strike(Foe& f) {
    lunge = face;
    sound(Snd::Swing, 0);
    if (f.kind == Jack && !f.state) {
        f.state = 1;
        bookFoes |= 1u << Jack;
        say("どうぐじゃない! びっくりばこだ!");
        sound(Snd::Reveal, 4);
        clock = 12;
        return;
    }
    const bool nap = f.stun > 0;
    if (!nap && rng.pct(4)) {
        pop(f.x, f.y, "ミス", 4, 5), sound(Snd::Miss, 5);
        clock = 12;
        return;
    }
    const int weapon = hand >= 0 ? bag[static_cast<size_t>(hand)].kind : None;
    int dmg = attack() * (88 + rng(25)) / 100;
    if (nap) dmg = perks[Sneak] ? dmg * 4 : dmg * 3 / 2;
    if (weapon == HotPan && edible(f.kind)) dmg *= 2;
    dmg = std::max(1, dmg - breeds[f.kind].def);
    const int fx0 = f.x, fy0 = f.y;
    sound(Snd::Hit, 5);
    hurtFoe(f, dmg, 5);
    clock = 12;
    if (perks[Twin] && f.hp > 0) hurtFoe(f, dmg * 7 / 10, 12), sound(Snd::Hit, 12), clock = 18;
    if (giant) {  // きょだい: まわりも まとめて
        effect(Fx::Shake, x, y, 5);
        for (int d = 0; d < 4; ++d)
            if (Foe* o = foeAt(x + DX[d], y + DY[d]); o && o != &f) hurtFoe(*o, dmg / 2, 8);
    }
    if (perks[Flash] && f.hp <= 0) flash_ = true;
    if (f.hp > 0) {
        if (weapon == Thunder && rng.pct(34)) daze(f, Dizzy, 3), sound(Snd::Zap, 8), say("ビリビリ! " + std::string(breeds[f.kind].name) + "は しびれた");
        if (weapon == HomeRun && !huge(f.kind)) {
            int n = 0;
            while (n < 4 && free(f.x + DX[face], f.y + DY[face])) f.x += DX[face], f.y += DY[face], ++n;
            if (n < 4) hurtFoe(f, 6, 12);
        }
        if (f.kind == Mochi && f.hp >= 2) {
            const int half = f.hp / 2;
            f.hp -= half;
            split(fx0, fy0, half);
        }
    }
}
void Game::hurtMe(int dmg, const std::string& by, int at, bool pierce) {
    if (phase != Phase::Play) return;
    if (!pierce) {
        const int d = defense();
        dmg = std::max(1, dmg * 100 / (100 + d * 9) - d / 3);
        if (giant) dmg = std::max(1, dmg / 3);
        if (perks[Circle])
            for (int k = 0; k < 4; ++k)
                if (allyAt(x + DX[k], y + DY[k])) dmg = std::max(1, dmg * 8 / 10);
    }
    hp -= dmg;
    pop(x, y, std::to_string(dmg), 1, at);
    sound(Snd::Hurt, at);
    if (dmg * 4 >= maxHp) effect(Fx::Shake, x, y, at);
    if (hp <= 0 && perks[Guts] && !gutsUsed) {
        gutsUsed = 1, hp = maxHp / 2;
        pop(x, y, "まだ ねない!", 3, at + 8), sound(Snd::Level, at + 8);
        say("「まだ ねない!」 ぐっと おきあがった");
    }
    if (hp <= 0) {
        hp = 0;
        phase = Phase::Dead;
        cause = by;
        say("めのまえが まっくらに なった…");
    }
}
void Game::bite(Foe& f, int dmg) {
    if (phase != Phase::Play) return;
    f.lunge = f.dir, f.lungeAt = clock;
    const std::string name = breeds[f.kind].name;
    hurtMe(dmg * (88 + rng(25)) / 100, name, clock + 4);
    clock += 10;
    if (phase != Phase::Play) return;
    if (body >= 0 && bag[static_cast<size_t>(body)].kind == Volt) hurtFoe(f, 4, clock), sound(Snd::Zap, clock);
}
void Game::heal(int n) {
    n = std::min(n, maxHp - hp);
    hp += n;
    pop(x, y, "+" + std::to_string(n), 2, 0);
}
void Game::rollOffer() {
    int bag2[PerkCount], n = 0;
    for (int i = 0; i < PerkCount; ++i)
        if (!perks[i]) bag2[n++] = i;
    if (n < 3) {
        pending = 0;
        return;
    }
    for (int i = 0; i < 3; ++i) {
        const int j = i + rng(n - i);
        std::swap(bag2[i], bag2[j]);
        offer[i] = bag2[i];
    }
}
void Game::gain(int n) {
    exp += n;
    while (exp >= expNext()) {
        exp -= expNext();
        ++level;
        maxHp += 4, hp = std::min(maxHp, hp + 8);
        if (level % 2 && ++pending == 1) rollOffer();
        say("レベルが " + std::to_string(level + 1) + "に あがった!");
        pop(x, y, "レベルアップ", 3, clock + 8);
        sound(Snd::Level, clock + 8);
    }
}
void Game::choose(int i) {
    if (pending <= 0) return;
    const int p = offer[std::clamp(i, 0, 2)];
    ++perks[p];
    say(std::string("とくぎ「") + skills[p].name + "」を おぼえた");
    if (--pending) rollOffer();
}

// ---------------------------------------------------------------- しょうひんの うごき
bool Game::foeStep(Foe& f, int nx, int ny) {
    if (!free(nx, ny)) return false;
    f.x = nx, f.y = ny;
    return true;
}
void Game::chase(Foe& f, bool away) {
    int best = away ? -1 : 9999, pickD = -1;
    const int off = rng(4);
    for (int i = 0; i < 4; ++i) {
        const int d = (i + off) % 4, a = f.x + DX[d], b = f.y + DY[d];
        if (!free(a, b)) continue;
        const int v = dist_[id(a, b)];
        if (v < 0) continue;
        if (away ? v > best : v < best) best = v, pickD = d;
    }
    const int now = dist_[id(f.x, f.y)];
    if (pickD < 0 || (!away && now >= 0 && best > now)) return;
    f.dir = pickD;
    foeStep(f, f.x + DX[pickD], f.y + DY[pickD]);
}
void Game::wander(Foe& f) {
    if (rng.pct(30)) f.dir = rng(4);
    if (!foeStep(f, f.x + DX[f.dir], f.y + DY[f.dir])) f.dir = rng(4);
}
// たて・よこ いっちょくせんに みえるか
bool Game::line(const Foe& f, int range, int& dir, int& len) const {
    for (int d = 0; d < 4; ++d)
        for (int i = 1; i <= range; ++i) {
            const int a = f.x + DX[d] * i, b = f.y + DY[d] * i;
            if (a == x && b == y) {
                dir = d, len = i;
                return true;
            }
            if (!open(a, b)) break;
        }
    return false;
}
void Game::shove(int dir, int n, const char* by) {
    if (body >= 0 && bag[static_cast<size_t>(body)].kind == SuperBox) {
        say("スーパーダンボールは びくとも しない");
        return;
    }
    int moved = 0;
    while (moved < n && free(x + DX[dir], y + DY[dir])) x += DX[dir], y += DY[dir], ++moved;
    if (by && moved < n) hurtMe(5 + floor, by, clock + 6);
    clock = std::max(clock, 0) + 10;
    if (moved) arrive();
}

void Game::think(size_t i) {
    Foe& f = foes[i];
    if (f.stun > 0) {
        // ねている しょうひんは ちかづくと ときどき おきる
        if (f.how == Sleep && f.stun >= 900 && !hidden) {
            const int d = std::abs(f.x - x) + std::abs(f.y - y);
            const bool sale = saleRoom >= 0 && roomAt(f.x, f.y) == saleRoom && roomAt(x, y) == saleRoom;
            if (sale || (d <= 5 && roomAt(f.x, f.y) == roomAt(x, y) && rng.pct(18))) f.stun = 0, f.how = Awake, f.alert = 1;
        }
        return;
    }
    if (f.kind == Boss) return bossThink(f);
    if (f.kind >= Cake) return nushiThink(f), mercy();
    const int d = dist_[id(f.x, f.y)];
    const bool sees = !hidden && d >= 0 && (visible(f.x, f.y) || d <= 4);
    if (hidden) f.alert = 0, f.state = f.kind == Jack ? f.state : 0;
    else if (sees) f.alert = 1;
    else if (d > 14 && f.kind != Guard) f.alert = 0;
    const int atk = foeAtk(f);
    int dir = 0, len = 0;
    const bool aligned = f.alert && line(f, 6, dir, len);
    const bool next = aligned && len == 1;
    if (f.kind == Jack && !f.state) return;  // どうぐの ふり
    if (!f.alert) {
        if (f.kind != Jack && f.kind != Mannequin && f.kind != Tv) wander(f);
        return;
    }
    if (aligned) f.dir = dir;
    switch (f.kind) {
        case Melon:
            if (f.state == 1) {  // ころがる!
                f.state = 0;
                bool hit = false;
                int n = 0;
                // ためた ときの むき (loot.plus に おぼえておく)
                const int go = f.loot.plus;
                while (n < 6) {
                    const int a = f.x + DX[go], b = f.y + DY[go];
                    if (a == x && b == y) { hit = true; break; }
                    if (!foeStep(f, a, b)) break;
                    ++n;
                }
                f.dir = go;
                f.loot.plus = 0;
                sound(Snd::Wind, clock);
                if (hit) bite(f, atk * 3 / 2);
                else if (n < 6) f.how = Dizzy, f.stun = 3;
                return;
            }
            if (aligned && len >= 2) {
                f.state = 1, f.loot.plus = dir;
                pop(f.x, f.y, "!", 3, clock);
                return;
            }
            break;
        case Robot:
            f.state ^= 1;
            if (f.state) return;
            break;
        case Mannequin: {
            // しゅじんこうが むいている がわに いる あいだは とまる
            const int vx = f.x - x, vy = f.y - y;
            const int along = vx * DX[face] + vy * DY[face], side = std::abs(vx * DY[face]) + std::abs(vy * DX[face]);
            if (visible(f.x, f.y) && along > 0 && side <= along) return;
            break;
        }
        case Hanger:
            if (f.loot.kind != None) {
                chase(f, true);
                return;
            }
            if (next && phase == Phase::Play) {
                std::vector<int> loose;
                for (size_t k = 0; k < bag.size(); ++k)
                    if (static_cast<int>(k) != hand && static_cast<int>(k) != body) loose.push_back(static_cast<int>(k));
                if (!loose.empty() && rng.pct(55)) {
                    const int k = loose[static_cast<size_t>(rng(static_cast<int>(loose.size())))];
                    f.loot = bag[static_cast<size_t>(k)];
                    takeAway(k);
                    say("ハンガーに " + label(f.loot) + "を とられた!");
                    f.lunge = dir, f.lungeAt = clock;
                    sound(Snd::Wind, clock);
                    clock += 8;
                    int a, b;
                    if (randomSpot(a, b, roomAt(x, y))) {
                        effect(Fx::Poof, f.x, f.y, clock);
                        f.x = f.ox = a, f.y = f.oy = b, f.lunge = -1;
                    }
                    return;
                }
            }
            break;
        case Heel:
            if (next || beside(f)) break;
            chase(f);
            if (line(f, 1, dir, len)) {
                f.dir = dir;
                return bite(f, atk);
            }
            chase(f);
            return;
        case Vacuum:
            if (aligned && len >= 2 && len <= 5 && rng.pct(70)) {
                say("ゴォーッ! すいこまれる!");
                sound(Snd::Wind, clock);
                f.lunge = dir ^ 1, f.lungeAt = clock;
                shove(dir ^ 1, len - 1, nullptr);
                return;
            }
            break;
        case Fan:
            if (aligned && len <= 4 && rng.pct(60)) {
                say("ビュオーッ! ふきとばされた!");
                sound(Snd::Wind, clock);
                f.lunge = dir, f.lungeAt = clock;
                shove(dir, 4, "せんぷうき");
                return;
            }
            break;
        case Tv:
            if (aligned && len <= 5) {
                if (len > 1) {
                    Fx s;
                    s.type = Fx::Shot, s.x = f.x, s.y = f.y, s.x2 = x, s.y2 = y, s.at = clock, s.tone = -1;
                    fx.push_back(s);
                    sound(Snd::Zap, clock);
                    clock += 6;
                }
                sleepy = std::min(1000, sleepy + 40);
                bite(f, atk);
                f.lunge = -1;
                return;
            }
            break;
        default: break;
    }
    if ((!next || rng.pct(45)) && biteAlly(f, atk)) return;
    if (next) {
        f.dir = dir;
        bite(f, atk);
        if (f.kind == Bear && !held && rng.pct(45) && phase == Phase::Play) held = 3, say("だっこグマが だきついた! うごけない");
        return;
    }
    if (f.kind != Jack) chase(f);
}

// おおどけい: はりの むき・きみの あしもとを よこくしてから うつ
void Game::bossThink(Foe& f) {
    const int maxB = foeMaxHp(f);
    const bool rage = f.hp * 2 < maxB;
    const int t = f.state++;
    const int power = foeAtk(f);
    auto mark = [&](int a, int b) {
        if (!open(a, b) || std::any_of(danger.begin(), danger.end(), [&](auto& q) { return q.x == a && q.y == b && q.fuse == 2; })) return;
        danger.push_back({a, b, 2, power});
    };
    static constexpr int RX[8] = {0, 1, 1, 1, 0, -1, -1, -1}, RY[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    auto hand2 = [&](int k, int n) {
        for (int i = 1; i <= n; ++i) mark(f.x + RX[k & 7] * i, f.y + RY[k & 7] * i);
    };
    int dir = 0, len = 0;
    const bool next = line(f, 1, dir, len);
    if (hidden) return;
    if (t % 14 == 6 && foes.size() + born_.size() < (rage ? 5u : 4u)) {
        static constexpr int team[] = {Shrimp, Melon, Bear, Heel, Robot};
        say("ボーン! ボーン! かねが なかまを よぶ");
        sound(Snd::Alarm, clock);
        for (int n = 0; n < (rage ? 2 : 1); ++n) {
            int a, b;
            if (!randomSpot(a, b, -1)) break;
            Foe g;
            g.kind = team[rng(rage ? 5 : 3)], g.x = g.ox = a, g.y = g.oy = b, g.hp = foeMaxHp(g), g.alert = 1;
            born_.push_back(g);
            effect(Fx::Poof, a, b, clock);
        }
        clock += 10;
        return;
    }
    const int beat = t % (rage ? 3 : 4);
    if (beat == 0) {
        sound(Snd::Tick, clock);
        clock += 4;
        const int kind = (t / (rage ? 3 : 4)) % 3;
        if (kind == 0) {
            for (int k = 0; k < 8; k += 2) hand2(k, 12);
            if (rage) for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) mark(f.x + a, f.y + b);
        } else if (kind == 1) {
            for (int k = 1; k < 8; k += 2) hand2(k, 12);
            if (rage) mark(x, y);
        } else {
            for (int b = -1; b <= 1; ++b)
                for (int a = -1; a <= 1; ++a) mark(x + a, y + b);
            if (rage) for (int k = 0; k < 8; k += 4) hand2(k, 12);
        }
        return;
    }
    if (beat == 1) return;  // よけるための 1ターン
    if ((!next || rng.pct(40)) && biteAlly(f, power)) return;
    if (next) {
        f.dir = dir;
        bite(f, power);
    } else {
        chase(f);
    }
}

// ---------------------------------------------------------------- しゅじんこうの うごき
void Game::warpMe() {
    int a, b;
    if (!randomSpot(a, b, roomAt(x, y))) return;
    effect(Fx::Poof, x, y, 0);
    x = ox = a, y = oy = b;
    held = 0;
    sound(Snd::Warp, 0);
    look();
}
void Game::pick() {
    for (size_t i = 0; i < drops.size(); ++i) {
        if (drops[i].x != x || drops[i].y != y) continue;
        const Item it = drops[i].item;
        if (it.kind == Coin) {
            const int n = it.plus * (2 + gift(Trait::Rich)) / 2;
            coins += n;
            say(std::to_string(n) + "コイン ひろった");
            sound(Snd::Coin, 5);
        } else if (static_cast<int>(bag.size()) < capacity()) {
            bag.push_back(it);
            say(label(it) + "を ひろった");
            sound(Snd::Pick, 5);
        } else {
            say("もちものが いっぱい。" + label(it) + "が ある");
            return;
        }
        drops.erase(drops.begin() + static_cast<long>(i));
        return;
    }
}
void Game::arrive() {
    pick();
    if (at(x, y) == Stairs) say("エスカレーターだ。A で うえの かいへ");
}
bool Game::move(int dir) {
    begin();
    atShop = false, found = 0;
    face = dir;
    const int nx = x + DX[dir], ny = y + DY[dir];
    if (nx == shopX && ny == shopY) {
        atShop = true;
        return false;
    }
    if (Foe* f = foeAt(nx, ny)) {
        strike(*f);
        finish();
        return true;
    }
    if (!open(nx, ny)) return false;
    if (held > 0) {
        say("ぎゅっと だかれて うごけない!");
        sound(Snd::Miss, 0);
        finish();
        return true;
    }
    const int before = roomAt(x, y);
    if (Ally* a = allyAt(nx, ny)) a->x = x, a->y = y;  // なかまとは いれかわる
    x = nx, y = ny;
    sound(Snd::Step, 0);
    if (at(x, y) == Wet) {
        while (at(x, y) == Wet && free(x + DX[dir], y + DY[dir])) x += DX[dir], y += DY[dir];
        sound(Snd::Wind, 0);
    } else if (at(x, y) == Fit) {
        for (int i = 0; i < kMap * kMap; ++i)
            if (tile[static_cast<size_t>(i)] == Fit && i != static_cast<int>(id(x, y))) {
                const int a = i % kMap, b = i / kMap;
                if (foeAt(a, b)) break;
                effect(Fx::Poof, x, y, 0);
                x = ox = a, y = oy = b;
                say("カーテンの むこうは べつの しちゃくしつ!");
                sound(Snd::Warp, 0);
                break;
            }
    }
    arrive();
    if (at(x, y) == Spot) enjoy();
    if (at(x, y) == Left) {
        tile[id(x, y)] = Floor, found = floor, lost |= 1 << (floor - 1);
        say("わすれものを みつけた: " + std::string(losts[floor - 1].name));
        sound(Snd::Level, 4);
    }
    if (kid == 1 && x == kidX && y == kidY) {
        kid = 2, say("まいごと てを つないだ。きゅうけいしつへ!");
        sound(Snd::Join, 4), effect(Fx::Heart, x, y, 4);
    }
    if (const int r = roomAt(x, y); kid == 2 && r != kHall && rooms[static_cast<size_t>(r)].corner == StaffRoom) {
        kid = 3, coins += 60 + floor * 15;
        say(strayMemos[rng(kStrayMemos)]);
        say("おれいに コイン " + std::to_string(60 + floor * 15) + "と げんきを もらった");
        sound(Snd::StarUp, 4), effect(Fx::White, x, y, 6);
        hp = maxHp, sleepy = std::max(0, sleepy - 200);
        for (size_t i = 0; i < party.size(); ++i)
            if (active(i)) party[i].hp = allyMax(party[i]), party[i].charge = talents[party[i].kind].turns;
    }
    if (saleRoom >= 0 && roomAt(x, y) == saleRoom && before != saleRoom) {
        bool napping = false;
        for (auto& f : foes) napping = napping || (f.how == Sleep && f.stun >= 900 && roomAt(f.x, f.y) == saleRoom);
        if (napping) say("ただいまより タイムセール! おいそぎください!"), sound(Snd::Alarm, 0);
    }
    clock = 8;
    finish();
    return true;
}
// うりばの めいぶつ
void Game::enjoy() {
    const int zone = zoneOf(floor);
    auto crew = [&](auto fn) {
        for (size_t i = 0; i < party.size(); ++i)
            if (active(i)) fn(party[i]);
    };
    if (zone == 1 && coins < 30) {
        say("ガチャガチャだ! 1かい 30コイン…");
        return;
    }
    tile[id(x, y)] = Floor;
    sound(Snd::Level, 4);
    if (zone == 0) {
        say("ししょく コーナー! みんなで ひとくち。おいしい!");
        heal(maxHp / 2), sleepy = std::max(0, sleepy - 250);
        crew([&](Ally& a) { a.hp = allyMax(a); if (a.x >= 0) effect(Fx::Heart, a.x, a.y, 4); });
    } else if (zone == 1) {
        static constexpr Kind prize[] = {Rocket, Cracker, Strobe, Search, Ninja, Rock, BigPan, Morning};
        const Item it{prize[rng(8)], 0};
        coins -= 30;
        say("ガチャガチャ… ポン! " + label(it) + "が でた!");
        sound(Snd::Craft, 0);
        if (static_cast<int>(bag.size()) < capacity()) bag.push_back(it);
        else drops.push_back({x, y, it});
    } else if (zone == 2) {
        say("おおきな かがみで みだしなみ チェック。こうげき +1!");
        ++might, maxHp += 3, hp += 3;
        pop(x, y, "キリッ", 3, 4);
    } else if (zone == 3) {
        say("じゅうでん コーナー! みんなの ちからが まんたん!");
        sound(Snd::Zap, 0);
        crew([&](Ally& a) { a.charge = talents[a.kind].turns; if (a.x >= 0) pop(a.x, a.y, "♪", 3, 4); });
    } else {
        say("ふるい しゃしん。わかい なおしやさんが とけいを まいて いる");
        gain(expNext() - exp);
    }
}
// いま その こ の おねがいが かなうか
bool Game::granted(int kind) const {
    const Cast& c = cast[kind];
    bool with = false;
    for (size_t i = 0; i < party.size(); ++i) with = with || (active(i) && party[i].kind == c.arg);
    switch (c.wish) {
        case Wish::Floor: return floor == c.arg;
        case Wish::With: return with;
        case Wish::Item: return std::any_of(bag.begin(), bag.end(), [&](const Item& i) { return i.kind == c.arg; });
        default: return false;
    }
}
bool Game::rest() {
    begin();
    finish();
    return true;
}
bool Game::climb(bool darkWay) {
    if (floor >= kRoof) return false;
    if (gate()) dark = darkWay;
    enterFloor(floor + 1);
    return true;
}
void Game::takeAway(int slot) {
    bag.erase(bag.begin() + slot);
    for (int* e : {&hand, &body}) {
        if (*e == slot) *e = -1;
        else if (*e > slot) --*e;
    }
}
bool Game::put(int slot) {
    if (dropAt(x, y) || at(x, y) != Floor) {
        say("ここには おけない");
        return false;
    }
    begin();
    say(label(bag[static_cast<size_t>(slot)]) + "を ゆかに おいた");
    drops.push_back({x, y, bag[static_cast<size_t>(slot)]});
    takeAway(slot);
    finish();
    return true;
}
void Game::blast(int cx, int cy, int dmg, int dazeN, int at) {
    sound(Snd::Boom, at);
    for (int b = cy - 1; b <= cy + 1; ++b)
        for (int a = cx - 1; a <= cx + 1; ++a) {
            if (open(a, b)) effect(Fx::Blast, a, b, at);
            if (Foe* f = foeAt(a, b)) {
                hurtFoe(*f, dmg, at + 3);
                if (f->hp > 0) daze(*f, Dizzy, dazeN);
            }
        }
}
bool Game::toss(int slot, int dir) {
    begin();
    face = dir, lunge = dir;
    const Item it = bag[static_cast<size_t>(slot)];
    const Stuff& s = stuff[it.kind];
    takeAway(slot);
    int cx = x, cy = y;
    Foe* hit = nullptr;
    for (int i = 0; i < 10; ++i) {
        const int a = cx + DX[dir], b = cy + DY[dir];
        if (!open(a, b)) break;
        cx = a, cy = b;
        if ((hit = foeAt(a, b))) break;
    }
    Fx f;
    f.type = Fx::Shot, f.x = x, f.y = y, f.x2 = cx, f.y2 = cy, f.tone = it.kind;
    fx.push_back(f);
    sound(Snd::Throw, 0);
    const int land = 4 + (std::abs(cx - x) + std::abs(cy - y)) * 2;
    clock = land + 10;
    const int boost = 2;
    if (perks[Bomber] && it.kind != Marbles && it.kind != Cracker) {
        blast(cx, cy, 12 + level * 3 + (it.kind == Firework ? 16 : 0), 2, land);
        effect(Fx::Shake, x, y, land);
        finish();
        return true;
    }
    say(label(it) + "を なげた");
    if (it.kind == Marbles) {
        blast(cx, cy, s.power, 5, land);
    } else if (it.kind == Cracker) {
        blast(cx, cy, s.power * boost / 2, 4, land);
    } else if (it.kind == Firework) {
        sound(Snd::Boom, land);
        effect(Fx::Blast, cx, cy, land);
        if (hit) hurtFoe(*hit, s.power * boost / 2, land + 2);
    } else {
        if (hit) hurtFoe(*hit, (s.cls == Hand ? 6 + s.power * 2 + it.plus : 4) * boost / 2, land);
        // ゆかに おちる
        for (int i = 0; i < 9; ++i) {
            const int a = cx + (i % 3 == 0 ? 0 : i % 3 == 1 ? 1 : -1), b = cy + (i / 3 == 0 ? 0 : i / 3 == 1 ? 1 : -1);
            if (!open(a, b) || dropAt(a, b) || at(a, b) == Stairs) continue;
            drops.push_back({a, b, it});
            break;
        }
    }
    finish();
    return true;
}
bool Game::use(int slot, int dir) {
    const Item it = bag[static_cast<size_t>(slot)];
    const Stuff& s = stuff[it.kind];
    if (s.cls == Toss) return toss(slot, dir);
    if (it.kind == Battery) {
        say("でんちは なにかと あわせて つかおう");
        return false;
    }
    if (it.kind == Tape && hand < 0 && body < 0) {
        say("ほきょうする そうびが ない");
        return false;
    }
    if ((it.kind == Ticket || it.kind == Ninja) && floor == kRoof && it.kind == Ticket) {
        say("これより うえの かいは ない");
        return false;
    }
    begin();
    clock = 6;
    if (s.cls == Hand || s.cls == Body) {
        int& e = s.cls == Hand ? hand : body;
        if (e == slot) e = -1, say(label(it) + "を はずした");
        else e = slot, say(label(it) + (s.cls == Hand ? "を てに もった" : "を みに つけた"));
        sound(Snd::Craft, 0);
        finish();
        return true;
    }
    auto inRoom = [&](auto fn) {
        for (auto& f : foes)
            if (f.hp > 0 && visible(f.x, f.y)) fn(f);
    };
    switch (it.kind) {
        case Anpan: say("あんパンを たべた。おいしい!"); heal(s.power); sleepy = std::max(0, sleepy - 60); break;
        case Coffee: say("ゴクゴク… めが さえてきた!"); heal(s.power); sleepy = std::max(0, sleepy - 600); break;
        case BigPan: say("おおきな あんパンを ほおばった!"); maxHp += 3; heal(s.power); sleepy = std::max(0, sleepy - 100); break;
        case Morning: say("ちょっと はやい あさごはん!"); heal(s.power); sleepy = 0; break;
        case Stirfry: say("ジュワッ! ネギの パワーが みなぎる"); heal(999); ++might; sleepy = std::max(0, sleepy - 200); break;
        case Camera:
            say("パシャッ! みんな まぶしくて うごけない");
            inRoom([&](Foe& f) { daze(f, Dizzy, 7); });
            break;
        case Strobe:
            say("ピカーッ! かいじゅうが とまった");
            for (auto& f : foes) daze(f, Dizzy, 12);
            break;
        case Torch: say("この かいの つくりが わかった"); survey(true); break;
        case Search:
            say("サーチライトで すみずみまで てらした");
            survey(true);
            inRoom([&](Foe& f) { daze(f, Dizzy, 6); });
            break;
        case Cloth: say("ふろしきを かぶって かくれた"); hidden = 21; break;
        case Ninja: say("ドロン!"); warpMe(); hidden = 31; break;
        case Radio:
            say("♪ねんねんころりよ… みんな ねむった");
            inRoom([&](Foe& f) { daze(f, Sleep, 14); });
            break;
        case Rock:
            say("♪ジャジャーン! みんな おどりだした");
            inRoom([&](Foe& f) { daze(f, Dance, 10); });
            break;
        case Rocket:
            say("ヒュルルル… ドーン!!");
            effect(Fx::Shake, x, y, 4);
            inRoom([&](Foe& f) {
                effect(Fx::Blast, f.x, f.y, 6);
                hurtFoe(f, s.power + level, 9);
            });
            break;
        case Tape: {
            Item& t = bag[static_cast<size_t>(hand >= 0 && (body < 0 || bag[static_cast<size_t>(hand)].plus <= bag[static_cast<size_t>(body)].plus) ? hand : body)];
            ++t.plus;
            say(std::string(stuff[t.kind].name) + "が じょうぶに なった! +" + std::to_string(t.plus));
            break;
        }
        case Ticket:
            takeAway(slot);
            enterFloor(floor + 1);
            sound(Snd::Stairs, 0);
            return true;
        default: break;
    }
    if (s.cls == Food && perks[Feast])
        for (auto& a : party) a.charge = talents[a.kind].turns;
    if (s.cls == Food) sound(Snd::Eat, 0);
    else if (it.kind == Camera || it.kind == Strobe || it.kind == Search || it.kind == Torch) sound(Snd::Flash, 0), effect(Fx::White, x, y, 0);
    else if (it.kind == Rocket) sound(Snd::Boom, 6);
    else if (it.kind == Tape) sound(Snd::Craft, 0);
    else sound(Snd::Warp, 0);
    clock = 14;
    takeAway(slot);
    finish();
    return true;
}
int Game::combine(int a, int b) {
    if (a == b) return -1;
    const Item p = bag[static_cast<size_t>(a)], q = bag[static_cast<size_t>(b)];
    const int r = recipeOf(p.kind, q.kind);
    if (r < 0) return -1;
    begin();
    Item out{recipes[r].out, 0};
    const Class c = stuff[out.kind].cls;
    if (c == Hand || c == Body) out.plus = p.plus + q.plus;
    const bool worn = a == hand || b == hand || a == body || b == body;
    takeAway(std::max(a, b));
    takeAway(std::min(a, b));
    bag.push_back(out);
    const int slot = static_cast<int>(bag.size()) - 1;
    if (worn && c == Hand) hand = slot;
    if (worn && c == Body) body = slot;
    bookRecipes |= 1u << r;
    say(label(out) + "が できた!");
    sound(Snd::Craft, 0);
    clock = 6;
    finish();
    return r;
}
int Game::price(const Item& it) const {
    return (stuff[it.kind].price + it.plus * 40) * (100 + (floor - 3) * 8) / 100;
}
bool Game::buy(int i) {
    const Item it = stock[static_cast<size_t>(i)];
    if (coins < price(it) || static_cast<int>(bag.size()) >= capacity()) return false;
    coins -= price(it);
    bag.push_back(it);
    stock.erase(stock.begin() + i);
    say(label(it) + "を かった");
    return true;
}

// ---------------------------------------------------------------- セーブ
namespace {
struct Writer {
    std::ostringstream o;
    void num(int& v) { o << v << ' '; }
    bool ok() const { return true; }
};
struct Reader {
    std::istringstream i;
    void num(int& v) { i >> v; }
    bool ok() const { return !i.fail(); }
};
template <class A, class V, class F> void list(A& a, V& v, int most, F fn) {
    int n = static_cast<int>(v.size());
    a.num(n);
    if (!a.ok() || n < 0 || n > most) n = 0;
    v.resize(static_cast<size_t>(n));
    for (auto& e : v) fn(e);
}
template <class A> void item(A& a, Item& it) {
    a.num(it.kind), a.num(it.plus);
    if (it.kind < 0 || it.kind >= KindCount) it.kind = None;
}
}  // namespace

template <class A> void Game::archive(A& a) {
    int dice = static_cast<int>(rng.s), ph = static_cast<int>(phase);
    int bf = static_cast<int>(bookFoes), br = static_cast<int>(bookRecipes), bc = static_cast<int>(bookCombos);
    for (int* v : {&dice, &seed, &level, &floor, &turns, &floorTurns, &coins, &kills, &dark, &cart, &luck, &saved, &giant, &gutsUsed, &wishes, &lost, &event, &lair, &beaten, &kid, &kidX, &kidY, &x, &y, &face, &hp, &maxHp, &exp, &might,
                   &sleepy, &held, &hidden, &regen, &hand, &body, &pending, &ph, &shopX, &shopY, &saleRoom, &bf, &br, &bc})
        a.num(*v);
    rng.s = static_cast<uint32_t>(dice), phase = static_cast<Phase>(ph);
    bookFoes = static_cast<uint32_t>(bf), bookRecipes = static_cast<uint32_t>(br), bookCombos = static_cast<uint32_t>(bc);
    for (int& p : perks) a.num(p);
    for (int& p : offer) a.num(p);
    for (auto* v : {&party, &waiting})
        list(a, *v, 14, [&](Ally& f) {
            for (int* n : {&f.kind, &f.star, &f.shiny, &f.hp, &f.charge, &f.tired, &f.x, &f.y, &f.guest}) a.num(*n);
            f.ox = f.x, f.oy = f.y;
        });
    list(a, bag, 12, [&](Item& i) { item(a, i); });
    list(a, stock, 8, [&](Item& i) { item(a, i); });
    list(a, rooms, 9, [&](Room& r) { a.num(r.x), a.num(r.y), a.num(r.w), a.num(r.h), a.num(r.corner); if (r.corner < -1 || r.corner >= CornerCount) r.corner = -1; });
    list(a, drops, 200, [&](Drop& d) { a.num(d.x), a.num(d.y), item(a, d.item); });
    list(a, danger, 200, [&](Danger& d) { a.num(d.x), a.num(d.y), a.num(d.fuse), a.num(d.power); });
    list(a, foes, 99, [&](Foe& f) {
        for (int* v : {&f.kind, &f.x, &f.y, &f.hp, &f.stun, &f.how, &f.state, &f.dir, &f.alert, &f.shiny}) a.num(*v);
        item(a, f.loot);
        f.ox = f.x, f.oy = f.y;
    });
    // ちずは おなじ マスが つづく かずで みじかく かく
    for (auto* m : {&tile, &room, &known})
        for (size_t i = 0; i < m->size();) {
            int v = (*m)[i], n = 1;
            while (i + static_cast<size_t>(n) < m->size() && (*m)[i + static_cast<size_t>(n)] == v) ++n;
            a.num(v), a.num(n);
            if (!a.ok() || n < 1 || n > static_cast<int>(m->size() - i)) return;
            std::fill_n(m->begin() + static_cast<long>(i), n, static_cast<uint8_t>(v));
            i += static_cast<size_t>(n);
        }
    int mark = 20265;
    a.num(mark);
    if (mark != 20265) level = -1;
}
std::string Game::encode() const {
    Game copy = *this;
    Writer w;
    copy.archive(w);
    return "5 " + w.o.str();
}
// こわれた セーブでも とまらないように する。ふつうに あそんで でる すうじは かわらない
void Game::tidy() {
    constexpr int kMany = 100000000, kStat = 99999;
    const auto fit = [](int lo, int hi, std::initializer_list<int*> v) { for (int* n : v) *n = std::clamp(*n, lo, hi); };
    const auto goods = [&](Item& i) { fit(0, kStat, {&i.plus}); };
    fit(0, kMany, {&turns, &floorTurns, &coins, &kills, &exp});
    fit(0, 999, {&level});
    fit(0, kStat, {&might});
    fit(1, kStat, {&maxHp});
    hp = std::min(hp, maxHp);
    fit(0, 1, {&dark, &gutsUsed});
    fit(0, 99, {&cart, &luck, &giant, &held, &hidden, &pending});
    fit(0, 1000, {&sleepy, &regen});
    fit(0, EventCount - 1, {&event});
    fit(0, 3, {&kid});
    fit(-1, kMap - 1, {&kidX, &kidY, &shopX, &shopY});
    fit(-1, static_cast<int>(rooms.size()) - 1, {&saleRoom});
    for (int& p : perks) fit(0, 1, {&p});
    for (auto* v : {&party, &waiting})
        for (auto& f : *v) {
            fit(0, 1, {&f.shiny, &f.tired, &f.guest});
            fit(0, kStat, {&f.hp});
            fit(0, 999, {&f.charge});
            if (f.x < 0) f.x = f.y = f.ox = f.oy = -1;
        }
    for (auto* v : {&bag, &stock})
        for (auto& i : *v) goods(i);
    for (auto& r : rooms) {
        fit(0, kMap - 1, {&r.x, &r.y});
        fit(1, kMap - r.x, {&r.w});
        fit(1, kMap - r.y, {&r.h});
    }
    std::erase_if(drops, [](auto& d) { return !in(d.x, d.y); });
    for (auto& d : drops) goods(d.item);
    std::erase_if(danger, [](auto& d) { return !in(d.x, d.y); });
    for (auto& d : danger) fit(0, 99, {&d.fuse}), fit(0, kStat, {&d.power});
    for (auto& f : foes) {
        fit(0, kStat, {&f.hp});
        fit(0, 999, {&f.stun});
        fit(Awake, Dance, {&f.how});
        fit(0, kMany, {&f.state});
        fit(0, 1, {&f.alert, &f.shiny});
        goods(f.loot);
        if (f.kind == Melon && f.state) fit(0, 3, {&f.loot.plus});  // ころがる むき
    }
}
bool Game::decode(const std::string& text) {
    if (text.compare(0, 2, "5 ") != 0) return false;
    Game g;
    Reader r{std::istringstream(text.substr(2))};
    g.archive(r);
    const int n = static_cast<int>(g.bag.size());
    bool ok = r.ok() && g.level >= 0 && g.floor >= 1 && g.floor <= kRoof && g.lair >= 0 && g.lair <= 2 && (!g.lair || g.gate()) && g.phase == Phase::Play && in(g.x, g.y) && g.hp > 0 &&
              g.face >= 0 && g.face < 4 && g.hand >= -1 && g.hand < n && g.body >= -1 && g.body < n && !g.rooms.empty() && g.rng.s;
    for (auto& f : g.foes) ok = ok && f.kind >= 0 && (f.kind < FoeCount || (f.kind >= Cake && f.kind < BreedCount && g.lair)) && in(f.x, f.y) && f.dir >= 0 && f.dir < 4;
    for (auto* v : {&g.party, &g.waiting})
        for (auto& f : *v) ok = ok && f.kind >= 0 && f.kind < kFriends && f.star >= 1 && f.star <= 3 && ((f.x < 0 && f.y < 0) || in(f.x, f.y));
    for (int p : g.offer) ok = ok && p >= 0 && p < PerkCount;
    for (int i = 0; i < kMap * kMap; ++i) {
        const auto k = static_cast<size_t>(i);
        ok = ok && g.tile[k] <= Left && (g.room[k] == kHall || g.room[k] < g.rooms.size());
    }
    if (!ok) return false;
    g.tidy();
    g.ox = g.x, g.oy = g.y;
    *this = g;
    return true;
}

}  // namespace uri::depart
