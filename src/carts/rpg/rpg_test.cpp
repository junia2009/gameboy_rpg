// やおよろず の どうさテスト (ヘッドレス)。
//   ./build/native/uriboy_headless shots   → shots/rpg/*.ppm
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "../../platform/native/cart_test.h"
#include "bond.h"
#include "extras.h"
#include "music.h"
#include "battle.h"
#include "scenes.h"
#include "musubi.h"
#include "shade.h"
#include "sato.h"
#include "trial.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {
namespace {

using test::Context;
using test::Step;

// バトル画面 (上が空色) か 画素で しらべる
bool inBattle(const Context&) { return battleActive(); }

// BGM: メロディ・ベース・ドラムの ながさが そろっているか
// A を おしつづける テスト用: いちばん つよい わざを さいしょに おく
Chibi lead(SpeciesId sp, int lv) {
    Chibi c = makeChibi(sp, lv);
    size_t b = 0;
    for (size_t i = 0; i < 4; ++i)
        if (c.moves[i] != MoveId::None && moveDef(c.moves[i]).power > moveDef(c.moves[b]).power) b = i;
    std::swap(c.moves[0], c.moves[b]);
    return c;
}

void checkMusic(Context& ctx) {
    for (const Song* song : music::all()) {
        const auto tracks = compileSong(*song);
        for (const auto& t : tracks) {
            if (t.total != tracks[0].total || t.total % 192 != 0) {
                std::string why = "music length mismatch: bpm " + std::to_string(song->bpm) + ", tracks";
                for (const auto& u : tracks) why += " " + std::to_string(u.total);
                ctx.fail(why);
                break;
            }
        }
    }
}

// ちびがみの データ: しんかの つながり・タイプ相性・セーブ
void checkSpecies(Context& ctx) {
    for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i) {
        const auto sp = static_cast<SpeciesId>(i);
        const SpeciesDef& d = speciesDef(sp);
        if (d.evolvesTo != SpeciesId::None) {
            const SpeciesDef& n = speciesDef(d.evolvesTo);
            if (d.evolvesTo == sp || d.evolveLevel < 2 || d.evolveLevel > kMaxLevel)
                ctx.fail("bad evolution: " + std::string(d.name));
            if (n.evolvesTo != SpeciesId::None && n.evolveLevel <= d.evolveLevel)
                ctx.fail("evolution levels not increasing: " + std::string(d.name));
            if (n.hp + n.atk + n.def + n.spd <= d.hp + d.atk + d.def + d.spd)
                ctx.fail("evolved form is not stronger: " + std::string(n.name));
        }
        if (d.learn.empty() || d.learn[0].level != 1) ctx.fail("no level 1 move: " + std::string(d.name));
    }
    Chibi c = makeChibi(SpeciesId::Honoko, 16);
    if (!canEvolve(c)) ctx.fail("honoko 16 cannot evolve");
    c.hp = 10;
    evolve(c);
    if (c.species != SpeciesId::Homurako || c.hp <= 10) ctx.fail("evolve() wrong");
    const auto back = deserializeParty(serializeParty({c, makeChibi(SpeciesId::Haniyasu, 50)}));
    if (back.size() != 2 || back[0].species != SpeciesId::Homurako || back[1].species != SpeciesId::Haniyasu)
        ctx.fail("party save roundtrip");
    {
        GameState a;
        a.name = "ウリ";
        a.party = {makeChibi(SpeciesId::Honoko, 5)};
        a.box = {makeChibi(SpeciesId::Kawappa, 12), makeChibi(SpeciesId::Narukami, 44)};
        GameState b;
        if (!b.deserialize(a.serialize()) || b.box.size() != 2 || b.box[1].species != SpeciesId::Narukami ||
            b.box[1].level != 44)
            ctx.fail("box save roundtrip");
        // こわれた セーブ: ちずの そと・マイナスの けいけんち
        a.x = -2147483647 - 1;
        if (!b.deserialize(a.serialize()) || b.x != -1 || b.y != -1) ctx.fail("position outside the map");
        const auto old = deserializeParty("0.10.-1000.20.1.2.0.0", 6);
        if (old.size() != 1 || old[0].nature < 0 || old[0].nature >= kNatureCount || old[0].exp < 0) ctx.fail("old save with broken exp");
    }
    // あいしょう: ひ → き → みず → ひ
    if (effectiveness(Type::Fire, Type::Grass) != 200 || effectiveness(Type::Grass, Type::Water) != 200 ||
        effectiveness(Type::Water, Type::Fire) != 200 || effectiveness(Type::Grass, Type::Fire) != 50 ||
        effectiveness(Type::Spirit, Type::Spirit) != 200 || effectiveness(Type::Normal, Type::Normal) != 100)
        ctx.fail("type chart");
}

// レベル 15 の ほのこが かって レベル 16 → しんか。stop = B で とめる。bench = ほのこは ひかえ (けいけんちを わけて もらう)
void evolveBattle(Context& ctx, bool stop, const char* prefix, bool bench = false) {
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.party = {lead(SpeciesId::Honoko, 15)};
    g.party[0].exp = expForLevel(16) - 1;
    if (bench) g.party.insert(g.party.begin(), lead(SpeciesId::Mebuki, 12));
    g.map = MapId::Route1;
    g.x = 4;
    g.y = 16;
    BattleSetup b;
    b.enemies = {makeChibi(SpeciesId::Koromochi, 3)};
    ctx.console.goTo(makeBattle(g, b), 1);
    ctx.play({{0, 0, 120, nullptr}});
    const std::string p(prefix);
    // バトルが おわって しんかの がめんに なるまで A
    bool evo = false;
    for (int i = 0; i < 40 && !evo; ++i) {
        const std::string film = p + "_m" + std::to_string(100 + i);
        ctx.play({{kA, 2, 40, bench ? film.c_str() : nullptr}});
        const uint8_t* px = ctx.console.rgba();
        evo = px[0] < 80 && px[1] < 80 && px[2] > 70 && px[2] < 120;  // こい あおむらさきの そら
    }
    if (!evo) {
        ctx.fail(p + ": no evolution scene");
        return;
    }
    ctx.play({{0, 0, 30, (p + "_a_intro").c_str()}, {kA, 2, 60, (p + "_b_anim").c_str()}});
    if (stop) {
        ctx.play({{kB, 40, 60, (p + "_c_stopped").c_str()}});
    } else {
        ctx.play({{0, 0, 150, (p + "_c_anim2").c_str()}, {0, 0, 110, (p + "_d_flash").c_str()},
                  {0, 0, 90, (p + "_e_done").c_str()}});
    }
    ctx.play(Context::spamA(4, 60, (p + "_f_field").c_str()));
    ctx.play({{kStart, 2, 20, nullptr}, {kA, 2, 30, (p + "_g_party").c_str()}, {kB, 2, 20, nullptr},
              {kB, 2, 20, nullptr}});
}

// わざの えんしゅつ: タイプごとに 1こずつ つかって コマを とる
void moveFx(Context& ctx) {
    const MoveId list[] = {MoveId::Tackle,  MoveId::Kitsunebi, MoveId::Mizubashira, MoveId::Konohamai,
                           MoveId::Kazakiri, MoveId::Tsubute,  MoveId::Inabikari,  MoveId::Hikarinoya,
                           MoveId::Yamiuchi, MoveId::Tatari,   MoveId::Curl,       MoveId::Growl};
    int n = 0;
    for (MoveId mv : list) {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Mikumaru, 70)};
        g.party[0].moves = {mv, MoveId::None, MoveId::None, MoveId::None};
        BattleSetup b;
        b.enemies = {makeChibi(SpeciesId::Haniyasu, 40)};
        ctx.console.goTo(makeBattle(g, b), 1);
        ctx.play({{0, 0, 120, nullptr}});
        ctx.play(Context::spamA(2, 70, nullptr));
        ctx.play({{kA, 2, 20, nullptr}, {kA, 2, 20, nullptr}, {kA, 2, 4, nullptr}});
        char name[32];
        for (int k = 0; k < 5; ++k) {
            std::snprintf(name, sizeof name, "m%02d_%d", n, k);
            ctx.play({{0, 0, 8, name}});
        }
        ++n;
    }
}

// じょうたいへんか・どうぐ
// ひとや つづらを おいても みちが ふさがらず、みんなに はなしかけられるか
void checkReach(Context& ctx) {
    for (int mi = 0; mi < static_cast<int>(MapId::Count); ++mi) {
        const MapDef& m = mapDef(static_cast<MapId>(mi));
        const int W = m.w(), H = m.h();
        std::vector<char> solid(static_cast<size_t>(W * H));
        auto at = [&](int x, int y) -> char& { return solid[static_cast<size_t>(y * W + x)]; };
        auto tile = [&](int x, int y) { const char t = m.at(x, y); return t == 'O' ? '.' : t; };
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) at(x, y) = tile(x, y) != '_' && tileSolid(tile(x, y));
        for (const auto& b : m.buildings)
            for (int y = b.y; y < b.y + b.h; ++y)
                for (int x = b.x; x < b.x + b.w; ++x)
                    if (!(y == b.y + b.h - 1 && x == b.x + b.doorCol && b.to != MapId::Count)) at(x, y) = 1;
        for (const auto& t : m.toriis) at(t.x, t.y + 2) = at(t.x + 2, t.y + 2) = 1;
        std::vector<std::pair<int, int>> things;
        for (const auto& p : m.props) {
            if (p.kind == PropKind::Treasure && at(p.x, p.y)) ctx.fail("treasure on a blocked tile: " + std::string(m.name));
            things.push_back({p.x, p.y});
        }
        for (const auto& n : m.npcs) {
            if (n.show || n.wander) continue;
            for (const auto& q : quests())
                if (static_cast<int>(q.map) == mi && q.x == n.x && q.y == n.y && at(n.x, n.y)) ctx.fail("quest npc on a blocked tile: " + std::string(m.name));
            things.push_back({n.x, n.y});
        }
        for (const auto& t : things) at(t.first, t.second) = 1;
        for (const auto& f : flySpots())
            if (static_cast<int>(f.map) == mi && (at(f.x, f.y) || std::any_of(m.warps.begin(), m.warps.end(), [&](const auto& w) { return w.x == f.x && w.y == f.y; })))
                ctx.fail("fly spot is blocked: " + std::string(m.name));
        // 1つの いりぐちから ぜんぶの いりぐちへ いけること (とうげの だんさは おりるだけ)
        std::vector<std::pair<int, int>> doors;
        for (const auto& w : m.warps) doors.push_back({w.x, w.y});
        for (const auto& e : m.exits) doors.push_back({e.x, e.y});
        for (const auto& b : m.buildings)
            if (b.to != MapId::Count) doors.push_back({b.x + b.doorCol, b.y + b.h - 1});
        std::vector<char> seen(static_cast<size_t>(W * H));
        std::vector<std::pair<int, int>> q;
        for (const auto& d : doors) {
            if (!seen[static_cast<size_t>(d.second * W + d.first)]) q.push_back(d);
            seen[static_cast<size_t>(d.second * W + d.first)] = 1;
        }
        if (mi == static_cast<int>(MapId::Olyun)) {  // もんの まえから はじまる
            seen[static_cast<size_t>(19 * W + 12)] = 1;
            q.push_back({12, 19});
        }
        for (size_t i = 0; i < q.size(); ++i)
            for (int k = 0; k < 4; ++k) {
                const int dx = k == 0 ? 1 : k == 1 ? -1 : 0, dy = k == 2 ? 1 : k == 3 ? -1 : 0;
                int x = q[i].first + dx, y = q[i].second + dy;
                if (x < 0 || y < 0 || x >= W || y >= H) continue;
                if (tile(x, y) == '_') {
                    if (dy != 1) continue;
                    ++y;
                }
                if (y >= H || at(x, y) || seen[static_cast<size_t>(y * W + x)]) continue;
                seen[static_cast<size_t>(y * W + x)] = 1;
                q.push_back({x, y});
            }
        auto touch = [&](int x, int y) {
            for (int k = 0; k < 4; ++k) {
                const int a = x + (k == 0) - (k == 1), b = y + (k == 2) - (k == 3);
                if (a >= 0 && b >= 0 && a < W && b < H && seen[static_cast<size_t>(b * W + a)]) return true;
            }
            return false;
        };
        for (const auto& p : m.props)
            if (p.kind == PropKind::Treasure && !touch(p.x, p.y))
                ctx.fail("unreachable treasure: " + std::string(m.name) + " " + std::to_string(p.x) + "," + std::to_string(p.y));
        for (const auto& n : m.npcs)
            if (!n.show && !n.wander && n.trainer < 0 && !touch(n.x, n.y))
                ctx.fail("unreachable npc: " + std::string(m.name) + " " + std::to_string(n.x) + "," + std::to_string(n.y));
    }
}

// おねがいごと・つづら・さいせん・ためしの とう
void extras(Context& ctx) {
    checkReach(ctx);
    if (quests().size() > 20 || treasures().size() > 58) ctx.fail("too many quests or treasures");
    if (mapDef(MapId::Tower).name != "ためしの とう") ctx.fail("tower map order");
    for (int i = 0; i < static_cast<int>(quests().size()); ++i) {
        const QuestDef& q = quests()[static_cast<size_t>(i)];
        GameState g;
        g.tod = Tod::Day;
        for (int k = 0; k < i; ++k) g.beaten.set(static_cast<size_t>(kQuestDoneBit + k));  // まえの おねがいは おわった
        questTalk(g, i);
        if (questDone(g, i) || !g.beat(kQuestAskedBit + i)) ctx.fail(std::string("quest done too early: ") + q.title);
        questTalk(g, i);
        if (questDone(g, i)) ctx.fail(std::string("quest done without goal: ") + q.title);
        // かなえる
        for (int sp = 0; sp < 150; ++sp) g.own(static_cast<SpeciesId>(sp));
        g.kira.set(1);
        g.party = {makeChibi(SpeciesId::Ootengu, 45), makeChibi(SpeciesId::Karasuten, 30), makeChibi(SpeciesId::Honoko, 9)};
        g.party[0].bond = kBondMax;
        if (std::string_view(q.title) == "よるの やくそく") g.tod = Tod::Night;
        if (std::string_view(q.title) == "あさの おつとめ") g.tod = Tod::Morning;
        if (q.costN > 0) g.item(q.cost) = q.costN;
        const int before = q.cost == q.prize && q.costN > 0 ? 0 : g.item(q.prize), money = g.money;
        const Talk t = questTalk(g, i);
        if (!questDone(g, i) || t.action != Action::Got) ctx.fail(std::string("quest not done: ") + q.title);
        if (g.item(q.prize) != before + q.prizeN || g.money != money + q.money) ctx.fail(std::string("quest prize: ") + q.title);
        if (q.costN > 0 && q.cost != q.prize && g.item(q.cost) != 0) ctx.fail(std::string("quest cost: ") + q.title);
    }
    for (int i = 0; i < static_cast<int>(treasures().size()); ++i) {
        GameState g;
        const auto& t = treasures()[static_cast<size_t>(i)];
        if (t.count > 0) {
            g.item(t.item) = kItemMax;
            openTreasure(g, i);
            if (g.beat(kTreasureBit + i)) ctx.fail("treasure lost when full");
            g.item(t.item) = 0;
        }
        const int money = g.money;
        openTreasure(g, i);
        openTreasure(g, i);
        if ((t.count > 0 && g.item(t.item) != t.count) || g.money != money + t.money || treasureCount(g) != 1) ctx.fail("treasure " + std::to_string(i));
    }
    for (int f = 1; f <= 60; ++f)
        for (uint32_t s = 1; s < 6; ++s) {
            const BattleSetup b = towerBattle(f, s * 7919u);
            if (b.enemies.size() < 2 || b.enemies.size() > 6 || b.enemies.back().level > kMaxLevel) ctx.fail("tower floor " + std::to_string(f));
        }
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.own(SpeciesId::Honoko);
    for (int i = 0; i < 79; ++i) g.beaten.set(static_cast<size_t>(i));
    g.party = {lead(SpeciesId::Amateru, 100), lead(SpeciesId::Watatsumi, 100), lead(SpeciesId::Raiji, 100)};
    auto at = [&](MapId m, int x, int y, Dir d) {
        GameState t = g;
        t.map = m;
        t.x = x;
        t.y = y;
        t.dir = d;
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 40, nullptr}});
    };
    // みためと はなし
    for (int i : {0, 1, 2, 3}) g.beaten.set(static_cast<size_t>(kQuestAskedBit + i));
    for (int i : {0, 1}) g.beaten.set(static_cast<size_t>(kQuestDoneBit + i));
    g.beaten.set(kTreasureBit + 5);
    g.towerBest = 12;
    at(MapId::Town, 13, 13, Dir::Right);
    ctx.play({{kA, 2, 60, "s0_hakase"}});
    for (int i = 0; i < 8; ++i) ctx.play({{kB, 2, 40, nullptr}});
    ctx.play({{kStart, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr},
              {kA, 2, 20, nullptr}, {kA, 2, 20, "s1_notebook"}});
    at(MapId::Route1, 3, 18, Dir::Left);
    ctx.play({{0, 0, 10, "s2_treasure"}, {kA, 2, 60, "s3_open"}});
    at(MapId::Asahi, 18, 9, Dir::Up);
    ctx.play({{0, 0, 10, "s4_tower_out"}, {kUp, 60, 80, "s5_lobby"}});
    at(MapId::Tower, 4, 3, Dir::Up);
    ctx.play({{kA, 2, 60, "s6_closed"}});
    // むかしの セーブ: いまの とうの うらに いても あるきだせる
    at(MapId::Asahi, 18, 2, Dir::Down);
    ctx.play({{0, 0, 20, "sc_unstuck"}, {kLeft, 40, 10, nullptr}, {kDown, 60, 10, "sd_walked"}});
    // クリアの あと: とう
    g.beaten.set(kClearBit);
    g.beaten.set(kShadeIntroBit);
    at(MapId::Tower, 4, 3, Dir::Up);
    bool rest = false;
    for (int i = 0; i < 1500 && !rest; ++i) {
        ctx.play({{kA, 2, 30, nullptr}});
        rest = ctx.console.audio().music() == &music::boss();  // 10かいの ぬし
    }
    if (!rest) ctx.fail("tower did not reach floor 10");
    ctx.play({{0, 0, 50, "s7_lord"}, {0, 0, 120, "s8_lord_battle"}});
    // まける: とうに もどって 1かいから
    g.party = {makeChibi(SpeciesId::Koromochi, 3)};
    at(MapId::Tower, 4, 3, Dir::Up);
    for (int i = 0; i < 20 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
    for (int i = 0; i < 60 && inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
    if (inBattle(ctx)) ctx.fail("tower loss did not end");
    ctx.play({{0, 0, 80, "s9_lost"}});
    // でんせつ: たおした だけなら もどってくる。なかまに した ものは もどらない
    {
        GameState h = g;
        h.legendBack = 0;
        h.party = {lead(SpeciesId::Mizuhame, 100), lead(SpeciesId::Ootengu, 100)};  // でんせつを いれると「なかまに した」ことに なる
        for (int i = 0; i < 12; ++i) h.beaten.set(static_cast<size_t>(kLegendBit + i));  // まえの セーブで たおした
        for (int i = 0; i < 256; ++i) h.caught.reset(static_cast<size_t>(i));
        h.own(SpeciesId::Kagutsuchi);
        if (missingLegends(h, true).size() != 11) ctx.fail("defeated legends");
        for (const auto& l : mapDef(MapId::Town).npcs)
            if (l.look == Look::Hiker)
                for (const auto& p : l.talk(h).lines) {
                    std::string_view v = p;
                    const size_t e = v.find('\n');
                    if (Screen::textWidth(v.substr(0, e)) > 206 || (e != std::string_view::npos && (Screen::textWidth(v.substr(e + 1)) > 206 || v.find('\n', e + 1) != std::string_view::npos))) ctx.fail("sage line: " + p);
                }
        GameState d;
        if (!d.deserialize(h.serialize()) || reviveLegends(d) != 11 || reviveLegends(d) != 0) ctx.fail("revive count");
        if (!legendGone(d, kLegendBit) || legendGone(d, kLegendBit + 1) || !d.beat(kLegendAmateru)) ctx.fail("revive bits");
        GameState e;
        if (!e.deserialize(d.serialize()) || e.legendBack != d.legendBack) ctx.fail("revive save");
        legendBeaten(e, kLegendBit + 1);
        if (!legendGone(e, kLegendBit + 1) || reviveLegends(e) != 1) ctx.fail("revive twice");
        auto saved = [&](const char* key, const char* what) {
            const auto it = ctx.storage.find(key);
            GameState b;
            if (it == ctx.storage.end() || !b.deserialize(it->second) || legendGone(b, kLegendBit + 1) || !legendGone(b, kLegendBit)) ctx.fail(std::string("legends did not return: ") + what);
        };
        const GameState keep = g;
        g = h;
        at(MapId::Town, 5, 12, Dir::Down);
        for (int i = 0; i < 14; ++i) ctx.play({{kA, 2, 110, ("t0_sage" + std::to_string(i)).c_str()}});
        at(MapId::Tower, 4, 3, Dir::Up);
        for (int i = 0; i < 20 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
        for (int i = 0; i < 400 && inBattle(ctx); ++i) ctx.play({{kA, 2, 30, nullptr}});
        ctx.play({{0, 0, 120, nullptr}, {kA, 2, 130, "t1_tower"}});
        for (int i = 0; i < 16; ++i) ctx.play({{kB, 2, 60, nullptr}});
        ctx.play({{kDown, 90, 90, "t2_out"}});
        saved(kAutoKey, "tower");
        ctx.console.goTo(makeEnding(h), 1);
        ctx.storage.erase(kSaveKey);
        for (int i = 0; i < 400 && !ctx.storage.count(kSaveKey); ++i) ctx.play({{kA, 40, 8, nullptr}});
        ctx.play({{0, 0, 190, "t3_ending"}});
        saved(kSaveKey, "ending");
        g = keep;
    }
    // やしろの ぬしと さいせん
    g.party = {lead(SpeciesId::Raiji, 100), lead(SpeciesId::Amateru, 100)};
    at(MapId::Trial, 7, 3, Dir::Up);
    ctx.play({{kA, 2, 60, nullptr}, {kA, 2, 60, "sa_rematch"}, {kA, 2, 50, nullptr}, {kA, 2, 60, "sb_rematch_cutin"}});
    for (int i = 0; i < 20 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
    if (!inBattle(ctx)) ctx.fail("no rematch");
    for (int i = 0; i < 300 && inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
    if (inBattle(ctx)) ctx.fail("rematch did not end");
    at(MapId::Takama, 13, 4, Dir::Right);
    for (int i = 0; i < 20 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
    if (!inBattle(ctx) || ctx.console.audio().music() != &music::rival()) ctx.fail("no minamo rematch");
    GameState a, b;
    a.towerBest = 37;
    if (!b.deserialize(a.serialize()) || b.towerBest != 37 || b.name != a.name) ctx.fail("tower save");
}

// そだてる: なかよし・せいかく・おまもり・なまえ
void raising(Context& ctx) {
    {  // セーブ: なまえ・おまもり・ふるい かたち
        GameState a, b;
        a.party = {makeChibi(SpeciesId::Honoko, 9), makeChibi(SpeciesId::Mebuki, 9)};
        a.party[0].nick = "ぽんた！";
        a.party[0].bond = 123;
        a.party[0].nature = 4;
        a.party[0].charm = CharmId::Kagami;
        a.charms[static_cast<int>(CharmId::Suzu)] = 3;
        if (!b.deserialize(a.serialize()) || b.party.size() != 2) return ctx.fail("raise save");
        const Chibi& c = b.party[0];
        if (c.name() != "ぽんた！" || c.bond != 123 || c.nature != 4 || c.charm != CharmId::Kagami || !b.party[1].nick.empty() ||
            b.charms[static_cast<int>(CharmId::Suzu)] != 3 || b.name != a.name)
            ctx.fail("raise save values");
        const auto old = deserializeParty("0.9.729.20.1.2.0.0.0.1");
        if (old.size() != 1 || !old[0].kira || hearts(old[0]) < 1) ctx.fail("old party without bond");
    }
    {  // はんのうの せりふは 2ぎょう 18もじに おさまる
        auto width = [](const std::string& l) {
            int w = 0, mx = 0, rows = 1;
            for (unsigned char ch : l) {
                if (ch == 10) { w = 0; ++rows; }
                else if ((ch & 0xC0) != 0x80) mx = std::max(mx, ++w);
            }
            return rows > 2 ? 99 : mx;
        };
        std::vector<std::string> bad;
        auto check = [&](const Lines& ls) {
            for (const auto& l : ls)
                if (width(l) > 18 && std::find(bad.begin(), bad.end(), l) == bad.end()) bad.push_back(l);
        };
        size_t longest = 0;
        SpeciesId sp = SpeciesId::Honoko;
        for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i)
            if (speciesDef(static_cast<SpeciesId>(i)).name.size() > longest) {
                longest = speciesDef(static_cast<SpeciesId>(i)).name.size();
                sp = static_cast<SpeciesId>(i);
            }
        GameState g;
        Chibi c = makeChibi(sp, 10);
        for (int m = 0; m < static_cast<int>(MapId::Count); ++m)
            for (int t = 0; t < 4; ++t)
                for (int n = 0; n < kNatureCount; ++n)
                    for (int b : {0, 20, 60, 110, 170, 255}) {
                        g.map = static_cast<MapId>(m);
                        g.tod = static_cast<Tod>(t);
                        c.nature = n;
                        c.bond = b;
                        c.kira = true;
                        c.charm = CharmId::Obi;
                        for (uint32_t s = 0; s < 24; ++s) check(bondLines(g, c, s));
                        check(petLines(c, 0));
                        check(petLines(c, 1));
                    }
        for (const auto& l : bad) ctx.fail("line too long: " + l);
        for (int i = 1; i < kCharmCount; ++i) check({charmDef(static_cast<CharmId>(i)).desc});
    }
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.party = {lead(SpeciesId::Honoko, 30), lead(SpeciesId::Mebuki, 20)};
    g.party[0].bond = 59;
    g.party[0].nature = 5;
    g.charms[static_cast<int>(CharmId::Obi)] = 1;
    g.charms[static_cast<int>(CharmId::Suzu)] = 1;
    auto at = [&](const GameState& s, MapId m, int x, int y, Dir d) {
        GameState t = s;
        t.map = m;
        t.x = x;
        t.y = y;
        t.dir = d;
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 40, nullptr}});
    };
    at(g, MapId::Town, 13, 16, Dir::Down);
    ctx.play({{kDown, 50, 30, "r0_walk"}});  // うしろに だれも ついてこない
    ctx.play({{kStart, 2, 20, nullptr}, {kA, 2, 20, nullptr}, {kA, 2, 20, nullptr}, {kA, 2, 20, "r3_detail"}, {kA, 2, 30, "r4_pet"},
              {0, 0, 40, "r5_pet2"}, {kA, 2, 20, nullptr}, {kA, 2, 60, "r6_look"}, {kA, 2, 20, nullptr}, {kRight, 2, 10, nullptr},
              {kA, 2, 20, "r7_charms"}, {kDown, 2, 10, nullptr}, {kA, 2, 20, "r8_equipped"}, {kRight, 2, 10, nullptr}, {kA, 2, 20, "r9_name"},
              {kA, 2, 10, nullptr}, {kRight, 2, 10, nullptr}, {kA, 2, 10, nullptr}, {kStart, 2, 10, "ra_name2"}, {kA, 2, 30, "rb_named"}});
    ctx.play({{kB, 2, 20, "rc_party"}});
    // だんさを とびおりる・いえに はいる
    at(g, MapId::Route1, 9, 8, Dir::Down);
    ctx.play({{kDown, 140, 20, "rd_route"}});
    // おまもりや
    at(g, MapId::Kawase, 11, 12, Dir::Up);
    ctx.play({{kA, 2, 60, nullptr}, {kA, 2, 60, "re_charmgift"}});
    for (int i = 0; i < 9; ++i) ctx.play({{kA, 2, 50, ("rf_shop" + std::to_string(i)).c_str()}});
    // なかよしの ちから: たおれそうでも ふんばる (なんどか ためす)
    {
        GameState t = g;
        t.party = {makeChibi(SpeciesId::Honoko, 20)};
        t.party[0].charm = CharmId::Obi;
        t.party[0].moves = {MoveId::Hayate, MoveId::None, MoveId::None, MoveId::None};
        BattleSetup b;
        b.enemies = {makeChibi(SpeciesId::Mizuhame, 60)};
        ctx.console.goTo(makeBattle(t, b), 1);
        for (int i = 0; i < 14; ++i) ctx.play({{kA, 2, 30, nullptr}});
        ctx.shot("rg_endure");
        if (!inBattle(ctx)) ctx.fail("charm did not hold");
    }
}

// あそびやすさ: せってい・ひとっとび・オートにっき・ずかんの すみか
void comfort(Context& ctx) {
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.party = {lead(SpeciesId::Honoko, 30)};
    {
        GameState a = g, b;
        a.opt = {2, 1, 1, 0, 1, 0};
        a.visited.set(static_cast<size_t>(MapId::Yomi));
        if (!b.deserialize(a.serialize()) || b.opt.text != 2 || !b.opt.battle || !b.opt.run || b.opt.autosave || b.opt.bgm != 1 ||
            b.opt.se != 0 || !b.visited.test(static_cast<size_t>(MapId::Yomi)) || b.name != "ウリ")
            ctx.fail("option save");
        // ふるい セーブ: しるしの ある さとへ とべる
        GameState o;
        if (!o.deserialize("v=1;m=0;x=13;y=16;d=0;f=127;t=5;p=0.9.729.20.1.2.0.0;w=001;n=ウリ")) ctx.fail("old save");
        if (o.opt.bgm != 3 || !o.opt.autosave || !o.visited.test(static_cast<size_t>(MapId::Town)) || o.visited.test(static_cast<size_t>(MapId::Asahi)))
            ctx.fail("old save options");
        if (o.beat(kTrainerMizuki) != o.visited.test(static_cast<size_t>(MapId::Kawase))) ctx.fail("old save visited");
    }
    int homes = 0;
    for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i) homes += !habitatsOf(static_cast<SpeciesId>(i)).empty();
    if (homes < 60) ctx.fail("habitats " + std::to_string(homes));
    auto field = [&](const GameState& s, MapId m, int x, int y) {
        GameState t = s;
        t.map = m;
        t.x = x;
        t.y = y;
        t.dir = Dir::Down;
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 40, nullptr}});
    };
    auto menu = [&](int n) {
        ctx.play({{kStart, 2, 20, nullptr}});
        for (int i = 0; i < n; ++i) ctx.play({{kDown, 2, 8, nullptr}});
        ctx.play({{kA, 2, 20, nullptr}});
    };
    for (int m = 0; m < 17; ++m) g.visited.set(static_cast<size_t>(m));
    for (int i = 0; i < 90; ++i) (i % 3 ? g.own(static_cast<SpeciesId>(i)) : g.see(static_cast<SpeciesId>(i)));
    // ひとっとび: かぜの しるしと かぜタイプの ちびがみが そろうまでは とべない
    auto tryFly = [&](const GameState& s, const char* shot) {
        ctx.storage.erase(kAutoKey);
        field(s, MapId::Town, 13, 16);
        menu(4);
        ctx.play({{0, 0, 60, shot}});
        for (int i = 0; i < 3; ++i) ctx.play({{kDown, 2, 8, nullptr}});
        ctx.play({{kA, 2, 300, nullptr}});
        GameState a;
        if (loadGame(ctx.console, a, kAutoKey) && a.map != MapId::Town) ctx.fail(std::string("could fly: ") + shot);
    };
    g.party.push_back(lead(SpeciesId::Ootengu, 40));
    tryFly(g, "tb_nobadge");
    for (int i = 0; i <= kTrainerSoramaru; ++i) g.beaten.set(static_cast<size_t>(i));
    g.sato.memo = kMemoIntro;  // もりの こえは もう きいた
    g.party.pop_back();
    tryFly(g, "tc_nowind");
    g.party.push_back(lead(SpeciesId::Ootengu, 40));
    ctx.storage.erase(kAutoKey);
    field(g, MapId::Town, 13, 16);
    menu(4);
    for (int i = 0; i < 7; ++i) ctx.play({{kDown, 2, 8, nullptr}});
    ctx.play({{kDown, 2, 20, "t0_fly"}, {kA, 2, 18, "td_mount"}, {0, 0, 22, "t1_flying"}, {0, 0, 60, "te_sky"}});
    ctx.play({{0, 0, 76, nullptr}, {0, 0, 14, "t2_landing"}, {0, 0, 60, "t3_landed"}});
    GameState a;
    if (!loadGame(ctx.console, a, kAutoKey) || a.map != MapId::Narukami) ctx.fail("fly or autosave");
    if (!ctx.storage[kSaveKey].empty() && ctx.storage[kSaveKey] == ctx.storage[kAutoKey]) ctx.fail("autosave overwrote the report");
    menu(2);  // カーソルは ひとっとびに のこっている
    ctx.play({{0, 0, 5, "t4_option"}, {kRight, 2, 10, nullptr}, {kDown, 2, 8, nullptr}, {kRight, 2, 10, nullptr}, {kDown, 2, 8, nullptr}, {kRight, 2, 10, nullptr},
              {kUp, 2, 8, nullptr}, {kUp, 2, 8, nullptr}, {kUp, 2, 8, nullptr}, {kLeft, 2, 10, "t5_option2"}});
    if (MessageBox::speed() != 2) ctx.fail("text speed not applied");
    ctx.play({{kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    field(g, MapId::Town, 13, 16);
    if (MessageBox::speed() != 1) ctx.fail("text speed not restored");
    menu(2);
    ctx.play({{kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr},
              {kDown, 2, 8, nullptr}, {kDown, 2, 8, nullptr}, {kA, 2, 20, "t6_habitat"}, {kSelect, 2, 20, "t7_filter"}, {kSelect, 2, 20, "t8_filter2"},
              {kSelect, 2, 10, nullptr}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    // タイトル: オートの つづき
    ctx.console.goTo(makeTitle(), 1);
    ctx.play({{0, 0, 40, nullptr}, {kStart, 2, 20, "t9_title"}});
    // しつないと あなの なかでは とべない
    field(g, MapId::Home, 3, 4);
    menu(4);
    ctx.play({{0, 0, 40, "ta_nofly"}});
    // みちや もりへも とべる (いわあなへは とべない)
    for (int i = 0; i < static_cast<int>(MapId::Count); ++i) g.visited.set(static_cast<size_t>(i));
    int k = 0;
    for (const auto& f : flySpots()) {
        ctx.storage.erase(kAutoKey);
        field(g, MapId::Town, 13, 16);
        menu(4);
        for (int i = 0; i < k; ++i) ctx.play({{kDown, 2, 4, nullptr}});
        if (k == 10) ctx.shot("tf_all");
        ctx.play({{kA, 2, 80, nullptr}, {kA, 2, 90, nullptr}});
        GameState b;
        if (!loadGame(ctx.console, b, kAutoKey) || b.map != f.map) ctx.fail("fly to " + std::string(mapDef(f.map).name));
        ++k;
    }
}

// ばしょごとの バトルの はいけいと、カットイン
void stages(Context& ctx) {
    const MapId maps[] = {MapId::Route1, MapId::Kawase, MapId::Forest, MapId::FireMt, MapId::Pass, MapId::Mine,
                          MapId::Kazahaya, MapId::Shirayuki, MapId::Lake, MapId::Yomi, MapId::Asahi, MapId::Takama,
                          MapId::Iwayado, MapId::Trial, MapId::FireTrial, MapId::NightTrial};
    int k = 0;
    for (MapId m : maps) {
        GameState g;
        g.name = "ウリ";
        g.party = {makeChibi(SpeciesId::Honoko, 30)};
        BattleSetup b;
        b.map = m;
        b.enemies = {makeChibi(SpeciesId::Kagamimochi, 30)};
        ctx.console.goTo(makeBattle(g, b), 1);
        const std::string p = "y" + std::to_string(k / 10) + std::to_string(k % 10);
        ++k;
        ctx.play({{0, 0, 150, p.c_str()}});
    }
    // でんせつに はなしかける → カットイン → バトル
    GameState g;
    g.name = "ウリ";
    g.party = {lead(SpeciesId::Mizuhame, 70)};
    for (int i = 0; i < 79; ++i) g.beaten.set(static_cast<size_t>(i));
    g.beaten.set(kClearBit);
    g.beaten.set(kShadeIntroBit);
    for (int mi = 0; mi < static_cast<int>(MapId::Count); ++mi) {
        const auto& L = mapDef(static_cast<MapId>(mi)).legends;
        if (L.empty() || (L[0].show && !L[0].show(g))) continue;
        g.map = static_cast<MapId>(mi);
        g.x = L[0].x;
        g.y = L[0].y + 1;
        g.dir = Dir::Up;
        break;
    }
    ctx.console.goTo(makeField(g, false), 1);
    ctx.play({{0, 0, 40, nullptr}});
    bool song = false;
    for (int i = 0; i < 40 && !song; ++i) {
        ctx.play(Context::spamA(1, 10));
        song = ctx.console.audio().music() == &music::legend();
    }
    if (!song) ctx.fail("no legend song");
    ctx.play({{0, 0, 24, "z1_cutin"}, {0, 0, 22, "z2_cutin"}, {0, 0, 90, "z3_legend"}});
    if (!inBattle(ctx)) ctx.fail("no legend battle after cut-in");
    // いろいろな あいて: きょくと カットイン
    const struct { MapId m; int trainer; const Song* song; const char* name; } foes[] = {
        {MapId::Trial, kTrainerMizuki, &music::boss(), "z4"},
        {MapId::Pass, kTrainerMinamo2, &music::rival(), "z5"},
        {MapId::Mine, kTrainerMukuro, &music::boss(), "z6"},
        {MapId::Takama, kTrainerYasomaga, &music::lastBoss(), "z7"},
        {MapId::Mine, 28, &music::magatsu(), "z8"}};
    for (const auto& f : foes) {
        GameState t;
        t.name = "ウリ";
        t.own(SpeciesId::Honoko);
        t.party = {lead(SpeciesId::Mizuhame, 70)};
        for (int i = 0; i < f.trainer; ++i) t.beaten.set(static_cast<size_t>(i));
        t.beaten.set(kTrialBit);
        for (int mi = 0; mi < static_cast<int>(MapId::Count); ++mi)
            for (const auto& n : mapDef(static_cast<MapId>(mi)).npcs)
                if (n.trainer == f.trainer) {
                    t.map = static_cast<MapId>(mi);
                    t.x = n.x + (n.dir == Dir::Right) - (n.dir == Dir::Left);
                    t.y = n.y + (n.dir == Dir::Down) - (n.dir == Dir::Up);
                    t.dir = n.dir == Dir::Down ? Dir::Up : n.dir == Dir::Up ? Dir::Down : n.dir == Dir::Left ? Dir::Right : Dir::Left;
                }
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 40, nullptr}});
        bool on = false;
        for (int i = 0; i < 60 && !on; ++i) {
            ctx.play(Context::spamA(1, 10));
            on = ctx.console.audio().music() == f.song;
        }
        if (!on) ctx.fail(std::string("song: ") + f.name);
        ctx.play({{0, 0, 45, (std::string(f.name) + "_cutin").c_str()}, {0, 0, 90, (std::string(f.name) + "_battle").c_str()}});
        if (!inBattle(ctx)) ctx.fail(std::string("cut-in battle: ") + f.name);
    }
}

// ずらっと ならべて みる (ふつう と きらめき)
class Gallery final : public Scene {
public:
    explicit Gallery(int from) : from_(from) {}
    void update(Console&) override {}
    void draw(Console&, Screen& s) override {
        s.fillRect(0, 0, kScreenW, kScreenH, hex(0xD8E8D0));
        for (int i = 0; i < 28 && from_ + i < static_cast<int>(SpeciesId::Count); ++i) {
            const auto sp = static_cast<SpeciesId>(from_ + i);
            const int x = (i % 4) * 60, y = (i / 4) * 41;
            drawChibi(s, sp, x - 1, y + 4);
            drawChibi(s, sp, x + 27, y + 4, 1, false, kClear, 1 << 20, true);
        }
    }

private:
    int from_;
};

// とけい: じかんたいの いろ・であい、きらめく ちびがみ
void living(Context& ctx) {
    const struct { int h; Tod t; } hours[] = {{4, Tod::Night}, {5, Tod::Morning}, {9, Tod::Day}, {16, Tod::Evening}, {19, Tod::Night}, {0, Tod::Night}};
    for (const auto& x : hours)
        if (todOf(x.h) != x.t) ctx.fail("tod " + std::to_string(x.h));
    for (const auto& gst : todGuests()) {
        const auto& base = mapDef(gst.map).encounters;
        if (base.empty()) ctx.fail("tod guest on a map without encounters");
        for (const auto& e : base)
            if (e.species == gst.species) ctx.fail("tod guest already lives there: " + std::string(speciesDef(gst.species).name));
        if (encountersAt(gst.map, gst.tod).size() != base.size() + 1) ctx.fail("tod guest count");
    }
    for (int p = 0; p < 7; ++p) {
        ctx.console.goTo(std::make_unique<Gallery>(p * 28), 1);
        ctx.play({{0, 0, 40, ("kira" + std::to_string(p)).c_str()}});
    }
    // きらめきは ひとめで わかるくらい いろが ちがう
    for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i) {
        static Screen a, b;
        a.clear(kClear);
        b.clear(kClear);
        drawChibi(a, static_cast<SpeciesId>(i), 0, 0);
        drawChibi(b, static_cast<SpeciesId>(i), 0, 0, 1, false, kClear, 1 << 20, true);
        int px = 0, diff = 0;
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x) {
                const Color p = a.get(x, y), q = b.get(x, y);
                if (p & kClear) continue;
                ++px;
                int d = 0;
                for (int sh : {0, 5, 10}) d += std::abs(((p >> sh) & 31) - ((q >> sh) & 31));
                diff += d >= 8;
            }
        if (diff * 100 < px * 25) ctx.fail("kira looks the same: " + std::string(speciesDef(static_cast<SpeciesId>(i)).name) + " " + std::to_string(diff * 100 / std::max(1, px)) + "%");
    }
    // セーブ: きらめきが のこる
    {
        GameState a, b;
        a.party = {makeChibi(SpeciesId::Honoko, 9), makeChibi(SpeciesId::Mebuki, 9)};
        a.party[1].kira = true;
        a.own(a.party[1]);
        if (!b.deserialize(a.serialize()) || b.party[0].kira || !b.party[1].kira || !b.kira.test(static_cast<size_t>(SpeciesId::Mebuki)))
            ctx.fail("kira save");
        if (b.name != a.name) ctx.fail("kira save name");
    }
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.party = {lead(SpeciesId::Uribo, 20), lead(SpeciesId::Homurako, 30)};
    g.party[0].kira = true;
    g.own(g.party[0]);
    const struct { int h; MapId m; int x, y; const char* shot; } scenes[] = {
        {6, MapId::Town, 13, 12, "u0_morning"}, {12, MapId::Town, 13, 12, "u1_day"}, {17, MapId::Town, 13, 12, "u2_evening"},
        {21, MapId::Town, 13, 12, "u3_night"}, {21, MapId::Kawase, 12, 9, "u4_night_kawase"}, {22, MapId::Shirayuki, 11, 20, "u5_night_snow"}};
    for (const auto& sc : scenes) {
        uri::test::g_hour = sc.h;
        g.map = sc.m;
        g.x = sc.x;
        g.y = sc.y;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 60, sc.shot}});
    }
    ctx.play({{kStart, 2, 20, "u6_menu"}, {kA, 2, 30, "u7_party"}, {kB, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 20, nullptr}});
    for (int i = 0; i < kZukanSize; ++i)
        if (speciesAtZukan(i + 1) == SpeciesId::Uribo) {
            for (int k = 0; k < i; ++k) ctx.play({{kDown, 2, 3, nullptr}});
            break;
        }
    ctx.play({{0, 0, 10, "u8_zukan"}, {kStart, 2, 10, "u9_zukan_normal"}, {kB, 2, 10, nullptr}});
    BattleSetup b;
    b.tod = Tod::Night;
    b.enemies = {makeChibi(SpeciesId::Houhou, 5)};
    b.enemies[0].kira = true;
    ctx.console.goTo(makeBattle(g, b), 1);
    ctx.play({{0, 0, 50, "ua_kira"}, {0, 0, 230, "ub_kira2"}});
    uri::test::g_hour = 9;
}

void tactics(Context& ctx) {
    // セーブ: じょうたいが のこる / ふるい セーブ (8こ・どうぐ 2つ) も よめる
    {
        Chibi c = makeChibi(SpeciesId::Honoko, 20);
        c.status = Status::Poison;
        const auto back = deserializeParty(serializeParty({c}));
        if (back.size() != 1 || back[0].status != Status::Poison) ctx.fail("status save roundtrip");
        const auto old = deserializeParty("0.5.125.10.0.1.-1.-1,1.7.343.12.0.10.4.-1");
        if (old.size() != 2 || old[0].status != Status::None || old[1].level != 7) ctx.fail("old party save");
        GameState a, b;
        a.item(ItemId::Dango) = 3;
        std::string t = a.serialize();
        const size_t i = t.find(";i="), e = t.find(';', i + 1);
        t = t.substr(0, i) + ";i=7.4" + t.substr(e);
        if (!b.deserialize(t) || b.item(ItemId::Dango) != 7 || b.item(ItemId::Yakusou) != 4 || b.item(ItemId::Mannouyaku) != 0)
            ctx.fail("old item save");
    }
    // くすり
    {
        std::string n;
        Chibi c = makeChibi(SpeciesId::Honoko, 40);
        c.status = Status::Burn;
        if (applyMedicine(ItemId::Yakusou, c, n)) ctx.fail("yakusou at full hp");
        if (!applyMedicine(ItemId::Dokudamicha, c, n) || c.status != Status::None) ctx.fail("dokudamicha");
        c.hp = 0;
        if (applyMedicine(ItemId::Mannouyaku, c, n)) ctx.fail("mannouyaku on fainted");
        if (!applyMedicine(ItemId::Kitsuke, c, n) || c.hp != c.maxHp() / 2) ctx.fail("kitsuke");
        c.status = Status::Sleep;
        if (!applyMedicine(ItemId::Mannouyaku, c, n) || c.hp != c.maxHp() || c.status != Status::None) ctx.fail("mannouyaku");
    }
    // わざの おぼえる じゅんばん
    for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i) {
        const auto& l = speciesDef(static_cast<SpeciesId>(i)).learn;
        bool attack = false;
        for (size_t k = 1; k < l.size(); ++k)
            if (l[k].level < l[k - 1].level) ctx.fail("learn order: " + std::string(speciesDef(static_cast<SpeciesId>(i)).name));
        for (int lv : {5, 20, 40, 70}) {
            attack = false;
            for (auto m : makeChibi(static_cast<SpeciesId>(i), lv).moves)
                if (m != MoveId::None && moveDef(m).power > 0) attack = true;
            if (!attack) ctx.fail("no attack move: " + std::string(speciesDef(static_cast<SpeciesId>(i)).name) + " Lv" + std::to_string(lv));
        }
    }
    // バトルで それぞれの じょうたいを つける
    const MoveId mv[] = {MoveId::Dokukemuri, MoveId::Uzumibi, MoveId::Biribiri, MoveId::Komoriuta, MoveId::Shimobashira};
    for (int k = 0; k < 5; ++k) {
        GameState g;
        g.name = "ウリ";
        g.playFrames = 1000u + static_cast<uint32_t>(k);
        g.party = {makeChibi(SpeciesId::Mizuhame, 60), makeChibi(SpeciesId::Honoko, 30)};
        g.party[0].moves = {mv[k], MoveId::Hayate, MoveId::Suiageru, MoveId::Izuminomegumi};
        g.party[0].status = static_cast<Status>(k + 1);
        g.party[0].sleepTurns = 1;
        g.party[0].hp = 90;
        for (int i = 0; i < kItemCount; ++i) g.items[i] = 3;
        BattleSetup b;
        b.enemies = {makeChibi(SpeciesId::Kagamimochi, 55)};
        ctx.console.goTo(makeBattle(g, b), 1);
        ctx.play({{0, 0, 90, nullptr}});
        ctx.play(Context::spamA(2, 90));
        const std::string p = "x" + std::to_string(k);
        const std::string m = p + "_menu", h = p + "_status", i1 = p + "_bag", i2 = p + "_target", i3 = p + "_healed";
        ctx.play({{kA, 2, 30, m.c_str()}, {kA, 2, 40, nullptr}, {0, 0, 700, h.c_str()}});
        ctx.play({{kDown, 2, 8, nullptr}, {kA, 2, 20, nullptr}, {kDown, 2, 8, nullptr}, {kDown, 2, 8, i1.c_str()},
                  {kA, 2, 20, i2.c_str()}, {kA, 2, 700, i3.c_str()}});
    }
    // だんごや: しるしが ふえると しなものが ふえる。フィールドの バッグと なかま
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {makeChibi(SpeciesId::Ukanobi, 60), makeChibi(SpeciesId::Mizuhame, 60)};
        g.party[0].status = Status::Poison;
        g.party[1].hp = 0;
        g.money = 9000;
        for (int i = 0; i < kItemCount; ++i) g.items[i] = 2;
        for (int i = 0; i < 80; ++i) g.beaten.set(static_cast<size_t>(i));
        g.map = MapId::Town;
        g.x = 10;
        g.y = 5;
        g.dir = Dir::Up;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 30, "xa_shop"}});
        for (int i = 0; i < 6; ++i) ctx.play({{kDown, 2, 8, nullptr}});
        ctx.play({{kA, 2, 20, "xb_shop_qty"}, {kB, 2, 10, nullptr}, {kB, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}});
        ctx.play({{kStart, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 20, nullptr}, {kDown, 2, 8, nullptr},
                  {kDown, 2, 8, "xc_bag"}, {kA, 2, 20, "xd_party"}, {kA, 2, 20, "xe_cured"}});
    }
}

void run(Context& ctx) {
    checkMusic(ctx);
    checkSpecies(ctx);
    if (!ctx.bootCart("やおよろず")) return;
    ctx.shot("13_cart_title");

    const uint16_t A = kA, U = kUp, D = kDown, L = kLeft, R = kRight, S = kStart;
    // --- はじめから: なまえ → いえ → むら → きたの もん → メニュー → たびにっき ---------
    std::vector<Step> script = {
        {S, 2, 30, "20_title_menu"},
        {A, 2, 80, "21_intro"},
        {A, 2, 90, nullptr}, {A, 2, 90, "22_intro_spirit"}, {A, 2, 90, nullptr}, {A, 2, 90, nullptr},
        {A, 2, 30, "23_name_entry"},
        {R, 2, 8, nullptr}, {R, 2, 8, nullptr}, {A, 2, 8, nullptr},              // ウ
        {D, 2, 8, nullptr}, {D, 2, 8, nullptr}, {D, 2, 8, nullptr}, {D, 2, 8, nullptr},
        {L, 2, 8, nullptr}, {A, 2, 20, "24_name_typed"},                          // リ
        {S, 2, 8, nullptr}, {A, 2, 90, "25_name_done"},
        {A, 2, 90, nullptr}, {A, 2, 120, "26_home"},
        {D, 16, 10, nullptr},                                                     // (8,4) へ
        {L, 23, 10, "27_near_mom"},                                               // (7,4) へ
        {A, 2, 80, "28_talk_mom"}, {A, 2, 80, nullptr}, {A, 2, 80, nullptr}, {A, 2, 20, nullptr},
        {D, 23, 10, nullptr},                                                     // (7,5)
        {L, 55, 10, "29_on_mat"},                                                 // (4,5)
        {D, 10, 60, "30_town"},
        {D, 33, 0, nullptr}, {D, 12, 0, "31_jump"}, {0, 0, 30, nullptr},          // だんさを とびおりる
        {L, 87, 10, nullptr},                                                     // (13,11)
        {U, 152, 10, "32_gate_exclaim"},
        {0, 0, 40, nullptr}, {A, 2, 60, "33_gate_talk"}, {A, 2, 80, nullptr}, {A, 2, 80, nullptr},
        {A, 2, 40, "34_pushed_back"},
        {S, 2, 20, "35_menu"},
        {U, 2, 8, nullptr}, {U, 2, 8, nullptr}, {U, 2, 8, nullptr}, {U, 2, 8, nullptr},  // じぶんの なまえ
        {A, 2, 20, "36_card"}, {kB, 2, 10, nullptr},
        {D, 2, 8, nullptr}, {A, 2, 60, "37_report_ask"},
        {A, 2, 80, "38_report_done"}, {A, 2, 30, nullptr},
    };
    ctx.play(script);

    // --- いえの ふとんで ねる -------------------------------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = 0;  // おばばに あう まえでも ねられること
        g.map = MapId::Home;
        g.x = 8;
        g.y = 3;
        g.dir = Dir::Up;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 60, "30_home_futon"}});
        ctx.play({{kA, 2, 60, "31_futon_a"}, {kA, 2, 60, "32_futon_ask"}, {kA, 2, 140, "33_slept"}});
        ctx.play(Context::spamA(2, 60, "34_morning"));
    }

    // --- ぎしきの ひ: やしろで おばばに はなしかける -----------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2;
        g.map = MapId::Shrine;
        g.x = 4;
        g.y = 3;
        g.dir = Dir::Up;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 60, "40_shrine_day2"}});
        ctx.play(Context::spamA(5, 70, "41_choose"));
        ctx.play({{R, 2, 20, "42_choose_right"}, {A, 2, 70, "43_confirm"}, {A, 2, 80, "44_got_starter"}});
        ctx.play(Context::spamA(4, 80, "45_rival_lines"));
        ctx.play({{0, 0, 100, "46_battle_intro"}});
        ctx.play(Context::spamA(4, 80, "47_battle_command"));
        ctx.play({{A, 2, 20, "48_moves"}});
        // あとは A を おしつづけて しょうぶを すすめる
        for (int i = 0; i < 40; ++i) ctx.play({{A, 2, 60, i == 3 ? "49_battle_mid" : nullptr}});
        ctx.play({{0, 0, 60, "50_after_rival"}});
        ctx.play(Context::spamA(16, 80, "51_after_rival_end"));
        ctx.play({{S, 2, 20, nullptr}, {A, 2, 30, "52_party"}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
    }
    // --- こみちの くさむらで やせいの ちびがみ ----------------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Mebuki, 6)};
        g.map = MapId::Route1;
        g.x = 4;
        g.y = 16;
        g.dir = Dir::Down;
        ctx.console.goTo(makeField(g, true), 1);
        ctx.play({{0, 0, 60, "60_route"}});
        // くさむらを いったり きたり して であうまで
        bool met = false;
        for (int i = 0; i < 40 && !met; ++i) {
            ctx.play({{(i % 2) ? U : D, 18, 4, nullptr}});
            met = inBattle(ctx);
        }
        if (!met) ctx.fail("no wild encounter");
        ctx.play({{0, 0, 90, "61_wild_intro"}});
        ctx.play(Context::spamA(2, 80, "62_wild_command"));
        for (int i = 0; i < 30; ++i) ctx.play({{A, 2, 60, i == 2 ? "63_wild_mid" : nullptr}});
        ctx.play({{0, 0, 60, "64_after_wild"}});
    }

    // --- どうぐ: いれかえ → おだんごを さしだして なかまに する ---------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Mebuki, 12), lead(SpeciesId::Honoko, 9)};
        g.item(ItemId::Dango) = 8;
        g.item(ItemId::Yakusou) = 2;
        g.party[0].hp -= 9;
        g.map = MapId::Route1;
        g.x = 4;
        g.y = 16;
        g.playFrames = 777;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, nullptr}, {S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "70_field_bag"}});
        ctx.play({{D, 2, 10, nullptr}, {A, 2, 30, "71_field_yakusou"}, {A, 2, 30, "72_field_healed"}});
        ctx.play({{kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
        bool met = false;
        for (int i = 0; i < 60 && !met; ++i) {
            ctx.play({{(i % 2) ? U : D, 18, 4, nullptr}});
            met = inBattle(ctx);
        }
        if (!met) ctx.fail("no wild encounter (2)");
        ctx.play({{0, 0, 90, nullptr}});
        ctx.play(Context::spamA(2, 80, "73_command"));
        // なかま → ほのこに いれかえ
        ctx.play({{R, 2, 20, nullptr}, {A, 2, 30, "74_switch"}, {D, 2, 10, nullptr}, {A, 2, 120, "75_switching"}});
        ctx.play({{0, 0, 400, "76_switched"}});
        // どうぐ → おだんご を なんども さしだす
        ctx.play({{D, 2, 10, nullptr}, {L, 2, 10, nullptr}, {A, 2, 30, "77_battle_bag"}});
        for (int i = 0; i < 8; ++i) {
            if (i > 0) ctx.play({{A, 2, 30, nullptr}});
            ctx.play({{A, 2, 0, nullptr}});
            static const char* const film[] = {"78a", "78b", "78c", "78d", "78e", "78f", "78g", "78h", "78i", "78j",
                                               "78k", "78l", "78m", "78n", "78o", "78p", "78q", "78r", "78s", "78t"};
            for (int k = 0; k < 20; ++k) ctx.play({{0, 0, 26, i == 0 ? film[k] : nullptr}});
            if (!inBattle(ctx)) {
                std::printf("  caught after %d offers\n", i + 1);
                break;
            }
        }
        ctx.play({{0, 0, 120, "80_after_catch"}, {S, 2, 20, nullptr}, {A, 2, 30, "81_party"}});
    }

    // --- だんごやで かいもの → こみちで ケンタに みつかる ----------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Mebuki, 12)};
        g.map = MapId::Town;
        g.x = 10;
        g.y = 6;
        g.dir = Dir::Up;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, "82_stall"}, {U, 4, 30, nullptr}, {A, 2, 60, "83_merchant"}, {A, 2, 30, "84_shop"}});
        ctx.play({{A, 2, 20, nullptr}, {U, 2, 10, nullptr}, {U, 2, 10, "85_qty"}, {A, 2, 20, "86_bought"}});
        ctx.play({{kB, 2, 30, nullptr}, {A, 2, 30, nullptr}, {A, 2, 30, nullptr}});
        ctx.play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "87_card"}});
        ctx.play({{kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});

        GameState r = g;
        r.map = MapId::Route1;
        r.x = 9;
        r.y = 10;
        ctx.console.goTo(makeField(r, false), 1);
        ctx.play({{0, 0, 40, nullptr}, {U, 50, 0, nullptr}, {0, 0, 20, "88_spotted"}, {0, 0, 50, "89_approach"}});
        ctx.play(Context::spamA(3, 60, "90_trainer_talk"));
        ctx.play({{0, 0, 120, "91_trainer_battle"}});
        static const char* const bfilm[] = {"95a", "95b", "95c", "95d", "95e", "95f", "95g", "95h", "95i", "95j",
                                            "95k", "95l", "95m", "95n", "95o", "95p", "95q", "95r", "95s", "95t",
                                            "95u", "95v", "95w", "95x", "95y"};
        for (int i = 0; i < 50; ++i) ctx.play({{A, 2, 50, (i % 2) ? bfilm[i / 2] : nullptr}});
        ctx.play({{0, 0, 80, "92_after_trainer"}, {L, 2, 20, nullptr}, {A, 2, 80, "93_talk_again"}, {A, 2, 40, nullptr}, {A, 2, 40, nullptr}});
        ctx.play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr},
                  {A, 2, 30, "94_card_after"}});
        ctx.play({{kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }


    // --- しんか -------------------------------------------------------------------
    evolveBattle(ctx, false, "a0_evolve");
    stages(ctx);
    living(ctx);
    tactics(ctx);
    evolveBattle(ctx, true, "a1_evolve_stop");
    evolveBattle(ctx, false, "a2_evolve_bench", true);
    moveFx(ctx);

    // --- わざが いっぱいの ときに あたらしい わざ → わすれる わざを えらぶ ---------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Homurako, 19)};
        g.party[0].exp = expForLevel(20) - 1;
        g.map = MapId::Route1;
        g.x = 4;
        g.y = 16;
        BattleSetup b;
        b.enemies = {makeChibi(SpeciesId::Koromochi, 3)};
        ctx.console.goTo(makeBattle(g, b), 1);
        ctx.play({{0, 0, 120, nullptr}});
        static const char* const film[] = {"c0", "c1", "c2", "c3", "c4", "c5", "c6", "c7", "c8", "c9", "c10", "c11",
                                           "c12", "c13", "c14", "c15", "c16", "c17", "c18", "c19"};
        for (int i = 0; i < 20; ++i) ctx.play({{A, 2, 45, film[i]}});
        ctx.play({{0, 0, 120, nullptr}});
        ctx.play(Context::spamA(4, 60, nullptr));
        ctx.play({{S, 2, 20, nullptr}, {A, 2, 30, "c20_party"}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
    }

    // --- もりの ちびがみ どうしの バトル (え の かくにん) -----------------------------------
    {
        static const SpeciesId pairs[][2] = {{SpeciesId::Ootengu, SpeciesId::Uribo},
                                             {SpeciesId::Mitama, SpeciesId::Ponpoko},
                                             {SpeciesId::Gooujishi, SpeciesId::Hikaribotaru}};
        static const char* const names[] = {"d0_battle", "d1_battle", "d2_battle"};
        for (int k = 0; k < 3; ++k) {
            GameState g;
            g.name = "ウリ";
            g.flags = kFlagGotStarter;
            g.party = {lead(pairs[k][0], 40)};
            BattleSetup b;
            b.enemies = {makeChibi(pairs[k][1], 10)};
            ctx.console.goTo(makeBattle(g, b), 1);
            ctx.play({{0, 0, 120, nullptr}, {A, 2, 80, nullptr}, {A, 2, 30, names[k]}});
        }
    }

}

void runForest(Context& ctx) {
    if (!ctx.bootCart("やおよろず")) return;
    [[maybe_unused]] const uint16_t A = kA, U = kUp, D = kDown, L = kLeft, R = kRight, S = kStart;

    // --- がけくずれ → ちびがみの もり -------------------------------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Honoko, 15)};
        g.party[0].exp = expForLevel(16) - 1;
        g.map = MapId::Route1;
        g.x = 9;
        g.y = 3;
        g.dir = Dir::Up;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, nullptr}, {U, 40, 20, "b0_rocks"}});
        g.beaten = 7;  // こみちの 3にんに かった
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, "b1_rocks_gone"}, {U, 60, 120, "b2_forest"}});
        // もりの こみちを のぼって タロウに みつかる → バトル → しんか
        bool met = false;
        for (int i = 0; i < 30 && !met; ++i) {
            ctx.play({{U, 16, 6, nullptr}});
            met = inBattle(ctx);
            if (!met) {
                ctx.play({{0, 0, 60, nullptr}});
                met = inBattle(ctx);
            }
            if (!met && i == 4) ctx.shot("b3_forest_mid");
        }
        if (!met) {
            // みつかって はなしかけられている (かいわ) かもしれない
            ctx.play(Context::spamA(3, 60, nullptr));
            ctx.play({{0, 0, 120, nullptr}});
            met = inBattle(ctx);
        }
        if (!met) ctx.fail("forest trainer battle did not start");
        ctx.shot("b4_forest_battle");
        for (int i = 0; i < 40; ++i) ctx.play({{A, 2, 50, i == 20 ? "b5_forest_battle_mid" : nullptr}});
        ctx.play({{0, 0, 300, "b6_after"}});
        ctx.play(Context::spamA(6, 60, "b7_after2"));
        ctx.play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "b8_zukan"},
                  {D, 2, 10, nullptr}, {A, 2, 20, "b9_zukan_homurako"}, {R, 2, 10, nullptr}, {R, 2, 10, nullptr},
                  {R, 2, 10, nullptr}, {R, 2, 10, nullptr}, {R, 2, 10, nullptr}, {D, 2, 10, "b10_zukan_chunpi"},
                  {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

    // --- もり → かわせの さと → みずの やしろ の しれん -----------------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Narukami, 30), lead(SpeciesId::Himorogi, 30)};
        g.beaten = 0x7F;  // こみちと もりの ひとたちに かった
        g.map = MapId::Forest;
        g.x = 3;
        g.y = 3;
        g.dir = Dir::Left;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 40, nullptr}, {L, 50, 120, "e0_kawase"}});
        {
            GameState k = g;
            k.map = MapId::Kawase;
            k.x = 12;
            k.y = 9;
            ctx.console.goTo(makeField(k, false), 1);
            ctx.play({{0, 0, 40, "e0b_kawase_center"}});
            k.y = 15;
            ctx.console.goTo(makeField(k, false), 1);
            ctx.play({{0, 0, 40, "e0c_kawase_south"}});
        }
        // やしろの なかから はじめる
        GameState t = g;
        t.map = MapId::Trial;
        t.x = 7;
        t.y = 6;
        t.dir = Dir::Up;
        t.beaten.set(kTrialBit);
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 40, "e1_trial"}, {U, 16, 60, "e2_spotted"}});
        ctx.play(Context::spamA(3, 60, nullptr));
        ctx.play({{0, 0, 120, nullptr}});
        if (!inBattle(ctx)) ctx.fail("trial apprentice battle did not start");
        for (int i = 0; i < 30; ++i) ctx.play({{A, 2, 50, nullptr}});
        ctx.play({{0, 0, 100, "e3_after_kou"}});
        ctx.play(Context::spamA(3, 60, nullptr));
        // かんぬしの まえまで あるいて はなしかける
        ctx.play({{U, 16, 10, nullptr}, {U, 16, 10, nullptr}, {U, 16, 20, "e4_before_mizuki"}});
        ctx.play(Context::spamA(4, 70, "e5_mizuki_talk"));
        ctx.play({{0, 0, 120, nullptr}});
        if (!inBattle(ctx)) ctx.fail("mizuki battle did not start");
        static const char* const film[] = {"e6a", "e6b", "e6c", "e6d", "e6e", "e6f", "e6g", "e6h", "e6i", "e6j"};
        for (int i = 0; i < 80 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, (i >= 10 && i < 20) ? film[i - 10] : nullptr}});
        if (inBattle(ctx)) ctx.fail("mizuki battle did not end");
        ctx.play({{0, 0, 100, "e7_after_mizuki"}, {A, 2, 80, "e8_mizuki_after"}});
        for (int i = 0; i < 8; ++i) ctx.play({{kB, 2, 40, nullptr}});
        ctx.play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr},
                  {A, 2, 30, "e9_card_badge"}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

    // --- てもちが 6たいで つかまえる → おやしろへ。おやしろの がめん、にがす ---------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        for (SpeciesId sp : {SpeciesId::Honoko, SpeciesId::Mebuki, SpeciesId::Shizumaru, SpeciesId::Chunpi,
                             SpeciesId::Donguri, SpeciesId::Moguchi})
            g.party.push_back(lead(sp, 50));
        g.box = {makeChibi(SpeciesId::Kawappa, 12)};
        g.item(ItemId::Dango) = 20;
        g.own(SpeciesId::Koromochi);  // まえにも なかまに した → おだんごの しるし
        g.map = MapId::Kawase;
        g.x = 10;
        g.y = 7;
        g.dir = Dir::Up;
        BattleSetup b;
        b.enemies = {makeChibi(SpeciesId::Koromochi, 2)};
        ctx.console.goTo(makeBattle(g, b), 1);
        ctx.play({{0, 0, 120, nullptr}});
        // どうぐ に カーソルを あわせて、あとは A だけ (なんども おだんごを さしだす)
        ctx.play({{kA, 2, 60, nullptr}, {kA, 2, 60, nullptr}, {kB, 2, 20, nullptr}, {kDown, 2, 20, nullptr}});
        for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{kA, 2, 40, i == 2 ? "g0_dango" : nullptr}});
        if (inBattle(ctx)) ctx.fail("box catch battle did not end");
        ctx.play({{0, 0, 60, "g1_after"}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
        // かんばんを しらべて おやしろへ
        ctx.play({{kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {0, 0, 20, "g2_box"}});
        ctx.play({{kRight, 2, 20, "g3_box_right"}, {kDown, 2, 10, nullptr}, {kA, 2, 20, "g4_box_pop"},
                  {kDown, 2, 10, nullptr}, {kA, 2, 20, "g5_release_ask"}, {kA, 2, 20, "g6_released"}});
        // ひだり: あずける
        ctx.play({{kLeft, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 20, nullptr}, {kA, 2, 20, "g7_deposit"},
                  {0, 0, 100, "g8_box_after"}, {kB, 2, 30, nullptr}});
        // なかま がめんの ポップアップ
        ctx.play({{kStart, 2, 20, nullptr}, {kA, 2, 30, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 20, "g9_party_pop"},
                  {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, "h0_swap_pick"},
                  {kA, 2, 30, "h1_swapped"}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

    // --- だい1しょう: いなほの あぜみち → ひのもと まち → ひの しるし ---------------------------
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Mizuhame, 40), lead(SpeciesId::Narukami, 40)};
        g.beaten = 0x1FF;  // みずの しるし まで
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 12 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 120 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        at(MapId::Kawase, 12, 18, Dir::Down);
        ctx.play({{kDown, 60, 100, "i0_inaho_top"}});
        at(MapId::Inaho, 12, 10, Dir::Down);
        ctx.play({{0, 0, 10, "i1_inaho_mid"}});
        at(MapId::Inaho, 12, 25, Dir::Down);
        ctx.play({{0, 0, 10, "i2_inaho_low"}});
        // したっぱ (はしの まえ)
        at(MapId::Inaho, 17, 12, Dir::Down);
        ctx.play({{kDown, 16, 20, nullptr}, {kDown, 16, 20, nullptr}, {kDown, 16, 20, nullptr}, {kDown, 16, 30, "i3_grunt"}});
        ctx.play({{kA, 2, 60, "i4_grunt_talk"}});
        fight("grunt1");
        ctx.play({{0, 0, 20, "i5_after_grunt"}});
        g.beaten.set(11);
        // ひのもと まち
        at(MapId::Inaho, 11, 31, Dir::Down);
        ctx.play({{kDown, 40, 100, "j0_hinomoto"}});
        at(MapId::Hinomoto, 13, 11, Dir::Down);
        ctx.play({{0, 0, 10, "j1_hinomoto_mid"}});
        at(MapId::Hinomoto, 13, 20, Dir::Down);
        ctx.play({{0, 0, 10, "j2_hinomoto_low"}});
        at(MapId::Hinomoto, 7, 9, Dir::Up);
        ctx.play({{kA, 2, 60, "j3_apprentice"}});
        ctx.play(Context::spamA(3, 50, nullptr));
        // ひだねを とりもどす
        at(MapId::Hinomoto, 18, 22, Dir::Right);
        ctx.play({{kRight, 16, 20, nullptr}, {kRight, 16, 20, nullptr}, {kRight, 16, 40, "j4_grunt2"}});
        fight("grunt2");
        g.beaten.set(kTrainerHidane);
        at(MapId::Hinomoto, 7, 9, Dir::Up);
        ctx.play({{0, 0, 10, "j5_door_open"}, {kUp, 50, 100, "j6_fire_trial"}});
        g.beaten.set(kTrialBit + 1);
        at(MapId::FireTrial, 7, 6, Dir::Up);
        ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, "j7_spotted"}});
        fight("kaen");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 20, "j8_homura"}});
        ctx.play({{kA, 2, 60, nullptr}});
        fight("homura");
        ctx.play({{0, 0, 60, "j9_homura_after"}});
        for (int i = 0; i < 8; ++i) ctx.play({{kB, 2, 40, nullptr}});
        ctx.play({{kStart, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr},
                  {kA, 2, 30, "j9b_card"}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

    // --- だい2しょう: ほのおの やま → かみなり とうげ → なるかみの さと → いかずちの しるし ---
    {
        const struct { int id; const char* name; } ids[] = {
            {kTrainerMizuki, "かんぬしの ミズキ"}, {kTrainerHomura, "かじやの ホムラ"}, {kTrainerHidane, "まがつしゅうの したっぱ"},
            {kTrainerMinamo2, "ミナモ"}, {kTrainerMinamo2 + 2, "ミナモ"}, {kTrainerRaizou, "たいこうちの ライゾウ"}};
        for (const auto& t : ids)
            if (std::string_view(trainerDef(t.id).name) != t.name) ctx.fail("trainer id mismatch: " + std::to_string(t.id));
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Ukanobi, 45), lead(SpeciesId::Haniyasu, 45)};
        for (int i = 0; i <= kTrainerHidane; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 12 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 150 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        at(MapId::Hinomoto, 13, 22, Dir::Down);
        ctx.play({{kDown, 50, 100, "n0_firemt_top"}});
        at(MapId::FireMt, 11, 14, Dir::Down);
        ctx.play({{0, 0, 10, "n1_firemt_mid"}});
        at(MapId::FireMt, 11, 26, Dir::Down);
        ctx.play({{0, 0, 10, "n2_firemt_low"}});
        at(MapId::FireMt, 11, 29, Dir::Down);
        ctx.play({{kDown, 40, 100, "n3_pass_top"}});
        at(MapId::Pass, 11, 12, Dir::Down);
        ctx.play({{0, 0, 10, "n4_pass_mid"}});
        at(MapId::Pass, 16, 16, Dir::Down);
        ctx.play({{kDown, 16, 20, nullptr}, {kDown, 16, 20, nullptr}, {kDown, 16, 40, "n5_minamo"}});
        fight("minamo2");
        ctx.play({{0, 0, 20, "n6_after_minamo"}});
        at(MapId::Pass, 11, 30, Dir::Down);
        ctx.play({{kDown, 50, 100, "n7_narukami"}});
        at(MapId::Narukami, 12, 12, Dir::Down);
        ctx.play({{0, 0, 10, "n8_narukami_mid"}});
        g.beaten.set(kTrialBit + 2);
        at(MapId::ThunderTrial, 7, 7, Dir::Up);
        ctx.play({{0, 0, 10, "o0_thunder_trial"}, {kUp, 16, 40, nullptr}});
        fight("don");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
        fight("pon");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 20, "o1_raizou"}, {kA, 2, 60, nullptr}});
        fight("raizou");
        ctx.play({{0, 0, 60, "o2_raizou_after"}});
        for (int i = 0; i < 8; ++i) ctx.play({{kB, 2, 40, nullptr}});
        ctx.play({{kStart, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr},
                  {kA, 2, 30, "o3_card"}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

}

void runMid(Context& ctx) {
    if (!ctx.bootCart("やおよろず")) return;
    [[maybe_unused]] const uint16_t A = kA, U = kUp, D = kDown, L = kLeft, R = kRight, S = kStart;

    // --- だい3しょう: くろがね こうざん → たたらの まち → かねの しるし ---
    {
        if (std::string_view(trainerDef(kTrainerMukuro).name) != "まがつしゅう かんぶの ムクロ") ctx.fail("mukuro id");
        if (std::string_view(trainerDef(kTrainerKanae).name) != "たたらしの カナエ") ctx.fail("kanae id");
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Ukanobi, 50), lead(SpeciesId::Haniyasu, 50)};
        for (int i = 0; i <= kTrainerRaizou; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 150 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        at(MapId::Narukami, 20, 10, Dir::Right);
        ctx.play({{kRight, 70, 100, "q0_mine_entry"}});
        at(MapId::Mine, 8, 10, Dir::Right);
        ctx.play({{0, 0, 10, "q1_mine_west"}});
        at(MapId::Mine, 18, 13, Dir::Right);
        ctx.play({{0, 0, 10, "q2_mine_east"}});
        for (int i = 27; i <= 30; ++i) g.beaten.set(static_cast<size_t>(i));
        at(MapId::Mine, 14, 5, Dir::Up);
        ctx.play({{0, 0, 10, "q3_mukuro"}, {kUp, 16, 40, nullptr}});
        fight("mukuro");
        ctx.play({{0, 0, 30, "q4_after_mukuro"}});
        ctx.play(Context::spamA(4, 50, nullptr));
        ctx.play({{kUp, 70, 120, "q5_tatara"}});
        at(MapId::Tatara, 12, 12, Dir::Down);
        ctx.play({{0, 0, 10, "q6_tatara_mid"}});
        g.beaten.set(kTrialBit + 3);
        at(MapId::MetalTrial, 7, 7, Dir::Up);
        ctx.play({{0, 0, 10, "q7_metal_trial"}, {kUp, 16, 40, nullptr}});
        fight("tonten");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
        fight("akane");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 20, "q8_kanae"}, {kA, 2, 60, nullptr}});
        fight("kanae");
        ctx.play({{0, 0, 60, "q9_kanae_after"}});
    }

    // --- だい4しょう: かざはやの はら → つむじの さと (ミナモ 3) → かぜの しるし ---
    {
        if (std::string_view(trainerDef(kTrainerSoramaru).name) != "てんぐの ソラマル") ctx.fail("soramaru id");
        if (std::string_view(trainerDef(kTrainerMinamo3 + 2).name) != "ミナモ") ctx.fail("minamo3 id");
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Ukanobi, 60), lead(SpeciesId::Narukami, 60)};
        for (int i = 0; i <= kTrainerKanae; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 180 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        at(MapId::Tatara, 12, 4, Dir::Up);
        ctx.play({{kUp, 70, 100, "r0_kazahaya"}});
        at(MapId::Kazahaya, 16, 12, Dir::Down);
        ctx.play({{0, 0, 10, "r1_kazahaya_mid"}});
        at(MapId::Kazahaya, 28, 7, Dir::Right);
        ctx.play({{0, 0, 10, "r2_kazahaya_east"}});
        at(MapId::Tsumuji, 1, 12, Dir::Right);
        ctx.play({{0, 0, 10, "r3_minamo3"}, {kRight, 16, 30, nullptr}, {kRight, 16, 30, nullptr}});
        fight("minamo3");
        ctx.play(Context::spamA(5, 50, nullptr));
        ctx.play({{0, 0, 20, "r4_after_minamo3"}});
        at(MapId::Tsumuji, 12, 12, Dir::Down);
        ctx.play({{0, 0, 10, "r5_tsumuji"}});
        g.beaten.set(kTrialBit + 4);
        at(MapId::WindTrial, 7, 7, Dir::Up);
        ctx.play({{0, 0, 10, "r6_wind_trial"}, {kUp, 16, 40, nullptr}});
        fight("konoha");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
        fight("ibuki");
        ctx.play(Context::spamA(3, 50, nullptr));
        ctx.play({{kUp, 16, 20, "r7_soramaru"}, {kA, 2, 60, nullptr}});
        fight("soramaru");
        ctx.play({{0, 0, 60, "r8_soramaru_after"}});
        for (int i = 0; i < 10; ++i) ctx.play({{kB, 2, 40, nullptr}});
        ctx.play({{kStart, 2, 20, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr},
                  {kA, 2, 30, "r9_card"}, {kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

}

void runLate(Context& ctx) {
    if (!ctx.bootCart("やおよろず")) return;
    [[maybe_unused]] const uint16_t A = kA, U = kUp, D = kDown, L = kLeft, R = kRight, S = kStart;

    // --- だい5しょう: しらゆき やま → ゆきみの ゆ → ゆきの しるし ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Mikaboshi, 65), lead(SpeciesId::Ukanobi, 65), lead(SpeciesId::Narukami, 65),
                   lead(SpeciesId::Mizuhame, 65), lead(SpeciesId::Ootengu, 65), lead(SpeciesId::Iwanagame, 65)};
        for (int i = 0; i <= kTrainerSoramaru; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        auto trial = [&](MapId m, const char* p) {
            g.beaten.set(static_cast<size_t>(kTrialBit + static_cast<int>(trialKind(m))));
            at(m, 7, 7, Dir::Up);
            ctx.play({{0, 0, 10, (std::string(p) + "_trial").c_str()}, {kUp, 16, 40, nullptr}});
            fight("trial1");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
            fight("trial2");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 20, nullptr}, {kA, 2, 60, nullptr}});
            fight("leader");
            ctx.play({{0, 0, 60, (std::string(p) + "_leader_after").c_str()}});
            for (int i = 0; i < 12; ++i) ctx.play({{kB, 2, 40, nullptr}});
        };
        (void)trial;
        if (std::string_view(trainerDef(kTrainerShizuri).name) != "ゆきおんなの シズリ") ctx.fail("shizuri id");
        at(MapId::Kazahaya, 16, 5, Dir::Up);
        ctx.play({{kUp, 80, 100, "s0_shirayuki"}});
        at(MapId::Shirayuki, 17, 18, Dir::Down);
        ctx.play({{0, 0, 10, "s1_shirayuki_mid"}});
        at(MapId::Shirayuki, 18, 6, Dir::Right);
        ctx.play({{kRight, 80, 100, "s2_yukimi"}});
        at(MapId::Yukimi, 12, 13, Dir::Down);
        ctx.play({{0, 0, 10, "s3_yukimi_mid"}});
        trial(MapId::SnowTrial, "s4");
        if (!g.beat(kTrainerShizuri)) { /* g は コピーの もと。 じっさいの けっかは ゲームの なか */ }
    }

    // --- だい6しょう: つきみの さと → つくよの みずうみ (アジト 2) → よみの さか → よるの しるし ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Mikaboshi, 70), lead(SpeciesId::Ukanobi, 70), lead(SpeciesId::Narukami, 70),
                   lead(SpeciesId::Mizuhame, 70), lead(SpeciesId::Ootengu, 70), lead(SpeciesId::Iwanagame, 70)};
        for (int i = 0; i <= kTrainerShizuri; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        auto trial = [&](MapId m, const char* p) {
            g.beaten.set(static_cast<size_t>(kTrialBit + static_cast<int>(trialKind(m))));
            at(m, 7, 7, Dir::Up);
            ctx.play({{0, 0, 10, (std::string(p) + "_trial").c_str()}, {kUp, 16, 40, nullptr}});
            fight("trial1");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
            fight("trial2");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 20, nullptr}, {kA, 2, 60, nullptr}});
            fight("leader");
            ctx.play({{0, 0, 60, (std::string(p) + "_leader_after").c_str()}});
            for (int i = 0; i < 12; ++i) ctx.play({{kB, 2, 40, nullptr}});
        };
        (void)trial;
        if (std::string_view(trainerDef(kTrainerYodomi).name) != "まがつしゅう かんぶの ヨドミ") ctx.fail("yodomi id");
        if (std::string_view(trainerDef(kTrainerYoi).name) != "つきよみの ヨイ") ctx.fail("yoi id");
        at(MapId::Tsumuji, 20, 12, Dir::Right);
        ctx.play({{kRight, 80, 100, "t0_tsukimi"}});
        at(MapId::Tsukimi, 12, 11, Dir::Up);
        ctx.play({{0, 0, 10, "t1_tsukimi_mid"}});
        at(MapId::Lake, 13, 22, Dir::Up);
        ctx.play({{0, 0, 10, "t2_lake"}});
        for (int i = 53; i <= 56; ++i) g.beaten.set(static_cast<size_t>(i));
        at(MapId::Lake, 14, 10, Dir::Up);
        ctx.play({{0, 0, 10, "t3_yodomi"}, {kUp, 16, 40, nullptr}, {kUp, 16, 40, nullptr}});
        fight("yodomi");
        ctx.play(Context::spamA(5, 50, "t4_after_yodomi"));
        at(MapId::Yomi, 9, 14, Dir::Down);
        ctx.play({{0, 0, 10, "t5_yomi"}});
        g.beaten.set(static_cast<size_t>(kTrainerYodomi));
        at(MapId::Tsukimi, 7, 9, Dir::Up);
        ctx.play({{0, 0, 10, "t6_tsukimi_open"}});
        trial(MapId::NightTrial, "t7");
    }

    // --- だい7しょう: あさひの みや (ミナモ 4) → ひかりの しるし ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Mikaboshi, 80), lead(SpeciesId::Ukanobi, 80), lead(SpeciesId::Narukami, 80),
                   lead(SpeciesId::Mizuhame, 80), lead(SpeciesId::Ootengu, 80), lead(SpeciesId::Iwanagame, 80)};
        for (int i = 0; i <= kTrainerYoi; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        auto trial = [&](MapId m, const char* p) {
            g.beaten.set(static_cast<size_t>(kTrialBit + static_cast<int>(trialKind(m))));
            at(m, 7, 7, Dir::Up);
            ctx.play({{0, 0, 10, (std::string(p) + "_trial").c_str()}, {kUp, 16, 40, nullptr}});
            fight("trial1");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
            fight("trial2");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 20, nullptr}, {kA, 2, 60, nullptr}});
            fight("leader");
            ctx.play({{0, 0, 60, (std::string(p) + "_leader_after").c_str()}});
            for (int i = 0; i < 12; ++i) ctx.play({{kB, 2, 40, nullptr}});
        };
        (void)trial;
        if (std::string_view(trainerDef(kTrainerAsahi).name) != "みこの アサヒ") ctx.fail("asahi id");
        if (std::string_view(trainerDef(kTrainerMinamo4 + 2).name) != "ミナモ") ctx.fail("minamo4 id");
        at(MapId::Tsukimi, 20, 12, Dir::Right);
        ctx.play({{kRight, 80, 100, "u0_asahi"}});
        at(MapId::Asahi, 1, 18, Dir::Right);
        ctx.play({{kRight, 16, 30, nullptr}, {kRight, 16, 30, nullptr}});
        fight("minamo4");
        ctx.play(Context::spamA(6, 50, "u1_after_minamo4"));
        at(MapId::Asahi, 12, 12, Dir::Up);
        ctx.play({{0, 0, 10, "u2_asahi_mid"}});
        trial(MapId::LightTrial, "u3");
        at(MapId::Kawase, 10, 12, Dir::Down);
        ctx.play({{0, 0, 10, "u4_kawase"}});
    }

    // --- だい8しょう: たかまの かけはし → いわやどの ヤソマガ → あまてる → ミナモ さいご → エンディング ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Mikaboshi, 80), lead(SpeciesId::Ukanobi, 80), lead(SpeciesId::Narukami, 80),
                   lead(SpeciesId::Mizuhame, 80), lead(SpeciesId::Ootengu, 80), lead(SpeciesId::Iwanagame, 80)};
        for (int i = 0; i <= kTrainerAsahi; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        auto trial = [&](MapId m, const char* p) {
            g.beaten.set(static_cast<size_t>(kTrialBit + static_cast<int>(trialKind(m))));
            at(m, 7, 7, Dir::Up);
            ctx.play({{0, 0, 10, (std::string(p) + "_trial").c_str()}, {kUp, 16, 40, nullptr}});
            fight("trial1");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
            fight("trial2");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 20, nullptr}, {kA, 2, 60, nullptr}});
            fight("leader");
            ctx.play({{0, 0, 60, (std::string(p) + "_leader_after").c_str()}});
            for (int i = 0; i < 12; ++i) ctx.play({{kB, 2, 40, nullptr}});
        };
        (void)trial;
        if (std::string_view(trainerDef(kTrainerYasomaga).name) != "まがつしゅうの かしら ヤソマガ") ctx.fail("yasomaga id");
        if (std::string_view(trainerDef(kTrainerMinamo5 + 2).name) != "ミナモ") ctx.fail("minamo5 id");
        if (badgeCount(g) != 8) ctx.fail("badges != 8");
        at(MapId::Asahi, 12, 4, Dir::Up);
        ctx.play({{kUp, 64, 100, "v0_kakehashi"}});
        at(MapId::Kakehashi, 9, 15, Dir::Up);
        ctx.play({{0, 0, 10, "v1_kakehashi_mid"}});
        for (int i = 71; i <= 74; ++i) g.beaten.set(static_cast<size_t>(i));
        at(MapId::Iwayado, 10, 6, Dir::Up);
        ctx.play({{0, 0, 10, "v2_iwayado"}, {kUp, 16, 40, nullptr}});
        fight("yasomaga");
        ctx.play(Context::spamA(6, 50, "v3_after_yasomaga"));
        g.beaten.set(static_cast<size_t>(kTrainerYasomaga));
        at(MapId::Iwayado, 10, 4, Dir::Up);
        ctx.play({{0, 0, 30, "v4_amateru"}});
        fight("amateru");
        ctx.play({{0, 0, 30, "v5_after_amateru"}});
        g.beaten.set(static_cast<size_t>(kLegendAmateru));
        at(MapId::Iwayado, 10, 2, Dir::Up);
        ctx.play({{kUp, 32, 100, "v6_takama"}});
        at(MapId::Takama, 12, 17, Dir::Up);
        ctx.play({{kUp, 16, 40, nullptr}});
        fight("minamo5");
        ctx.play(Context::spamA(6, 50, "v7_after_minamo5"));
        ctx.play({{kUp, 64, 60, nullptr}, {kUp, 64, 60, nullptr}});
        ctx.play({{kUp, 64, 60, nullptr}, {kUp, 64, 60, nullptr}, {kUp, 2, 30, "v8_sakaki"}});
        ctx.play(Context::spamA(4, 60, nullptr));
        ctx.play({{0, 0, 200, "v9_ending"}});
        ctx.play(Context::spamA(8, 60, nullptr));
        ctx.play({{kA, 400, 10, "va_credits"}, {kA, 400, 10, nullptr}, {0, 0, 200, "vb_owari"}, {kA, 2, 200, "vc_home"}});
    }

    // --- だい9しょう: クリアの あとの でんせつ 11たい ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.own(SpeciesId::Honoko);
        g.party = {lead(SpeciesId::Mikaboshi, 80), lead(SpeciesId::Ukanobi, 80), lead(SpeciesId::Narukami, 80),
                   lead(SpeciesId::Mizuhame, 80), lead(SpeciesId::Ootengu, 80), lead(SpeciesId::Iwanagame, 80)};
        for (int i = 0; i <= kTrainerMinamo5 + 2; ++i) g.beaten.set(static_cast<size_t>(i));
        auto at = [&](MapId m, int x, int y, Dir d) {
            GameState t = g;
            t.map = m;
            t.x = x;
            t.y = y;
            t.dir = d;
            ctx.console.goTo(makeField(t, false), 1);
            ctx.play({{0, 0, 40, nullptr}});
        };
        auto fight = [&](const char* name) {
            for (int i = 0; i < 24 && !inBattle(ctx); ++i) ctx.play({{kA, 2, 50, nullptr}});
            ctx.play({{0, 0, 120, nullptr}});
            if (!inBattle(ctx)) {
                ctx.fail(std::string(name) + ": battle did not start");
                return;
            }
            for (int i = 0; i < 200 && inBattle(ctx); ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            if (inBattle(ctx)) ctx.fail(std::string(name) + ": battle did not end");
            ctx.play({{0, 0, 60, nullptr}});
        };
        auto trial = [&](MapId m, const char* p) {
            g.beaten.set(static_cast<size_t>(kTrialBit + static_cast<int>(trialKind(m))));
            at(m, 7, 7, Dir::Up);
            ctx.play({{0, 0, 10, (std::string(p) + "_trial").c_str()}, {kUp, 16, 40, nullptr}});
            fight("trial1");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 10, nullptr}, {kUp, 16, 40, nullptr}});
            fight("trial2");
            ctx.play(Context::spamA(3, 50, nullptr));
            ctx.play({{kUp, 16, 20, nullptr}, {kA, 2, 60, nullptr}});
            fight("leader");
            ctx.play({{0, 0, 60, (std::string(p) + "_leader_after").c_str()}});
            for (int i = 0; i < 12; ++i) ctx.play({{kB, 2, 40, nullptr}});
        };
        (void)trial;
        // もじの なかに「\」が まじって いないか (かいぎょうの かきまちがい)
        for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i)
            if (speciesDef(static_cast<SpeciesId>(i)).about.find('\\') != std::string_view::npos) ctx.fail("backslash in species text");
        for (int t = 0; t <= kTrainerMinamo5 + 2; ++t) {
            const auto& d = trainerDef(t);
            std::string all = d.lose + d.prize;
            for (const auto& l : d.before) all += l;
            for (const auto& l : d.after) all += l;
            if (all.find('\\') != std::string::npos) ctx.fail("backslash in trainer text " + std::to_string(t));
        }
        at(MapId::FireMt, 3, 22, Dir::Up);
        ctx.play({{0, 0, 10, "w0_before_clear"}});
        g.beaten.set(kClearBit);
    g.beaten.set(kShadeIntroBit);
        struct Spot { MapId m; int x, y; const char* shot; Dir d = Dir::Up; };
        const Spot spots[] = {
            {MapId::FireMt, 3, 22, "w1_kagutsuchi"}, {MapId::Kawase, 5, 11, "w2_watatsumi", Dir::Down},
            {MapId::Forest, 11, 3, "w3_kukunochi"}, {MapId::Takama, 20, 4, "w4_ooyamatsu"},
            {MapId::Kazahaya, 25, 4, "w5_fuuji"}, {MapId::Pass, 5, 2, "w6_raiji"},
            {MapId::Shirayuki, 5, 2, "w7_shirahime"}, {MapId::Mine, 22, 5, "w8_kanayama"},
            {MapId::Lake, 15, 11, "w9_tsukuyo"}, {MapId::Yomi, 10, 26, "wz_yomotsu", Dir::Down},
        };
        for (const auto& sp : spots) {
            at(sp.m, sp.x, sp.y, sp.d);
            ctx.play({{0, 0, 10, sp.shot}});
            if (sp.m == MapId::Takama) {
                // くもの うみが ひだりうえに うつるので inBattle() が つかえない: きまった かずだけ すすめる
                for (int i = 0; i < 160; ++i) ctx.play({{static_cast<uint16_t>((i % 6 == 5) ? kB : kA), 2, 50, nullptr}});
            } else {
                fight(sp.shot);
            }
            ctx.play({{0, 0, 1, (std::string(sp.shot) + "_after").c_str()}});
        }
        int legends = 0;
        for (int i = 0; i < 12; ++i) legends += g.beat(kLegendBit + i) ? 1 : 0;
        (void)legends;
        at(MapId::Yomi, 10, 26, Dir::Down);
        ctx.play({{0, 0, 10, "wa_yomi_after"}});
        at(MapId::Town, 21, 12, Dir::Down);
        ctx.play({{0, 0, 10, "wb_town_no_ookuni"}});
        for (int i = 0; i < 160; ++i) g.caught.set(static_cast<size_t>(i));
        at(MapId::Town, 21, 12, Dir::Down);
        ctx.play({{0, 0, 10, "wc_ookuni"}});
        fight("ookuni");
        at(MapId::Town, 5, 12, Dir::Down);
        ctx.play({{kA, 2, 30, "wd_sage"}});
    }

    // --- ちびがみの おやしろ (3かしょ おなじ みため) ---
    {
        GameState g;
        g.name = "ウリ";
        g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
        g.party = {lead(SpeciesId::Honoko, 10)};
        const struct { MapId m; int x, y; const char* shot; } spots[] = {
            {MapId::Shrine, 1, 2, "k0_hokora_shrine"}, {MapId::Kawase, 10, 7, "k1_hokora_kawase"},
            {MapId::Hinomoto, 11, 13, "k2_hokora_hinomoto"}};
        for (const auto& sp : spots) {
            g.map = sp.m;
            g.x = sp.x;
            g.y = sp.y;
            g.dir = Dir::Up;
            ctx.console.goTo(makeField(g, false), 1);
            ctx.play({{0, 0, 40, sp.shot}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}});
            const std::string b = std::string(sp.shot) + "_box";
            ctx.play({{kA, 2, 40, nullptr}, {0, 0, 20, b.c_str()}, {kB, 2, 30, nullptr}});
        }
    }

    if (!ctx.storage.count(kSaveKey)) ctx.fail("no save written");
    else std::printf("  save: %s\n", ctx.storage[kSaveKey].c_str());
}

// ---------------------------------------------------------------- かげの まき
struct ShadeNode {
    ShadeSim s;
    std::vector<uint16_t> keys;  // 1フレームごとの ボタン
    double score = 0;
};
// ボタンの くみあわせを ためして goal まで いけるか さがす (よい ものだけ のこす)
template <class Score, class Goal>
bool searchShade(ShadeNode& best, const std::vector<uint16_t>& acts, size_t keep, int depth, Score score, Goal goal) {
    std::vector<ShadeNode> now = {best};
    for (int d = 0; d < depth; ++d) {
        std::vector<ShadeNode> next;
        for (const auto& p : now)
            for (uint16_t a : acts) {
                ShadeNode q = p;
                for (int f = 0; f < 8; ++f) {
                    const uint16_t prev = q.keys.empty() ? uint16_t{0} : q.keys.back();
                    q.s.step(a, static_cast<uint16_t>(a & ~prev));
                    q.keys.push_back(a);
                    if (goal(q.s)) {
                        best = q;
                        return true;
                    }
                }
                if (q.s.life <= 0) continue;
                q.score = score(q.s);
                next.push_back(std::move(q));
            }
        std::sort(next.begin(), next.end(), [](const ShadeNode& a, const ShadeNode& b) { return a.score > b.score; });
        now.clear();
        for (auto& q : next) {
            const bool dup = std::any_of(now.begin(), now.end(), [&](const ShadeNode& z) {
                return std::abs(z.s.x - q.s.x) < 3 && std::abs(z.s.y - q.s.y) < 4 && std::abs(z.s.vy - q.s.vy) < 0.5 && z.s.bhp == q.s.bhp &&
                       z.s.bubbled == q.s.bubbled;
            });
            if (!dup) now.push_back(std::move(q));
            if (now.size() >= keep) break;
        }
        if (now.empty()) return false;
    }
    return false;
}

// 12の ちからが どれも ちゃんと きくか (たいらな ゆかで はかる)
void checkBoons(Context& ctx) {
    auto flat = [](Boon b) {
        ShadeSim m;
        for (int j = 0; j < ShadeSim::kRows; ++j) m.rows[static_cast<size_t>(j)].assign(m.rows[0].size(), j >= 15 ? '#' : ' ');
        m.foes.clear();
        m.lifts.clear();
        m.pathA = m.pathB = 0;
        m.setBoon(b, 60);
        m.respawn(true);
        m.invul = 0;
        for (int i = 0; i < 5; ++i) m.step(0, 0);
        return m;
    };
    // みぎへ とんで、at フレームめから B を おす。つくまでの きょりと たかさ
    struct Hop { float far = 0, high = 0; };
    auto hop = [&](Boon b, int at) {
        ShadeSim m = flat(b);
        for (int i = 0; i < 30; ++i) m.step(kRight | (b == Boon::Normal ? kB : 0), 0);
        const float x0 = m.x;
        Hop h;
        for (int i = 0; i < 400; ++i) {
            const uint16_t k = static_cast<uint16_t>(kRight | (i < 24 ? kA : 0) | (i >= at ? kB : 0));
            m.step(k, static_cast<uint16_t>(i == 0 ? kA : 0) | static_cast<uint16_t>(i == at ? kB : 0));
            h.high = std::max(h.high, 240 - m.y);
            h.far = m.x - x0;
            if (i > 3 && m.ground) break;
        }
        return h;
    };
    const Hop base = hop(Boon::None, 999), water = hop(Boon::Water, 24), wind = hop(Boon::Wind, 24), run = hop(Boon::Normal, 0);
    std::printf("  jump: plain %.0f/%.0f  water %.0f/%.0f  wind %.0f/%.0f  run %.0f/%.0f (far/high)\n", base.far, base.high, water.far, water.high, wind.far, wind.high, run.far, run.high);
    if (water.high < base.high * 2) ctx.fail("water: the second jump is too weak");
    if (wind.far < base.far * 3) ctx.fail("wind: does not fly far");
    if (run.far < base.far * 1.4f) ctx.fail("normal: does not run fast");
    auto tap = [](ShadeSim& m, int frames, bool hold = false) {
        unsigned ev = 0;
        for (int i = 0; i < frames; ++i) {
            m.step(i == 0 || hold ? kB : 0, i == 0 ? kB : 0);
            ev |= m.events;
        }
        return ev;
    };
    auto foe = [](ShadeSim& m, Foe::Kind k, float dx) { m.foes.push_back({k, m.x + dx, 240, 0, 0, m.x + dx, 240, 1, false, 0}); };
    for (Boon b : {Boon::Fire, Boon::Grass, Boon::Earth, Boon::Thunder}) {  // こうげき
        ShadeSim m = flat(b);
        foe(m, Foe::Amphora, 50);
        tap(m, 40);
        if (!m.foes.empty()) ctx.fail(std::string("no effect on a foe: ") + boonName(b));
    }
    {
        ShadeSim m = flat(Boon::Spirit);
        foe(m, Foe::Amphora, 24);
        m.rows[13][5] = 'o';
        tap(m, 30);
        if (!m.foes.empty() || m.olives != 1) ctx.fail("spirit: souls do nothing");
    }
    {
        ShadeSim m = flat(Boon::Snow);
        foe(m, Foe::Amphora, 40);
        for (int j = 15; j < ShadeSim::kRows; ++j)
            for (int i = 6; i < 9; ++i) m.rows[static_cast<size_t>(j)][static_cast<size_t>(i)] = j == 15 ? ' ' : '~';
        tap(m, 2);
        if (m.foes.empty() || m.foes[0].ice == 0) ctx.fail("snow: foe is not frozen");
        m.foes.clear();
        for (int i = 0; i < 120; ++i) m.step(kRight, 0);
        if (m.falls || m.x < 9 * 16) ctx.fail("snow: cannot walk over the ice");
    }
    for (Boon b : {Boon::Metal, Boon::None}) {
        ShadeSim m = flat(b);
        for (int i = 5; i < 7; ++i) m.rows[14][static_cast<size_t>(i)] = '^';
        for (int i = 0; i < 70; ++i) m.step(kRight | kB, 0);
        if ((m.life == ShadeSim::kLifeMax) != (b == Boon::Metal)) ctx.fail("metal: spikes");
    }
    {
        ShadeSim m = flat(Boon::Light);
        for (int i = 0; i < 18; ++i) m.step(kA, i == 0 ? kA : 0);
        tap(m, 60);
        if (!m.ground || m.y > 215) ctx.fail("light: no bridge under the feet");
    }
    {
        ShadeSim m = flat(Boon::Night);
        foe(m, Foe::Gorgon, 30);
        m.step(kRight | kB, kB);
        for (int i = 0; i < 40; ++i) m.step(kRight, 0);
        if (m.life != ShadeSim::kLifeMax || m.x < 40 + 45) ctx.fail("night: cannot slip through");
    }
    for (int i = 1; i < static_cast<int>(Boon::Count); ++i)
        for (int j = 1; j < i; ++j)
            if (std::string(boonName(static_cast<Boon>(i))) == boonName(static_cast<Boon>(j))) ctx.fail("two types share a boon");
}

void checkLines(Context& ctx) {
    // もじの はば
    for (const auto& page : shadeLines()) {
        size_t from = 0;
        int lines = 0;
        while (from <= page.size()) {
            const size_t to = std::min(page.find('\n', from), page.size());
            std::string l = page.substr(from, to - from);
            if (const size_t k = l.find("{N}"); k != std::string::npos) l.replace(k, 3, "ああああ");
            if (Screen::textWidth(l) > 18 * 11 + 8) ctx.fail("shade line too wide: " + l);
            ++lines;
            from = to + 1;
        }
        if (lines > 2) ctx.fail("shade page too long: " + page);
    }
}

// みつけた とおりに ほんものの がめんで うごかす
bool replayShade(Context& ctx, const std::vector<uint16_t>& keys, char tag, int every) {
    int shots = 0, idle = 0;
    for (int i = 0; i < 20000 && shadeLive() && shadeLive()->boss != ShadeSim::Boss::Down; ++i) {
        const ShadeSim& m = *shadeLive();
        if (shadeTalking()) {
            if (++idle == 40) ctx.shot((std::string(1, tag) + "_talk" + std::to_string(m.t)).c_str());
            ctx.play({{kA, i % 2, (i + 1) % 2, nullptr}});
            continue;
        }
        idle = 0;
        if (m.t >= (shots + 1) * every) {
            char b[24];
            std::snprintf(b, sizeof b, "%c%02d_run", tag, shots++);
            ctx.shot(b);
        }
        const size_t k = static_cast<size_t>(m.t);
        ctx.play({{k < keys.size() ? keys[k] : uint16_t{0}, 1, 0, nullptr}});
    }
    if (shadeLive() && shadeLive()->boss == ShadeSim::Boss::Down) return true;
    ctx.shot("y99_fail");
    ctx.fail("replay did not clear the stage: t " + std::to_string(shadeLive() ? shadeLive()->t : -1));
    return false;
}

// ちからなし (ジャンプだけ) で さいごまで いける やりかたを さがす
bool clearShade(ShadeNode& n, size_t keep) {
    return searchShade(
        n, {kRight, kRight | kA, 0, kA, kLeft, kLeft | kA}, keep, 1100,
        [](const ShadeSim& s) {
            const bool fight = s.boss != ShadeSim::Boss::Off;
            return (s.ground ? 45 : 0) + s.x - s.falls * 400 + s.life * 12 +
                   (fight ? 9000 + (s.bossHp() - s.bhp) * 1500 - s.x + (s.boss == ShadeSim::Boss::Stun ? 200 - std::abs(s.x - s.bx) : 0) : 0);
        },
        [](const ShadeSim& s) { return s.boss == ShadeSim::Boss::Down; });
}

struct ShardWay { int bit; Boon boon; int fromX, fromY; };  // かけらから みた はじめの ばしょ (マス)
void checkShards(Context& ctx, int stage, const std::vector<ShardWay>& ways) {
    for (const auto& w : ways) {
        ShadeNode n;
        n.s = ShadeSim(stage);
        n.s.setBoon(w.boon, 60);
        int sx = 0, sy = 0, no = 0;
        for (int i = 0; i < n.s.width(); ++i)
            for (int j = 0; j < ShadeSim::kRows; ++j)
                if (n.s.at(i, j) == 'S' && no++ == w.bit) sx = i, sy = j;
        if (n.s.tower()) {  // とうの かけらは したから。ばしょは マスで じかに
            no = 0;
            for (int j = n.s.height() - 1; j >= 0; --j)
                for (int i = 0; i < n.s.width(); ++i)
                    if (n.s.at(i, j) == 'S' && no++ == w.bit) sx = i, sy = j;
        }
        n.s.checkX = (sx + w.fromX) * 16.f + 8;
        n.s.checkY = (n.s.tower() ? sy + w.fromY : w.fromY) * 16.f;
        n.s.respawn(true);
        const bool ok = searchShade(
            n, stage == 2 ? std::vector<uint16_t>{kRight, kRight | kA, kRight | kB, kLeft, kLeft | kA, kLeft | kB, kLeft | kA | kB, kA, kA | kB, kB, 0}
                          : std::vector<uint16_t>{kRight, kRight | kA, kRight | kB, kRight | kA | kB, kA, kB, 0, kLeft}, 60, 110,
            [&](const ShadeSim& s) {
                return -std::abs(s.x - sx * 16 - 8) - 0.6 * std::abs(s.y - sy * 16 - 16) - s.falls * 500 + s.life * 5 + (s.at(sx - 3, sy) == 'T' || s.at(sx + 2, sy) == 'T' || s.at(sx - 4, sy) == 'B' ? 0 : 60) + (s.phase > 0 ? 30 : 0);
            },
            [&](const ShadeSim& s) { return ((s.shards >> w.bit) & 1) != 0; });
        std::printf("  stage %d shard %d with %s: %s\n", stage, w.bit, boonName(w.boon), ok ? "ok" : "NO");
        if (!ok) ctx.fail("shard is not reachable");
    }
}

// オリュンの みやこ と じぶんの かげ
void city(Context& ctx) {
    checkShards(ctx, 1, {{0, Boon::Fire, -11, 15}, {0, Boon::Night, -11, 15}, {1, Boon::Wind, -15, 9}, {1, Boon::Water, -15, 9}, {1, Boon::Light, -15, 9}, {1, Boon::Grass, -9, 15},
                         {2, Boon::Metal, -13, 15}, {2, Boon::Night, -13, 15}});
    ShadeNode n;
    n.s = ShadeSim(1);
    if (!clearShade(n, 80)) {
        ctx.fail("city is not clearable by jumping only");
        return;
    }
    std::printf("  city clear: %d frames, %d falls, life %d\n", n.s.t, n.s.falls, n.s.life);
    if (!ctx.bootCart("やおよろず")) return;
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    for (int b : {kClearBit, kShadeIntroBit, kShadeEchoBit, kShadeStageBit}) g.beaten.set(static_cast<size_t>(b));
    g.party = {lead(SpeciesId::Honoko, 50), lead(SpeciesId::Raiji, 50), lead(SpeciesId::Shirahime, 50)};
    ctx.console.goTo(makeShade(g), 1);
    ctx.play({{0, 0, 60, "a0_select"}, {kA, 2, 60, "a1_city"}});
    if (!replayShade(ctx, n.keys, 'c', 330)) return;
    ctx.play({{0, 0, 120, "d0_down"}});
    for (int i = 0; i < 30 && shadeLive(); ++i) {
        char b[24];
        std::snprintf(b, sizeof b, "d1_%02d", i);
        ctx.play({{kA, 2, 60, b}});
    }
    if (shadeLive()) ctx.fail("did not go on to the shadow");
    for (int i = 0; i < 20 && !inBattle(ctx); ++i) ctx.play({{0, 0, 20, nullptr}});
    if (!inBattle(ctx)) {
        ctx.fail("no battle with the shadow");
        return;
    }
    ctx.play({{0, 0, 60, "e0_shadow"}, {kA, 2, 60, "e1_shadow"}, {kA, 2, 100, "e2_shadow"}, {kA, 2, 100, "e3_shadow"}, {kA, 2, 60, "e4_shadow"}});
    // かった あと・まけた あと
    for (int won = 1; won >= 0; --won) {
        GameState h = g;
        h.beaten.set(kCityStageBit);
        h.beaten.set(kCityIntroBit);
        BattleSetup b;
        b.kind = BattleKind::Last;
        b.trainer = b.shade = true;
        b.trainerName = "ウリの かげ";
        b.trainerLook = Look::Hero;
        h.party = {lead(SpeciesId::Raiji, won ? 90 : 3)};
        b.enemies = {lead(SpeciesId::Honoko, won ? 3 : 90)};
        ctx.console.goTo(makeBattle(h, b), 1);
        ctx.play({{0, 0, 30, nullptr}});
        for (int i = 0; i < 80 && inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
        ctx.play({{0, 0, 60, nullptr}});
        if (inBattle(ctx) || !shadeLive()) {
            ctx.shot("e9_fail");
            ctx.fail(won ? "no tale after winning" : "no tale after losing");
            return;
        }
        for (int i = 0; i < 24 && shadeLive(); ++i) {
            char nm[24];
            std::snprintf(nm, sizeof nm, "%c_%02d", won ? 'f' : 'g', i);
            ctx.play({{kA, 2, 60, nm}});
        }
        if (shadeLive()) ctx.fail("tale did not end");
        ctx.play({{0, 0, 60, won ? "h0_after_win" : "h1_after_lose"}});
        const auto it = ctx.storage.find(kAutoKey);
        GameState back;
        if (it == ctx.storage.end() || !back.deserialize(it->second) || back.beat(kShadowBit) != (won == 1)) ctx.fail("shadow result is not saved");
    }
}

// あけがたの とう: たてに のぼって、せいかを ともして、おひさまを しずめる
bool clearTower(ShadeNode& n, size_t keep) {
    return searchShade(
        n, {kRight, kRight | kA, 0, kA, kLeft, kLeft | kA}, keep, 1300,
        [](const ShadeSim& s) {
            double v = (s.ground ? 14 : 0) - s.falls * 400 + s.life * 14;
            if (s.boss == ShadeSim::Boss::Off) return v - s.y;
            v += 9000 + (s.bossHp() - s.bhp) * 2000;
            if (s.boss == ShadeSim::Boss::Stun) return v + 1000 - std::abs(s.x - s.bx) + (240 - s.y) * 0.4;
            if (s.boss == ShadeSim::Boss::Bark || s.boss == ShadeSim::Boss::Down) return v;
            double near = 400;
            for (const auto& f : s.torches)
                if (!f.lit) near = std::min<double>(near, std::abs(f.x - s.x) + 1.5 * std::abs(f.y - s.y));
            return v + s.litTorches() * 300 - near;
        },
        [](const ShadeSim& s) { return s.boss == ShadeSim::Boss::Down; });
}
GameState shadeState(std::initializer_list<int> bits) {
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    for (int b : {kClearBit, kShadeIntroBit, kShadeEchoBit, kShadeStageBit, kCityStageBit, kCityIntroBit, kShadowBit}) g.beaten.set(static_cast<size_t>(b));
    for (int b : bits) g.beaten.set(static_cast<size_t>(b));
    g.party = {lead(SpeciesId::Honoko, 50), lead(SpeciesId::Raiji, 50), lead(SpeciesId::Shirahime, 50)};
    return g;
}
bool savedBit(Context& ctx, int bit) {
    const auto it = ctx.storage.find(kAutoKey);
    GameState g;
    return it != ctx.storage.end() && g.deserialize(it->second) && g.beat(bit);
}
void tower(Context& ctx) {
    checkShards(ctx, 2, {{0, Boon::Fire, 5, 1}, {0, Boon::Night, 5, 1}, {1, Boon::Wind, 2, 7}, {1, Boon::Water, 2, 7}, {1, Boon::Grass, 2, 7}, {1, Boon::Light, 2, 7}, {2, Boon::Earth, -6, 1}, {2, Boon::Night, -6, 1}});
    ShadeNode n;
    n.s = ShadeSim(2);
    if (!clearTower(n, 80)) {
        ctx.fail("tower is not clearable by jumping only");
        return;
    }
    std::printf("  tower clear: %d frames, %d falls, life %d\n", n.s.t, n.s.falls, n.s.life);
    if (!ctx.bootCart("やおよろず")) return;
    // ゼノスとの しょうぶ (まだ かって いない とき)
    ctx.console.goTo(makeShade(shadeState({kTowerIntroBit, kTowerTopBit})), 1);
    ctx.play({{0, 0, 60, "a0_select"}, {kA, 2, 60, "a1_top"}});
    for (int i = 0; i < 30 && !inBattle(ctx); ++i) {
        char b[24];
        std::snprintf(b, sizeof b, "a2_%02d", i);
        ctx.play({{kA, 2, 40, b}});
    }
    if (!inBattle(ctx)) {
        ctx.fail("no battle with Zenos");
        return;
    }
    ctx.play({{0, 0, 60, "b0_zenos"}, {kA, 2, 60, "b1_zenos"}, {kA, 2, 100, "b2_zenos"}, {kA, 2, 100, "b3_zenos"}});
    if (!savedBit(ctx, kTowerTopBit)) ctx.fail("top is not saved");
    for (int won = 0; won < 2; ++won) {
        GameState h = shadeState({kTowerIntroBit, kTowerTopBit});
        BattleSetup b;
        b.kind = BattleKind::Last;
        b.trainer = b.zenos = true;
        b.trainerName = "ゼノス";
        b.trainerLook = Look::Zenos;
        h.party = {lead(SpeciesId::Raiji, won ? 90 : 3)};
        b.enemies = {lead(SpeciesId::Honoko, won ? 3 : 90)};
        ctx.console.goTo(makeBattle(h, b), 1);
        ctx.play({{0, 0, 30, nullptr}});
        for (int i = 0; i < 80 && inBattle(ctx); ++i) ctx.play({{kA, 2, 40, nullptr}});
        ctx.play({{0, 0, 60, nullptr}});
        if (inBattle(ctx) || !shadeLive()) {
            ctx.fail(won ? "no tale after beating Zenos" : "no tale after losing to Zenos");
            return;
        }
        for (int i = 0; i < 16 && shadeLive() && (i == 0 || shadeTalking()); ++i) {
            char nm[24];
            std::snprintf(nm, sizeof nm, "%c_%02d", won ? 'd' : 'c', i);
            ctx.play({{kA, 2, 50, nm}});
        }
        if (won ? !shadeLive() || shadeLive()->boss == ShadeSim::Boss::Off : shadeLive() != nullptr) ctx.fail("wrong state after Zenos");
        if (savedBit(ctx, kZenosBit) != (won == 1)) ctx.fail("Zenos result is not saved");
    }
    // したから てっぺんまで、ほんものの がめんで
    ctx.console.goTo(makeShade(shadeState({kZenosBit}), 2), 1);
    if (!replayShade(ctx, n.keys, 't', 300)) return;
    ctx.play({{0, 0, 40, "u0_down"}, {0, 0, 80, "u1_down"}});
    for (int i = 0; i < 24 && shadeLive() && shadeLive()->stage == 2; ++i) {
        char nm[24];
        std::snprintf(nm, sizeof nm, "u2_%02d", i);
        ctx.play({{kA, 2, 60, nm}});
    }
    if (!shadeLive() || shadeLive()->stage != 3) ctx.fail("the way home did not start");
    if (!savedBit(ctx, kTowerBit)) ctx.fail("tower is not saved");
}
void dawn(Context& ctx) {
    ShadeNode n;
    n.s = ShadeSim(3);
    if (!clearShade(n, 60)) {
        ctx.fail("the way home is not clearable by jumping only");
        return;
    }
    std::printf("  way home: %d frames, %d falls, life %d\n", n.s.t, n.s.falls, n.s.life);
    {  // ふりかえると のまれる
        ShadeSim m(3);
        for (int i = 0; i < 240; ++i) m.step(kRight, 0);
        const int before = m.falls;
        for (int i = 0; i < 90; ++i) m.step(kLeft, 0);
        if (m.falls == before) ctx.fail("looking back should be dangerous");
    }
    if (!ctx.bootCart("やおよろず")) return;
    ctx.console.goTo(makeShade(shadeState({kZenosBit, kTowerBit}), 3), 1);
    if (!replayShade(ctx, n.keys, 'v', 300)) return;
    for (int i = 0; i < 12 && shadeLive(); ++i) {
        char nm[24];
        std::snprintf(nm, sizeof nm, "w0_%02d", i);
        ctx.play({{0, 0, 30, nullptr}, {kA, 2, 30, nm}});
    }
    if (shadeLive()) {
        ctx.fail("did not reach the dawn");
        return;
    }
    for (int i = 0; i < 30; ++i) {
        char nm[24];
        std::snprintf(nm, sizeof nm, "x0_%02d", i);
        ctx.play({{0, 0, 40, nm}, {kA, 2, 20, nullptr}});
    }
    ctx.play({{0, 0, 200, "x1_roll"}, {kA, 900, 10, "x2_end"}, {0, 0, 200, "x3_end"}, {kA, 2, 80, "x4_field"}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {0, 0, 20, "x5_field"}});
    const auto it = ctx.storage.find(kSaveKey);
    GameState back;
    if (it == ctx.storage.end() || !back.deserialize(it->second) || !back.beat(kDawnBit)) ctx.fail("the ending is not saved");
}

void shade(Context& ctx) {
    checkBoons(ctx);
    checkLines(ctx);
    // かげの かけら: その ちからが あれば とれる
    const struct { int bit; Boon boon; } ways[] = {{0, Boon::Fire}, {0, Boon::Night}, {1, Boon::Wind}, {1, Boon::Water}, {1, Boon::Grass}, {1, Boon::Light}, {2, Boon::Earth}, {2, Boon::Night}};
    for (const auto& w : ways) {
        ShadeNode n;
        n.s.setBoon(w.boon, 60);  // なかよしで なくても
        int sx = 0, sy = 0, no = 0;
        for (int i = 0; i < n.s.width(); ++i)
            for (int j = 0; j < ShadeSim::kRows; ++j)
                if (n.s.at(i, j) == 'S' && no++ == w.bit) sx = i, sy = j;
        n.s.checkX = (sx - (w.bit == 1 ? 21 : 11)) * 16.f + 8;
        n.s.checkY = 15 * 16;
        n.s.respawn(true);
        if (w.bit == 1) {  // はなれじま: まず だいざへ のぼる (ジャンプだけ)、そこから わたる
            const int px = (sx - 10) * 16 + 8, py = (sy + 1) * 16;
            if (!searchShade(
                    n, {kRight, kRight | kA, kA, 0, kLeft, kLeft | kA}, 60, 80,
                    [&](const ShadeSim& s) { return -std::abs(s.x - px) - 2.0 * std::max(0.f, s.y - py); },
                    [&](const ShadeSim& s) { return s.ground && s.y <= py + 1 && std::abs(s.x - px) < 24; }))
                ctx.fail("cannot climb to the high platform");
        }
        const bool ok = searchShade(
            n, {kRight, kRight | kA, kRight | kB, kRight | kA | kB, kA, kB, 0, kLeft}, 60, 110,
            [&](const ShadeSim& s) { return -std::abs(s.x - sx * 16 - 8) - 0.6 * std::abs(s.y - sy * 16 - 16) - s.falls * 500 + s.life * 5 + (s.at(sx - 3, sy) == 'T' ? 0 : 60) + (s.phase > 0 ? 30 : 0); },
            [&](const ShadeSim& s) { return ((s.shards >> w.bit) & 1) != 0; });
        std::printf("  shard %d with %s: %s\n", w.bit, boonName(w.boon), ok ? "ok" : "NO");
        if (!ok) ctx.fail("shard is not reachable");
    }
    ShadeNode run0;
    if (!clearShade(run0, 60)) {
        ctx.fail("stage is not clearable by jumping only");
        return;
    }
    std::printf("  shade clear: %d frames, %d falls, life %d\n", run0.s.t, run0.s.falls, run0.s.life);

    // エンディング → どんでんがえし → むら
    if (!ctx.bootCart("やおよろず")) return;
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    g.party = {lead(SpeciesId::Honoko, 50), lead(SpeciesId::Raiji, 50), lead(SpeciesId::Koromochi, 50), lead(SpeciesId::Shirahime, 50), lead(SpeciesId::Fuuji, 50)};
    ctx.console.goTo(makeEnding(g), 1);
    for (int i = 0; i < 20; ++i) ctx.play({{kA, 2, 40, nullptr}});
    for (int i = 0; i < 60; ++i) ctx.play({{kA, 6, 0, nullptr}});
    ctx.play({{0, 0, 40, "x0_owari"}, {0, 0, 170, "x1_dusk"}, {0, 0, 330, "x2_first_volume"}, {kA, 2, 120, "x3_no_shadow"}});
    // まえに クリアした セーブ: つづきから でも はじまる
    g.beaten.set(kClearBit);
    g.map = MapId::Kawase;
    g.x = 12;
    g.y = 14;
    ctx.console.goTo(makeField(g, false), 1);
    ctx.play({{0, 0, 60, "x4_old_save"}});
    g.beaten.set(kShadeIntroBit);
    g.map = MapId::Town;
    g.x = 15;
    g.y = 22;
    g.dir = Dir::Up;
    ctx.console.goTo(makeField(g, false), 1);
    ctx.play({{0, 0, 60, "x5_gate"}, {kA, 2, 40, "x6_yasomaga"}});
    for (int i = 0; i < 16; ++i) ctx.play({{kB, 2, 30, nullptr}});
    ctx.play({{kRight, 14, 10, nullptr}, {kUp, 3, 10, nullptr}});
    for (int i = 0; i < 12 && !shadeLive(); ++i) ctx.play({{kA, 2, 50, nullptr}});
    if (!shadeLive()) {
        ctx.shot("x7_fail");
        ctx.fail("gate did not open");
        return;
    }
    ctx.play({{0, 0, 40, "x7_enter"}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 60, "x8_echo"}});
    if (!replayShade(ctx, run0.keys, 'y', 330)) return;
    ctx.play({{0, 0, 60, "z0_down"}, {0, 0, 60, "z1_win"}});
    for (int i = 0; i < 24 && shadeLive(); ++i) {
        char b[24];
        std::snprintf(b, sizeof b, "z2_%02d", i);
        ctx.play({{kA, 2, 60, b}});
    }
    if (shadeLive()) ctx.fail("did not return to the village");
    ctx.play({{0, 0, 80, "z3_back"}});
    const auto it = ctx.storage.find(kAutoKey);
    if (it == ctx.storage.end()) ctx.fail("no autosave after the shade stage");
    // ちからの みため
    for (int ty = 0; ty < static_cast<int>(Type::Count); ++ty) {
        GameState h = g;
        h.beaten.set(kShadeEchoBit);
        for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i)
            if (speciesDef(static_cast<SpeciesId>(i)).type == static_cast<Type>(ty)) {
                h.party = {lead(static_cast<SpeciesId>(i), 50)};
                break;
            }
        ctx.console.goTo(makeShade(h), 1);
        char b[24];
        std::snprintf(b, sizeof b, "w_type%02d", ty);
        ctx.play({{0, 0, 60, nullptr}, {kRight, 256, 0, nullptr}, {kRight | kA, 12, 0, nullptr}, {kRight | kB, 12, 0, b}});
    }
    ctx.play({{0, 0, 60, nullptr}, {kStart, 2, 20, "w8_pause"}, {kDown, 2, 10, nullptr}, {kA, 2, 100, "w9_left"}});
    if (shadeLive()) ctx.fail("pause menu did not leave");
}

// おやしろの ならべかえ: START 1かいで ばんごう じゅん、2かいで つよい じゅん
void boxSorting(Context& ctx) {
    GameState g = shadeState({});
    g.map = MapId::Kawase;
    g.x = 10;
    g.y = 7;
    g.dir = Dir::Up;
    for (int i = 0; i < 40; ++i) g.box.push_back(makeChibi(static_cast<SpeciesId>((i * 37 + 11) % 188), 5 + i * 7 % 60));
    for (int k = 1; k <= 2; ++k) {
        ctx.storage.erase(kSaveKey);
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 50, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}, {kA, 2, 40, nullptr}});
        for (int i = 0; i < k; ++i) ctx.play({{kStart, 2, 30, nullptr}});
        ctx.play({{kRight, 2, 20, k == 1 ? "sort1" : "sort2"}, {0, 0, 80, k == 1 ? "sort1b" : nullptr}, {kB, 2, 20, nullptr}, {kStart, 2, 20, nullptr}});
        for (int i = 0; i < 5; ++i) ctx.play({{kDown, 2, 8, nullptr}});
        for (int i = 0; i < 6; ++i) ctx.play({{kA, 2, 60, nullptr}});
        const auto it = ctx.storage.find(kSaveKey);
        GameState b;
        if (it == ctx.storage.end() || !b.deserialize(it->second) || b.box.size() != g.box.size()) {
            ctx.fail("box sort: no save");
            continue;
        }
        for (size_t i = 1; i < b.box.size(); ++i)
            if (k == 1 ? zukanNo(b.box[i - 1].species) > zukanNo(b.box[i].species) : b.box[i - 1].level < b.box[i].level) {
                ctx.fail("box is not sorted " + std::to_string(k));
                break;
            }
    }
}

// むすびの まき: ぜんぶの いとむすびが とける、くみあわせ、おまつりの おしまいまで
void musubiTest(Context& ctx) {
    for (int no = 0; no < static_cast<int>(threadDefs().size()); ++no) {
        ThreadBoard h(no);
        for (int k = 0; k < h.colors(); ++k) h.help();
        if (!h.solved()) ctx.fail("thread puzzle has no answer: " + std::to_string(no));
        // じぶんで ひいても とける
        ThreadBoard b(no);
        for (int k = 0; k < h.colors(); ++k) {
            const auto& w = h.path(k);
            while (b.x != w[0] % b.n()) b.move(b.x < w[0] % b.n() ? 1 : -1, 0);
            while (b.y != w[0] / b.n()) b.move(0, b.y < w[0] / b.n() ? 1 : -1);
            b.grab();
            for (size_t i = 1; i < w.size(); ++i)
                if (!b.move(w[i] % b.n() - b.x, w[i] / b.n() - b.y)) ctx.fail("thread blocked");
        }
        if (!b.solved()) ctx.fail("thread puzzle by hand: " + std::to_string(no));
    }
    {  // いとは ほかの たまを こえない・よこぎると きれる・もどせる
        ThreadBoard b(3);  // 2つの ちがう たまが となりあう ところを さがす
        int at = -1;
        for (int i = 0; i + 1 < b.n() * b.n() && at < 0; ++i)
            if ((i + 1) % b.n() && b.bead(i) >= 0 && b.bead(i + 1) >= 0 && b.bead(i) != b.bead(i + 1)) at = i;
        if (at < 0) ctx.fail("no neighbouring beads to test");
        b.x = at % b.n();
        b.y = at / b.n();
        b.grab();
        if (b.holding() != b.bead(at)) ctx.fail("bead not held");
        if (b.move(1, 0)) ctx.fail("thread went through another bead");
        b.erase();
        if (b.filled() || b.holding() >= 0) ctx.fail("erase");
    }
    for (const auto& l : musubiTexts()) {
        std::string_view v = l;
        int n = 0;
        while (!v.empty()) {
            const size_t e = v.find('\n');
            if (Screen::textWidth(expandName(v.substr(0, e), "ウリウリウ")) > 206) ctx.fail("musubi line too wide: " + l);
            ++n;
            if (e == std::string_view::npos) break;
            v.remove_prefix(e + 1);
        }
        if (n > 2) ctx.fail("musubi page too long: " + l);
    }
    // ちょうちんは うえの マスに かぶって みえるので、ひとと ユラに はなしかける ばしょの すぐ したには おかない
    for (const auto& p : mapDef(MapId::Town).props) {
        if (p.kind != PropKind::Lantern) continue;
        bool hit = p.x == 14 && p.y == 23;
        for (const auto& n : mapDef(MapId::Town).npcs) hit = hit || (!n.wander && n.x == p.x && (n.y == p.y || n.y == p.y - 1));
        if (hit) ctx.fail("lantern hides someone: " + std::to_string(p.x) + "," + std::to_string(p.y));
    }
    if (!ctx.bootCart("やおよろず")) return;
    GameState g = shadeState({kZenosBit, kTowerBit, kDawnBit});
    auto go = [&](MapId m, int x, int y, Dir d, const char* shot) {
        g.map = m;
        g.x = x;
        g.y = y;
        g.dir = d;
        ctx.console.goTo(makeField(g, false), 1);
        ctx.play({{0, 0, 50, shot}});
    };
    auto reload = [&](const char* key) {
        const auto it = ctx.storage.find(key);
        GameState b;
        if (it == ctx.storage.end() || !b.deserialize(it->second)) ctx.fail("musubi: no save");
        else g = b;
    };
    // もんの まえから はじまり、みやこの まちへ はいって もどる
    go(MapId::Town, 14, 22, Dir::Up, "m0_yura");
    for (int i = 0; i < 9; ++i) ctx.play({{kA, 2, 110, i == 2 ? "m0_talk" : nullptr}});
    ctx.play({{kRight, 34, 10, nullptr}, {kUp, 3, 10, nullptr}});
    for (int i = 0; i < 14 && !shadeLive(); ++i) ctx.play({{kA, 2, 50, nullptr}});
    if (!shadeLive()) ctx.fail("gate did not open");
    ctx.play({{0, 0, 40, "m1_menu"}, {kA, 2, 90, "m1_city"}, {kUp, 3, 10, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 60, nullptr}, {kA, 2, 100, "m1_back"}});
    reload(kAutoKey);
    if (g.map != MapId::Town || !musubiOn(g)) ctx.fail("city round trip: map " + std::to_string(static_cast<int>(g.map)));
    // みやこの なかを みる
    const MapDef& city = mapDef(MapId::Olyun);
    int talked = 0;
    for (const auto& n : city.npcs)
        for (int i = 0; i < kPairs; ++i)
            if (n.look == pairDef(i).lookB && !n.wander) {
                const Talk a = n.talk(g);
                if (!heardB(g, i) || a.action != Action::Got) ctx.fail("wish not heard");
                ++talked;
            }
    if (talked != kPairs) ctx.fail("city people");
    g.musubi &= ~0xFF00u;
    go(MapId::Olyun, 12, 13, Dir::Up, "m2_fountain");
    go(MapId::Olyun, 20, 9, Dir::Up, "m2_taro");
    ctx.play({{kA, 2, 90, "m2_talk"}});
    go(MapId::Olyun, 6, 12, Dir::Left, "m2_west");
    go(MapId::Olyun, 19, 19, Dir::Up, "m2_south");
    // むらの ぬしに きく (いちどめは ねがい、つぎは いつもの はなし)
    for (int i = 0; i < kPairs; ++i) {
        if (musubiLeaderTalk(g, pairDef(i).trainer).lines.empty() || !heardA(g, i)) ctx.fail("leader wish");
        if (!musubiLeaderTalk(g, pairDef(i).trainer).lines.empty()) ctx.fail("leader wish twice");
        g.musubi |= 1u << (8 + i);
    }
    {
        GameState b;
        if (!b.deserialize(g.serialize()) || b.musubi != g.musubi) ctx.fail("musubi save");
    }
    // えんむすびちょう
    const int* order = musubiOrderB();
    ctx.console.goTo(makeMusubi(g, false), 1);
    ctx.play({{0, 0, 40, "m3_book"}, {kA, 2, 20, nullptr}, {kA, 2, 60, "m3_wrong"}, {kA, 2, 30, nullptr}, {kB, 2, 20, nullptr}});
    auto phase = [&] { return musubiProbe().phase; };
    auto solveNow = [&](const std::string& shot) {
        for (int k = 0; k < 12 && (phase() == 1 || phase() == 11); ++k) {
            ctx.play({{kStart, 2, 6, nullptr}, {kDown, 2, 6, nullptr}, {kA, 2, 6, (shot + std::to_string(k)).c_str()}});
            if (musubiProbe().board->solved()) ctx.play({{0, 0, 80, nullptr}});
        }
    };
    for (int i = 0; i < kPairs; ++i) {
        for (int k = 0; k < 20 && musubiProbe().left != i; ++k) ctx.play({{kDown, 2, 6, nullptr}});
        ctx.play({{kA, 2, 10, nullptr}});
        for (int k = 0; k < 20 && musubiProbe().right != i; ++k) ctx.play({{kDown, 2, 6, nullptr}});
        ctx.play({{kA, 2, 30, ("m4_thread" + std::to_string(i)).c_str()}});
        if (phase() != 1) { ctx.fail("pair did not open the puzzle " + std::to_string(i)); return; }
        solveNow("m4_s" + std::to_string(i) + "_");
        if (phase() != 2) { ctx.fail("no meeting scene " + std::to_string(i)); return; }
        ctx.play({{0, 0, 90, ("m5_tale" + std::to_string(i)).c_str()}});
        for (int k = 0; k < 16 && phase() == 2; ++k) ctx.play({{kA, 2, 40, nullptr}});
        if (i == 3) ctx.play({{0, 0, 10, "m5_book"}});
    }
    ctx.play({{0, 0, 80, "m6_field"}});
    reload(kAutoKey);
    if (tiedCount(g) != kPairs || order[0] < 0) ctx.fail("not all tied: " + std::to_string(tiedCount(g)));
    g.opt.autosave = 1;
    go(MapId::Olyun, 11, 14, Dir::Down, "m6_city");
    go(MapId::Town, 18, 9, Dir::Up, "m6_stalls");
    // おまつり
    go(MapId::Town, 14, 22, Dir::Up, "m7_town");
    for (int i = 0; i < 4 && phase() < 10; ++i) ctx.play({{kA, 2, 60, nullptr}});
    ctx.play({{0, 0, 60, "m7_party"}});
    if (phase() != 10) { ctx.fail("the festival did not start"); return; }
    for (int i = 0; i < 24 && phase() == 10; ++i) ctx.play({{kA, 2, 50, i == 5 ? "m7_rumble" : nullptr}});
    ctx.play({{0, 0, 20, "m8_big"}});
    solveNow("m8_s");
    ctx.play({{0, 0, 60, "m9_rope"}});
    for (int i = 0; i < 24 && phase() == 12; ++i) ctx.play({{kA, 2, 60, nullptr}});
    if (phase() != 13) { ctx.fail("no tug"); return; }
    ctx.play({{kA, 2, 3, "m9_early"}, {0, 0, 150, nullptr}});
    if (phase() != 13) ctx.fail("the tug must not be lost");
    for (int i = 0; i < 4000 && phase() == 13; ++i) {
        if (std::abs(musubiProbe().ring) <= 4) ctx.play({{kA, 1, 8, musubiProbe().tug == 5 ? "m9_pull" : nullptr}});
        else ctx.play({{0, 0, 1, nullptr}});
    }
    ctx.play({{0, 0, 60, "n0_stop"}});
    for (int i = 0; i < 30 && phase() == 14; ++i) ctx.play({{kA, 2, 60, nullptr}});
    if (phase() != 15) ctx.fail("no credits");
    ctx.play({{0, 0, 400, "n1_roll"}, {kA, 700, 160, "n2_end"}, {kA, 2, 100, "n3_field"}});
    reload(kSaveKey);
    if (!musubiDone(g)) ctx.fail("the festival is not saved");
    // いとむすび あそび
    ctx.console.goTo(makeMusubi(g, true), 1);
    ctx.play({{0, 0, 40, "n4_list"}, {kDown, 2, 10, nullptr}, {kDown, 2, 10, nullptr}, {kA, 2, 30, "n4_play"}});
    solveNow("n4_s");
    ctx.play({{0, 0, 100, "n5_prize"}, {kA, 2, 30, nullptr}, {kB, 2, 60, nullptr}});
    reload(kAutoKey);
    if (!((g.threads >> 10) & 1u)) ctx.fail("free thread puzzle is not saved");
}

// やしろの しれん: しかけが とけるかを さがして、その とおりに じっさいに あそぶ
struct TrialNode {
    int x, y;
    TrialState st;
    int from;
    int dir;    // すすむ / しらべる むき
    bool use;
};
constexpr int kDx[] = {0, 0, -1, 1}, kDy[] = {1, -1, 0, 0};  // Dir の じゅん
std::string trialKey(const TrialNode& n) {
    std::string k = std::to_string(n.x) + "," + std::to_string(n.y) + "," + std::to_string(n.st.water[0] * 4 + n.st.water[1] * 2 + n.st.helped) + "," + std::to_string(n.st.furnace) + "," + std::to_string(n.st.flame);
    for (int v : n.st.lit) k += "l" + std::to_string(v);
    for (int v : n.st.burnt) k += "b" + std::to_string(v);
    k += "w" + std::to_string(n.st.wind) + "h" + std::to_string(n.st.held) + "g" + std::to_string(n.st.goal);
    std::vector<int> men = n.st.men;
    std::sort(men.begin(), men.end());
    for (int v : men) k += "m" + std::to_string(v);
    for (const auto& [a, v] : n.st.part) k += static_cast<char>('0' + v);
    return k;
}
// ぬしの まへの とびらまで。とけない とき からっぽ
std::vector<TrialNode> solveTrial(const GameState& g, MapId m, int* dead = nullptr) {
    std::vector<TrialNode> v;
    std::set<std::string> seen;
    TrialNode s{7, trialHallY(m) - 3, {}, -1, 0, false};
    s.st.enter(g, m);
    v.push_back(s);
    seen.insert(trialKey(s));
    int goal = -1;
    std::vector<int> ok;
    std::map<std::string, int> id = {{trialKey(s), 0}};
    std::map<int, std::vector<int>> back;
    const MapDef& md = mapDef(m);
    auto prop = [&](int x, int y) {
        for (const auto& p : md.props)
            if (p.x == x && p.y == y) return true;
        return false;
    };
    for (size_t i = 0; i < v.size() && v.size() < 600000; ++i) {
        if (v[i].y == kTrialGateY) {
            if (goal < 0) goal = static_cast<int>(i);
            ok.push_back(static_cast<int>(i));
            if (!dead) break;
            continue;
        }
        for (int d = 0; d < 4; ++d) {
            TrialNode n = v[i];
            n.from = static_cast<int>(i);
            n.dir = d;
            n.use = false;
            const int x = n.x + kDx[d], y = n.y + kDy[d];
            const char c = md.at(x, y);
            if ((tileSolid(c) && !n.st.solid(c, x, y)) || c == 'x' || prop(x, y) || y > trialHallY(m) - 3) continue;
            if (int gx = n.x, gy = n.y, len = 0; trialGlide(n.st, gx, gy, kDx[d], kDy[d], len)) {
                n.x = gx;
                n.y = gy;
            } else if (n.st.solid(c, x, y)) {
                if (c == '7') continue;
                const TrialUse u = trialUse(g, n.st, x, y, n.x, n.y);
                n.st.busy = 0;
                n.use = true;
                if (u.ask) trialAnswer(g, n.st);
            } else {
                n.x = x;
                n.y = y;
                if (trialStep(n.st, x, y)) continue;  // ひを きらさずに いける みちを さがす
            }
            const std::string key = trialKey(n);
            if (seen.insert(key).second) {
                v.push_back(n);
                if (dead) id[key] = static_cast<int>(v.size()) - 1;
            }
            if (dead) back[id[key]].push_back(static_cast<int>(i));
        }
        for (int d = 0; dead && d < 4; ++d)
            if (md.at(v[i].x + kDx[d], v[i].y + kDy[d]) == '7') ok.push_back(static_cast<int>(i));
    }
    if (dead) {
        std::set<int> good(ok.begin(), ok.end());
        if (md.at(7, trialHallY(m) - 3) == 'f' && trialKind(m) == TrialKind::Wind) good.insert(0);
        std::vector<int> q(good.begin(), good.end());
        for (size_t i = 0; i < q.size(); ++i)
            for (int b : back[q[i]])
                if (good.insert(b).second) q.push_back(b);
        *dead = static_cast<int>(v.size() - good.size());
    }
    std::vector<TrialNode> path;
    for (int i = goal; i >= 0; i = v[static_cast<size_t>(i)].from) path.push_back(v[static_cast<size_t>(i)]);
    std::reverse(path.begin(), path.end());
    return path;
}
int deadEnds(const GameState& g, MapId m) {
    int n = 0;
    solveTrial(g, m, &n);
    return n;
}
SpeciesId helperFor(TrialKind k) {
    for (int i = 1; i < static_cast<int>(SpeciesId::Count); ++i)
        if (speciesDef(static_cast<SpeciesId>(i)).type == trialType(k)) return static_cast<SpeciesId>(i);
    return SpeciesId::None;
}
// ばしょから ばしょへ (しかけは うごかさない)
std::vector<int> walkTrial(const TrialState& st, int x, int y, int tx, int ty) {
    const MapDef& m = mapDef(st.map);
    std::map<int, std::pair<int, int>> from;
    std::vector<int> q = {TrialState::key(x, y)}, path;
    from[q[0]] = {-1, -1};
    for (size_t i = 0; i < q.size(); ++i) {
        if (q[i] == TrialState::key(tx, ty)) {
            for (int k = q[i]; from[k].first >= 0; k = from[k].first) path.insert(path.begin(), from[k].second);
            return path;
        }
        for (int d = 0; d < 4; ++d) {
            const int a = q[i] % 64 + kDx[d], b = q[i] / 64 + kDy[d];
            const char c = m.at(a, b);
            if (tileSolid(c) || c == 'x' || c == 'D' || st.solid(c, a, b) || from.count(TrialState::key(a, b))) continue;
            from[TrialState::key(a, b)] = {q[i], d};
            q.push_back(TrialState::key(a, b));
        }
    }
    return {-1};
}
void trials(Context& ctx) {
    GameState g;
    g.name = "ウリ";
    g.flags = kFlagTalkedMom | kFlagMetObaba | kFlagDay2 | kFlagGotStarter;
    for (int i = 0; i < 80; ++i) g.beaten.set(static_cast<size_t>(i));
    for (int i : {7, 8, 12, 13, 24, 25, 26, 32, 33, 42, 43, 50, 51, 60, 61, 68, 69, kTrainerKanae, kTrainerSoramaru, kTrainerShizuri, kTrainerYoi, kTrainerAsahi}) g.beaten.reset(static_cast<size_t>(i));
    g.own(SpeciesId::Honoko);
    g.party = {lead(SpeciesId::Moguchi, 60)};
    const TrialProbe& pr = trialProbe();
    const uint16_t keys[] = {kDown, kUp, kLeft, kRight};
    int no = 0;
    auto shot = [&](const char* s) { ctx.shot((std::string("v") + s).c_str()); };
    auto closeTalk = [&] {
        for (int i = 0; i < 60 && !pr.walk; ++i) ctx.play({{kB, 2, 12, nullptr}});
        if (!pr.walk) ctx.fail("trial talk does not close"), ctx.shot("v_stuck");
    };
    auto enter = [&](MapId m, const GameState& s) {
        GameState t = s;
        t.map = m;
        t.x = 7;
        t.y = trialHallY(m) + 1;
        t.dir = Dir::Up;
        trialProbe() = {};
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 90, nullptr}});
    };
    auto step = [&](int d) {
        const int x = pr.x + kDx[d], y = pr.y + kDy[d];
        // まえぶれを みて しずくを よける
        for (int i = 0; i < 300 && mapDef(pr.st.map).at(x, y) == 'd' && (pr.st.t + static_cast<uint32_t>(x * 37 + y * 53)) % 130 != 38; ++i) ctx.play({{0, 0, 1, nullptr}});
        int gx = pr.x, gy = pr.y, len = 0;
        const bool glide = trialGlide(pr.st, gx, gy, kDx[d], kDy[d], len);
        const int ox = pr.x, oy = pr.y;
        for (int i = 0; i < 40 && pr.x == ox && pr.y == oy && pr.walk; ++i) ctx.play({{keys[d], 1, 0, nullptr}});
        for (int i = 0; i < 120 && !pr.walk; ++i) ctx.play({{0, 0, 1, nullptr}});
        if (glide ? pr.x != gx || pr.y != gy : pr.x != x || pr.y != y) ctx.fail("trial step blocked at " + std::to_string(pr.x) + "," + std::to_string(pr.y));
    };
    auto playPath = [&](const std::vector<TrialNode>& p, const char* name) {
        for (size_t i = 1; i < p.size() && !ctx.failed(); ++i) {
            if (!p[i].use) {
                step(p[i].dir);
            } else {
                ctx.play({{keys[p[i].dir], 2, 8, nullptr}, {kA, 2, 8, nullptr}, {0, 0, 1, (no + 1) % 5 == 0 ? (std::string("vbusy_") + name).c_str() : nullptr}, {0, 0, 22, nullptr}});
                for (int k = 0; k < 90 && pr.st.busy > 0; ++k) ctx.play({{0, 0, 1, nullptr}});
                if (no++ % 3 == 0) shot((std::string(name) + std::to_string(no)).c_str());
                for (int k = 0; k < 12 && p[i].st.helped && !pr.st.helped; ++k) ctx.play({{kA, 2, 40, nullptr}});
                closeTalk();
            }
            if (i + 1 < p.size() && (p[i].x != pr.x || p[i].y != pr.y || p[i].st.flame != pr.st.flame || p[i].st.men != pr.st.men || p[i].st.part != pr.st.part || p[i].st.wind != pr.st.wind)) ctx.fail(std::string(name) + ": play differs from the plan at " + std::to_string(pr.x) + "," + std::to_string(pr.y) + " flame " + std::to_string(pr.st.flame) + "/" + std::to_string(p[i].st.flame));
            if (i == p.size() / 2) shot((std::string(name) + "_half").c_str());
        }
    };
    const MapId solved[] = {MapId::Trial, MapId::FireTrial, MapId::WindTrial, MapId::SnowTrial, MapId::LightTrial};
    const char* const names[] = {"water", "fire", "thunder", "metal", "wind", "snow", "night", "light"};
    for (MapId m : solved) {
        const int kind = static_cast<int>(trialKind(m));
        const char* name = names[kind];
        const auto path = solveTrial(g, m);
        if (path.empty()) return ctx.fail(std::string(name) + " trial cannot be solved");
        GameState h = g;  // とくいな ちびがみが いると はやい
        h.party.push_back(makeChibi(helperFor(static_cast<TrialKind>(kind)), 30));
        const auto quick = solveTrial(h, m);
        int uses = 0;
        for (const auto& n : path) uses += n.use;
        std::printf("  %s trial: %zu steps (%d uses), with a helper %zu\n", name, path.size() - 1, uses, quick.size() - 1);
        if (quick.empty() || quick.size() >= path.size()) ctx.fail(std::string(name) + ": the helper does not help");
        enter(m, g);
        shot((std::string(name) + "_intro").c_str());
        closeTalk();
        shot((std::string(name) + "_hall").c_str());
        for (int i = 0; i < 4; ++i) step(1);
        playPath(path, name);
        ctx.play({{0, 0, 30, nullptr}});
        shot((std::string(name) + "_clear").c_str());
        closeTalk();
        if (!pr.st.open) ctx.fail(std::string(name) + " trial is not cleared");
        enter(m, h);
        closeTalk();
        for (int i = 0; i < 4; ++i) step(1);
        const std::string qn = std::string(name) + "_help";
        playPath(quick, qn.c_str());
        ctx.play({{0, 0, 30, nullptr}});
        shot(qn.c_str());
        closeTalk();
        if (!pr.st.open) ctx.fail(qn + " is not cleared");
        // わきの とびら
        GameState d = g;
        d.beaten.set(static_cast<size_t>(kTrialBit + kind));
        enter(m, d);
        step(1);
        for (int i = 0; i < 6; ++i) step(2);
        ctx.play({{kUp, 2, 8, nullptr}, {kUp, 6, 90, nullptr}});
        ctx.play({{0, 0, 60, nullptr}});
        shot((std::string(name) + "_side").c_str());
        if (pr.y > 3) ctx.fail(std::string(name) + ": the side door does not open");
    }
    int metalTurns = 0;
    // かね: みぞの むきを ぜんぶ ためして、つながる みちを つくる
    for (int help = 0; help < 2 && !ctx.failed(); ++help) {
        GameState h = g;
        if (help) h.party.push_back(makeChibi(helperFor(TrialKind::Metal), 30));
        enter(MapId::MetalTrial, h);
        shot(help ? "metal_help_intro" : "metal_intro");
        closeTalk();
        for (int i = 0; i < 4; ++i) step(1);
        const MapDef& md = mapDef(MapId::MetalTrial);
        auto use = [&](int tx, int ty) {
            std::vector<int> best = {-1};
            int face = 0;
            for (int d = 0; d < 4; ++d) {
                const int a = tx - kDx[d], b = ty - kDy[d];
                if (tileSolid(md.at(a, b)) || md.at(a, b) == 'x' || pr.st.solid(md.at(a, b), a, b)) continue;
                const auto w = walkTrial(pr.st, pr.x, pr.y, a, b);
                if (!w.empty() && w[0] < 0) continue;
                if ((!best.empty() && best[0] < 0) || w.size() < best.size()) best = w, face = d;
            }
            if (!best.empty() && best[0] < 0) return ctx.fail("metal: cannot reach " + std::to_string(tx) + "," + std::to_string(ty));
            for (int d : best) step(d);
            ctx.play({{keys[face], 2, 8, nullptr}, {kA, 2, 12, nullptr}});
        };
        int turns = 0;
        for (int part = 0; part < 2 && !ctx.failed(); ++part) {
            int tx = 0, ty = 0;
            for (int y = 0; y < md.h(); ++y)
                for (int x = 0; x < md.w(); ++x)
                    if (md.at(x, y) == '<' && (y > 16) == (part == 0)) tx = x, ty = y;
            if (part == 0 && !help) {  // つながって いなければ こぼれる
                use(tx, ty);
                ctx.play({{0, 0, 30, "v_metal_spill"}});
                for (int i = 0; i < 300 && pr.st.busy > 0; ++i) ctx.play({{0, 0, 1, nullptr}});
                closeTalk();
                if (pr.st.bridge) ctx.fail("metal must spill at first");
            }
            // むきの くみあわせを みちに そって さがす
            std::map<int, int> want;
            std::map<int, int> bestWant;
            size_t bestN = 99;
            const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
            auto go = [&](auto&& self, int x, int y, int d) -> void {
                x += dx[d], y += dy[d];
                const char c = md.at(x, y);
                if (c == '-' || c == '>') {
                    if (want.size() < bestN) bestN = want.size(), bestWant = want;
                    return;
                }
                if (c == '/' || c == '|') return self(self, x, y, d);
                const int k = TrialState::key(x, y);
                if ((c != '(' && c != ')' && c != '[') || want.count(k)) return;
                const int from = (d + 2) % 4;
                for (int r = 0; r < 4; ++r) {
                    if (c == '[' && !help && r != pr.st.part.at(k)) continue;
                    if (c == ')' && r != d % 2) continue;
                    const int out = c == ')' ? d : from == r ? (r + 1) % 4 : from == (r + 1) % 4 ? r : -1;
                    if (out < 0) continue;
                    want[k] = r;
                    self(self, x, y, out);
                    want.erase(k);
                }
            };
            go(go, tx, ty, tx < 7 ? 1 : 3);
            if (bestWant.empty()) return ctx.fail("metal trial cannot be solved");
            for (const auto& [k, r] : bestWant)
                for (int i = 0; i < 4 && (md.at(k % 64, k / 64) == ')' ? pr.st.part.at(k) % 2 != r % 2 : pr.st.part.at(k) != r); ++i, ++turns) {
                    use(k % 64, k / 64);
                    closeTalk();
                }
            use(tx, ty);
            ctx.play({{0, 0, 40, (std::string("v_metal_flow") + std::to_string(help * 2 + part)).c_str()}});
            for (int i = 0; i < 400 && pr.st.busy > 0; ++i) ctx.play({{0, 0, 1, nullptr}});
            closeTalk();
            if (part == 0 ? !pr.st.bridge : !pr.st.goal) ctx.fail("metal: the iron does not arrive");
        }
        const auto w = walkTrial(pr.st, pr.x, pr.y, 7, kTrialGateY);
        for (int d : w) d < 0 ? ctx.fail("metal: the gate is not reachable") : step(d);
        ctx.play({{0, 0, 30, "v_metal_clear"}});
        closeTalk();
        std::printf("  metal trial: %d turns%s\n", turns, help ? " with a helper" : "");
        if (!pr.st.done) ctx.fail("metal trial is not cleared");
        if (help && turns >= metalTurns) ctx.fail("metal: the helper does not help");
        metalTurns = turns;
    }
    // よる: つきを おいかける。1ぽごとに さきを よむ
    for (int help = 0; help < 2 && !ctx.failed(); ++help) {
        GameState h = g;
        if (help) h.party.push_back(makeChibi(helperFor(TrialKind::Night), 30));
        enter(MapId::NightTrial, h);
        closeTalk();
        for (int i = 0; i < 4; ++i) step(1);
        const MapDef& md = mapDef(MapId::NightTrial);
        if (!help) {  // やみに でると もどされる
            step(1);
            ctx.play({{kLeft, 90, 0, nullptr}, {0, 0, 400, "v_night_dark"}});
            if (pr.walk && md.at(pr.x, pr.y) == '8') ctx.fail("the dark does not swallow");
            closeTalk();
            if (md.at(pr.x, pr.y) != 'f') ctx.fail("must return to a safe floor");
        }
        int steps = 0;
        const uint32_t t0 = pr.st.t;
        struct N { int x, y, t, dark, from, d; };
        while (pr.y > kTrialGateY && !ctx.failed() && steps < 400) {
            std::vector<N> v = {{pr.x, pr.y, 0, pr.st.dark, -1, -1}};
            std::set<std::array<int, 3>> seen;
            int goal = -1;
            for (size_t i = 0; i < v.size() && goal < 0 && v.size() < 400000; ++i) {
                for (int d = -1; d < 4; ++d) {
                    N n = v[i];
                    n.from = static_cast<int>(i);
                    n.d = d;
                    const int len = d < 0 ? 6 : 18;
                    if (d >= 0) n.x += kDx[d], n.y += kDy[d];
                    const char c = md.at(n.x, n.y);
                    if (d >= 0 && (tileSolid(c) || c == 'x' || n.y > trialHallY(MapId::NightTrial) - 3)) continue;
                    if (c != '8') n.dark = 0;
                    else
                        for (int k = 0; k < len; ++k) n.dark = trialMoonlit(pr.st.t + static_cast<uint32_t>(n.t + k), n.x, n.y) ? std::max(0, n.dark - 3) : n.dark + 1;
                    n.t += len;
                    if (n.dark > trialGrace(help) - 6 || n.t > 4000) continue;
                    if (!seen.insert({n.x * 64 + n.y, n.t / 6, n.dark / 4}).second) continue;
                    v.push_back(n);
                    if (n.y == kTrialGateY) {
                        goal = static_cast<int>(v.size()) - 1;
                        break;
                    }
                }
            }
            if (goal < 0) return ctx.fail("night trial cannot be solved from " + std::to_string(pr.x) + "," + std::to_string(pr.y));
            std::vector<int> ds;
            for (int i = goal; v[static_cast<size_t>(i)].from >= 0; i = v[static_cast<size_t>(i)].from) ds.insert(ds.begin(), v[static_cast<size_t>(i)].d);
            for (size_t i = 0; i < ds.size() && i < 6 && pr.y > kTrialGateY; ++i, ++steps) {
                if (ds[i] < 0) ctx.play({{0, 0, 6, nullptr}});
                else step(ds[i]);
                if (steps % 25 == 24 && !help) shot(("night" + std::to_string(steps / 25)).c_str());
            }
        }
        std::printf("  night trial: %d frames%s\n", static_cast<int>(pr.st.t - t0), help ? " with a helper" : "");
        ctx.play({{0, 0, 30, "v_night_clear"}});
        closeTalk();
        if (!pr.st.done) ctx.fail("night trial is not cleared");
    }
    // すず: もとに もどる。どこまで うごかしても すずか とびらに いける
    for (MapId m : {MapId::SnowTrial, MapId::LightTrial, MapId::WindTrial}) {
        const int dead = deadEnds(g, m);
        if (dead) ctx.fail(std::string(names[static_cast<int>(trialKind(m))]) + ": stuck states " + std::to_string(dead));
    }
    // しるしを もっていても、わきの とびらからでは こえた ことに ならない
    {
        GameState t = g;
        t.beaten.set(static_cast<size_t>(kTrainerSoramaru));
        t.map = MapId::WindTrial;
        t.x = 7;
        t.y = 6;
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 90, nullptr}});
        closeTalk();
        step(0);
        ctx.play({{0, 0, 40, nullptr}});
        if (pr.st.done) ctx.fail("the reward must be earned");
    }
    // どの とびらも、こえる まえは しまっている。とちゅうの セーブは いりぐちから
    {
        GameState t = g;
        t.map = MapId::FireTrial;
        t.x = 7;
        t.y = 3;
        ctx.console.goTo(makeField(t, false), 1);
        ctx.play({{0, 0, 90, nullptr}});
        if (pr.y < trialHallY(t.map)) ctx.fail("a save in the middle of a trial must start from the hall");
        closeTalk();
    }
    // たいこ: 3つ うつ。なにも しなければ すすまない
    enter(MapId::ThunderTrial, g);
    shot("thunder_intro");
    closeTalk();
    for (int i = 0; i < 4; ++i) step(1);
    auto go = [&](std::initializer_list<int> ds) {
        for (int d : ds) step(d);
    };
    auto drum = [&](int k, int face) {
        ctx.play({{keys[face], 2, 8, nullptr}, {kA, 2, 20, nullptr}});
        if (!pr.drumming) return ctx.fail("the drum does not start");
        if (k == 0) {
            ctx.play({{0, 0, 900, "v_drum_idle"}});
            if (!pr.drumming || pr.st.drums != 0) ctx.fail("the drum must wait");
            ctx.play({{kStart, 2, 10, nullptr}});
            if (pr.drumming) ctx.fail("cannot leave the drum");
            ctx.play({{kA, 2, 20, nullptr}});
        }
        for (int i = 0; i < 9000 && pr.drumming; ++i) {
            const uint16_t b = pr.due == 'x' ? kA : pr.due == 'o' ? kB : 0;
            ctx.play({{b, 1, b ? 1 : 0, nullptr}});
            if (i == 130 || i == 240 || i == 330) shot(("drum" + std::to_string(k) + "_" + std::to_string(i)).c_str());
        }
        if (pr.st.drums != k + 1) ctx.fail("drum " + std::to_string(k) + " is not done");
        closeTalk();
    };
    go({1, 3, 3});
    drum(0, 3);
    shot("thunder_room");
    go({2, 2, 1, 1, 1, 1, 2, 2});
    drum(1, 2);
    go({3, 3, 1, 1, 1, 1, 3, 3});
    drum(2, 3);
    go({2, 2, 1, 1});
    ctx.play({{0, 0, 30, "v_thunder_clear"}});
    closeTalk();
    if (!pr.st.open) ctx.fail("thunder trial is not cleared");
}

// ---------------------------------------------------------------- さとづくり
struct SatoSim {
    Context& ctx;
    GameState g;
    SatoLife life;
    std::string where = "?";
    bool first = true;  // えらぶ ときの こたえ
    int fights = 0, fests = 0;

    void check(const Lines& l) {
        for (const auto& p : l) {
            int rows = 1;
            size_t b = 0;
            while (true) {
                const size_t e = p.find('\n', b);
                if (codepointCount(p.substr(b, e == std::string::npos ? e : e - b)) > 18) ctx.fail("sato: long line [" + where + "] " + p);
                if (e == std::string::npos) break;
                b = e + 1;
                ++rows;
            }
            if (rows > 2 || p.empty()) ctx.fail("sato: bad page [" + where + "] " + p);
            if (p.find('{') != std::string::npos) ctx.fail("sato: raw key " + p);
        }
    }
    void refresh() { life.enter(g, MapId::Sato, 77 + static_cast<uint32_t>(g.sato.day)); }
    void night() {
        check(satoTick(g, 1));
        refresh();
    }
    void run(SatoOut o) {
        for (int k = 0; k < 8 && o.any(); ++k) {
            check(o.lines);
            if (codepointCount(o.yes) > 14 || codepointCount(o.no) > 14) ctx.fail("sato: long choice " + o.yes);
            if (o.code > 0) {
                SatoOut n = life.answer(g, o.code, o.ask ? first : true);
                if (n.any()) { o = n; continue; }
            }
            if (o.act == SatoOut::Night) night();
            else if (o.act == SatoOut::Fight) { ++fights; refresh(); o = life.poll(g); continue; }
            else if (o.act == SatoOut::Fest) {
                ++fests;
                life.startFest(g);
                for (int i = 0; i < kFestTime + 2; ++i) life.update(g, 16, 18, false, static_cast<uint32_t>(i));
                o = life.poll(g);
                continue;
            } else if (o.act == SatoOut::Name) { g.sato.name = "ひだまりの"; g.sato.main = kSatoWaitShige; }
            break;
        }
    }
    bool talk(int who, bool person = true) {
        for (const auto& f : life.folk())
            if (f.person == person && f.id == who && !f.hidden) {
                const SatoPos p{f.x, f.y};
                run(life.use(g, p.x, p.y, Dir::Up));
                return true;
            }
        return false;
    }
    void use(int x, int y, Dir d = Dir::Up) { run(life.use(g, x, y, d)); }
    void move(SpeciesId sp) { g.sato.mates.push_back({makeChibi(sp, 12), 0, -1, 0}); refresh(); }
    void need(int step, const char* what) {
        if (g.sato.main != step) ctx.fail(std::string("sato step: ") + what + " main=" + std::to_string(g.sato.main) + " want " + std::to_string(step));
        // どの だんかいでも セーブして おなじに もどる・ばしょに とどく
        GameState r;
        if (!r.deserialize(g.serialize()) || r.sato.pack() != g.sato.pack() || r.sato.packMates() != g.sato.packMates()) ctx.fail(std::string("sato save: ") + what);
        check(satoSay(g, {satoGoal(g)}));
        std::vector<int> seen(kSatoW * kSatoH, 0);
        std::vector<SatoPos> q = {{26, 13}};
        seen[13 * kSatoW + 26] = 1;
        for (size_t i = 0; i < q.size(); ++i)
            for (const auto& [a, b] : {SatoPos{1, 0}, SatoPos{-1, 0}, SatoPos{0, 1}, SatoPos{0, -1}}) {
                const int x = q[i].x + a, y = q[i].y + b;
                if (x < 0 || y < 0 || x >= kSatoW || y >= kSatoH || seen[static_cast<size_t>(y * kSatoW + x)]) continue;
                if (life.solid(g, x, y, false)) { seen[static_cast<size_t>(y * kSatoW + x)] = 2; continue; }
                seen[static_cast<size_t>(y * kSatoW + x)] = 1;
                q.push_back({x, y});
            }
        auto reach = [&](int x, int y, const char* n) { if (!seen[static_cast<size_t>(y * kSatoW + x)]) ctx.fail(std::string("sato reach: ") + n + " at " + what); };
        reach(14, 3, "hokora");
        reach(21, 5, "hut");
        reach(kSatoLamp.x, kSatoLamp.y, "lamp");
        for (const auto& p : kSatoPlotPos) reach(p.x + 1, p.y + 3, "plot");
        for (const auto& p : kStormPos) reach(p.x, p.y, "storm");
        for (const auto& f : life.folk())
            if (!f.hidden) reach(f.x, f.y, "folk");
        for (int x = kDigX; x < kDigX + kDigW; ++x) reach(x, 14, "dig");
    }
    void raise(int plot, int kind) {
        g.sato.wood = std::max(g.sato.wood, 20);
        g.sato.stone = std::max(g.sato.stone, 20);
        if (!satoCanBuild(g, kind)) ctx.fail("sato cannot build");
        g.sato.plot[plot] = kind + kSatoWork;
        if (g.sato.main == kSatoBuild) g.sato.main = kSatoWaitBuild;
        refresh();
        need(g.sato.main, "scaffold");
        night();
        if (!g.sato.built(kind)) ctx.fail("sato not built");
    }
    void solveEvent() {
        SatoState& s = g.sato;
        const int ev = s.ev;
        where = "event " + std::to_string(ev);
        need(s.main, "event");
        switch (ev) {
            case kEvLostChild: case kEvHide:
                if (ev == kEvHide && !(s.evStep & 1)) { const bool f = first; first = true; if (!talk(kMame)) ctx.fail("sato hide: no mame"); first = f; }
                for (const auto& p : {SatoPos{8, 21}, {24, 23}, {12, 3}, {24, 5}, {8, 9}, {25, 21}, {3, 25}, {13, 21}}) use(p.x, p.y);
                break;
            case kEvQuarrel: refresh(); talk(s.evA, false); break;
            case kEvFever: { const bool f = first; first = true; g.item(ItemId::Yakusou) = 1; talk(kNae); first = f; break; }
            case kEvRelic: for (const auto& p : {SatoPos{9, 22}, {23, 24}, {11, 6}, {17, 7}, {8, 16}, {18, 20}}) use(p.x, p.y); break;
            case kEvGuest: use(18, 13); s.ev = kEvNone; break;
            case kEvDish: talk(kNae); break;
            case kEvFlowers: talk(kMame); for (const auto& p : {SatoPos{13, 8}, {16, 8}, {13, 10}, {16, 10}, {13, 16}, {16, 16}, {13, 18}, {16, 20}}) use(p.x, p.y); break;
            case kEvBoar: g.party = {lead(SpeciesId::Raijuu, 60)}; use(8, 17); break;
            default: break;
        }
        if (s.ev != kEvNone) ctx.fail("sato event left " + std::to_string(ev) + " step " + std::to_string(s.evStep));
    }
};

void satoStory(Context& ctx, bool first, std::set<int>& seenEv) {
    SatoSim t{ctx, {}, {}, "start", first};
    GameState& g = t.g;
    g.map = MapId::Sato;
    g.name = "まんまるん";
    g.x = 26; g.y = 13;
    g.beaten.set(kTrainerMizuki);
    for (int id : {kTrainerHomura, kTrainerRaizou, kTrainerKanae, kTrainerSoramaru, kTrainerShizuri, kTrainerYoi, kTrainerAsahi}) g.beaten.set(static_cast<size_t>(id));
    g.set(kFlagGotStarter);
    g.party = {lead(SpeciesId::Homurako, 30), makeChibi(SpeciesId::Mikumaru, 20)};
    SatoState& s = g.sato;
    s.date = 20800;
    t.refresh();
    const bool keep = t.first;
    t.need(kSatoNew, "new");
    t.talk(kKoyomi);
    t.need(kSatoWeeds, "weeds");
    for (const auto& p : {SatoPos{13, 3}, {15, 3}, {13, 4}, {14, 4}, {15, 4}, {14, 5}}) t.use(p.x, p.y);
    t.first = true;
    t.refresh();
    t.talk(kKoyomi);
    t.need(kSatoInvite, "invite");
    t.talk(kKoyomi);
    t.need(kSatoInvite, "nobody yet");
    t.move(SpeciesId::Moguradon);
    t.talk(kKoyomi);
    t.need(kSatoWaitShige, "named");
    t.talk(kKoyomi);  // やすむ
    t.need(kSatoHut, "shige");
    for (const auto& p : {SatoPos{18, 7}, {21, 7}, {12, 11}, {8, 14}, {20, 14}, {24, 14}, {17, 22}, {11, 20}, {10, 7}, {24, 11}, {8, 18}, {12, 25}, {24, 20}, {18, 25}}) t.use(p.x, p.y);
    if (s.wood < 16 || s.stone < 12) ctx.fail("sato junk");
    t.talk(kShige);
    t.talk(kShige);
    t.need(kSatoWaitHut, "hut");
    t.night();
    t.need(kSatoBuild, "build");
    t.raise(0, kHouseTea);
    t.need(kSatoWater, "nae");
    t.use(3, 5);  // はなす まえは ほれない
    if (s.dig) ctx.fail("sato dig early");
    t.talk(kNae);
    // むだに ほる → かずが つきる → うめもどせる
    for (int x = 2; x < 8; ++x) for (int y : {9, 11, 14}) t.use(x, y);
    if (satoDigCount(s.dig) > satoDigMax(g)) ctx.fail("sato dig over");
    for (int x = 2; x < 8; ++x) for (int y : {9, 11, 14}) if (s.dig >> ((y - 5) * 6 + x - 2) & 1) t.use(x, y);
    if (s.dig) ctx.fail("sato dig undo");
    for (const auto& [y, x] : {std::pair<int, int>{0, 1}, {1, 1}, {2, 1}, {2, 2}, {3, 2}, {4, 2}, {4, 3}, {5, 3}, {5, 4}, {6, 4}, {7, 4}, {8, 3}, {8, 4}, {9, 4}}) t.use(x + 2, y + 5);
    t.need(kSatoWaitWater, "water");
    t.night();
    t.need(kSatoLive1, "live1");
    t.raise(1, kHouseSmith);
    t.move(SpeciesId::Mizuhame);
    t.move(SpeciesId::Soyorin);
    auto live = [&](int until) {
        for (int d = 0; d < 40 && s.main != until; ++d) {
            if (s.ev) { seenEv.insert(s.ev); t.solveEvent(); }
            const bool f = t.first;
            t.first = false;
            for (int i = 0; i < kSatoPeople; ++i) t.talk(i);
            for (int i = 0; i < static_cast<int>(s.mates.size()); ++i) t.talk(i, false);
            t.first = f;
            if (s.main != until) t.night();
        }
    };
    t.first = keep;
    live(kSatoKurobe);
    t.need(kSatoKurobe, "kurobe");
    t.talk(kKurobe);
    t.need(kSatoWaitKurobe, "helped");
    t.night();
    t.need(kSatoLost, "lost");
    for (int i : {kKoyomi, kShige, kNae, kMame, kKurobe}) t.talk(i);
    t.talk(kKoyomi);
    if (s.has(kMemoAccused) != keep) ctx.fail("sato accuse");
    t.refresh();
    t.need(kSatoLost, "prints");
    t.use(20, 21, Dir::Right);
    if (keep) { t.refresh(); t.need(kSatoLost, "leaving"); t.talk(kKurobe); }
    t.need(kSatoWaitLost, "found");
    t.night();
    t.need(kSatoLive2, "live2");
    t.raise(2, kHouseBath);
    live(kSatoStorm);
    t.need(kSatoStorm, "storm");
    t.first = true;
    t.talk(kShige);
    if (!t.life.storming()) ctx.fail("sato storm start");
    if (keep) for (const auto& p : kStormPos) for (int i = 0; i < kStormNeed; ++i) t.life.use(g, p.x, p.y, Dir::Up);
    int frames = 0;
    while (t.life.storming() && frames < kStormTime + 10) t.life.update(g, 14, 13, true, static_cast<uint32_t>(frames++));
    std::printf("  sato storm: %d frames\n", frames);
    t.run(t.life.poll(g));
    t.need(kSatoMissing, "missing");
    t.talk(kMame);
    t.use(14, 3);
    t.need(kSatoFumi, "fumi");
    { const Talk o = satoObaba(g); t.check(o.lines); if (o.lines.empty() || !satoObaba(g).lines.empty()) ctx.fail("sato obaba"); }
    t.refresh();
    t.need(kSatoWarm, "warm");
    t.talk(kFumi);
    for (int i : {kShige, kNae, kMame, kKurobe}) if (!t.talk(i)) ctx.fail("sato warm: nobody " + std::to_string(i));
    for (int i = 0; i < static_cast<int>(s.mates.size()); ++i) t.talk(i, false);
    t.need(kSatoRelight, "relight");
    t.talk(kFumi);
    t.refresh();
    t.need(kSatoFest, "fest");
    for (int i : {kShige, kNae, kMame, kKurobe, kFumi}) t.talk(i);
    t.first = keep;
    t.talk(kKoyomi);
    t.need(kSatoDone, "done");
    if (t.fests != 1) ctx.fail("sato fest");
    // そのあとの くらし: ぜんぶの できごと・どの じかんたいでも ひとが いる
    for (int k = kHouseSchool, p = 3; k < kHouseCount; ++k, ++p) t.raise(p, k);
    for (SpeciesId sp : {SpeciesId::Yorunotobari, SpeciesId::Kodamaru, SpeciesId::Hitodama, SpeciesId::Hikirine, SpeciesId::Hinatan}) t.move(sp);
    for (int d = 0; d < 90; ++d) {
        g.tod = static_cast<Tod>(d % 4);
        s.date += d % 3 == 0;
        if (d % 3 == 0) s.gift = 0;
        t.refresh();
        for (int i = 0; i < 900; ++i) t.life.update(g, 14, 20, true, static_cast<uint32_t>(i));
        if (s.ev) seenEv.insert(s.ev);
        for (int i = 0; i < kSatoPeople; ++i) t.talk(i);
        for (int i = 0; i < static_cast<int>(s.mates.size()); ++i) t.talk(i, false);
        g.tod = Tod::Day;
        t.refresh();
        if (s.ev) { seenEv.insert(s.ev); t.solveEvent(); }
        for (const auto& p : kSatoPlotPos) t.use(p.x + 1, p.y + 3);
        t.need(kSatoDone, "after");
        t.night();
    }
    if (static_cast<int>(s.notes.size()) != kSatoNotes || s.notes[0].id != 1) ctx.fail("sato notes " + std::to_string(s.notes.size()));
    for (const auto& n : s.notes) if (satoNoteText(g, n).empty() || satoNoteText(g, n).find('{') != std::string::npos) ctx.fail("sato note text");
    std::printf("  sato: day %d relics %x guests %x fights %d mates %d save %zu bytes\n", s.day, s.relics, s.guests, t.fights, static_cast<int>(s.mates.size()), g.serialize().size());
}

void satoTest(Context& ctx) {
    std::set<int> ev;
    satoStory(ctx, true, ev);
    satoStory(ctx, false, ev);
    for (int i = 1; i < kEvCount; ++i) if (!ev.count(i)) ctx.fail("sato event never " + std::to_string(i));
    // ふるい セーブ・こわれた セーブ
    {
        GameState o, r;
        o.party = {makeChibi(SpeciesId::Honoko, 5)};
        std::string v = o.serialize();
        v.erase(v.find(";s="), v.find(";n=") - v.find(";s="));
        if (!r.deserialize(v) || r.sato.main != 0 || !r.sato.mates.empty()) ctx.fail("sato old save");
        for (const char* bad : {"s=99.1.2", "s=12.0.5.1.0.0.0.77.3.3.3.3.3.0.0.0.0.0.0.2.9.9.1.0/a/b", "s=////,,,/...", "s=-5.x.y/", "s=16"}) {
            GameState q;
            std::string w = v;
            w.insert(w.find(";n="), std::string(";") + bad + ";h=5.10.0.10.0.-1.-1.-1.0.0.20.0.0.あ");
            if (!q.deserialize(w) || q.sato.mates.size() != 1) ctx.fail(std::string("sato bad save ") + bad);
            SatoLife l;
            l.enter(q, MapId::Sato, 3);
            for (int i = 0; i < 300; ++i) l.update(q, 14, 20, true, static_cast<uint32_t>(i));
            satoTick(q, 1);
        }
    }
    // がめん
    GameState g;
    g.set(kFlagGotStarter); g.set(kFlagMetObaba); g.set(kFlagDay2);
    g.beaten.set(kTrainerMizuki);
    g.party = {lead(SpeciesId::Homurako, 30), makeChibi(SpeciesId::Mikumaru, 20)};
    g.box = {makeChibi(SpeciesId::Moguradon, 22), makeChibi(SpeciesId::Kodamaru, 18)};
    g.map = MapId::Town;
    g.x = 5; g.y = 19; g.dir = Dir::Left;
    test::g_hour = 10;
    auto open = [&](const GameState& q) { ctx.console.goTo(makeField(q, false), 1); ctx.play({{0, 0, 60, nullptr}}); };
    auto state = [&] { GameState q; q.deserialize(ctx.storage[kAutoKey]); return q; };
    auto skip = [&](int n) { ctx.play(Context::spamA(n, 6)); };
    open(g);
    ctx.play({{0, 0, 40, "sato_00_rumor"}});
    skip(6);
    ctx.play({{kLeft, 130, 90, "sato_01_arrive"}});
    skip(8);
    if (state().map != MapId::Sato) ctx.fail("sato warp");
    ctx.play({{0, 0, 10, "sato_02_ruin"}});
    GameState q = state();
    q.x = 14; q.y = 6; q.dir = Dir::Up;
    q.sato.main = kSatoWeeds;
    open(q);
    ctx.play({{0, 0, 10, "sato_03_weeds"}, {kA, 4, 20, nullptr}, {kUp, 20, 10, nullptr}, {kA, 4, 20, "sato_04_cut"}});
    q.sato.weeds = 63;
    q.sato.main = kSatoFire;
    q.y = 5;
    open(q);
    auto now = [&]() -> SatoState { return satoProbe().st; };
    auto until = [&](auto ok, int max) { for (int i = 0; i < max && !ok(); ++i) ctx.play({{kA, 3, 14, nullptr}}); if (!ok()) ctx.fail("sato until " + std::to_string(now().main)); };
    // その ひとの となりに たって はなす
    auto near = [&](GameState& v, bool person, int id) {
        ctx.console.goTo(makeField(v, false), 1);
        ctx.play({{0, 0, 8, nullptr}});
        for (int tries = 0; tries < 40; ++tries) {
            for (const auto& f : satoProbe().folk) {
                if (f.person != person || f.id != id) continue;
                const int k = tries % 4;
                static constexpr int ax[] = {0, 1, -1, 0}, ay[] = {1, 0, 0, -1};
                static constexpr Dir d[] = {Dir::Up, Dir::Left, Dir::Right, Dir::Down};
                // もう となりに いる?
                static constexpr uint16_t key[] = {kUp, kLeft, kRight, kDown};
                for (int j = 0; j < 4; ++j)
                    if (tries > 0 && f.x + ax[j] == satoProbe().x && f.y + ay[j] == satoProbe().y) {
                        ctx.play({{key[j], 2, 4, nullptr}});  // そちらを むく
                        return;
                    }
                v.x = f.x + ax[k]; v.y = f.y + ay[k]; v.dir = d[k];
                break;
            }
            ctx.console.goTo(makeField(v, false), 1);
        ctx.play({{0, 0, 8, nullptr}});
        }
        ctx.fail("sato near: nobody " + std::to_string(id));
    };
    test::g_hour = 23;  // よる おそくでも すすめる
    near(q, true, kKoyomi);
    ctx.play({{kA, 4, 60, "sato_05_fire"}});
    until([&] { return now().main == kSatoInvite; }, 20);
    ctx.play({{0, 0, 60, "sato_06_lit"}});
    until([&] { return satoProbe().walk; }, 20);
    until([&] { return now().mates.size() == 1; }, 14);  // はなす → ちょうめん → よぶ → 1ぴきめ
    ctx.play({{0, 0, 30, "sato_09_moved"}, {kB, 4, 40, nullptr}});
    if (!satoProbe().walk) ctx.fail("sato menu close");
    until([&] { return now().main == kSatoName; }, 4);
    ctx.play(Context::spamA(9, 14));
    ctx.play({{0, 0, 30, "sato_10_name"}, {kRight, 3, 6, nullptr}, {kA, 3, 6, nullptr}, {kRight, 3, 6, nullptr}, {kA, 3, 6, nullptr}, {kStart, 3, 8, nullptr}, {kA, 3, 60, "sato_11_named"}});
    until([&] { return now().main == kSatoHut; }, 30);
    ctx.play({{0, 0, 100, "sato_12_morning"}});
    if (state().sato.main != kSatoHut || state().sato.name.empty()) ctx.fail("sato field story");
    test::g_hour = 10;
    // そだった さと
    q = state();
    q.sato.name = "ひだまり";
    q.sato.weeds = 0xFFFFFF; q.sato.junk = 0x3FFF;
    q.sato.main = kSatoWater; q.sato.sub = 2; q.sato.day = 6;
    for (const auto& [y, x] : {std::pair<int, int>{0, 1}, {1, 1}, {2, 1}, {2, 2}, {3, 2}, {4, 2}, {6, 4}}) q.sato.dig |= 1ull << (y * 6 + x);
    q.sato.plot[0] = kHouseTea; q.sato.plot[1] = kHouseSmith + kSatoWork;
    q.sato.mates = {{makeChibi(SpeciesId::Moguradon, 22), 4, 1, 1}, {makeChibi(SpeciesId::Mizuhame, 25), 3, 0, 1}, {makeChibi(SpeciesId::Kodamaru, 18), 2, -1, 0}, {makeChibi(SpeciesId::Homurako, 30), 2, -1, 0}, {makeChibi(SpeciesId::Hiyokko, 9), 1, -1, 0}};
    q.x = 8; q.y = 10; q.dir = Dir::Left;
    open(q);
    ctx.play({{0, 0, 30, "sato_20_dig"}, {kA, 4, 10, "sato_21_dig2"}});
    q.sato.dig = 0;
    for (const auto& [y, x] : {std::pair<int, int>{0, 1}, {1, 1}, {2, 1}, {2, 2}, {3, 2}, {4, 2}, {4, 3}, {5, 3}, {5, 4}, {6, 4}, {7, 4}, {8, 3}, {8, 4}, {9, 4}}) q.sato.dig |= 1ull << (y * 6 + x);
    q.sato.main = kSatoDone; q.sato.day = 31; q.sato.rice = 4; q.sato.hero = "ドングリ"; q.sato.lamp = "ホムラコ";
    q.sato.memo = kMemoRed | kMemoSweet;
    for (int i = 0; i < 6; ++i) q.sato.plot[i] = i + 1;
    for (int i : {1, 2, 5, 9, 10, 14, 20, 27, 32, 36, 43}) { q.sato.day = 20 + i % 11; satoNote(q, i, "ドングリ", "コダマル"); }
    q.sato.day = 32;
    struct Shot { int x, y, hour; const char* a; const char* b; };
    for (const Shot& h : {Shot{15, 12, 10, "sato_30_day", "sato_31_day2"}, {10, 19, 13, "sato_32_field", "sato_33_field2"}, {19, 19, 17, "sato_34_tree", "sato_35_eve2"}, {15, 8, 21, "sato_36_night", "sato_37_night2"}, {19, 7, 7, "sato_38_north", "sato_39_north2"}}) {
        test::g_hour = h.hour;
        q.x = h.x; q.y = h.y; q.dir = Dir::Down;
        open(q);
        ctx.play({{0, 0, 60, h.a}, {0, 0, 900, h.b}});
    }
    test::g_hour = 10;
    q.x = 13; q.y = 15; q.dir = Dir::Up;
    open(q);
    ctx.play({{kA, 4, 30, "sato_40_now"}, {kRight, 4, 20, "sato_41_mates"}, {kRight, 4, 20, "sato_42_build"}, {kRight, 4, 20, "sato_43_diary"}, {kB, 4, 20, nullptr}});
    q.sato.main = kSatoStorm;
    q.x = 15; q.y = 12;
    open(q);
    ctx.play({{0, 0, 20, "sato_50_before"}});
    for (int h : {13, 23}) {
        test::g_hour = h;
        q.sato.main = kSatoStorm;
        near(q, true, kShige);
        until([&] { return satoProbe().storm; }, 30);
        until([&] { return satoProbe().walk; }, 20);
        ctx.play({{0, 0, 300, h == 13 ? "sato_53_storm" : "sato_54_storm"}});
        ctx.play({{0, 0, kStormTime, nullptr}});
        until([&] { return now().main == kSatoMissing && satoProbe().walk; }, 40);
        ctx.play({{0, 0, 30, h == 13 ? "sato_55_after" : "sato_56_after"}});
        if (now().day != q.sato.day + 1) ctx.fail("sato storm night");
    }
    // おばばの ところへ
    GameState b = q;
    b.sato.main = kSatoFumi;
    b.map = MapId::Shrine; b.x = 4; b.y = 3; b.dir = Dir::Up;
    open(b);
    ctx.play({{kA, 4, 60, "sato_57_obaba"}});
    skip(60);
    q.sato.main = kSatoWarm;
    q.sato.sub = 0b1011;
    near(q, true, kFumi);
    ctx.play({{0, 0, 60, "sato_58_warm"}});
    q.sato.main = kSatoFest;
    test::g_hour = 15;
    near(q, true, kKoyomi);
    until([&] { return satoProbe().fest; }, 60);
    ctx.play({{0, 0, 150, "sato_51_fest"}, {0, 0, 350, "sato_52_festend"}, {0, 0, kFestTime - 500, nullptr}});
    until([&] { return now().main == kSatoDone && satoProbe().walk; }, 90);
    ctx.play({{0, 0, 200, "sato_59_done"}});
    if (state().sato.main != kSatoDone) ctx.fail("sato fest field " + std::to_string(state().sato.main));
}

}  // namespace

// ながいので 14に わけて、べつべつに (いっしょに) はしらせられるように している
URI_CART_TEST("rpg", run);
URI_CART_TEST("rpg8", shade);
URI_CART_TEST("rpg9", city);
URI_CART_TEST("rpg10", tower);
URI_CART_TEST("rpg11", dawn);
URI_CART_TEST("rpg12", musubiTest);
URI_CART_TEST("rpg2", runForest);
URI_CART_TEST("rpg7", [](Context& ctx) {
    if (!ctx.bootCart("やおよろず")) return;
    comfort(ctx);
    boxSorting(ctx);
});
URI_CART_TEST("rpg6", [](Context& ctx) {
    if (ctx.bootCart("やおよろず")) raising(ctx);
});
URI_CART_TEST("rpg5", [](Context& ctx) {
    if (ctx.bootCart("やおよろず")) extras(ctx);
});
URI_CART_TEST("rpg13", [](Context& ctx) {
    if (ctx.bootCart("やおよろず")) trials(ctx);
});
URI_CART_TEST("rpg14", [](Context& ctx) {
    if (ctx.bootCart("やおよろず")) satoTest(ctx);
});
URI_CART_TEST("rpg3", runMid);
URI_CART_TEST("rpg4", runLate);

}  // namespace uri::rpg
