// DEEP OTHELLO の テスト: ルール・AI・セーブ・1 きょくの 進行と 画面。
#include "game.h"
#include "sound.h"
#include "../../platform/native/cart_test.h"

namespace uri::othello {
namespace {

// 盤を ずに かく ('#' = やみ, 'o' = ひかり)
Board boardOf(std::string_view picture) {
    Board b;
    for (int i = 0; i < kCells; ++i) {
        if (picture[static_cast<size_t>(i)] == '#') b.discs[Dark] |= bit(i);
        if (picture[static_cast<size_t>(i)] == 'o') b.discs[Light] |= bit(i);
    }
    return b;
}

// depth 手さきまでの てじゅんの かず。よく しられた 値と くらべると ルールの まちがいが わかる
long perft(const Board& b, Side s, int depth) {
    if (!depth) return 1;
    Cells moves = b.moves(s);
    if (!moves) return b.moves(opponent(s)) ? perft(b, opponent(s), depth - 1) : 1;
    long n = 0;
    while (moves) {
        const int cell = takeLowest(moves);
        Board next = b;
        next.place(s, cell, b.flips(s, cell));
        n += perft(next, opponent(s), depth - 1);
    }
    return n;
}

int choose(const Board& b, Side s, Level level, int slice, uint32_t random = 0) {
    Thinker t;
    t.start(b, s, level, random);
    while (!t.run(slice)) {}
    return t.move();
}

// a (やみ) と b (ひかり) を たたかわせた 石の さ
int duel(Level a, Level b, uint32_t seed) {
    Match m;
    while (!m.over) {
        seed = seed * 1664525u + 1013904223u;
        // はじめの 6 手は ばらばらに して、ちがう きょくに する
        const bool opening = m.score(Dark) + m.score(Light) < 10;
        m.play(choose(m.board, m.turn, opening ? Easy : m.turn == Dark ? a : b, 100000, seed >> 8));
    }
    return m.lead(Dark);
}

void testRules(test::Context& ctx) {
    constexpr long known[] = {4, 12, 56, 244, 1396, 8200, 55092};
    for (int d = 0; d < 7; ++d)
        if (perft(Board::initial(), Dark, d + 1) != known[d]) ctx.fail("perft " + std::to_string(d + 1));

    Match pass;  // やみが 2 に うつと ひかりは うてず、もういちど やみ
    pass.board = boardOf("#o......" "........" "........" "........" "........" "........" "........" "#o......");
    if (pass.play(2) != Event::Pass || pass.turn != Dark) ctx.fail("pass keeps the turn");
    if (pass.play(58) != Event::Over || !pass.over || pass.moves()) ctx.fail("game over when nobody can move");
    if (pass.score(Dark) != 6 || pass.lead(Light) != -6) ctx.fail("score");
}

void testAi(test::Context& ctx) {
    // もとの Web 版の「主」が よみの とちゅうの パスで とまらなくなった 局面
    Board trap = boardOf("........" "........" "........" "...o#..." "...o#..." "..#o#..." "...o...." "........");
    Search search;
    search.start(trap, Dark, Nushi);
    if (!search.run(200000)) ctx.fail("nushi search must stay bounded");

    if (choose(boardOf(".o#....." "........" "........" "...#o..." "........" "........" "........" "........"), Dark, Hard, 999) != 0)
        ctx.fail("hard takes the corner");

    Match m;
    uint32_t seed = 11;
    while (!m.over) {  // こまぎれに 読んでも、いっきに 読んでも おなじ 手
        for (Level level : {Hard, Nushi}) {
            const int cell = choose(m.board, m.turn, level, 97);
            if (!(m.moves() & bit(cell))) ctx.fail("illegal cpu move");
            if (cell != choose(m.board, m.turn, level, 1 << 30)) ctx.fail("slicing changes the move");
        }
        seed = seed * 1664525u + 1013904223u;
        m.play(choose(m.board, m.turn, Easy, 1, seed >> 8));
    }
    int hard = 0, nushi = 0;
    for (uint32_t i = 0; i < 6; ++i) {
        hard += (duel(Hard, Easy, i) > 0) + (duel(Easy, Hard, i) < 0);
        nushi += (duel(Nushi, Hard, i) > 0) + (duel(Hard, Nushi, i) < 0);
    }
    if (hard < 10) ctx.fail("hard should beat easy: " + std::to_string(hard) + "/12");
    if (nushi < 8) ctx.fail("nushi should beat hard: " + std::to_string(nushi) + "/12");
}

void testSave(test::Context& ctx) {
    Progress p;
    p.level = Hard;
    p.human = Light;
    p.hints = false;
    for (int i = 1; i <= kNushiWins; ++i)
        if (p.winHard() != (i == kNushiWins)) ctx.fail("nushi awakens on the fifth win");
    if (p.winHard()) ctx.fail("nushi awakens once");
    p.level = Nushi;
    const Progress q = Progress::decode(p.encode());
    if (q.encode() != p.encode() || !q.nushi()) ctx.fail("save round trip");
    for (const char* bad : {"", "bad", "2 0 1 0 1 0", "1 0 1"})
        if (Progress::decode(bad).encode() != Progress{}.encode()) ctx.fail("broken save");
    if (Progress::decode("1 0 3 0 1 2").level != Hard) ctx.fail("nushi stays locked");
}

void testSongs(test::Context& ctx) {
    for (const Song* song : {&sound::title, &sound::match, &sound::nushi}) {
        const auto tracks = compileSong(*song);
        for (const auto& tr : tracks)
            if (tr.total != 8 * 192)
                ctx.fail("song track " + std::to_string(&tr - tracks.data()) + " at bpm " + std::to_string(song->bpm) +
                         " is " + std::to_string(tr.total / 192.0) + " bars");
    }
}

// Game を じかに うごかす
struct Driver {
    test::Context& ctx;
    Game game;
    Screen screen;
    explicit Driver(test::Context& c) : ctx(c) { game.enter(c.console); }
    void tap(uint16_t button) { frame(button); frame(0); }
    void frame(uint16_t button = 0) {
        ctx.console.input().latch(button);
        game.update(ctx.console);
    }
    void wait(int n) { while (n--) frame(); }
    void begin() {
        tap(kStart);
        while (game.diving()) frame();
    }
    // 人の 番は level の AI に うたせて 終局まで すすめる
    void playOut(Level level) {
        for (int i = 0; i < 20000 && !game.match.over; ++i) {
            if (!game.cpuTurn()) {
                game.cursor = choose(game.match.board, game.match.turn, level, 100000);
                tap(kA);
            }
            frame();
        }
        if (!game.match.over) ctx.fail("match did not finish");
    }
    void untilOverlay(Overlay o) {
        for (int i = 0; i < 400 && game.overlay != o; ++i) frame();
        if (game.overlay != o) ctx.fail("overlay did not open");
    }
};

void testFlow(test::Context& ctx) {
    ctx.storage[kSaveKey] = "1 0 1 0 1 0";
    Driver d(ctx);
    d.begin();
    if (d.game.page != Page::Match || d.game.cpuTurn()) ctx.fail("dark human starts");
    d.game.cursor = 0;
    d.tap(kA);
    if (!(d.game.match.board == Board::initial())) ctx.fail("illegal move is refused");
    d.tap(kR);
    if (d.game.cursor != 19) ctx.fail("R jumps to the next move");
    d.tap(kA);
    if (!d.game.cpuTurn() || d.game.match.score(Dark) != 4) ctx.fail("human move");

    // CPU が かんがえている あいだに やりなおしても、まえの 手が まぎれこまない
    // (もとの Web 版では のこった タイマーが あたらしい 盤に うっていた)
    d.wait(10);
    d.tap(kStart);
    d.wait(100);
    if (d.game.match.score(Dark) != 4) ctx.fail("pause stops the cpu");
    d.game.menu = PauseRestart;
    d.tap(kA);
    d.wait(150);
    if (!(d.game.match.board == Board::initial())) ctx.fail("stale cpu move after restart");

    d.playOut(Hard);
    d.untilOverlay(Overlay::Result);
    d.tap(kB);
    while (d.game.diving()) d.frame();
    if (d.game.page != Page::Title) ctx.fail("back to title");

    // ひかりを えらぶと CPU から はじまる
    d.game.progress.human = Light;
    d.begin();
    if (!d.game.cpuTurn()) ctx.fail("cpu starts when human is light");

    // ふたりで あそぶときは CPU が うごかない
    d.game.progress.twoPlayers = true;
    d.tap(kStart);
    d.game.menu = PauseRestart;
    d.tap(kA);
    d.playOut(Normal);
    d.untilOverlay(Overlay::Result);

    // 「つよい」への 5 かいめの かちで ぬしが めざめる
    for (int seed = 0; seed < 8; ++seed) {
        ctx.storage[kSaveKey] = "1 0 2 " + std::to_string(seed % 2) + " 1 4";
        Driver h(ctx);
        h.begin();
        // はじめだけ てを ちらして べつの きょくに する
        for (int k = 0; k < seed / 2 + 1;) {
            if (h.game.cpuTurn()) { h.frame(); continue; }
            h.game.cursor = choose(h.game.match.board, h.game.match.turn, Easy, 1, static_cast<uint32_t>(seed + k));
            h.tap(kA);
            ++k;
        }
        h.playOut(Nushi);
        const bool won = h.game.match.lead(h.game.progress.human) > 0;
        if (h.game.progress.nushi() != won) ctx.fail("only a win counts");
        if (!won) continue;
        h.untilOverlay(Overlay::Awaken);
        h.untilOverlay(Overlay::Result);
        if (!Progress::decode(ctx.storage[kSaveKey]).nushi()) ctx.fail("unlock is saved");
        return;
    }
    ctx.fail("nushi never beat hard");
}

void testScreens(test::Context& ctx) {
    ctx.storage[kSaveKey] = "1 0 2 0 1 4";
    if (!ctx.bootCart(kTitle)) return;
    ctx.play({{0, 0, 30, "01_title"}, {kUp, 2, 10, nullptr}, {kUp, 2, 10, nullptr}, {kRight, 2, 10, "02_level"}});
    for (int i = 0; i < 7; ++i) ctx.play({{kSelect, 2, 6, nullptr}});
    ctx.play({{0, 0, 400, "03_angler"}, {kStart, 2, 18, "04_dive"}, {0, 0, 60, "05_start"}});
    ctx.play({{kA, 2, 8, "06_place"}, {0, 0, 10, "07_flip"}, {0, 0, 120, "08_reply"}});
    for (int i = 0; i < 9; ++i) ctx.play({{kR, 2, 4, nullptr}, {kA, 2, 130, nullptr}});
    ctx.play({{0, 0, 60, "09_middle"}, {kStart, 2, 10, "10_pause"}});
}

// つくった 状態の 絵だけを とる (画面の くずれを 目で たしかめる ため)
class Still final : public Scene {
public:
    explicit Still(Game& g) : g_(g) {}
    void update(Console&) override {}
    void draw(Console& c, Screen& s) override { g_.draw(c, s); }
private:
    Game& g_;
};
void testStills(test::Context& ctx) {
    auto shot = [&](Game& g, const char* name) {
        ctx.console.goTo(std::make_unique<Still>(g));
        ctx.play({{0, 0, 40, name}});
    };
    ctx.storage[kSaveKey] = "1 0 2 0 1 4";
    Driver d(ctx);
    d.begin();
    // のこり 1 手で「つよい」に かつ 局面
    d.game.match.board = boardOf("oooooooo" "o######o" "o######o" "o######o" "o######o" "o######o" "o######o" "#oooooo.");
    d.game.cursor = 63;
    d.tap(kA);
    d.untilOverlay(Overlay::Awaken);
    d.wait(160);
    shot(d.game, "11_awaken");
    d.untilOverlay(Overlay::Result);
    shot(d.game, "12_result");
    d.tap(kB);
    while (d.game.diving()) d.frame();
    d.game.row = RowLevel;
    d.tap(kRight);
    shot(d.game, "13_title_nushi");
    d.begin();
    d.game.match.turn = Light;
    d.wait(5);
    shot(d.game, "14_nushi_thinking");
    // パスの しらせ
    d.game.match = {};
    d.game.match.board = boardOf("#o......" "........" "........" "........" "........" "........" "........" "#o......");
    d.game.cursor = 2;
    d.tap(kA);
    d.wait(20);
    shot(d.game, "15_pass");
    ctx.console.setPower(false);
}

void run(test::Context& ctx) {
    testRules(ctx);
    testAi(ctx);
    testSave(ctx);
    testSongs(ctx);
    testFlow(ctx);
    testScreens(ctx);
    testStills(ctx);
}
URI_CART_TEST("othello", run);

}  // namespace
}  // namespace uri::othello
