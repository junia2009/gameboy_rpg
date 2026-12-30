// HOVER DODGE 2 の どうさテスト
#include <cstdio>

#include "../../platform/native/cart_test.h"
#include "solver.h"
#include "sound.h"
#include "story.h"
#include "wrap.h"

namespace {
using namespace uri;
using namespace uri::ray;
using test::Context;

// ぜんぶの ステージで ゴールと きろくメダル 3つに たどりつけるか
void reachable(Context& ctx) {
    for (int node = 0; node < kNodes; ++node) {
        if (isBossNode(node)) continue;
        const Stage s(node, Profile{});
        if (s.medals.size() != 3) ctx.fail("medals != 3 at node " + std::to_string(node));
        if (s.checks.empty()) ctx.fail("no checkpoint at node " + std::to_string(node));
        for (int target = -1; target < 3; ++target) {
            Profile p;
            p.leaves = target < 0 ? (1 << (node / 3)) - 1 : 31;  // ゴールは そのとき もっている はだけで
            if (!solve(node, p, target, 12000).ok) ctx.fail("unreachable: node " + std::to_string(node) + " target " + std::to_string(target));
        }
    }
}

// 楽譜の パートの ながさが そろっているか、おとの たかさが おかしくないか
void music(Context& ctx) {
    const std::pair<const char*, const Song*> songs[] = {{"title", &sound::title}, {"map", &sound::map}, {"aegis", &sound::aegis}, {"nereis", &sound::nereis}, {"yumeyuki", &sound::yumeyuki},
        {"hephais", &sound::hephais}, {"nox", &sound::nox}, {"memory", &sound::memory}, {"boss", &sound::boss}, {"echo", &sound::echoBoss}, {"flight", &sound::flight}, {"talk", &sound::talk}, {"ending", &sound::ending}, {"clear", &sound::clear}};
    for (const auto& [name, song] : songs) {
        const auto tracks = compileSong(*song);
        for (size_t i = 0; i < tracks.size(); ++i) {
            if (tracks[i].notes.empty()) continue;
            if (song->loop && tracks[i].total != tracks[0].total) ctx.fail(std::string("song ") + name + " track " + std::to_string(i) + " beats " + std::to_string(tracks[i].total / 48.0) + " / " + std::to_string(tracks[0].total / 48.0));
            float lo = 1e9f, hi = 0;
            for (const auto& n : tracks[i].notes) { lo = std::min(lo, n.freq); hi = std::max(hi, n.freq); }
            const float low = i == 1 ? 30.f : 100.f, high = i == 1 ? 700.f : i == 2 ? 8000.f : 2100.f;
            if (lo < low || hi > high) ctx.fail(std::string("song ") + name + " track " + std::to_string(i) + " range " + std::to_string(lo) + ".." + std::to_string(hi));
        }
    }
}

// ぜんぶの セリフが わくに おさまるか
void texts(Context& ctx) {
    const auto fit = [&](std::string_view text, Frame f) {
        const auto lines = wrapText(text, f.cols);
        bool ok = static_cast<int>(lines.size()) <= f.lines;
        for (const auto& l : lines) ok = ok && Screen::textWidth(l) <= f.cols * 8;
        if (!ok) ctx.fail("text overflow (" + std::to_string(lines.size()) + " lines): " + std::string(text));
    };
    const auto script = [&](const Script& s) { for (const char* l : s) if (l[1] == ':') fit(l + 2, l[0] == '-' ? kNarrFrame : kTalkFrame); };
    script(kOpening);
    for (int w = 0; w < kWorlds; ++w) { script(kArrive[w]); script(kBefore[w]); script(kAfter[w]); for (const auto& s : kChat[w]) script(s); }
    for (const auto& list : kFlightTalk) for (const char* l : list) fit(l + 2, kFlightFrame);
    for (int n = 0; n < kNodes; ++n) for (const char* l : levelAt(n).radio) fit(l, kRadioFrame);
    for (const auto& k : kSkillInfo) fit(k.desc, kDescFrame);
    for (const auto& k : kGearInfo) fit(k.desc, kDescFrame);
    for (int g = 0; g < kGuns; ++g) fit(kGunInfo[g].desc, kGunFrame);
    for (const char* l : kCredits) if (Screen::textWidth(l) > 232) ctx.fail(std::string("credit too wide: ") + l);
}

// セーブの うしろから n こ けずる (まえの バージョンの セーブを つくる)
std::string older(std::string text, int n) {
    while (n-- > 0) text.resize(text.rfind(' '));
    return text;
}

// 銃: まえの てきに あたり、うしろには あたらない。たて・つらぬき・ばくはつ・ゆうどう・ボス
void guns(Context& ctx) {
    const auto arena = [](int gun, int node = 0) {
        Profile p;
        p.level = 5; p.guns = 127; p.gun = gun;
        Stage s(node, p);
        if (node == 0) {
            std::fill(s.tiles.begin(), s.tiles.end(), ' '); std::fill(s.wet.begin(), s.wet.end(), 0);
            for (int x = 0; x < s.w; ++x) for (int y = s.h - 2; y < s.h; ++y) s.tiles[static_cast<size_t>(y * s.w + x)] = '#';
        }
        s.ents.clear();
        s.god = true;
        if (node) { for (int i = 0; i < 30; ++i) s.step(0, 0); s.pl.dir = 1; return s; }
        s.pl.x = 200; s.pl.y = static_cast<float>((s.h - 2) * kT); s.pl.dir = 1; s.pl.ground = true;
        for (int i = 0; i < 90; ++i) s.step(0, 0);  // カメラが おいつくまで
        return s;
    };
    const auto put = [](Stage& s, Kind k, float dx, float dy = 0) { Ent e{k, s.pl.x + dx, s.pl.y + dy}; e.ox = e.x; e.oy = e.y; e.hp = 500; e.dir = -1; s.ents.push_back(e); };
    const auto fire = [](Stage& s, int frames = 60) { s.step(kB, kB); for (int i = 1; i < frames; ++i) s.step(0, 0); };
    const auto lost = [](const Stage& s, size_t i) { return 500 - s.ents[i].hp; };
    const auto want = [&](bool ok, const char* what, int gun) { if (!ok) ctx.fail(std::string("gun ") + kGunInfo[gun].name + ": " + what); };
    for (int g = 0; g < kGuns; ++g) {
        Stage s = arena(g);
        put(s, Porun, 74); put(s, Porun, -74);
        fire(s);
        want((lost(s, 0) > 0) == (g > 0), "front", g);
        want(lost(s, 1) == 0, "back", g);
        Stage wall = arena(g);  // かべの むこう: ケラウノスだけ とどく
        for (int y = 0; y < wall.h; ++y) wall.tiles[static_cast<size_t>(y * wall.w + 15)] = '#';
        put(wall, Porun, 110);
        fire(wall, 40);
        want((lost(wall, 0) > 0) == (g == 6), "wall", g);
        if (!g) continue;
        Stage two = arena(g);
        put(two, Porun, 60); put(two, Porun, 84);
        fire(two, 40);
        want(lost(two, 0) > 0, "first", g);
        if (g == 1) want(lost(two, 1) == 0, "should stop", g);
        if (g == 3 || g == 4 || g == 6) want(lost(two, 1) > 0, "pierce/blast", g);
        Stage shield = arena(g);
        put(shield, Tatemushi, 64);
        fire(shield, 40);
        want((lost(shield, 0) > 0) == (g == 3 || g == 4 || g == 6), "shield", g);
        Stage air = arena(g);
        put(air, Hanemushi, 90, -70);
        fire(air, 90);
        if (g == 5) want(lost(air, 0) > 0, "homing", g);
        Stage big = arena(g), small = arena(g);  // ためると つよい
        put(big, Porun, 60); put(small, Porun, 60);
        fire(small, 40);
        big.step(kB, kB); for (int i = 0; i < 60; ++i) { big.step(kB, 0); big.ents[0].x = 260; }
        const int early = lost(big, 0);
        for (int i = 0; i < 40; ++i) big.step(0, 0);
        want(lost(big, 0) - early > lost(small, 0), "charge", g);
        Stage boss = arena(g, 2);
        boss.boss.t = 0; boss.boss.x = boss.pl.x + 90; boss.boss.y = boss.pl.y - 2;
        const int hp = boss.boss.hp;
        boss.step(kB, kB); for (int i = 0; i < 40; ++i) { boss.boss.x = boss.pl.x + 90; boss.boss.y = boss.pl.y - 2; boss.step(0, 0); }
        want(boss.boss.hp < hp, "boss", g);
    }
}

void saving(Context& ctx) {
    Profile p;
    p.gain(300); p.seeds = 77; p.skill[HpUp] = 2; p.gears = 5; p.gear = 2; p.medals[4] = 5; p.leaves = 3; p.cleared = 63;
    Profile q;
    if (!q.decode(p.encode()) || q.encode() != p.encode()) ctx.fail("save round trip");
    if (q.decode("") || q.decode("9 9 9") || q.decode("1 5 x")) ctx.fail("broken save accepted");
    // レイの いばしょが ない まえの セーブも よめる (いちばん さきの ほしに いる)
    if (!q.decode(older(p.encode(), 3)) || q.at != 2 || q.seeds != 77) ctx.fail("old save");
    p.at = 5;
    if (!q.decode(p.encode()) || q.at != 2) ctx.fail("locked planet");
    p.at = 2; p.guns = 0b1011; p.gun = 3;
    if (!q.decode(p.encode()) || q.gun != 3 || q.guns != 0b1011) ctx.fail("gun save");
    if (!q.decode(older(p.encode(), 2)) || q.gun != 0 || q.guns != 1 || q.at != 2) ctx.fail("save before guns");
    p.gun = 4;
    if (!q.decode(p.encode()) || q.gun != 0) ctx.fail("gun not owned");
    Profile r;
    if (!r.worldOpen(0) || r.worldOpen(1) || r.nodeOpen(0, 1)) ctx.fail("lock");
}

// ボスを ふくめて、さいしょから さいごまで ふつうに あそべるか
void campaign(Context& ctx, bool armed) {
    std::printf("  %s\n", armed ? "-- with guns" : "-- pulse only");
    Profile p;
    int earned = 0;
    for (int node = 0; node < kNodes; ++node) {
        const int w = node / 3;
        while (p.sp > 0) { static constexpr int plan[] = {HpUp, PulseUp, GuardUp, StompUp, FlapUp}; int k = plan[(p.level + p.sp) % 5]; for (int i = 0; i < kSkills && p.skill[static_cast<size_t>(k)] >= kSkillInfo[k].max; ++i) k = i; if (p.skill[static_cast<size_t>(k)] >= kSkillInfo[k].max) break; ++p.skill[static_cast<size_t>(k)]; --p.sp; }
        for (int g = kGuns - 1; armed && g > p.gun; --g) {  // かえる なかで いちばん いい 銃
            if (!p.worldOpen(kGunInfo[g].world) || p.seeds < kGunInfo[g].cost) continue;
            p.seeds -= kGunInfo[g].cost; p.guns |= 1 << g; p.gun = g;
        }
        while (p.bento < (armed ? 2 : 5) && p.seeds >= 20) { p.seeds -= 20; ++p.bento; }
        Played best{};
        const int before = p.seeds;
        for (uint32_t seed = 1; seed <= 4 && !best.won; ++seed) best = playthrough(node, p, seed);
        std::printf("  node %2d %-4s %3ds KO%d Lv%d HP%d x%.0f gun%d seeds%d\n", node, best.won ? "ok" : "--", best.frames / 60, best.kos, best.level, best.hp, static_cast<double>(best.x), p.gun, best.p.seeds);
        if (isBossNode(node) && !best.won) ctx.fail("boss too hard: node " + std::to_string(node));
        if (best.won || best.p.level > p.level) p = best.p;
        if (best.won) { p.cleared |= 1 << node; earned += best.p.seeds - before; }
        if (isBossNode(node) && w < 5) { p.leaves |= 1 << w; p.leaf = w == 1 ? 0 : w == 3 ? 0 : w; }
    }
    std::printf("  seeds earned %d\n", earned);
}

void screens(Context& ctx) {
    if (!ctx.bootCart("HOVER DODGE 2")) return;
    ctx.play({{0, 0, 40, "01_title"}, {kDown, 2, 6, nullptr}, {kA, 2, 60, "02_opening"}});
    for (int i = 0; i < 12; ++i) ctx.play({{kA, 2, 8, nullptr}, {kA, 2, 40, i == 3 ? "03_opening_ray" : i == 9 ? "04_pallas" : nullptr}});
    ctx.play({{kStart, 2, 200, "05_landing"}, {0, 0, 80, "05_landed"}, {kStart, 2, 90, "05_arrive"}, {kStart, 2, 90, nullptr}, {0, 0, 60, "06_map"}});
    if (ctx.storage["ray.save"].empty()) ctx.fail("not saved after opening");
    ctx.play({{kB, 2, 20, "07_skill"}, {kRight, 2, 20, "08_shop"}, {kRight, 2, 20, "09_guns"}, {kDown, 2, 20, "09_gun1"}, {kRight, 2, 20, "09_gear"}, {kRight, 2, 20, "10_record"}, {kB, 2, 20, nullptr}});
    ctx.play({{kA, 2, 70, "11_stage"}, {kRight, 60, 60, "12_walk"}, {kRight | kA, 20, 6, "13_jump"}, {kB, 2, 4, "14_pulse"}, {kStart, 2, 20, "15_pause"}, {kStart, 2, 4, nullptr}});
}

// すべての ステージと ボスの がめんを とる
void gallery(Context& ctx) {
    for (int node = 0; node < kNodes; ++node) {
        Profile p;
        p.level = 1 + node; p.leaves = (1 << (node / 3)) - 1; p.leaf = std::max(0, node / 3 - 1);
        for (int n = 0; n < node; ++n) p.cleared |= 1 << n;
        p.seen = ~0; p.seeds = 120; p.at = node / 3;
        for (int s = 0; s < std::min(5, node / 3); ++s) p.skill[static_cast<size_t>(s)] = 1;
        std::map<std::string, std::string> store{{kSaveKey, p.encode()}};
        ctx.storage = store;
        if (!ctx.bootCart("HOVER DODGE 2")) return;
        char name[32];
        std::snprintf(name, sizeof name, "map_%02d", node);
        ctx.play({{kA, 2, 100, node % 3 == 0 ? name : nullptr}, {kA, 2, 180, nullptr}});
        for (int k = 0; k < 3; ++k) {
            std::snprintf(name, sizeof name, "s%02d_%c", node, 'a' + k);
            if (isBossNode(node)) ctx.play({{0, 0, 150, nullptr}, {kRight, 10, 4, nullptr}, {kB, 2, 60, name}});
            else ctx.play({{kRight | kA, 24, 2, nullptr}, {kRight | kA, 18, 0, nullptr}, {kRight, 80, 0, nullptr}, {kRight | kA, 20, 0, nullptr}, {kRight | kB, 4, 3, name}});
        }
        ctx.console.setPower(false);
        ctx.play({{0, 0, 4, nullptr}});
    }
}

// おみせの 銃と、うっている ところ
void gunShots(Context& ctx) {
    for (int g = 1; g < kGuns; ++g) {
        Profile p;
        p.level = 12; p.cleared = 0x7FFF; p.seen = ~0; p.seeds = 900; p.guns = 127 & ~(2 << g); p.gun = g; p.at = g % 5;
        ctx.storage.clear(); ctx.storage[kSaveKey] = p.encode();
        if (!ctx.bootCart("HOVER DODGE 2")) return;
        const std::string n = std::to_string(g);
        ctx.play({{kA, 2, 90, nullptr}, {kB, 2, 20, nullptr}, {kRight, 2, 10, nullptr}, {kRight, 2, 10, nullptr}});
        for (int i = 0; i < g; ++i) ctx.play({{kDown, 2, 6, nullptr}});
        ctx.shot(("shop" + n).c_str());
        ctx.play({{kB, 2, 20, nullptr}, {kUp, 2, 4, nullptr}, {kUp, 2, 4, nullptr}, {kA, 2, 150, nullptr}, {kRight, 40, 30, nullptr}, {kB, 2, 5, ("gun" + n + "a").c_str()}, {0, 0, 9, ("gun" + n + "b").c_str()}});
        ctx.console.setPower(false);
        ctx.play({{0, 0, 4, nullptr}});
    }
}

// いばしょの ない まえの セーブで つづきから: となりの ほしへ とんで いける
void oldSave(Context& ctx) {
    Profile p;
    p.level = 14; p.leaves = 15; p.cleared = 4095; p.seen = ~0;
    ctx.storage.clear(); ctx.storage[kSaveKey] = older(p.encode(), 3);
    if (!ctx.bootCart("HOVER DODGE 2")) return;
    ctx.play({{kA, 2, 90, "old_map"}, {kLeft, 2, 40, "old_left"}, {kA, 2, 60, "old_board"}, {kStart, 2, 90, "old_stage"}});
    Profile now;
    if (!now.decode(ctx.storage[kSaveKey]) || now.at != 3) ctx.fail("old save trip: " + std::to_string(now.at));
    ctx.console.setPower(false);
    ctx.play({{0, 0, 4, nullptr}});
}

// ボスを たおす → おはなし → は → そらの たび → つぎの ほし、さいごは エンディング
void flow(Context& ctx) {
    for (int node : {2, 5, 8, 11, 14, 16}) {
        const int w = node / 3;
        Profile p;
        p.level = 40; p.leaves = (1 << w) - 1; p.cleared = (1 << node) - 1; p.seen = 63; p.at = w;
        p.skill = {3, 4, 4, 5, 4, 4, 3, 3};
        ctx.storage.clear(); ctx.storage[kSaveKey] = p.encode();
        if (!ctx.bootCart("HOVER DODGE 2")) return;
        const std::string n = std::to_string(w);
        ctx.play({{kA, 2, 90, nullptr}, {kA, 2, 100, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 60, nullptr}});
        ctx.shot(("before" + n).c_str());
        ctx.play({{kStart, 2, 60, nullptr}});
        Profile now;
        bool won = false;  // ぼうけんの けっかは クリアがめんで A を おすと セーブされる
        for (int i = 0; i < 120 && !won; ++i) {
            ctx.play({{static_cast<uint16_t>(i % 4 < 2 ? kRight | kA : kLeft | kA), 22, 2, nullptr}, {kB, 2, 14, nullptr}, {kR, 2, 14, nullptr}});
            won = now.decode(ctx.storage[kSaveKey]) && now.isCleared(node);
        }
        if (!won) { ctx.fail("boss flow: node " + std::to_string(node)); continue; }
        ctx.play({{0, 0, 90, nullptr}});
        for (int i = 0; i < 3; ++i) ctx.play({{kA, 2, 6, nullptr}, {kA, 2, 120, ("after" + n + "_" + std::to_string(i)).c_str()}});
        ctx.shot(("after" + n).c_str());
        ctx.play({{kStart, 2, 60, nullptr}});
        if (w < 5) {
            ctx.shot(("board" + n).c_str());
            ctx.play({{0, 0, 90, ("liftoff" + n).c_str()}, {0, 0, 210, nullptr}});
            for (int i = 0; i < 14; ++i) ctx.play({{kA, 2, 32, nullptr}});
            ctx.shot(("fly" + n).c_str());
            ctx.play({{kStart, 2, 60, ("near" + n).c_str()}, {0, 0, 330, ("landed" + n).c_str()}, {0, 0, 60, nullptr}});
            now.decode(ctx.storage[kSaveKey]);
            if (now.at != w + 1) ctx.fail("not arrived: " + std::to_string(now.at));
            // ちずで まえの ほしを えらぶと、とんで いって ステージが はじまる
            if (w == 1) {
                ctx.play({{0, 0, 60, nullptr}, {kLeft, 2, 40, "map_far"}, {kA, 2, 330, "trip_mid"}, {0, 0, 420, "trip_stage"}});
                now.decode(ctx.storage[kSaveKey]);
                if (now.at != w) ctx.fail("trip back: " + std::to_string(now.at));
                ctx.console.setPower(false);
                ctx.play({{0, 0, 4, nullptr}});
                continue;
            }
            ctx.play({{0, 0, 90, ("map" + n).c_str()}, {kSelect, 2, 100, ("chat" + n).c_str()}});
            now.decode(ctx.storage[kSaveKey]);
            if (!(now.leaves >> w & 1)) ctx.fail("leaf not given");
        } else {
            ctx.play({{0, 0, 300, "credits"}, {kA, 1000, 60, "theend"}});
            now.decode(ctx.storage[kSaveKey]);
            if (!now.ended) ctx.fail("ending not saved");
        }
        ctx.console.setPower(false);
        ctx.play({{0, 0, 4, nullptr}});
    }
}

void run(Context& ctx) { texts(ctx); saving(ctx); guns(ctx); music(ctx); reachable(ctx); screens(ctx); }
void runGuns(Context& ctx) { gunShots(ctx); }
void runCampaign(Context& ctx) { oldSave(ctx); campaign(ctx, false); campaign(ctx, true); flow(ctx); }
}  // namespace
URI_CART_TEST("ray", run);
URI_CART_TEST("ray2", runCampaign);
URI_CART_TEST("ray3", gallery);
URI_CART_TEST("ray4", runGuns);
