// むすびの まき: えんむすびちょう (だれと だれを むすぶか) → いとむすび → であい。おまつりの よる (もんの つなひき) と おしまい
#include <algorithm>
#include <cmath>

#include "../../core/console.h"
#include "bond.h"
#include "music.h"
#include "musubi.h"
#include "scenes.h"
#include "shade.h"
#include "ui.h"

namespace uri::rpg {

namespace {
constexpr int kOrderB[kPairs] = {3, 6, 0, 5, 1, 7, 2, 4};
MusubiProbe g_probe;

void center(Screen& s, int y, std::string_view t, Color c, Color sh) { s.text((kScreenW - Screen::textWidth(t)) / 2, y, t, c, sh); }
void disc(Screen& s, int x, int y, int r, Color c) {
    for (int d = -r; d <= r; ++d) {
        const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - d * d)));
        s.hline(x - w, y + d, w * 2 + 1, c);
    }
}
void paper(Screen& s) {
    s.gradientV(0, 0, kScreenW, kScreenH, hex(0xF0B0A8), hex(0xF8E0C0));
    for (int y = 0; y < kScreenH; y += 24)
        for (int x = (y / 24 % 2) * 12; x < kScreenW; x += 24) {
            s.rect(x + 4, y + 4, 9, 9, hex(0xF4C4B0));
            s.fillRect(x + 7, y + 7, 3, 3, hex(0xF8D8C0));
        }
}
void person(Screen& s, Look l, int x, int y, bool hop, int t) {
    s.blendRect(x + 6, y + 43, 22, 4, hex(0x101830), 6);
    drawPersonBig(s, l, x, y - (hop ? static_cast<int>(5 * std::fabs(std::sin(t * 0.12))) : 0), 2, false);
}

// いとむすびの がめん (3つの ばしょで つかう)
class ThreadPlay {
public:
    enum class Out { None, Solved, Quit };
    void start(int no) { b_ = ThreadBoard(no); menu_ = false; done_ = 0; }
    const ThreadBoard& board() const { return b_; }
    Out update(Console& c) {
        Input& in = c.input();
        if (done_ > 0) return ++done_ > 70 ? Out::Solved : Out::None;
        if (menu_) {
            if (in.repeat(kUp)) sel_ = (sel_ + 3) % 4;
            if (in.repeat(kDown)) sel_ = (sel_ + 1) % 4;
            if (in.pressed(kB) || in.pressed(kStart)) menu_ = false;
            else if (in.pressed(kA)) {
                c.audio().play(uri::sfx::confirm());
                menu_ = false;
                if (sel_ == 1) b_.help();
                else if (sel_ == 2) b_.clear();
                else if (sel_ == 3) return Out::Quit;
                check(c);
            }
            return Out::None;
        }
        if (in.pressed(kStart)) {
            menu_ = true;
            sel_ = 0;
            c.audio().play(sfx::menuOpen());
            return Out::None;
        }
        threadInput(c, b_);
        check(c);
        return Out::None;
    }
    void draw(Screen& s, const std::string& title, uint32_t t) const {
        const int size = std::min(30, 184 / b_.n()), w = size * b_.n(), x = (kScreenW - w) / 2;
        center(s, 8, title, hex(0x703038), hex(0xF8E8D8));
        drawThreads(s, b_, x, 32, size, t);
        const int y = 32 + w + 11;
        bool all = true;
        for (int k = 0; k < b_.colors(); ++k) all = all && b_.joined(k);
        const std::string left = "のこり " + std::to_string(b_.n() * b_.n() - b_.filled()) + "マス";
        center(s, y, done_ ? "きれいに むすべた！" : all ? "マスが あまって いるよ" : left, done_ ? hex(0xD03050) : hex(0x5A3838), hex(0xF8E8D8));
        center(s, 252, "A:つかむ・はなす  B:けす", hex(0x5A3838), hex(0xF8E8D8));
        center(s, 268, "スタート:ひんと・やめる", hex(0x5A3838), hex(0xF8E8D8));
        if (done_)
            for (int k = 0; k < 24; ++k) {
                const double a = k * 0.2618;
                s.fillRect(120 + static_cast<int>(std::cos(a) * done_ * 2.2), 122 + static_cast<int>(std::sin(a) * done_ * 2.2), 4, 4, k % 2 ? hex(0xF85870) : hex(0xF8D048));
            }
        if (menu_) {
            ui::window(s, 40, 84, 160, 92);
            static const char* const m[] = {"つづける", "1ぽん おしえて", "ぜんぶ ほどく", "やめる"};
            for (int i = 0; i < 4; ++i) s.text(68, 96 + i * 18, m[i], ui::kText, ui::kTextShadow);
            ui::cursor(s, 54, 96 + sel_ * 18, t);
        }
    }

private:
    void check(Console& c) {
        if (!b_.solved()) return;
        done_ = 1;
        c.audio().play(sfx::save());
    }
    ThreadBoard b_{0};
    bool menu_ = false;
    int sel_ = 0, done_ = 0;
};

// ---------------------------------------------------------------- えんむすびちょう
class MusubiScene final : public Scene {
public:
    MusubiScene(const GameState& g, bool play) : g_(g), play_(play) {}

    void enter(Console& c) override {
        applyOptions(c, g_.opt);
        c.audio().playMusic(&music::musubi());
        if (!play_) {
            col_ = 0;
            firstOpen();
        }
    }

    void update(Console& c) override {
        ++t_;
        g_probe = {static_cast<int>(phase_), left_, kOrderB[right_], &thread_.board(), 0, 0};
        if (leaving_) return;
        if (box_.active()) {
            box_.update(c);
            if (!box_.justClosed()) return;
            if (phase_ == Phase::Tale) {
                if (tiedCount(g_) == kPairs) leave(c);
                else { phase_ = Phase::Pick; firstOpen(); }
            }
            return;
        }
        if (phase_ == Phase::Pick) play_ ? pickThread(c) : pickPair(c);
        else if (phase_ == Phase::Thread) {
            const auto o = thread_.update(c);
            if (o == ThreadPlay::Out::Quit) phase_ = Phase::Pick;
            else if (o == ThreadPlay::Out::Solved) solved(c);
        }
    }

    void draw(Console&, Screen& s) override {
        paper(s);
        if (phase_ == Phase::Thread) {
            thread_.draw(s, play_ ? "いとむすび " + std::to_string(sel_ + 1) + "ばん" : std::string(pairDef(left_).nameA) + " と " + pairDef(left_).nameB, t_);
        } else if (phase_ == Phase::Tale) {
            drawTale(s);
        } else if (play_) {
            drawThreadList(s);
        } else {
            drawBook(s);
        }
        box_.draw(s, t_);
    }

private:
    enum class Phase { Pick, Thread, Tale };

    bool okA(int i) const { return heardA(g_, i) && !tied(g_, i); }
    bool okB(int slot) const { return heardB(g_, kOrderB[slot]) && !tied(g_, kOrderB[slot]); }
    void firstOpen() {
        col_ = 0;
        for (int i = 0; i < kPairs; ++i) if (okA(i)) { left_ = i; break; }
        for (int i = 0; i < kPairs; ++i) if (okB(i)) { right_ = i; break; }
    }
    void leave(Console& c) {
        leaving_ = true;
        if (g_.opt.autosave) saveGame(c, g_, kAutoKey);
        c.goTo(makeField(g_, false), 3);
    }
    void pickPair(Console& c) {
        Input& in = c.input();
        int& v = col_ == 0 ? left_ : right_;
        const int d = in.repeat(kDown) ? 1 : in.repeat(kUp) ? -1 : 0;
        if (d) {
            v = (v + d + kPairs) % kPairs;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            if (col_ == 1) col_ = 0;
            else leave(c);
            return;
        }
        if (in.pressed(kLeft)) col_ = 0;
        if (in.pressed(kRight) && okA(left_)) col_ = 1;
        if (!in.pressed(kA)) return;
        if (col_ == 0) {
            if (okA(left_)) { col_ = 1; c.audio().play(uri::sfx::confirm()); }
            else c.audio().play(sfx::bump());
            return;
        }
        if (!okB(right_)) { c.audio().play(sfx::bump()); return; }
        if (kOrderB[right_] == left_) {
            c.audio().play(uri::sfx::confirm());
            thread_.start(left_);
            phase_ = Phase::Thread;
            return;
        }
        c.audio().play(sfx::bump());
        Lines l = {"ユラ「うーん… この ふたりは\nちょっと かみあわないかも。」"};
        if (++miss_ >= 3) {
            miss_ = 0;
            const PairDef& p = pairDef(left_);
            l.push_back(heardB(g_, left_) ? std::string("ユラ「") + p.nameA + "には…\n" + p.nameB + "が あうんじゃ ない？」"
                                          : std::string("ユラ「") + p.nameA + "に あう ひとは\nまだ みやこに いるはず！」");
        }
        box_.open(l, g_.name);
    }
    void pickThread(Console& c) {
        Input& in = c.input();
        const int n = static_cast<int>(threadDefs().size());
        const int d = in.repeat(kRight) ? 1 : in.repeat(kLeft) ? -1 : in.repeat(kDown) ? 5 : in.repeat(kUp) ? -5 : 0;
        if (d && sel_ + d >= 0 && sel_ + d < n) { sel_ += d; c.audio().play(uri::sfx::cursor()); }
        if (in.pressed(kB)) { c.audio().play(uri::sfx::cancel()); leave(c); }
        else if (in.pressed(kA)) {
            c.audio().play(uri::sfx::confirm());
            thread_.start(sel_);
            phase_ = Phase::Thread;
        }
    }
    void solved(Console&) {
        if (play_) {
            phase_ = Phase::Pick;
            const uint32_t bit = 1u << sel_;
            if (!(g_.threads & bit) && sel_ >= kStoryThreads) {
                g_.item(ItemId::TokuDango) = std::min(kItemMax, g_.item(ItemId::TokuDango) + 2);
                box_.open({"はじめて とけた ごほうび！\n" + std::string(itemDef(ItemId::TokuDango).name) + "を 2つ もらった！"}, g_.name);
            }
            g_.threads |= bit;
            return;
        }
        g_.musubi |= 1u << (16 + left_);
        g_.threads |= 1u << left_;
        g_.money = std::min(kMoneyMax, g_.money + 1000);
        const PairDef& p = pairDef(left_);
        Lines l = p.tale;
        const int n = tiedCount(g_);
        l.push_back(std::string(p.nameA) + "と " + p.nameB + "の\nえんが むすばれた！");
        l.push_back("おれいに 1000もん もらった！\nえんの いと " + std::to_string(n) + "ほんめ。");
        static const char* const grow[] = {"むらに ちょうちんが ともった！", "ひろばの ちょうちんが ふえた！", "やしろの まえが あかるく なった！", "むらの みちに あかりが ならんだ！",
                                           "むらが もっと にぎやかに なった！", "はたけにも ちょうちんが ともった！", "いしの もんが ひかりだした！", "おまつりの じゅんびが できた！"};
        l.push_back(grow[n - 1]);
        if (left_ == 0 || left_ == 5) l.push_back(std::string("むらに あたらしい やたいが でた！\n") + (left_ == 0 ? "『オリーブおにぎり』" : "『こおりぶどう』"));
        box_.open(l, g_.name);
        phase_ = Phase::Tale;
        tale_ = left_;
        t_ = 0;
    }
    void drawTale(Screen& s) const {
        const int t = static_cast<int>(t_);
        drawShadeLand(s, t);
        const PairDef& p = pairDef(tale_);
        const int walk = std::max(0, 50 - t);
        person(s, leaderLook(p.trainer), 62 - walk, 158, t > 60, t);
        person(s, p.lookB, 144 + walk, 158, t > 60, t + 13);
        const int len = std::min(50, t * 2);
        for (int k = 0; k < len; ++k) {  // あかい いと
            const int y = 190 + static_cast<int>(7 * std::sin(k * 0.13 + t * 0.06));
            s.fillRect(94 + k, y, 2, 2, hex(0xF04058));
        }
        if (t > 60)
            for (int k = 0; k < 6; ++k) {
                const int y = 160 - (t + k * 17) % 70, x = 76 + k * 17 + static_cast<int>(4 * std::sin(t * 0.08 + k));
                s.fillRect(x, y, 2, 2, hex(0xF86880));
                s.fillRect(x + 3, y, 2, 2, hex(0xF86880));
                s.fillRect(x, y + 2, 5, 2, hex(0xF86880));
                s.hline(x + 1, y + 4, 3, hex(0xF86880));
                s.pset(x + 2, y + 5, hex(0xF86880));
            }
    }
    void drawBook(Screen& s) const {
        center(s, 6, "えんむすびちょう", hex(0x703038), hex(0xF8E8D8));
        const std::string n = "えんの いと " + std::to_string(tiedCount(g_)) + "/8";
        for (int c = 0; c < 2; ++c) {
            const int x = 6 + c * 118;
            ui::window(s, x, 26, 110, 162);
            s.text(x + 14, 32, c ? "みやこの ひと" : "むらの ひと", hex(0xB04838), kClear);
            for (int i = 0; i < kPairs; ++i) {
                const int id = c ? kOrderB[i] : i;
                const bool heard = c ? heardB(g_, id) : heardA(g_, id), done = tied(g_, id);
                const char* nm = !heard ? "？？？" : c ? pairDef(id).nameB : pairDef(id).nameA;
                s.text(x + 26, 48 + i * 17, nm, !heard || done ? hex(0xA8A0A0) : ui::kText, kClear);
                if (done) {
                    s.rect(x + 86, 51 + i * 17, 8, 6, hex(0xE84058));
                    s.fillRect(x + 82, 53 + i * 17, 16, 2, hex(0xE84058));
                }
            }
            const int v = c ? right_ : left_;
            if (col_ == c || (c == 0 && col_ == 1)) ui::cursor(s, x + 12, 48 + v * 17, col_ == c ? t_ : 0);
        }
        ui::window(s, 6, 192, 228, 66);
        const int id = col_ ? kOrderB[right_] : left_;
        const PairDef& p = pairDef(id);
        const bool heard = col_ ? heardB(g_, id) : heardA(g_, id);
        if (heard) {
            s.text(18, 200, std::string(col_ ? p.nameB : p.nameA) + "の ねがい" + (tied(g_, id) ? " (むすんだ)" : ""), hex(0xB04838), kClear);
            s.text(18, 217, col_ ? p.wishB : p.wishA, ui::kText, kClear, 17);
        } else if (col_) {
            s.text(18, 208, "みやこで まだ ねがいを\nきいて いない ひとが いる。", ui::kText, kClear, 17);
        } else {
            s.text(18, 208, std::string(p.place) + "の ひとに\nねがいを きいて みよう。", ui::kText, kClear, 17);
        }
        center(s, 266, col_ ? "だれと むすぶ？  B:もどる" : n + "  B:とじる", hex(0x5A3838), hex(0xF8E8D8));
    }
    void drawThreadList(Screen& s) const {
        center(s, 10, "いとむすび", hex(0x703038), hex(0xF8E8D8));
        const int n = static_cast<int>(threadDefs().size());
        for (int i = 0; i < n; ++i) {
            const int x = 16 + i % 5 * 42, y = 34 + i / 5 * 34;
            const bool ok = (g_.threads >> i) & 1u;
            s.roundRect(x, y, 38, 30, ok ? hex(0xF8D878) : hex(0xF8F0DC), i == sel_ ? ui::kAccent : hex(0x8A5A38));
            if (i == sel_) s.rect(x + 1, y + 1, 36, 28, ui::kAccent);
            const std::string t = std::to_string(i + 1);
            s.text(x + 19 - Screen::textWidth(t) / 2, y + 8, t, ui::kText, kClear);
        }
        const int z = threadDefs()[static_cast<size_t>(sel_)].n;
        center(s, 242, std::to_string(z) + "×" + std::to_string(z) + ((g_.threads >> sel_) & 1u ? "  とけた！" : "  まだ とけていない"), hex(0x5A3838), hex(0xF8E8D8));
        center(s, 266, "A:あそぶ  B:むらへ もどる", hex(0x5A3838), hex(0xF8E8D8));
    }

    GameState g_;
    bool play_, leaving_ = false;
    Phase phase_ = Phase::Pick;
    ThreadPlay thread_;
    MessageBox box_;
    uint32_t t_ = 0;
    int col_ = 0, left_ = 0, right_ = 0, miss_ = 0, tale_ = 0, sel_ = 0;
};

// ---------------------------------------------------------------- ふたつの くにの おまつり
const char* const kOpen[] = {
    "こんやは ふたつの くにの\nおおまつり！",
    "オリーブおにぎりに こおりぶどう。\nどんどこ たいこに たてごとの うた。",
    "ミナモ「{N}、すごいね！ これ\nぜんぶ {N}が むすんだんだよ！」",
    "ごごごごご……",
    "ゼノス「…もんが とじはじめた！\nおもったより ずっと はやい！」",
    "ユラ「みんなの いとを あんで\nつなを つくろう！ いそいで！」",
};
const char* const kTugLines[] = {
    "ユラ「できた！ むすびの つな！\nこれを もんに かけて ひっぱるの！」",
    "ヤソマガ「われも ひこう。\n…もう だれも とじこめさせん。」",
    "ゼノス「よこに ならんでも\nよいか、ヤソマガよ。」",
    "ヤソマガ「…ふん。 あしを\nひっぱるで ないぞ。」",
    "わが ちいさく なって かさなったら\nA！ みんなで「よいしょ！」",
};
const char* const kClose[] = {
    "…もんは ぴたりと とまった。\nもう とじる ことは ない。",
    "ヤソマガ「ながい あいだ おまえを\nうらんで いた。」",
    "ゼノス「わしも ながい あいだ\nあやまる ことばを さがして いた。」",
    "ユラ「はい、ふたりとも！\nて、だして！」",
    "ユラは ふたりの こゆびに\nいとの はしを むすんだ。",
    "その いとは どんな つなよりも\nほそくて つよかった。",
    "ミナモ「ねえ {N}。 つぎは\nどこの だれと であえるかな？」",
    "おまつりの うたは あさまで\nやまずに つづいた。",
};
struct Line { const char* text; bool head; };
const Line kRoll[] = {
    {"やおよろず", true}, {"ー むすびの まき ー", false}, {"", false}, {"", false},
    {"えんを むすんだ ひとたち", true}, {"ミズキ と ペリオ", false}, {"ホムラ と ダイス", false}, {"ライゾウ と メリア", false}, {"カナエ と リサ", false},
    {"ソラマル と ヒポ", false}, {"シズリ と アグロ", false}, {"ヨイ と アストラ", false}, {"アサヒ と リラ", false}, {"ヤソマガ と ゼノス", false}, {"", false},
    {"つなを あんだ ひと", true}, {"ユラ", false}, {"", false},
    {"いつも となりに いた", true}, {"ミナモ", false}, {"", false}, {"", false},
    {"ひかりの まき", true}, {"かげの まき", true}, {"むすびの まき", true}, {"", false}, {"3つの おはなしを むすんだのは", false}, {"", false},
    {"あなた です", true}, {"", false}, {"ほんとうに ありがとう！", true},
};
constexpr int kRollCount = static_cast<int>(std::size(kRoll)), kLineH = 18, kPulls = 10;

template <size_t N>
Lines lines(const char* const (&a)[N]) { return Lines(a, a + N); }

class MatsuriScene final : public Scene {
public:
    explicit MatsuriScene(const GameState& g) : g_(g) {}
    void enter(Console& c) override {
        applyOptions(c, g_.opt);
        for (int i = 0; i < kPairs; ++i) looks_[i] = leaderLook(pairDef(i).trainer);
        c.audio().playMusic(&music::greatMatsuri());
        box_.open(lines(kOpen), g_.name);
    }
    void update(Console& c) override {
        ++t_;
        g_probe = {10 + phase_, 0, 0, &thread_.board(), pulls_, ring_};
        if (shake_ > 0) --shake_;
        if (yell_ > 0) --yell_;
        switch (phase_) {
            case 0:
                box_.update(c);
                if (box_.active() && box_.page() == 3 && !rumbled_) {
                    rumbled_ = true;
                    shake_ = 50;
                    c.audio().playMusic(&music::shadeBoss());
                }
                if (box_.justClosed()) { thread_.start(kPairs); phase_ = 1; }
                break;
            case 1:
                switch (thread_.update(c)) {
                    case ThreadPlay::Out::Solved:
                        g_.threads |= 1u << kPairs;
                        box_.open(lines(kTugLines), g_.name);
                        phase_ = 2;
                        break;
                    case ThreadPlay::Out::Quit:
                        phase_ = 6;
                        c.audio().stopMusic();
                        c.goTo(makeField(g_, false), 3);
                        break;
                    default: break;
                }
                break;
            case 2:
                box_.update(c);
                if (box_.justClosed()) { phase_ = 3; ring_ = kRing; }
                break;
            case 3: tug(c); break;
            case 4:
                box_.update(c);
                if (box_.justClosed()) phase_ = 5;
                break;
            case 5:
                ++dim_;
                if (scroll_ / 2 <= kRollCount * kLineH + kScreenH) scroll_ += c.input().held(kA) || c.input().held(kB) ? 4 : 1;
                else if (++endT_ > 150 && c.input().pressed(kA)) finish(c);
                break;
            default: break;
        }
    }
    void draw(Console&, Screen& s) override {
        if (phase_ == 1) {
            paper(s);
            thread_.draw(s, "むすびの つなを あもう！", t_);
            return;
        }
        const int t = static_cast<int>(t_);
        if (phase_ == 2 || phase_ == 3) drawTug(s, t);
        else drawParty(s, t);
        if (phase_ == 5) {
            s.blendRect(0, 0, kScreenW, kScreenH, hex(0x181030), std::min(10, dim_ / 4));
            if (scroll_ / 2 <= kRollCount * kLineH + kScreenH) {
                for (int i = 0; i < kRollCount; ++i) {
                    const int y = kScreenH - scroll_ / 2 + i * kLineH;
                    if (y > -kLineH && y < kScreenH) center(s, y, kRoll[i].text, kRoll[i].head ? hex(0xFFF0A0) : kWhite, hex(0x181030));
                }
            } else {
                s.bigText(kScreenW / 2 - Screen::textWidth("むすびの まき"), 96, "むすびの まき", hex(0xF8A8B0), hex(0x181030), 2);
                s.bigText(kScreenW / 2 - Screen::textWidth("おしまい"), 128, "おしまい", kWhite, hex(0x181030), 2);
                if (endT_ > 150 && (t_ / 30) % 2) center(s, 172, "A: むらへ もどる", kWhite, hex(0x181030));
            }
        }
        box_.draw(s, t_);
    }

private:
    static constexpr int kRing = 60, kGood = 9;  // わの おおきさ、あっている とみなす はば

    void tug(Console& c) {
        // わが ちぢむ はやさは すこしずつ あがる。おしそこねても もんは ゆっくり もどるだけ
        step_ += 10 + pulls_;
        while (step_ >= 10) { step_ -= 10; --ring_; }
        bool miss = false;
        if (c.input().pressed(kA)) {
            if (std::abs(ring_) <= kGood) {
                ++pulls_;
                yell_ = 34;
                shake_ = 6;
                static const Sfx pull = {{0, {0, 196.f, 0, 0.12f, 0.4f, Wave::Pulse50}}, {5, {0, 392.f, 0, 0.16f, 0.35f, Wave::Triangle}}};
                c.audio().play(pull);
                ring_ = kRing;
                if (pulls_ >= kPulls) {
                    phase_ = 4;
                    c.audio().playMusic(&music::greatMatsuri());
                    c.audio().play(sfx::save());
                    box_.open(lines(kClose), g_.name);
                }
                return;
            }
            miss = true;
        }
        if (ring_ < -kGood) miss = true;
        if (miss) {
            if (pulls_ > 0 && ++slip_ % 2 == 0) --pulls_;
            c.audio().play(sfx::bump());
            ring_ = kRing;
        }
    }
    void nightSky(Screen& s, int t) const {
        s.gradientV(0, 0, kScreenW, 180, hex(0x182050), hex(0x704888));
        for (int i = 0; i < 40; ++i)
            if ((t / 20 + i) % 6) s.pset((i * 67 + 11) % kScreenW, (i * 37 + 5) % 140, hex(0xF0E8FF));
        for (int x = 0; x < kScreenW; ++x) {
            const int h = 146 + static_cast<int>(10 * std::sin(x * 0.03 + 1));
            s.vline(x, h, kScreenH - h, hex(0x305048));
        }
    }
    void lamps(Screen& s, int t, int y0) const {
        for (int i = 0; i < 7; ++i) {
            const int x = 10 + i * 36, y = y0 + static_cast<int>(8 * std::sin(i * 1.05)) + static_cast<int>(2 * std::sin(t * 0.04 + i));
            s.hline(x - 14, y - 9, 36, hex(0x201830));
            disc(s, x + 4, y, 8, i % 2 ? hex(0xE84038) : hex(0x58A8D8));
            s.fillRect(x, y - 6, 8, 12, hex(0xF8D070));
        }
    }
    void bigGate(Screen& s, int x, int t, int close) const {
        s.fillRect(x + 8, 76, 52, 92, hex(0x68A8E8));
        s.gradientV(x + 8, 76, 52, 92, hex(0x78B8F0), hex(0xF8E8C0));
        disc(s, x + 34, 104, 10, hex(0xFFF0A0));
        for (int k = 0; k < 5; ++k) s.fillRect(x + 10 + (k * 13 + t / 6) % 44, 128 + k * 7, 8, 2, kWhite);
        const int d = close * 26 / 100;  // りょうがわから とじる いしの とびら
        for (int e : {0, 1}) {
            const int dx = e ? x + 60 - d : x + 8;
            s.fillRect(dx, 76, d, 92, hex(0x9890B0));
            if (d > 4) s.rect(dx, 76, d, 92, hex(0x584878));
        }
        for (int e : {0, 56}) {
            s.fillRect(x + e, 74, 12, 96, hex(0xE8E4F0));
            s.vline(x + e + 4, 76, 92, hex(0xB0A8C8));
            s.vline(x + e + 9, 76, 92, hex(0xB0A8C8));
        }
        s.fillRect(x - 6, 64, 80, 11, hex(0xF0ECF8));
        s.hline(x - 6, 74, 80, hex(0xE8B848));
        for (int k = 0; k < 14; ++k) s.hline(x + 34 - k * 3, 50 + k, k * 6 + 1, k == 13 ? hex(0xB0A8C8) : hex(0xF0ECF8));
    }
    void drawParty(Screen& s, int t) const {
        const int sh = shake_ > 0 ? (shake_ % 4 < 2 ? 2 : -2) : 0;
        nightSky(s, t);
        for (int k = 0; k < 3; ++k) {  // はなび
            const int a = (t + k * 47) % 140, cx = 34 + k * 80, cy = 40 + k % 2 * 22;
            if (a < 70 && (phase_ >= 4 || !rumbled_))
                for (int i = 0; i < 18; ++i) {
                    const double g = i * 0.349;
                    s.fillRect(cx + static_cast<int>(std::cos(g) * a * 0.5), cy + static_cast<int>(std::sin(g) * a * 0.5 + a * a * 0.003), 2, 2, k == 0 ? hex(0xF86878) : k == 1 ? hex(0xF8D860) : hex(0x78D8F8));
                }
        }
        bigGate(s, 86 + sh, t, rumbled_ && phase_ == 0 ? 30 : 0);
        lamps(s, t, 98);
        const bool joy = !rumbled_ || phase_ >= 4;
        for (int i = 0; i < 4; ++i) {
            person(s, looks_[i], (i < 2 ? i * 34 - 2 : 104 + i * 32) + sh, 130, joy, t + i * 7);
            person(s, pairDef(i).lookB, (i < 2 ? i * 34 + 14 : 120 + i * 28) + sh, 150, joy, t + i * 9 + 4);
        }
        person(s, Look::Yasomaga, 48 + sh, 174, false, t);
        person(s, Look::Yura, 82 + sh, 178, joy, t);
        drawKing(s, 120 + sh, 156, 2);
        person(s, Look::Hero, 10 + sh, 178, joy, t + 5);
        person(s, Look::Girl, 186 + sh, 178, joy, t + 12);
    }
    void drawTug(Screen& s, int t) const {
        const int sh = shake_ > 0 ? (shake_ % 4 < 2 ? 2 : -2) : 0;
        nightSky(s, t);
        lamps(s, t, 36);
        bigGate(s, 168, t, 70 - pulls_ * 70 / kPulls + (t / 6) % 2);
        const int back = yell_ > 0 ? std::min(8, yell_ / 2) : 0;
        static const Look front[] = {Look::Girl, Look::Hero, Look::Yura, Look::Yasomaga};
        for (int i = 0; i < 4; ++i) person(s, looks_[i + 4], i * 34 + 14 - back, 122, false, t);
        for (int i = 0; i < 4; ++i) person(s, front[i], i * 30 - 4 - back, 146, false, t);
        drawKing(s, 112 - back, 130, 2);
        for (int k = 0; k < 176; ++k) {  // むすびの つな: みんなの いろ
            static const Color cs[] = {hex(0xE84850), hex(0x3878E0), hex(0xF0B020), hex(0x38A860), hex(0xA050D0), hex(0xF07828), hex(0x28B0C0), hex(0xE868B0)};
            s.fillRect(k + sh, 180 + static_cast<int>(3 * std::sin(k * 0.05 + t * 0.05)), 1, 5, cs[(k / 4) % 8]);
        }
        if (yell_ > 0) s.bigText(kScreenW / 2 - Screen::textWidth("よいしょ！"), 60, "よいしょ！", hex(0xFFF0A0), hex(0x682038), 2);
        if (phase_ != 3) return;
        // タイミングの わ
        const int cx = 120, cy = 236, r = 14;
        s.blendRect(60, 196, 120, 82, hex(0x101028), 8);
        disc(s, cx, cy, r + 2, hex(0xF8D860));
        disc(s, cx, cy, r, std::abs(ring_) <= kGood ? hex(0xF85868) : hex(0x903848));
        s.text(cx - Screen::textWidth("A") / 2, cy - 6, "A", kWhite, hex(0x401020));
        const int rr = r + 2 + std::max(0, ring_) / 3 * 2;
        for (int k = 0; k < 120; ++k) {
            const double a = k * 0.05236;
            const int px = cx + static_cast<int>(std::lround(std::cos(a) * rr)), py = cy + static_cast<int>(std::lround(std::sin(a) * rr));
            if (py < 280 && py > 194) s.fillRect(px, py, 2, 2, kWhite);
        }
        for (int i = 0; i < kPulls; ++i) s.fillRect(20 + i * 20, 280, 17, 5, i < pulls_ ? hex(0xF8D048) : hex(0x584870));
    }
    void finish(Console& c) {
        phase_ = 6;
        g_.musubi |= 1u << kMusubiDone;
        g_.healParty();
        g_.item(ItemId::Mannouyaku) = std::min(kItemMax, g_.item(ItemId::Mannouyaku) + 10);
        g_.money = std::min(kMoneyMax, g_.money + 20000);
        saveGame(c, g_);
        c.goTo(makeField(g_, false, FieldEvent::MusubiDone), 3);
    }

    GameState g_;
    MessageBox box_;
    ThreadPlay thread_;
    Look looks_[kPairs] = {};
    uint32_t t_ = 0;
    int phase_ = 0, pulls_ = 0, ring_ = kRing, step_ = 0, slip_ = 0, yell_ = 0, shake_ = 0, scroll_ = 0, endT_ = 0, dim_ = 0;
    bool rumbled_ = false;
};
}  // namespace

const MusubiProbe& musubiProbe() { return g_probe; }
const int* musubiOrderB() { return kOrderB; }
std::unique_ptr<Scene> makeMusubi(const GameState& g, bool play) { return std::make_unique<MusubiScene>(g, play); }
std::unique_ptr<Scene> makeMatsuri(const GameState& g) { return std::make_unique<MatsuriScene>(g); }

Lines musubiTexts() {
    Lines v;
    auto add = [&](const Lines& l) { v.insert(v.end(), l.begin(), l.end()); };
    for (int i = 0; i < kPairs; ++i) {
        const PairDef& p = pairDef(i);
        for (const Lines* l : {&p.talkA, &p.talkB, &p.tale}) add(*l);
        for (const char* q : {p.wishA, p.wishB, p.afterB, p.visitA}) v.push_back(q);
    }
    add(lines(kOpen));
    add(lines(kTugLines));
    add(lines(kClose));
    GameState g;
    g.name = "ウリ";
    add(talkYura(g).lines);
    add(talkYura(g).lines);
    g.musubi |= 0xFF0000u;
    add(talkYura(g).lines);
    g.musubi |= 1u << kMusubiDone;
    add(talkYura(g).lines);
    return v;
}

}  // namespace uri::rpg
