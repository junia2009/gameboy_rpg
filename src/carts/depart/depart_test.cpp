#include <cstdio>
#include <algorithm>
#include <set>

#include "../../platform/native/cart_test.h"
#include "book.h"
#include "bot.h"
#include "sound.h"
#include "story.h"
#include "view.h"

namespace uri::depart {
namespace {

// テスト用: ひろい へやを 1つ だけ もつ フロア
Game bare(int floor = 1) {
    Game g;
    g.start(7);
    g.enterFloor(floor);
    g.foes.clear(), g.drops.clear(), g.danger.clear();
    g.shopX = g.shopY = g.saleRoom = -1, g.event = Calm, g.kid = 0;
    g.tile.fill(Wall), g.room.fill(kHall);
    g.rooms = {{5, 5, 20, 20}, {28, 28, 5, 5}};
    for (size_t k = 0; k < g.rooms.size(); ++k)
        for (int y = g.rooms[k].y; y < g.rooms[k].y + g.rooms[k].h; ++y)
            for (int x = g.rooms[k].x; x < g.rooms[k].x + g.rooms[k].w; ++x)
                g.tile[Game::id(x, y)] = Floor, g.room[Game::id(x, y)] = static_cast<uint8_t>(k);
    g.x = g.ox = 12, g.y = g.oy = 12, g.face = 3;
    g.maxHp = g.hp = 500;
    return g;
}
// そだった おみせから 3たい つれて でかける
Loadout kit() {
    Loadout l;
    l.cart = 4, l.hp = 16, l.perks = 1, l.food = 2, l.luck = 1;
    for (int k : {Fan, Armor, Robot}) {
        Ally a;
        a.kind = k;
        l.guests.push_back(a);
    }
    return l;
}
Ally& ally(Game& g, int kind) {
    Ally a;
    a.kind = kind, a.star = 2, a.hp = 60, a.charge = talents[kind].turns;
    g.party.push_back(a);
    g.gather();
    return g.party.back();
}
Foe& put(Game& g, int kind, int x, int y) {
    Foe f;
    f.kind = kind, f.x = f.ox = x, f.y = f.oy = y, f.hp = 400, f.alert = 1;
    g.foes.push_back(f);
    return g.foes.back();
}
int give(Game& g, int kind) {
    g.bag.push_back({kind, 0});
    return static_cast<int>(g.bag.size()) - 1;
}

void rules(test::Context& ctx) {
    auto check = [&](bool ok, const char* what) { if (!ok) ctx.fail(what); };

    // きょくの トラックは ぜんぶ おなじ ながさ (くりかえしても ずれない)
    for (const Song* s : {&sound::title, &sound::food, &sound::toys, &sound::wear, &sound::volt, &sound::antique, &sound::boss, &sound::nushi, &sound::dawn, &sound::home}) {
        const auto t = compileSong(*s);
        for (auto& k : t)
            if (k.total != t[0].total || k.total % 192)
                ctx.fail("song bpm " + std::to_string(s->bpm) + " track length " + std::to_string(k.total) + " / " + std::to_string(t[0].total));
    }
    // メッセージや せつめいは がめんに おさまる (1ぎょう 26もじ)
    auto fits = [&](const char* text, int width) { check(Screen::textWidth(text) <= width * 8, text); };
    auto lines = [&](const char* text, int width, int rows) {  // おりかえした あとの ぎょうすう
        const std::string f = view::flow(text, width);
        check(Screen::textWidth(f) <= width * 8 && std::count(f.begin(), f.end(), '\n') < rows, text);
    };
    for (auto& s : stuff) fits(s.desc, 27);
    for (auto& b : breeds) if (b.name) fits(b.desc, 26);
    for (auto& s : skills) fits(s.desc, 24);
    for (auto* n : news) fits(n, 26);
    for (auto& t : talents) fits(t.skill, 14), fits(t.desc, 22);
    for (auto& c : combos) fits(c.name, 14), fits(c.desc, 24);
    for (auto& w : works) for (auto* d : w.desc) fits(d, 25);
    for (auto& t : tales) for (int i = 0; i < t.pages; ++i) lines(t.text[i], 25, 9);
    for (int k = 0; k < FoeCount; ++k) {
        const Cast& c = cast[k];
        fits(c.name, 9), fits(c.title, 15), fits(c.shadow, 14), fits(c.shout, 16), fits(c.hint, 18), fits(c.trait, 13);
        auto scene = [&](const Lines& l, int rows, int w) {
            for (auto& s : l)
                if (s.text) lines(s.text, s.who == Narrator ? 26 : w, rows);
        };
        if (c.join[0].text) lines(c.join[0].text, 26, 2);
        scene(c.join, 4, 21), scene(c.granted, 4, 21);
        for (auto& m : c.memory) scene(m, 4, 26);
        for (auto* s : c.floors) lines(s, 21, 4);
        for (auto* s : c.home) lines(s, 21, 4);
        lines(c.after, 21, 4);
        if (k < kFriends) check(c.join[0].text && c.memory[0][0].text && c.memory[1][0].text && c.memory[2][0].text && c.granted[0].text && c.wish != Wish::None, "every friend has a full story");
    }
    for (auto& c : chats) for (auto& s : c) lines(s.text, 21, 4);
    for (auto& c : corners) fits(c.name, 12);
    for (auto& l : losts) {
        fits(l.name, 14), lines(l.note, 26, 2), fits(l.owner, 9);
        for (auto* part : {&l.find, &l.back})
            for (auto& s : *part) if (s.text) lines(s.text, s.who == Narrator ? 26 : 21, 4);
        check(l.find[0].text && l.find[0].who == Narrator && l.back[0].text, "lost item has both scenes");
    }
    for (auto& e : evenings) for (auto& s : e.say) if (s.text) {
        lines(s.text, s.who == Narrator ? 26 : 21, 4);
        check(s.who == Narrator || s.who == e.a || s.who == e.b || s.who == e.c, "only the people on stage talk");
    }
    for (auto& q : nushis) {
        fits(q.piece, 12), lines(q.note, 26, 2), lines(q.tip, 26, 2), fits(q.rage, 14), lines(q.again, 21, 4), lines(q.bye, 21, 4);
        fits(breeds[Cake + nushiOn(q.floor)].name, 8);
        for (auto* part : {&q.meet, &q.calm}) for (auto& s : *part) if (s.text) lines(s.text, s.who == Narrator ? 26 : 21, 4);
    }
    for (auto* s : tsugiSays) lines(s, 21, 4);
    for (auto& h : hello) for (auto& s : h) if (s.text) lines(s.text, 21, 4);
    for (auto& d : roof) lines(d.say, 21, 4), lines(d.reply, 21, 4);
    for (auto& v : voices) for (auto* s : v) fits(s, 14);
    for (auto* const* set : {newsLater, newsDream}) for (int f = 1; f <= kRoof; ++f) lines(set[f], 26, 4);
    for (auto* s : eventNews) lines(s, 26, 4);
    for (auto* s : letter) lines(s, 25, 9);
    for (auto* s : strayMemos) fits(s, 28);

    // フロア: かいだんは 1つ、しかけを ふまずに たどりつける
    int events[EventCount] = {};
    for (int f = 1; f < kRoof; ++f)
        for (uint32_t seed = 1; seed <= 150; ++seed) {
            Game g;
            g.start(seed * 977);
            g.enterFloor(f);
            std::vector<std::pair<int, int>> q{{g.x, g.y}};
            std::set<std::pair<int, int>> seen{q[0]};
            bool stairs = false, shop = g.shopX < 0;
            for (size_t i = 0; i < q.size(); ++i)
                for (int d = 0; d < 4; ++d) {
                    const int a = q[i].first + DX[d], b = q[i].second + DY[d];
                    shop = shop || (a == g.shopX && b == g.shopY);
                    const Tile t = g.at(a, b);
                    if ((t != Floor && t != Stairs && t != Spot && t != Left) || !g.open(a, b) || !seen.insert({a, b}).second) continue;
                    stairs = stairs || t == Stairs;
                    q.push_back({a, b});
                }
            check(stairs, "stairs unreachable"), check(shop, "shop unreachable");
            check((g.shopX >= 0) == (f % 3 == 0), "shop floors");
            for (auto& d : g.drops) check(g.at(d.x, d.y) == Floor, "drop on gimmick");
            // うりばには うりばの こ と しなものだけ
            int spots = 0, staff = 0;
            for (auto& e : g.foes) {
                check(lives(e.kind, f), "foe on a wrong floor");
                const int c = g.rooms[static_cast<size_t>(g.roomAt(e.x, e.y))].corner;
                check(c != StaffRoom, "staff room must be safe");
            }
            for (auto& q : g.rooms) staff += q.corner == StaffRoom;
            for (auto k : g.tile) spots += k == Spot;
            int left = 0;
            for (int i = 0; i < kMap * kMap; ++i) if (g.tile[static_cast<size_t>(i)] == Left) ++left, check(seen.count({i % kMap, i / kMap}), "lost item unreachable");
            check(left == 1, "one lost item"), ++events[g.event];
            if (g.kid) check(g.kid == 1 && g.event == Stray && seen.count({g.kidX, g.kidY}), "stray child reachable");
            check(staff == 1 && spots == 1, "one staff room and one attraction");
            for (auto& d : g.drops) {
                bool ok = d.item.kind == Coin;
                for (int c : {layout[f][0], layout[f][1], layout[f][2], static_cast<int>(StaffRoom)})
                    for (Kind k : corners[c].goods) ok = ok || k == d.item.kind;
                check(ok || d.item.kind == Anpan || d.item.kind == Coffee || d.item.kind == Battery, "goods on a wrong floor");
            }
        }
    for (int n : events) check(n > 60, "every event happens");
    for (int k = 0; k < kNeeded; ++k) check(homeFloor(k) > 0, "everyone lives somewhere");

    {  // おなじ たねなら、とちゅうの こうどうが ちがっても おなじ フロア (きょうの デパート)
        Game a, b;
        a.start(20261224), b.start(20261224);
        for (int i = 0; i < 30; ++i) b.rest();
        a.enterFloor(2), b.enterFloor(2);
        check(a.tile == b.tile && a.x == b.x && a.drops.size() == b.drops.size(), "daily floors differ");
        b.start(20261225), b.enterFloor(2);
        check(a.tile != b.tile, "seeds look alike");
    }

    // あわせわざ: どちらの じゅんでも できる。そうびは つよさを ひきつぐ
    for (int i = 0; i < kRecipes; ++i)
        for (int flip = 0; flip < 2; ++flip) {
            Game g = bare();
            g.bag.clear(), g.hand = g.body = -1;
            const int a = give(g, flip ? recipes[i].b : recipes[i].a), b = give(g, flip ? recipes[i].a : recipes[i].b);
            check(g.combine(a, b) == i && g.bag.size() == 1 && g.bag[0].kind == recipes[i].out && (g.bookRecipes >> i & 1), "recipe");
        }
    {
        Game g = bare();  // かさ (そうび) + でんち
        g.bag[0].plus = 2;
        check(g.hand == 0 && g.combine(0, give(g, Battery)) >= 0, "worn recipe");
        check(g.hand >= 0 && g.bag[static_cast<size_t>(g.hand)].kind == Thunder && g.bag[static_cast<size_t>(g.hand)].plus == 2, "keep plus");
        check(g.combine(0, 1) == g.combine(0, 0) || g.bag.size() == 2, "anpan+coffee");
    }
    {  // ガムテープ・ならびの ずれ
        Game g = bare();
        const int before = g.attack();
        check(g.use(give(g, Tape), 0) && g.attack() == before + 1, "tape");
        check(!g.use(give(g, Battery), 0), "battery alone");
        g.toss(1, 3);
        check(g.hand == 0 && g.dropAt(17, 12) == nullptr && g.bag.size() == 3 - 0, "toss leaves equipment");
    }
    {  // マネキンは むいている あいだ とまる
        Game g = bare(5);
        put(g, Mannequin, 17, 12);
        for (int i = 0; i < 5; ++i) g.rest();
        check(g.foes[0].x == 17, "mannequin froze");
        g.face = 2;
        g.rest();
        check(g.foes[0].x == 16, "mannequin moves behind");
    }
    {  // メロンは 1ターン ためる。よこに よければ あたらない
        Game g = bare();
        put(g, Melon, 17, 12);
        g.rest();
        check(g.foes[0].state == 1 && g.hp == 500, "melon warns");
        g.move(0);
        check(g.hp == 500 && g.foes[0].x < 12, "melon sidestep");
        Game h = bare();
        put(h, Melon, 17, 12);
        h.rest(), h.rest();
        check(h.hp < 500, "melon hits");
    }
    {  // すいこみ・ふきとばし・スーパーダンボール
        Game g = bare(7);
        put(g, Vacuum, 16, 12);
        for (int i = 0; i < 12 && g.x == 12; ++i) g.foes[0].x = 16, g.rest();
        check(g.x == 15, "vacuum pull");
        Game f = bare(7);
        put(f, Fan, 14, 12);
        for (int i = 0; i < 12 && f.x == 12; ++i) f.foes[0].x = 14, f.rest();
        check(f.x == 8, "fan push");
        Game b = bare(7);
        b.body = give(b, SuperBox);
        put(b, Fan, 14, 12);
        for (int i = 0; i < 12; ++i) b.foes[0].x = 14, b.rest();
        check(b.x == 12, "super box holds");
    }
    {  // おもちは ふえる・ハンガーは とって かえす・びっくりばこ
        Game g = bare(2);
        put(g, Mochi, 13, 12);
        while (g.foes.size() == 1) g.move(3);
        check(g.foes.size() == 2 && g.foes[0].hp + g.foes[1].hp < 400, "mochi splits");
        Game h = bare(5);
        const size_t had = h.bag.size();
        put(h, Hanger, 13, 12);
        for (int i = 0; i < 60 && h.bag.size() == had; ++i) h.foes[0].x = 13, h.foes[0].y = 12, h.rest();
        check(h.bag.size() == had - 1 && h.foes[0].loot.kind != None, "hanger steals");
        h.foes[0].x = 13, h.foes[0].y = 12, h.foes[0].hp = 1;
        for (int i = 0; i < 9 && !h.foes.empty(); ++i) h.foes[0].x = 13, h.foes[0].y = 12, h.move(3);
        check(h.drops.size() == 1, "hanger returns");
        Game j = bare(3);
        put(j, Jack, 13, 12).loot = {Anpan, 0};
        j.move(3);
        check(j.foes[0].state == 1 && j.x == 12, "jack reveals");
    }
    {  // ゆかの しかけ
        Game g = bare();
        for (int x = 13; x <= 16; ++x) g.tile[Game::id(x, 12)] = Wet;
        g.move(3);
        check(g.x == 17, "wet slide");
        Game b = bare(3);
        b.tile[Game::id(13, 12)] = BeltD;
        b.move(3);
        check(b.x == 13 && b.y == 13, "belt");
        Game f = bare(5);
        f.tile[Game::id(13, 12)] = f.tile[Game::id(30, 30)] = Fit;
        f.move(3);
        check(f.x == 30 && f.y == 30, "fitting room");
        Game s = bare(7);
        s.tile[Game::id(12, 12)] = Shock;
        s.turns = 0;
        for (int i = 0; i < 2; ++i) s.rest();
        check(s.hp == 500 && s.shockSoon(), "shock warns");
        s.rest();
        check(s.hp < 500, "shock");
    }
    {  // ねむけ
        Game g = bare();
        g.sleepy = 1000, g.hp = 50;
        for (int i = 0; i < 10; ++i) g.rest();
        check(g.hp == 45, "sleepy damage");
        check(g.use(2, 0) && g.sleepy < 450, "coffee");
    }
    {  // おおどけい: よこくから 2ターンめに うつ
        Game g = bare(kRoof);
        put(g, Boss, 12, 8);
        g.rest();
        const bool marked = !g.danger.empty() && g.danger[0].fuse == 1;
        g.rest();
        check(marked && g.danger.empty() && g.hp < 500, "clock strikes after one free turn");
    }
    {  // セーブは ぴったり もどる。こわれた データは うけつけない
        Game g;
        g.start(4242, kit()), g.dark = 1;
        for (int i = 0; i < 150 && g.phase == Phase::Play; ++i) Bot::act(g);
        if (g.phase == Phase::Play) {
            const std::string text = g.encode();
            Game h;
            check(h.decode(text) && h.encode() == text, "save round trip");
            for (int i = 0; i < 40; ++i) Bot::act(g), Bot::act(h);
            check(h.encode() == g.encode(), "save keeps future");
            Game k;
            {  // こわれた すうじは ありえる はんいに おさまる
                Game bad = g, b;
                for (int& p : bad.perks) p = 2147483647;
                bad.perks[Cheer] = -1, bad.level = bad.might = bad.maxHp = bad.exp = 2147483647;
                bad.foes.clear();
                Foe m;
                m.kind = Melon, m.hp = 50, m.state = m.alert = 1, m.x = bad.x, m.y = bad.y, m.loot.plus = 100000000;
                bad.foes.push_back(m);
                bad.danger.push_back({2147483647, 5, 1, 1});
                check(b.decode(bad.encode()) && b.perks[Cheer] == 0 && b.perks[Echo] == 1 && b.level == 999 && b.maxHp == 99999 && b.foes[0].loot.plus == 3, "broken numbers are tamed");
                for (auto& d : b.danger) check(Game::in(d.x, d.y), "danger on the map");
            }
            for (size_t n = 0; n < text.size(); n += 97) check(!k.decode(text.substr(0, n)), "truncated save");
        } else {
            ctx.fail("save scenario died");
        }
        Book b;
        b.best = 7, b.recipes = 0x3FFF, b.foes = 0x7FFF, b.coins = 120, b.fac[AtBell] = 2;
        Ally a;
        a.kind = Tv, a.star = 3, a.shiny = 1;
        b.take(a);
        Book c;
        c.decode(b.encode());
        check(c.encode() == b.encode() && c.count[Tv] == 1 && c.star[Tv] == 3 && c.missing() == kNeeded - 1, "book round trip");
        c.decode("1 7 2 0 900 12 0 0 5 77");
        check(c.recipes == 5 && c.nights == 0, "old book keeps recipes");
        std::string old = b.encode();  // ひとつ まえの ばんは わすれものの 3つの かずが ない
        for (int i = 0; i < 3; ++i) old.resize(old.rfind(' '));
        for (int i = 0; i < 2; ++i) old.resize(old.rfind(' '));  // ぬしの 2つも
        old[0] = '3', c = Book{}, c.decode(old);
        check(c.encode() == b.encode(), "previous book carries over");
        c.decode("junk");
        check(c.best == 0, "broken book");
    }
    {  // なかま: であう・ほしが ふえる・いれかわる
        Game g = bare();
        g.waiting.push_back(Ally{});
        g.welcome(-1);
        check(g.party.size() == 1 && g.party[0].x >= 0 && g.allyAt(g.party[0].x, g.party[0].y), "joins and stands nearby");
        Ally& a = g.party[0];
        a.x = 13, a.y = 12;
        g.move(3);
        check(g.x == 13 && !(a.x == 13 && a.y == 12), "swap places");
        g.perks[Lucky] = 1;
        for (int i = 0; i < 40 && g.party[0].star < 3; ++i) {
            g.foes.clear();
            put(g, Shrimp, g.x + 1, g.y).hp = 1;
            if (Ally* o = g.allyAt(g.x + 1, g.y)) o->x = g.x, o->y = g.y + 1;
            g.hp = 500, g.move(3);
        }
        check(g.party.size() == 1 && g.party[0].star == 3, "duplicates raise stars");
        for (int k : {Melon, Mochi, Robot, Bear, Heel}) {
            Ally w;
            w.kind = k;
            g.waiting.push_back(w), g.welcome(-1);
        }
        check(static_cast<int>(g.party.size()) == kTeam + g.cart && g.room4() == 0, "cart is full");
        Ally w;
        w.kind = Tv;
        g.waiting.push_back(w), g.welcome(1);
        check(g.party[1].kind == Tv && static_cast<int>(g.party.size()) == kTeam + g.cart, "replace");
        g.trade(0, 4);
        check(g.party[4].x < 0 && g.party[0].x >= 0, "trade");
    }
    // わざは ぜんぶ なにかを おこし、つかうと からに なる
    for (int k = 0; k < kFriends; ++k) {
        Game g = bare(3);
        g.hp = 100;
        ally(g, k);
        put(g, Robot, 15, 12), put(g, Robot, 12, 15);
        const int hp = g.foes[0].hp + g.foes[1].hp;
        check(g.skill(0) && g.party[0].charge <= 1, "skill spends charge");
        check(!g.skill(0), "skill needs charge");
        int now = 0;
        bool dazed = false;
        for (auto& f : g.foes) now += f.hp, dazed = dazed || f.stun > 0;
        if (!(now < hp || dazed || g.hp > 110 || g.hidden)) ctx.fail(std::string("skill does nothing: ") + talents[k].skill);
    }
    for (int i = 0; i < kCombos; ++i) {
        Game g = bare(3);
        ally(g, combos[i].b), ally(g, combos[i].a), ally(g, Guard);
        put(g, Robot, 15, 12), put(g, Robot, 12, 15);
        g.drops.push_back({20, 20, {Anpan, 0}});
        g.hp = 10;
        check(g.comboReady() == i && g.combo() && (g.bookCombos >> i & 1) && g.hold > 0, "combo fires");
        check(g.comboReady() != i, "combo cannot loop");
    }
    {  // おねがいと とくべつな ちから
        Game g = bare(3);
        ally(g, Robot), ally(g, Shrimp);
        check(!g.granted(Robot) && !g.granted(Shrimp), "wish waits");
        g.bag.push_back({Morning, 0});
        check(g.granted(Shrimp), "item wish");
        const int atk = g.attack();
        g.wishes = 1 << Robot;
        check(g.attack() == atk + 3, "gift");
        g.floor = 9;
        check(g.granted(Robot), "floor wish");
        ally(g, Armor);
        check(g.granted(Armor), "friend wish");
        g.tile[Game::id(13, 12)] = Spot, g.floor = 1, g.hp = 100;
        g.party.clear(), g.move(3);
        check(g.hp >= 300 && g.at(13, 12) == Floor, "tasting corner");
    }
    {  // わすれもの・まいご・ていでん
        Game g = bare(3);
        g.tile[Game::id(13, 12)] = Left, g.lost = 0;
        g.move(3);
        check(g.found == 3 && g.lost == 4 && g.at(13, 12) == Floor, "lost item found");
        g.kid = 1, g.kidX = 14, g.kidY = 12, g.move(3);
        check(g.kid == 2 && !g.found, "hand in hand");
        g.rooms[0].corner = StaffRoom, g.hp = 10, g.move(3);
        check(g.kid == 3 && g.hp == g.maxHp && g.coins > 0, "child gets home");
        put(g, Robot, 20, 12);
        check(g.visible(20, 12), "lights on");
        g.event = Blackout;
        check(!g.visible(20, 12) && g.visible(g.x + 1, g.y), "blackout");
        Loadout l;
        l.lost = 0x1FF;
        Game h;
        h.start(5, l);
        for (auto k : h.tile) check(k != Left, "found items stay found");
    }
    {  // ひじょうぐち と くらい みち
        Game g = bare(2);
        check(g.gate(), "gate on 2F");
        g.climb(true);
        check(g.floor == 3 && g.dark && !g.gate(), "dark way");
        Foe f;
        f.kind = Bear;
        const int hard = g.foeMaxHp(f);
        g.dark = 0;
        check(hard > g.foeMaxHp(f), "dark is harder");
    }
    // ぬし: まに はいる・よこくどおりに よけられる・かつと かいだんが でる・セーブできる
    for (int n = 0; n < kNushi; ++n) {
        Game g;
        g.start(77, kit());
        g.enterFloor(nushis[n].floor), g.pending = 0;
        g.enterLair();
        check(g.lair == 1 && g.boss() && g.boss()->kind == Cake + n && !g.threatened() == false, "nushi waits");
        g.maxHp = g.hp = 9000;
        for (int i = 0; i < 40 && g.lair == 1; ++i) {
            Bot::act(g);
            Game h;
            check(h.decode(g.encode()) && h.encode() == g.encode(), "lair save");
        }
        for (int i = 0; i < 400 && g.lair == 1; ++i) Bot::act(g);
        bool stairs = false;
        for (auto k : g.tile) stairs = stairs || k == Stairs;
        check(g.lair == 2 && g.beaten && stairs && g.foes.empty() && g.danger.empty() && g.drops.size() + g.bag.size() > 5, "nushi calms down");
        // ひとりで よけるだけ: あかい ゆかは かならず よけられる (たたかれるのは べつ)
        Game d;
        d.start(5), d.enterFloor(nushis[n].floor), d.enterLair();
        int trapped = 0;
        for (int i = 0; i < 300; ++i) {
            d.maxHp = d.hp = 900, d.sleepy = 0;
            if (Foe* b = const_cast<Foe*>(d.boss())) b->hp = i < 150 ? d.foeMaxHp(*b) : d.foeMaxHp(*b) / 3;
            std::erase_if(d.foes, [&](auto& f) { return f.kind < Cake; });
            auto hot = [&](int a, int b) { return std::any_of(d.danger.begin(), d.danger.end(), [&](auto& q) { return q.x == a && q.y == b; }); };
            int go = -1;
            if (hot(d.x, d.y)) {
                for (int k = 0; k < 4; ++k) if (d.open(d.x + DX[k], d.y + DY[k]) && !d.foeAt(d.x + DX[k], d.y + DY[k]) && !hot(d.x + DX[k], d.y + DY[k])) go = k;
                trapped += go < 0;
            }
            if (go < 0) d.rest(); else d.move(go);
        }
        std::printf("  nushi %d: no way out %d/300\n", n, trapped);
        check(trapped <= 15, "attacks can be dodged");
    }
    {  // うつしみは いちげきで きえ、ほんものは のこる
        Game g;
        g.start(3), g.enterFloor(6), g.enterLair(), g.maxHp = g.hp = 900;
        for (int i = 0; i < 9 && g.foes.size() < 3; ++i) g.rest();
        const size_t many = g.foes.size();
        check(many >= 3, "bride multiplies");
        for (auto& f : g.foes) if (Game::copy(f)) { f.x = g.x, f.y = g.y - 1; break; }
        for (int i = 0; i < 5 && g.foes.size() == many; ++i) g.move(1);
        check(g.boss() && g.lair == 1, "the real one stays");
    }
    // じどう プレイヤー: とまらない・クリアできる・かんたん すぎない
    int won[2] = {}, stuck = 0, deep = 0, fell[2][kNushi + 1] = {}, met[2][kNushi] = {}, took[2][kNushi] = {}, worst[2][kNushi] = {};
    const int runs = 40;
    for (int mode = 0; mode < 2; ++mode)
        for (int i = 0; i < runs; ++i) {
            Game g;
            g.start(static_cast<uint32_t>(500 + i * 7919), mode ? kit() : Loadout{});
            if (!mode) g.waiting.push_back(Ally{});
            for (int n = 0; n < 9000 && g.phase == Phase::Play; ++n) {
                const int before = g.lair, hp = g.hp;
                Bot::act(g);
                if (before == 1) ++took[mode][nushiOn(g.floor)], worst[mode][nushiOn(g.floor)] += std::max(0, hp - g.hp) * 100 / g.maxHp;
                if (g.lair == 1 && !before) ++met[mode][nushiOn(g.floor)];
            }
            if (g.phase == Phase::Dead) ++fell[mode][g.lair == 1 ? nushiOn(g.floor) : kNushi];
            won[mode] += g.phase == Phase::Won, stuck += g.phase == Phase::Play, deep += g.floor >= 5;
        }
    std::printf("  depart bot: first night %d/%d won, grown shop %d/%d won, %d/%d reached 5F\n", won[0], runs, won[1], runs, deep, runs * 2);
    for (int m = 0; m < 2; ++m)
        for (int n = 0; n < kNushi; ++n) std::printf("  mode %d nushi %d: met %d fell %d, %d turns, lost %d%%\n", m, n, met[m][n], fell[m][n], took[m][n] / std::max(1, met[m][n]), worst[m][n] / std::max(1, met[m][n]));
    check(!stuck, "bot stuck");
    check(won[0] <= runs * 2 / 5 && won[1] > won[0] && won[1] >= runs / 5 && deep >= runs, "balance drifted");
}

void run(test::Context& ctx) {
    rules(ctx);
    if (!ctx.bootCart("よふかしデパート")) return;
    auto bookNow = [&] { Book b; b.decode(ctx.storage["depart.book"]); return b; };
    // はじめての よる: おはなし → エビフライが なかまに なる
    ctx.play({{0, 0, 30, "01_title"}, {kA, 2, 100, "02_intro"}, {kA, 2, 5, nullptr}, {kA, 2, 100, "03_intro2"}, {kStart, 2, 150, "04_news"}, {kA, 2, 4, nullptr}, {kA, 2, 50, "05_join"}, {kA, 2, 80, "05b_talk"}, {kStart, 2, 30, "06_floor1"},
              {kA, 2, 6, "07_skill"}, {kB, 2, 6, nullptr}, {kB, 2, 6, "08_bag"}, {kRight, 2, 6, "09_team"}, {kB, 2, 6, nullptr}, {kSelect, 2, 6, "10_map"}, {kB, 2, 30, nullptr}});
    Game probe;
    if (!probe.decode(ctx.storage["depart.run"]) || probe.party.size() != 1) ctx.fail("shrimp should be saved in the run");

    // つくった ばめんを セーブに いれて つづきから ひらく
    auto open = [&](const Game& g, const std::string& name, std::vector<test::Step> steps = {}, uint32_t chats = ~0u) {
        Book quiet = bookNow();
        quiet.chats = chats;
        ctx.storage["depart.book"] = quiet.encode();
        ctx.storage["depart.run"] = g.encode();
        ctx.console.setPower(false);
        if (!ctx.bootCart("よふかしデパート")) return;
        ctx.play({{kA, 2, 60, name.c_str()}});
        ctx.play(steps);
    };
    {  // ひじょうぐちから かえる → おはなし → おみせ
        Game g = bare(2);
        g.coins = 400;
        ally(g, Shrimp), ally(g, Mochi), ally(g, Melon), ally(g, Fan).shiny = 1;
        g.tile[Game::id(g.x, g.y)] = Stairs, g.lair = 2;
        open(g, "11_stairs", {{kA, 2, 30, "12_gate"}, {kDown, 2, 4, nullptr}, {kDown, 2, 4, "13_dark"}, {kUp, 2, 4, nullptr}, {kUp, 2, 4, nullptr}, {kA, 2, 60, "14_parade"}});
        for (int i = 0; i < 4; ++i) ctx.play({{kA, 2, 30, i == 2 ? "15_shiny" : nullptr}});
        ctx.play({{0, 0, 5, "16_summary"}, {kA, 2, 120, "17_story"}, {kStart, 2, 80, "18_evening"}, {kStart, 2, 30, "18_home"}});
        if (bookNow().rescued() != 4 || bookNow().coins < 500 || !(bookNow().shiny >> Fan & 1) || bookNow().story != 1) ctx.fail("rescue not recorded");
        if (!ctx.storage["depart.run"].empty()) ctx.fail("run should end after going home");
        ctx.play({{kLeft, 40, 4, nullptr}, {kUp, 10, 4, nullptr}, {kA, 2, 10, "19_works"}, {kDown, 2, 4, nullptr}, {kA, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
        if (bookNow().fac[AtBell] != 1) ctx.fail("bell not bought");
        ctx.play({{kUp, 12, 4, nullptr}, {kA, 2, 10, "1a_ready"}, {kA, 2, 5, nullptr}, {kStart, 2, 150, nullptr}, {kA, 2, 4, nullptr}, {kA, 2, 40, "1b_night2"}});
        Game n;
        if (!n.decode(ctx.storage["depart.run"]) || n.party.size() != 1 || !n.party[0].guest) ctx.fail("guest should come along");
    }
    {  // おもいで → おねがい → かなう
        Book b = bookNow();
        b.star[Shrimp] = 3, b.heard[Shrimp] = 3, b.heard[Armor] = b.count[Armor] = b.star[Armor] = 1;
        ctx.storage["depart.book"] = b.encode();
        Game g = bare(9);
        g.known.fill(1);
        ally(g, Armor), ally(g, Shrimp);
        open(g, "1c_wish", {{0, 0, 100, "1d_wish"}});
        for (int i = 0; i < 12; ++i) ctx.play({{kA, 2, 20, i == 8 ? "1e_granted" : nullptr}});
        if (!(bookNow().wishes >> Armor & 1)) ctx.fail("wish not granted");
        Game h = bare(3);
        ally(h, Melon), ally(h, Vacuum);
        open(h, "1f_chat", {{0, 0, 60, "1f_chat"}, {kStart, 2, 4, nullptr}}, 0);
        if (!(bookNow().chats >> 1 & 1)) ctx.fail("chat not recorded");
    }
    for (int f : {5, 9}) {  // わすれもの
        Game g = bare(f);
        g.known.fill(1), g.lost = 0;
        if (f == 5) ally(g, Mannequin);
        g.tile[Game::id(14, 12)] = Left;
        const std::string n = "80_lost" + std::to_string(f);
        open(g, n, {{kRight, 2, 20, nullptr}, {kRight, 2, 90, (n + "a").c_str()}, {kA, 2, 4, nullptr}, {kA, 2, 100, (n + "b").c_str()}, {kStart, 2, 4, nullptr}});
        if (!(bookNow().lost >> (f - 1) & 1)) ctx.fail("lost item not recorded");
    }
    {  // まいごと ていでん
        Game g = bare(4);
        g.known.fill(1), g.event = Stray, g.kid = 1, g.kidX = 14, g.kidY = 12;
        ally(g, Bear);
        open(g, "81_stray", {{kRight, 2, 20, nullptr}, {kRight, 2, 20, nullptr}, {kRight, 2, 20, "82_hand"}});
        g.event = Blackout, g.kid = 0;
        open(g, "83_blackout");
    }
    for (int n = 0; n < kNushi; ++n) {  // ぬし: かいだん → であい → たたかい → わかれ → 2どめは とおしてくれる
        const std::string name = "a" + std::to_string(n);
        Book b = bookNow();
        b.pieces &= ~(1u << n), ctx.storage["depart.book"] = b.encode();
        Game g = bare(nushis[n].floor);
        g.level = 4, ally(g, nushis[n].pal), ally(g, Fan);
        g.tile[Game::id(g.x, g.y)] = Stairs;
        open(g, name + "_stairs", {{kA, 2, 30, (name + "_ask").c_str()}, {kA, 2, 130, (name + "_meet").c_str()}, {kStart, 2, 30, (name + "_room").c_str()}});
        for (int i = 0; i < 9; ++i) ctx.play({{kL, 2, 34, i % 2 ? (name + "_f" + std::to_string(i)).c_str() : nullptr}});
        Game h;
        if (!h.decode(ctx.storage["depart.run"]) || h.lair != 1) { ctx.fail("lair not saved"); continue; }
        h.party.clear(), ally(h, nushis[n].pal);
        for (auto& f : h.foes) f.hp = f.kind == Cake + n && !Game::copy(f) ? 1 : 0;
        std::erase_if(h.foes, [](auto& f) { return f.hp <= 0; });
        h.danger.clear(), h.foes[0].x = h.x, h.foes[0].y = h.y - 1, h.foes[0].stun = 9, h.foes[0].how = Dizzy;
        if (h.party[0].x == h.x && h.party[0].y == h.y - 1) h.party[0].y = h.y, h.party[0].x = h.x + 1;
        h.level = 12, h.exp = 0;
        open(h, name + "_last", {{kUp, 2, 110, nullptr}});
        ctx.play({{kUp, 2, 150, (name + "_calm").c_str()}});
        for (int i = 0; i < 12; ++i) ctx.play({{kA, 2, 30, i == 11 ? (name + "_after").c_str() : nullptr}});
        if (!(bookNow().pieces >> n & 1)) ctx.fail("piece not recorded " + name);
        if (n == 0) open(g, name + "_again", {{kA, 2, 30, "a0_ask2"}, {kA, 2, 40, "a0_pass"}});
    }
    {  // かけらが そろって ツギが うまれる
        const std::string keep = ctx.storage["depart.book"];
        for (int stage = 0; stage < 2; ++stage) {
            Book b;
            b.nights = 5, b.story = 3, b.count[Shrimp] = b.star[Shrimp] = 1, b.pieces = stage ? 31 : 1, b.tsugi = stage, b.nightsTalk = 0xFFFF;
            ctx.storage["depart.book"] = b.encode();
            Game g = bare(2);
            ally(g, Shrimp), g.tile[Game::id(g.x, g.y)] = Stairs, g.lair = 2;
            open(g, "b_gate", {{kA, 2, 30, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 100, nullptr}});
            for (int i = 0; i < 6; ++i) ctx.play({{0, 0, 260, ("b" + std::to_string(stage) + "_tale" + std::to_string(i)).c_str()}, {kA, 2, 12, nullptr}});
            ctx.play({{0, 0, 90, ("b" + std::to_string(stage) + "_home").c_str()}});
            if (bookNow().tsugi != stage + 1) ctx.fail("tsugi story");
        }
        ctx.storage["depart.book"] = keep;
        ctx.console.setPower(false);
    }
    {  // ひとこと
        Game g = bare(3);
        g.maxHp = 500, g.hp = 155;
        ally(g, Armor);
        put(g, Robot, 13, 12), put(g, Robot, 11, 12), put(g, Robot, 12, 13);
        open(g, "86_voice", {{kL, 2, 40, "86_voice1"}, {kL, 2, 40, "86_voice2"}});
    }
    {  // おくじょうの もんどうと よまわりさんの おねがい
        Book b = bookNow();
        b.count[Guard] = b.star[Guard] = b.heard[Guard] = 1;
        ctx.storage["depart.book"] = b.encode();
        Game g;
        g.start(9, kit()), g.pending = 0;
        g.party.clear(), ally(g, Guard);
        g.enterFloor(9);
        g.foes.clear(), g.tile[Game::id(g.x, g.y)] = Stairs, g.lair = 2;
        open(g, "84_before_roof", {{kA, 2, 30, nullptr}});
        ctx.play({{0, 0, 40, "84_gate"}, {kDown, 2, 4, nullptr}, {kA, 2, 80, "84_news"}});
        for (int i = 0; i < 24; ++i) ctx.play({{kA, 2, 25, i % 4 == 0 ? ("85_roof" + std::to_string(i)).c_str() : nullptr}});
        if (!(bookNow().wishes >> Guard & 1)) ctx.fail("the watchman should meet the clock");
    }
    for (int f = 1; f < kRoof; ++f) {  // うりばの ようす
        Game g;
        g.start(static_cast<uint32_t>(f * 77), kit());
        g.enterFloor(f);
        g.known.fill(1), g.party.clear(), g.pending = 0;
        for (size_t k = 0, n = 0; k < g.rooms.size() && n < 2; ++k) {
            const Room& q = g.rooms[k];
            int shelves = 0;
            for (int y = q.y; y < q.y + q.h; ++y) for (int x = q.x; x < q.x + q.w; ++x) shelves += g.at(x, y) == Shelf;
            if (shelves < 5) continue;
            for (int y = q.y + q.h - 1; y >= q.y; --y) if (g.at(q.x + 2, y) == Floor && !g.foeAt(q.x + 2, y)) { g.x = g.ox = q.x + 2, g.y = g.oy = y; break; }
            open(g, "60_f" + std::to_string(f) + "_" + std::to_string(n++));
        }
    }
    for (int f : {3, 5, 7, 9}) {
        Game g;
        g.start(static_cast<uint32_t>(f * 31), kit());
        g.enterFloor(f);
        for (int i = 0; i < 25; ++i) Bot::act(g);
        g.maxHp = 80, g.hp = 62, g.coins = 500, g.phase = Phase::Play, g.level = f, g.sleepy = f * 80, g.pending = 0, g.waiting.clear();
        open(g, "20_floor" + std::to_string(f));
    }
    {
        Game g = bare(9);
        ally(g, Tv), ally(g, Robot);
        g.tile[Game::id(g.x, g.y)] = Stairs, g.lair = 2;
        open(g, "21_top", {{kA, 2, 30, "22_top_gate"}});
    }
    // わざと がったいわざ
    for (int i = 0; i < kCombos; ++i) {
        Game g = bare(3);
        g.known.fill(1);
        ally(g, combos[i].a), ally(g, combos[i].b), ally(g, Guard);
        for (int k = 0; k < 6; ++k) put(g, k % 4, 9 + k % 3 * 3, 9 + k / 3 * 6).hp = 60;
        const std::string n = std::to_string(i);
        open(g, "30_pre" + n, {{kA, 2, 6, i == 0 ? "31_ready" : nullptr}, {kDown, 2, 30, i % 3 == 0 ? ("32_cut" + n).c_str() : nullptr}, {0, 0, 38, nullptr}});
        ctx.shot(("33_hit" + n).c_str());
        ctx.play({{0, 0, 18, ("33_later" + n).c_str()}, {0, 0, 82, nullptr}});
    }
    {
        Game g = bare(5);
        g.known.fill(1);
        ally(g, Melon), ally(g, Hanger);
        put(g, Heel, 15, 12), put(g, Bear, 17, 12), put(g, Mannequin, 9, 9).shiny = 1;
        Ally w;
        w.kind = Heel, w.shiny = 1;
        open(g, "34_shiny", {{kA, 2, 6, nullptr}, {kLeft, 2, 14, "35_solo"}, {0, 0, 20, "36_roll"}});
        g.waiting.push_back(w);
        for (int k : {Bear, Robot, Shrimp}) ally(g, k);
        open(g, "37_full_join", {{0, 0, 30, "38_full_join"}});
        g.waiting.clear(), g.level = 3, g.pending = 1, g.offer[0] = Bomber, g.offer[1] = Chain, g.offer[2] = Guts;
        open(g, "39_perk", {{0, 0, 20, "39_perk"}});
    }
    {  // おみせで おもいでを きく
        Book b;
        b.nights = 3, b.story = 3, b.count[Bear] = 3;
        for (int k = 0; k < kFriends; ++k) b.count[k] = 1, b.star[k] = 3, b.heard[k] = 2;
        auto known = [&] { int n = 0; for (int v : bookNow().heard) n += v; return n; };
        const std::string keep = ctx.storage["depart.book"];
        ctx.storage["depart.book"] = b.encode(), ctx.storage["depart.run"] = "";
        ctx.console.setPower(false);
        ctx.bootCart("よふかしデパート");
        ctx.play({{kA, 2, 60, "70_home"}});
        ctx.play({{0, 0, 1, nullptr}});
        bool heard = false;
        for (int i = 0; i < 60 && !heard; ++i) {
            ctx.play({{i % 4 == 0 ? kDown : i % 4 == 1 ? kRight : i % 4 == 2 ? kDown : kLeft, 14 + i % 5 * 6, 2, nullptr}, {kA, 2, 4, nullptr}});
            heard = known() > kFriends * 2;
        }
        if (!heard) ctx.fail("nobody told a memory");
        ctx.play({{0, 0, 60, "71_dream"}, {kA, 2, 6, nullptr}, {kA, 2, 120, "72_dream"}, {kStart, 2, 60, "73_back"}, {kA, 2, 80, "74_hint"}});
        ctx.storage["depart.book"] = keep;
        ctx.console.setPower(false);
    }
    {  // たおれても ひとりは つれて かえる
        const int before = bookNow().rescued();
        Game d = bare(3);
        d.hp = 1, d.maxHp = 30, d.coins = 100;
        ally(d, Bear), ally(d, Jack);
        put(d, Robot, 13, 12), put(d, Robot, 11, 12), put(d, Robot, 12, 13), put(d, Robot, 12, 11);
        open(d, "40_danger", {{kL, 2, 40, nullptr}, {kL, 2, 40, nullptr}, {kL, 2, 40, nullptr}, {kL, 2, 200, "41_last"}, {kDown, 2, 6, nullptr}, {kA, 2, 80, nullptr}, {kA, 2, 30, nullptr}, {kA, 2, 80, nullptr}});
        if (bookNow().rescued() != before + 1 || !bookNow().count[Jack]) ctx.fail("one friend should be saved");
    }
    {  // おおどけい: みんな いない ときは よるが つづく。そろっていれば エンディング
        Game w = bare(kRoof);
        w.level = 9;
        ally(w, Melon);
        w.x = w.ox = 12, w.y = w.oy = 12;
        put(w, Boss, 13, 12).hp = 1;
        open(w, "50_boss", {{kRight, 2, 200, nullptr}, {kA, 2, 30, nullptr}, {kA, 2, 80, "51_not_yet"}});
        if (bookNow().ending || bookNow().wins != 1) ctx.fail("must not end before everyone is rescued");
        Book b = bookNow();
        for (int k = 0; k < kNeeded; ++k) b.count[k] = 1, b.star[k] = 1 + k % 3;
        for (int& f : b.fac) f = 3;
        ctx.storage["depart.book"] = b.encode();
        open(w, "52_boss", {{kRight, 2, 200, nullptr}, {kA, 2, 30, nullptr}, {kA, 2, 80, nullptr}});
        for (int i = 0; i < 9; ++i) ctx.play({{0, 0, 330, i == 1 ? "53_end" : i == 4 ? "54_end" : nullptr}, {kA, 2, 6, nullptr}});
        ctx.play({{0, 0, 60, "55_home_full"}});
        {  // よるの おしゃべり → わすれものの もちぬしが くる → さいごの おはなし
            for (int i = 0; i < 12; ++i) ctx.play({{kA, 2, 8, nullptr}});
            Book e = bookNow();
            e.lost = 0x1FF, e.back = 0;
            for (int i = 0; i < 10; ++i) {
                ctx.storage["depart.book"] = e.encode(), ctx.storage["depart.run"] = "";
                ctx.console.setPower(false), ctx.bootCart("よふかしデパート");
                ctx.play({{kA, 2, 90, i < 9 ? ("90_owner" + std::to_string(i)).c_str() : nullptr}});
                if (i < 9) ctx.play({{kStart, 2, 60, i == 8 ? "91_last_tale" : nullptr}});
                e = bookNow();
            }
            if (e.back != 0x1FF || e.story != 10) ctx.fail("owners should all come");
        }
        if (!bookNow().ending || !bookNow().count[Boss]) ctx.fail("ending not recorded");
        ctx.play({{kRight, 60, 4, nullptr}, {kUp, 20, 4, nullptr}, {kA, 2, 10, "56_album"}, {kR, 2, 10, "57_combos"}, {kR, 2, 10, "58_recipes"}, {kR, 2, 10, "58_floors"}, {kR, 2, 10, nullptr}, {kR, 2, 10, "58_nushi"}, {kB, 2, 10, nullptr}, {kUp, 20, 4, nullptr}, {kA, 2, 10, "59_ready"}, {kA, 2, 4, nullptr}, {kRight, 2, 4, nullptr}, {kA, 2, 4, nullptr}, {kRight, 2, 4, "5a_ready"}, {kB, 2, 4, nullptr}, {kB, 2, 80, "5b_title"}, {kDown, 2, 4, nullptr}, {kA, 2, 10, "5c_help"}, {kA, 2, 10, "5d_help"}, {kA, 2, 10, "5e_help"}, {kB, 2, 10, nullptr}, {kUp, 2, 4, nullptr}, {kA, 2, 60, nullptr}, {kDown, 25, 4, nullptr}, {kA, 2, 10, "5f_talk"}, {0, 0, 1, nullptr}});
    }
}
}  // namespace
URI_CART_TEST("depart", run);
}  // namespace uri::depart
