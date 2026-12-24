#include <cstdio>
#include <set>

#include "../../platform/native/cart_test.h"
#include "book.h"
#include "bot.h"
#include "sound.h"

namespace uri::depart {
namespace {

// テスト用: ひろい へやを 1つ だけ もつ フロア
Game bare(int floor = 1) {
    Game g;
    g.start(7, 0, false);
    g.enterFloor(floor);
    g.foes.clear(), g.drops.clear(), g.danger.clear();
    g.shopX = g.shopY = g.saleRoom = -1;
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
    for (const Song* s : {&sound::title, &sound::food, &sound::toys, &sound::wear, &sound::volt, &sound::antique, &sound::boss, &sound::dawn}) {
        const auto t = compileSong(*s);
        for (auto& k : t)
            if (k.total != t[0].total || k.total % 192)
                ctx.fail("song bpm " + std::to_string(s->bpm) + " track length " + std::to_string(k.total) + " / " + std::to_string(t[0].total));
    }
    // メッセージや せつめいは がめんに おさまる (1ぎょう 26もじ)
    auto fits = [&](const char* text, int width) { check(Screen::textWidth(text) <= width * 8, text); };
    for (auto& s : stuff) fits(s.desc, 27);
    for (auto& b : breeds) fits(b.desc, 26);
    for (auto& s : skills) fits(s.desc, 23);
    for (auto* n : news) fits(n, 26);

    // フロア: かいだんは 1つ、しかけを ふまずに たどりつける
    for (int f = 1; f < kRoof; ++f)
        for (uint32_t seed = 1; seed <= 150; ++seed) {
            Game g;
            g.start(seed * 977, 0, false);
            g.enterFloor(f);
            std::vector<std::pair<int, int>> q{{g.x, g.y}};
            std::set<std::pair<int, int>> seen{q[0]};
            bool stairs = false, shop = g.shopX < 0;
            for (size_t i = 0; i < q.size(); ++i)
                for (int d = 0; d < 4; ++d) {
                    const int a = q[i].first + DX[d], b = q[i].second + DY[d];
                    shop = shop || (a == g.shopX && b == g.shopY);
                    const Tile t = g.at(a, b);
                    if ((t != Floor && t != Stairs) || !g.open(a, b) || !seen.insert({a, b}).second) continue;
                    stairs = stairs || t == Stairs;
                    q.push_back({a, b});
                }
            check(stairs, "stairs unreachable"), check(shop, "shop unreachable");
            check((g.shopX >= 0) == (f % 3 == 0), "shop floors");
            for (auto& d : g.drops) check(g.at(d.x, d.y) == Floor, "drop on gimmick");
        }

    {  // おなじ たねなら、とちゅうの こうどうが ちがっても おなじ フロア (きょうの デパート)
        Game a, b;
        a.start(20261224, 0, false), b.start(20261224, 0, false);
        for (int i = 0; i < 30; ++i) b.rest();
        a.enterFloor(2), b.enterFloor(2);
        check(a.tile == b.tile && a.x == b.x && a.drops.size() == b.drops.size(), "daily floors differ");
        b.start(20261225, 0, false), b.enterFloor(2);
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
        g.start(4242, 1, true);
        for (int i = 0; i < 150 && g.phase == Phase::Play; ++i) Bot::act(g);
        if (g.phase == Phase::Play) {
            const std::string text = g.encode();
            Game h;
            check(h.decode(text) && h.encode() == text, "save round trip");
            for (int i = 0; i < 40; ++i) Bot::act(g), Bot::act(h);
            check(h.encode() == g.encode(), "save keeps future");
            Game k;
            for (size_t n = 0; n < text.size(); n += 97) check(!k.decode(text.substr(0, n)), "truncated save");
        } else {
            ctx.fail("save scenario died");
        }
        Book b;
        b.best = 7, b.recipes = 0x3FFF, b.foes = 0x7FFF, b.clears = 2;
        Book c;
        c.decode(b.encode());
        check(c.encode() == b.encode(), "book round trip");
        c.decode("junk");
        check(c.best == 0, "broken book");
    }
    // じどう プレイヤー: とまらない・クリアできる・かんたん すぎない
    int won = 0, stuck = 0, deep = 0;
    const int runs = 60;
    for (int i = 0; i < runs; ++i) {
        Game g;
        g.start(static_cast<uint32_t>(500 + i * 7919), i % 3, false);
        for (int n = 0; n < 9000 && g.phase == Phase::Play; ++n) Bot::act(g);
        won += g.phase == Phase::Won, stuck += g.phase == Phase::Play, deep += g.floor >= 5;
    }
    std::printf("  depart bot: %d/%d won, %d reached 5F\n", won, runs, deep);
    check(!stuck, "bot stuck");
    check(won >= runs / 6 && won <= runs * 4 / 5 && deep >= runs / 2, "balance drifted");
}

void run(test::Context& ctx) {
    rules(ctx);
    if (!ctx.bootCart("よふかしデパート")) return;
    ctx.play({{0, 0, 30, "01_title"}, {kA, 2, 20, "02_kit"}, {kA, 2, 60, nullptr}, {kA, 2, 10, "03_intro"}, {kStart, 2, 150, "04_news"},
              {kA, 2, 4, nullptr}, {kA, 2, 20, "05_floor1"}, {kSelect, 2, 6, "06_map"}, {kB, 2, 6, nullptr}, {kB, 2, 6, "07_bag"},
              {kDown, 2, 4, nullptr}, {kA, 2, 4, "08_action"}, {kDown, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 30, "09_recipe"},
              {kB, 2, 10, nullptr}, {kStart, 2, 6, "10_pause"}, {kDown, 2, 4, nullptr}, {kA, 2, 6, "11_help"}, {kB, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 60, "12_resume"}});
    Game probe;
    if (!probe.decode(ctx.storage["depart.run"]) || !(probe.bookRecipes >> 1 & 1)) ctx.fail("suspend save missing");
    if (ctx.storage["depart.book"].empty()) ctx.fail("book missing");

    // つくった ばめんを セーブに いれて つづきから ひらく
    auto open = [&](const Game& g, const std::string& name, std::vector<test::Step> steps = {}) {
        ctx.storage["depart.run"] = g.encode();
        ctx.console.setPower(false);
        if (!ctx.bootCart("よふかしデパート")) return;
        ctx.play({{kA, 2, 60, name.c_str()}});
        ctx.play(steps);
    };
    for (int f : {2, 3, 5, 7, 9, kRoof}) {
        Game g;
        g.start(static_cast<uint32_t>(f * 31), 0, false);
        while (g.floor != f) g.enterFloor(f);
        for (int i = 0; i < 25 && f < kRoof; ++i) Bot::act(g);
        g.maxHp = 80, g.hp = 62, g.coins = 500, g.phase = Phase::Play, g.level = f, g.sleepy = f * 80;
        if (f == kRoof) for (int i = 0; i < 4; ++i) g.move(1);
        g.pending = 0;
        open(g, "20_floor" + std::to_string(f));
        if (f == 3) {
            g.x = g.shopX, g.y = g.shopY + 1, g.face = 1;
            g.foes.clear();
            open(g, "21_shop_room", {{kA, 2, 20, "22_shop"}, {kA, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
        }
    }
    {  // しかけと よこくの みため
        Game g = bare(7);
        const Tile kinds[] = {Wet, BeltD, BeltU, BeltL, BeltR, Shock, Fit, Shelf, Stairs};
        for (int i = 0; i < 9; ++i)
            for (int y = 14; y < 17; ++y) g.tile[Game::id(8 + i, y)] = kinds[i];
        put(g, Melon, 9, 10), put(g, Tv, 16, 9), put(g, Armor, 14, 10), put(g, Guard, 10, 8), put(g, Fan, 17, 11);
        for (auto& f : g.foes) f.how = Dizzy, f.stun = 9;
        g.foes[0].how = Awake, g.foes[0].stun = 0, g.foes[0].y = 12;
        g.turns = 2, g.sleepy = 950, g.hidden = 3, g.saleRoom = -1;
        g.hidden = 0;
        for (int k = 0; k < KindCount - 1; ++k) g.drops.push_back({5 + k % 14, 6 + k / 14, {k + 1, 0}});
        open(g, "23_gimmicks", {{kL, 2, 10, "24_shock"}, {kB, 2, 6, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 6, "25_aim"}, {kRight, 2, 5, "26_throw"}});
        Game b = bare(kRoof);
        b.known.fill(1);
        put(b, Boss, 12, 9);
        open(b, "27_roof", {{kL, 2, 12, "28_danger"}, {kL, 2, 8, "29_strike"}});
    }
    {  // レベルアップ・たおれる・クリア
        Game g = bare(5);
        g.hp = g.maxHp = 60;
        put(g, Heel, 13, 12).hp = 1;
        put(g, Mannequin, 12, 9), put(g, Hanger, 16, 14), put(g, Bear, 9, 13).how = Sleep;
        g.foes.back().stun = 900;
        g.foes[2].how = Dance, g.foes[2].stun = 30;
        g.exp = g.expNext() - 1;
        open(g, "30_fight", {{kRight, 2, 4, "31_hit"}, {0, 0, 60, "32_perk"}, {kA, 2, 30, nullptr}, {0, 0, 10, "33_after"}});
        Game d = bare(3);
        d.hp = 1, d.maxHp = 30;
        put(d, Robot, 13, 12), put(d, Bear, 11, 12);
        open(d, "34_danger", {{kL, 2, 40, nullptr}, {kL, 2, 40, nullptr}, {kL, 2, 40, nullptr}, {kL, 2, 160, "35_dead"}, {kA, 2, 60, nullptr}});
        if (!ctx.storage["depart.run"].empty()) ctx.fail("dead run should be erased");
        Game w = bare(kRoof);
        put(w, Boss, 13, 12).hp = 1;
        open(w, "36_boss", {{kRight, 2, 20, nullptr}, {kRight, 2, 160, nullptr}});
        std::vector<test::Step> pages;
        for (int i = 0; i < 6; ++i) pages.push_back({0, 0, 250, i == 0 ? "40_end1" : i == 3 ? "41_end4" : i == 5 ? "42_end6" : nullptr}), pages.push_back({kA, 2, 6, nullptr});
        ctx.play(pages);
        ctx.play({{0, 0, 10, "43_clear"}, {kA, 2, 60, "44_title_cleared"}});
        Book b;
        b.decode(ctx.storage["depart.book"]);
        if (b.clears != 1 || b.best != kRoof) ctx.fail("clear not recorded");
        ctx.play({{kDown, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kDown, 2, 4, nullptr}, {kA, 2, 10, "50_recipes"}, {kRight, 2, 10, "51_goods"}, {kB, 2, 10, nullptr}});
    }
}
}  // namespace
URI_CART_TEST("depart", run);
}  // namespace uri::depart
