#include "game.h"

#include "../../core/art.h"
#include "../../core/cart_registry.h"
#include "sound.h"

namespace uri::othello {
namespace {

constexpr int kNodesPerFrame = 6000;   // CPU が 1 フレームで しらべる 局面の かず
constexpr int kThinkFrames = 36;       // はやく きまっても これだけは かんがえて みせる
constexpr int kToastFrames = 84;
constexpr int kDiveFrames = 54;
constexpr int kAwakenFrames = 228;
constexpr int kKnocks = 7, kKnockWindow = 210;
constexpr int kAnglerFrames = 780;

const char* sideName(Side s) { return s == Dark ? "やみ" : "ひかり"; }
const char* levelName(Level l) {
    constexpr const char* names[] = {"よわい", "ふつう", "つよい", "ぬし"};
    return names[l];
}
void center(Screen& s, int x, int y, std::string_view text, Color c, int scale = 1, Color shadow = kAbyss) {
    s.bigText(x - Screen::textWidth(text) * scale / 2, y, text, c, shadow, scale);
}
void panel(Screen& s, int x, int y, int w, int h, Color border, int opacity = 13) {
    s.blendRect(x + 1, y + 1, w - 2, h - 2, kPanel, opacity);
    s.hline(x + 2, y, w - 4, border);
    s.hline(x + 2, y + h - 1, w - 4, border);
    s.vline(x, y + 2, h - 4, border);
    s.vline(x + w - 1, y + 2, h - 4, border);
    for (int px : {x + 1, x + w - 2}) for (int py : {y + 1, y + h - 2}) s.pset(px, py, border);
}
// 文字を かいてから、上から 下へ 真珠いろ → あおの グラデーションに ぬりかえる
void gradientText(Screen& s, int y, std::string_view text, int scale) {
    constexpr Color key = hex(0xff00ff);
    const int w = Screen::textWidth(text) * scale, x = (kScreenW - w) / 2, h = 8 * scale;
    s.bigText(x, y, text, key, kAbyss, scale);
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx)
            if (s.get(xx, yy) == key) s.pset(xx, yy, mix(kPearl, hex(0x0090e0), (yy - y) * 16 / h));
}

}  // namespace

void Game::enter(Console& c) {
    progress = Progress::decode(c.loadData(kSaveKey));
    c.audio().setLevels(.55f, .8f);
    c.audio().playMusic(&sound::title);
}

// ---------------------------------------------------------------- 進行

void Game::diveTo(Console& c, Page next) {
    next_ = next;
    dive_ = kDiveFrames;
    sound::dive(c.audio());
}

void Game::startMatch(Console& c) {
    match = {};
    view.reset();
    overlay = Overlay::None;
    thinking_ = awakening_ = false;
    toast_ = after_ = 0;
    cursor = 19;
    rng_ ^= c.frame() * 2654435761u + 1;
    const bool boss = !progress.twoPlayers && progress.level == Nushi;
    c.audio().playMusic(boss ? &sound::nushi : &sound::match);
}

void Game::play(Console& c, int cell) {
    const Side side = match.turn;
    const Cells flipped = match.board.flips(side, cell);
    const Event event = match.play(cell);
    view.play(side, cell, flipped, rng_);
    sound::place(c.audio(), count(flipped));
    thinking_ = false;
    if (event == Event::Pass) {
        toast_ = kToastFrames;
        toastSide_ = opponent(side);
        sound::pass(c.audio());
    } else if (event == Event::Over) {
        after_ = 0;
        // 「つよい」に かつと、ぬしの めざめに ちかづく
        if (!progress.twoPlayers && progress.level == Hard && match.lead(progress.human) > 0) {
            awakening_ = progress.winHard();
            save(c);
        }
    }
}

void Game::think(Console& c) {
    if (!thinking_) {
        thinking_ = true;
        waited_ = 0;
        rng_ = rng_ * 1664525u + 1013904223u;
        thinker_.start(match.board, match.turn, progress.level, rng_ >> 8);
    }
    ++waited_;
    const bool decided = thinker_.run(kNodesPerFrame);
    if (decided && waited_ >= kThinkFrames && !view.busy() && toast_ <= 30) play(c, thinker_.move());
}

void Game::finish(Console& c) {
    if (view.busy() || ++after_ < 40) return;
    menu = 0;
    if (awakening_) {
        awakening_ = false;
        after_ = 0;
        overlay = Overlay::Awaken;
        c.audio().stopMusic();
        sound::awaken(c.audio());
        return;
    }
    overlay = Overlay::Result;
    const bool lost = !progress.twoPlayers && match.lead(progress.human) < 0;
    c.audio().playMusic(lost ? &sound::lose : &sound::win);
}

void Game::update(Console& c) {
    ocean.tick();
    if (angler_ > 0) --angler_;
    if (knockTime_ > 0 && --knockTime_ == 0) knocks_ = 0;
    if (dive_ > 0) {
        if (--dive_ == kDiveFrames / 2) {
            page = next_;
            if (page == Page::Match) startMatch(c);
            else {
                overlay = Overlay::None;
                angler_ = 0;
                c.audio().playMusic(&sound::title);
            }
        }
        return;
    }
    if (page == Page::Title) return titleInput(c);
    if (overlay == Overlay::Pause) return pauseInput(c);  // とめている あいだは CPU も とまる
    view.tick();
    if (toast_ > 0) --toast_;
    if (overlay == Overlay::Awaken) {
        if (++after_ >= kAwakenFrames || (after_ > 90 && c.input().pressed(kA))) {
            overlay = Overlay::None;
            after_ = 0;
        }
        return;
    }
    if (overlay == Overlay::Result) return resultInput(c);
    if (match.over) return finish(c);
    matchInput(c);
    if (overlay == Overlay::None && cpuTurn()) think(c);
}

// ---------------------------------------------------------------- 操作

void Game::titleInput(Console& c) {
    auto& in = c.input();
    const int dy = in.repeat(kDown) ? 1 : in.repeat(kUp) ? -1 : 0;
    const int dx = in.repeat(kRight) ? 1 : in.repeat(kLeft) ? -1 : 0;
    if (dy) {
        do row = (row + dy + kTitleRows) % kTitleRows;
        while (progress.twoPlayers && (row == RowLevel || row == RowSide));
        c.audio().play(sfx::cursor());
    }
    const bool change = dx || (in.pressed(kA) && row != RowStart);
    if (change && row != RowStart) {
        const int d = dx ? dx : 1;
        if (row == RowMode) progress.twoPlayers = !progress.twoPlayers;
        if (row == RowLevel) progress.level = static_cast<Level>((progress.level + d + progress.levels()) % progress.levels());
        if (row == RowSide) progress.human = opponent(progress.human);
        c.audio().play(sfx::cursor());
        save(c);
    } else if (in.pressed(kStart) || (in.pressed(kA) && row == RowStart)) {
        diveTo(c, Page::Match);
    } else if (in.pressed(kB)) {
        c.audio().play(sfx::cancel());
        c.goToMenu();
    } else if (in.pressed(kSelect)) {  // もとの「バージョンを 7 かい タップ」
        knockTime_ = kKnockWindow;
        c.audio().play(sfx::step());
        if (++knocks_ >= kKnocks && !angler_) {
            knocks_ = 0;
            angler_ = kAnglerFrames;
        }
    }
}

void Game::jump(Console& c, int step) {
    const Cells moves = match.moves();
    if (!moves) return;
    do cursor = (cursor + step + kCells) % kCells;
    while (!(moves & bit(cursor)));
    c.audio().play(sfx::cursor());
}

void Game::matchInput(Console& c) {
    auto& in = c.input();
    if (in.pressed(kStart | kB)) return openPause(c);
    if (in.pressed(kSelect)) {
        progress.hints = !progress.hints;
        c.audio().play(sfx::cursor());
        save(c);
    }
    int x = cursor % kSize, y = cursor / kSize;
    if (in.repeat(kRight)) ++x;
    if (in.repeat(kLeft)) --x;
    if (in.repeat(kDown)) ++y;
    if (in.repeat(kUp)) --y;
    const int to = (y + kSize) % kSize * kSize + (x + kSize) % kSize;
    if (to != cursor) {
        cursor = to;
        c.audio().play(sfx::step());
    }
    if (cpuTurn()) return;
    if (in.pressed(kR)) jump(c, 1);
    if (in.pressed(kL)) jump(c, -1);
    if (in.pressed(kA)) {
        if (match.moves() & bit(cursor)) play(c, cursor);
        else c.audio().play(sfx::buzz());
    }
}

void Game::openPause(Console& c) {
    overlay = Overlay::Pause;
    menu = PauseResume;
    c.audio().play(sfx::confirm());
}

void Game::pauseInput(Console& c) {
    auto& in = c.input();
    const int dy = in.repeat(kDown) ? 1 : in.repeat(kUp) ? -1 : 0;
    if (dy) {
        menu = (menu + dy + kPauseRows) % kPauseRows;
        c.audio().play(sfx::cursor());
    }
    if (in.pressed(kB | kStart)) {
        overlay = Overlay::None;
        c.audio().play(sfx::cancel());
    } else if (in.pressed(kA)) {
        c.audio().play(sfx::confirm());
        if (menu == PauseResume) overlay = Overlay::None;
        if (menu == PauseHints) {
            progress.hints = !progress.hints;
            save(c);
        }
        if (menu == PauseRestart) startMatch(c);
        if (menu == PauseMenu) diveTo(c, Page::Title);
    }
}

void Game::resultInput(Console& c) {
    auto& in = c.input();
    if (in.repeat(kUp) || in.repeat(kDown)) {
        menu ^= 1;
        c.audio().play(sfx::cursor());
    }
    if (in.pressed(kA | kStart)) {
        c.audio().play(sfx::confirm());
        if (menu == 0) startMatch(c);
        else diveTo(c, Page::Title);
    } else if (in.pressed(kB)) {
        diveTo(c, Page::Title);
    }
}

// ---------------------------------------------------------------- 描画

void Game::draw(Console&, Screen& s) {
    ocean.draw(s);
    if (page == Page::Title) drawTitle(s);
    else drawMatch(s);
    if (dive_ > 0) drawDive(s);
}

void Game::drawTitle(Screen& s) const {
    const int t = ocean.time();
    glow(s, 120, 52, 46, hex(0x0090d0), 5);
    gradientText(s, 18, "DEEP", 2);
    gradientText(s, 40, "OTHELLO", 4);
    for (int i = 0; i < 5; ++i) {  // 左から じゅんに うらがえる 石
        const int phase = (t + 600 - i * 9) % 300, half = phase / 150;
        const float turn = std::clamp((phase % 150) / 24.f, 0.f, 1.f);
        const Side from = (half + i) % 2 ? Light : Dark;
        drawTurning(s, 64 + i * 28, 96 + static_cast<int>(std::lround(2 * std::sin(t * .05f + i))), from, turn);
    }

    const std::string label[] = {"あいて", "つよさ", "あなたの いし", ""};
    const std::string value[] = {progress.twoPlayers ? "ふたりで" : "CPU", levelName(progress.level),
                                 progress.human == Dark ? "やみ" : "ひかり", ""};
    panel(s, 20, 118, 200, 118, kLine);
    for (int i = 0; i < kTitleRows; ++i) {
        const int y = 124 + i * 27;
        const bool on = i == row, off = progress.twoPlayers && (i == RowLevel || i == RowSide);
        const bool boss = i == RowLevel && progress.level == Nushi;
        if (on) {
            s.blendRect(25, y, 190, 24, hex(0x0078b0), 8);
            s.rect(25, y, 190, 24, kCyan);
        }
        if (i == RowStart) {
            center(s, 120, y + 4, "もぐる", on ? kPearl : kText, 2);
            continue;
        }
        const Color c = off ? mix(kPanel, kMuted, 7) : on ? kPearl : kText;
        s.text(33, y + 8, label[i], c, kAbyss);
        center(s, 172, y + 8, off ? "ー" : value[i], boss && !off ? kViolet : c);
        if (!off && i == RowSide) drawStone(s, 146, y + 12, progress.human, 7, 7);
        if (on) {
            art::drawArrow(s, 131, y + 9, 1, kCyan);
            art::drawArrow(s, 207, y + 9, 0, kCyan);
        }
    }
    const char* help[] = {"←→で かえる", "←→で かえる",
                          progress.human == Dark ? "やみは さきに うつ" : "ひかりは あとから うつ", "A で はじめる   B で おわる"};
    center(s, 120, 244, help[row], kText);
    // アンコウは メニューの まえを ゆうゆうと よこぎる
    if (angler_) drawAngler(s, 240 - (kAnglerFrames - angler_) * (240 + kAnglerW) / kAnglerFrames, 128, t);
}

void Game::drawScore(Screen& s, Side side) const {
    const bool left = side == Dark, on = !match.over && match.turn == side;
    const int x = left ? 4 : 142, stone = left ? x + 16 : x + 78;
    panel(s, x, 3, 94, 31, on ? kCyan : hex(0x0c3c5c));
    if (on) s.rect(x + 2, 5, 90, 27, hex(0x0078a8));
    drawStone(s, stone, 18, side);
    const std::string who = progress.twoPlayers ? "" : side == progress.human ? "あなた" : "CPU";
    const int nx = x + 33;
    s.text(left ? nx : x + 61 - Screen::textWidth(sideName(side)), 7, sideName(side), on ? kPearl : kMuted);
    s.text(left ? x + 66 : x + 4, 7, who, kMuted);
    const std::string n = std::to_string(match.score(side));
    s.bigText(left ? nx : x + 61 - Screen::textWidth(n) * 2, 16, n, kPearl, kAbyss, 2);
    if (view.gaining(side)) center(s, left ? x + 79 : x + 15, 22 - view.gainRise() / 2, "+" + std::to_string(view.gain()), kAqua);
}

void Game::drawMatch(Screen& s) const {
    const int t = ocean.time();
    for (int i = 0; i < 2; ++i) {
        ocean.seaweed(s, 3 + i * 4, 100 + i * 50, 286, i);
        ocean.seaweed(s, 231 + i * 4, 150 - i * 44, 286, i + 3);
    }
    drawScore(s, Dark);
    drawScore(s, Light);
    const bool cpu = cpuTurn();
    if (cpu) {  // ソナー
        const Color c = progress.level == Nushi ? kViolet : kCyan;
        for (int i = 0; i < 2; ++i) {
            const float r = static_cast<float>((t + i * 20) % 40) * .4f;
            ring(s, 120, 18, r, c, static_cast<int>(14 - r * .8f));
        }
        s.fillRect(119, 17, 3, 3, c);
    } else {
        center(s, 120, 14, "VS", kMuted);
    }
    const Cells hints = progress.hints && !cpu && overlay != Overlay::Result ? match.moves() : 0;
    view.draw(s, match, hints, match.over ? -1 : cursor, !cpu, t);

    panel(s, 12, 257, 216, 28, hex(0x0c3c5c), 15);
    if (match.over) {
        center(s, 120, 267, "しゅうきょく", kPearl);
    } else if (cpu) {
        center(s, 120, 267, progress.level == Nushi ? "ぬしが こちらを みている…" : "しんかいAI しこうちゅう…",
               progress.level == Nushi ? kViolet : kCyan);
    } else {
        drawStone(s, 24, 265, match.turn, 5, 5);
        s.text(34, 261, std::string(sideName(match.turn)) + "の ばん", kPearl);
        s.text(120, 261, std::string("SELECT ヒント") + (progress.hints ? "ON" : "OFF"), kMuted);
        s.text(20, 273, "L・R つぎの て  START メニュー", kMuted);
    }
    if (toast_ > 0) {
        panel(s, 52, 132, 136, 28, kAmber);
        center(s, 120, 142, std::string(sideName(toastSide_)) + "は パス", kAmber);
    }
    if (overlay == Overlay::Pause) {
        s.blendRect(0, 0, kScreenW, kScreenH, kAbyss, 9);
        drawMenu(s, 92, {"つづける", std::string("ヒント  ") + (progress.hints ? "ON" : "OFF"), "はじめから", "モードせんたく"});
    }
    if (overlay == Overlay::Awaken) drawAwaken(s);
    if (overlay == Overlay::Result) drawResult(s);
}

void Game::drawMenu(Screen& s, int y, std::initializer_list<std::string> items) const {
    const int n = static_cast<int>(items.size());
    panel(s, 48, y, 144, n * 23 + 10, kLine);
    int i = 0;
    for (const auto& item : items) {
        const int yy = y + 6 + i * 23;
        if (i == menu) {
            s.blendRect(53, yy, 134, 21, hex(0x0078b0), 8);
            s.rect(53, yy, 134, 21, kCyan);
            art::drawArrow(s, 59, yy + 7, 0, kCyan);
        }
        center(s, 120, yy + 7, item, i == menu ? kPearl : kText);
        ++i;
    }
}

void Game::drawResult(Screen& s) const {
    s.blendRect(0, 0, kScreenW, kScreenH, kAbyss, 8);
    panel(s, 22, 66, 196, 90, kCyan);
    const int lead = match.lead(Dark);
    const std::string title = lead == 0 ? "ひきわけ" : std::string(sideName(lead > 0 ? Dark : Light)) + "の しょうり！";
    center(s, 120, 76, title, kPearl, 2);
    for (Side side : {Dark, Light}) {
        const int x = side == Dark ? 72 : 168;
        drawStone(s, x - 30, 114, side);
        center(s, x + 12, 103, std::to_string(match.score(side)), kPearl, 3);
    }
    center(s, 120, 111, "：", kMuted);
    if (!progress.twoPlayers) {
        const int mine = match.lead(progress.human);
        center(s, 120, 139, mine > 0 ? "あなたの かち" : mine < 0 ? "CPUの かち" : "ごかくの たたかい", mine < 0 ? kMuted : kAqua);
    }
    drawMenu(s, 166, {"もういちど", "モードせんたく"});
}

// ぬしの めざめ: くらやみに ひかりが ひとつ、やがて すがたが うかぶ
void Game::drawAwaken(Screen& s) const {
    const int fade = std::min(after_ / 3, 16), out = std::clamp((after_ - 205) / 2, 0, 10);
    s.blendRect(0, 0, kScreenW, kScreenH, hex(0x080418), fade - out);
    if (after_ < 36 || out) return;
    const int rise = std::max(0, (96 - after_) / 3);
    if (after_ < 80) glow(s, 52 + kLureX, 66 + rise + kLureY, 10 + (after_ - 36) / 2, kAmber, 14);
    else drawAngler(s, 52, 66 + rise, after_);
    if (after_ < 110) return;
    glow(s, 120, 196, 44, kViolet, std::min(7, (after_ - 110) / 3));
    drawNushiKanji(s, 120, 196, 54, mix(hex(0x080418), hex(0xe0b8ff), std::min(16, (after_ - 110) / 2)));
    if (after_ > 130) {
        center(s, 120, 240, "しんかいの ぬし、めざめる", kPearl);
        center(s, 120, 258, "つよさに「ぬし」が ふえた", kViolet);
    }
}

void Game::drawDive(Screen& s) const {
    const int t = kDiveFrames - dive_, mid = kDiveFrames / 2;
    s.blendRect(0, 0, kScreenW, kScreenH, kAbyss, std::min(16, 18 - std::abs(t - mid) * 18 / mid));
    for (int i = 0; i < 46; ++i) {
        const int y = 300 + i * 37 % 190 - t * (7 + i % 5), r = 2 + i * 5 % 7;
        const int x = i * 71 % 240 + static_cast<int>(5 * std::sin(t * .2f + i));
        if (y < -10 || y > 298) continue;
        glow(s, x, y, r, hex(0x40b0e0), 4);
        ring(s, x, y, static_cast<float>(r), hex(0xa0e8ff), 11);
        blend(s, x - r / 3, y - r / 3, kPearl, 14);
    }
}

// ---------------------------------------------------------------- カセット

namespace {

class Cart final : public Cartridge {
public:
    std::string_view title() const override { return kTitle; }
    std::string_view description() const override { return "しんかいの オセロ\nCPU・ふたりで たいせん"; }
    const Sprite& label() const override {
        static const Sprite art = Sprite::fromArt({
            "00000020000000000000020000",
            "00200000000000000000000000",
            "00001111100000000333330000",
            "00011441110000033553333000",
            "00114111111000335533333300",
            "00114111111000335333333300",
            "02111111116000333333333700",
            "00111111166000333333337700",
            "00111111166020333333337700",
            "00011116660000033333777000",
            "00001666600000000377770020",
            "00000000000020000000000000",
            "08000080000000080000800080",
            "88808888088088888088880888",
        }, {hex(0x0a3e68), hex(0x081020), hex(0x60d8f8), kPearl, hex(0x90c8e8), hex(0xffffff), hex(0x3890c8),
            hex(0x70b8dc), hex(0xd85878)});
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Game>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(120, "othello", make);

}  // namespace
}  // namespace uri::othello
