// はじめから: おばばの おはなし → なまえを きめる → ぼうけんへ
#include <cmath>
#include <string>
#include <vector>

#include "../../core/console.h"
#include "music.h"
#include "scenes.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- なまえ入力
constexpr int kNameMax = 5;
constexpr int kCols = 10;
// ひらがな表 (1 行 10 文字。" " は空き)
const char* const kKana[] = {
    "あいうえおかきくけこ", "さしすせそたちつてと", "なにぬねのはひふへほ", "まみむめもやゆよわん",
    "らりるれろをー！？・", "がぎぐげござじずぜぞ", "だぢづでどばびぶべぼ", "ぱぴぷぺぽぁぃぅぇぉ",
    "っゃゅょゎ　　　　　",
};
constexpr int kRows = 9;
const char* const kCommands[] = {"カナ", "けす", "おわり"};

// 1 文字ずつ取り出す
std::vector<std::string> splitChars(std::string_view s) {
    std::vector<std::string> out;
    size_t i = 0;
    while (i < s.size()) {
        size_t n = 1;
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 0xF0) n = 4;
        else if (c >= 0xE0) n = 3;
        else if (c >= 0xC0) n = 2;
        out.emplace_back(s.substr(i, n));
        i += n;
    }
    return out;
}

// ひらがな → カタカナ (U+3041..U+3096 を +0x60)
std::string toKatakana(const std::string& ch) {
    size_t i = 0;
    uint32_t cp = nextCodepoint(ch, i);
    if (cp >= 0x3041 && cp <= 0x3096) cp += 0x60;
    std::string out;
    out += static_cast<char>(0xE0 | (cp >> 12));
    out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    out += static_cast<char>(0x80 | (cp & 0x3F));
    return out;
}

class NameEntry {
public:
    void reset() {
        chars_.clear();
        row_ = col_ = 0;
        kata_ = true;
        done_ = false;
    }
    bool done() const { return done_; }
    std::string name() const {
        std::string s;
        for (const auto& c : chars_) s += c;
        return s;
    }

    void update(Console& c) {
        Input& in = c.input();
        const int rows = kRows + 1;  // さいごの段は コマンド
        auto moved = [&] { c.audio().play(uri::sfx::cursor()); };
        if (in.repeat(kUp)) { row_ = (row_ + rows - 1) % rows; moved(); }
        if (in.repeat(kDown)) { row_ = (row_ + 1) % rows; moved(); }
        if (in.repeat(kLeft)) { col_ = (col_ + kCols - 1) % kCols; moved(); }
        if (in.repeat(kRight)) { col_ = (col_ + 1) % kCols; moved(); }
        if (in.pressed(kSelect)) {
            kata_ = !kata_;
            moved();
        }
        if (in.pressed(kStart)) {
            row_ = kRows;
            col_ = 7;
            moved();
        }
        if (in.pressed(kB)) {
            if (!chars_.empty()) {
                chars_.pop_back();
                c.audio().play(uri::sfx::cancel());
            } else {
                c.audio().play(uri::sfx::buzz());
            }
        }
        if (!in.pressed(kA)) return;
        if (row_ == kRows) {
            const int cmd = col_ < 3 ? 0 : (col_ < 7 ? 1 : 2);
            if (cmd == 0) {
                kata_ = !kata_;
                c.audio().play(uri::sfx::confirm());
            } else if (cmd == 1) {
                if (!chars_.empty()) chars_.pop_back();
                c.audio().play(uri::sfx::cancel());
            } else {
                if (chars_.empty()) {
                    c.audio().play(uri::sfx::buzz());
                } else {
                    c.audio().play(uri::sfx::confirm());
                    done_ = true;
                }
            }
            return;
        }
        const auto row = splitChars(kKana[row_]);
        std::string ch = row[static_cast<size_t>(col_)];
        if (ch == "　") {
            c.audio().play(uri::sfx::buzz());
            return;
        }
        if (static_cast<int>(chars_.size()) >= kNameMax) {
            c.audio().play(uri::sfx::buzz());
            row_ = kRows;
            col_ = 7;
            return;
        }
        if (kata_) ch = toKatakana(ch);
        chars_.push_back(ch);
        c.audio().play(sfx::talk());
        if (static_cast<int>(chars_.size()) == kNameMax) {
            row_ = kRows;  // いっぱいになったら「おわり」へ
            col_ = 7;
        }
    }

    void draw(Screen& s, uint32_t frame) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xF0E4C8), hex(0xD8C49C));
        // うえ: しつもんと なまえ
        ui::window(s, 8, 8, kScreenW - 16, 62);
        drawPortrait(s, Look::Hero, 18, 16, 2);
        s.text(60, 20, "あなたの なまえは？", ui::kText, ui::kTextShadow);
        for (int i = 0; i < kNameMax; ++i) {
            const int x = 64 + i * 18;
            if (i < static_cast<int>(chars_.size()))
                s.text(x + 1, 40, chars_[static_cast<size_t>(i)], ui::kText, ui::kTextShadow);
            const bool cur = i == static_cast<int>(chars_.size()) && (frame / 16) % 2 == 0;
            s.hline(x, 52, 12, cur ? ui::kAccent : hex(0xA89878));
        }
        // した: もじばん
        const int bx = 8, by = 78, bw = kScreenW - 16, bh = kScreenH - by - 8;
        ui::window(s, bx, by, bw, bh);
        for (int r = 0; r < kRows; ++r) {
            const auto row = splitChars(kKana[r]);
            for (int cidx = 0; cidx < kCols; ++cidx) {
                std::string ch = row[static_cast<size_t>(cidx)];
                if (ch == "　") continue;
                if (kata_) ch = toKatakana(ch);
                const int x = bx + 18 + cidx * 20 + (cidx >= 5 ? 6 : 0);
                const int y = by + 14 + r * 19;
                if (r == row_ && cidx == col_) s.roundRect(x - 4, y - 4, 16, 16, hex(0xF8D8A0), ui::kAccent);
                s.text(x, y, ch, ui::kText, ui::kTextShadow);
            }
        }
        // コマンド
        const int cy = by + 14 + kRows * 19 + 4;
        s.hline(bx + 8, cy - 6, bw - 16, hex(0xD8C8B0));
        for (int i = 0; i < 3; ++i) {
            const int x = bx + 22 + i * 70;
            const bool sel = row_ == kRows && (i == 0 ? col_ < 3 : i == 1 ? (col_ >= 3 && col_ < 7) : col_ >= 7);
            if (sel) s.roundRect(x - 6, cy - 4, Screen::textWidth(kCommands[i]) + 12, 16, hex(0xF8D8A0), ui::kAccent);
            const char* label = (i == 0) ? (kata_ ? "かな" : "カナ") : kCommands[i];
            s.text(x, cy, label, ui::kText, ui::kTextShadow);
        }
    }

private:
    std::vector<std::string> chars_;
    int row_ = 0, col_ = 0;
    bool kata_ = true;
    bool done_ = false;
};

// ---------------------------------------------------------------- オープニング
class IntroScene final : public Scene {
public:
    void enter(Console& c) override {
        c.audio().playMusic(&music::shrine());
        msg_.open(
            {
                "おや、よく きたねえ。",
                "ここは やおよろずの さと。\nやまにも かわにも たんぼにも…",
                "ちいさな かみさま\n『ちびがみ』が すんでいるのさ。",
                "ひとと ちびがみは むかしから\nなかよく くらしてきた。",
                "さて、おまえさんの なまえを\nおしえておくれ。",
            },
            "");
        phase_ = 0;
    }

    void update(Console& c) override {
        ++t_;
        switch (phase_) {
            case 0:
                msg_.update(c);
                if (msg_.justClosed()) {
                    phase_ = 1;
                    name_.reset();
                }
                break;
            case 1:
                name_.update(c);
                if (name_.done()) {
                    g_.name = name_.name();
                    msg_.open({"{N}… いい なまえだねえ。", "さあ、{N}の ものがたりが\nはじまるよ！"}, g_.name, false);
                    phase_ = 2;
                }
                break;
            case 2:
                msg_.update(c);
                if (msg_.justClosed()) {
                    phase_ = 3;
                    g_.map = kStartMap;
                    g_.x = kStartX;
                    g_.y = kStartY;
                    g_.dir = Dir::Down;
                    c.goTo(makeField(g_, true), 3);
                }
                break;
            default: break;
        }
    }

    void draw(Console&, Screen& s) override {
        if (phase_ == 1) {
            name_.draw(s, static_cast<uint32_t>(t_));
            return;
        }
        // くらい へやに スポットライト
        s.clear(hex(0x181828));
        for (int y = 0; y < 200; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                const int dx = x - kScreenW / 2, dy = (y - 100) * 3 / 2;
                const int d2 = dx * dx + dy * dy;
                if (d2 < 90 * 90) s.pset(x, y, mix(hex(0x404870), hex(0x181828), d2 * 16 / (90 * 90)));
            }
        drawPortrait(s, Look::Obaba, kScreenW / 2 - 32, 60, 4);
        // ちびがみが おばばの まわりを とぶ (ちびがみの話の ページから)
        const bool showSpirit = phase_ >= 2 || (msg_.active() && msg_.page() >= 2);
        if (showSpirit) {
            const float ph = t_ * 0.05f;
            const int x = kScreenW / 2 + static_cast<int>(60 * std::cos(ph)) - 8;
            const int y = 110 + static_cast<int>(20 * std::sin(ph * 2)) - 8;
            s.blit(chibigamiSprite((t_ / 20) & 1), x, y, {.scale = 2});
        }
        msg_.draw(s, static_cast<uint32_t>(t_));
    }

private:
    MessageBox msg_;
    NameEntry name_;
    GameState g_;
    int phase_ = 0;
    int t_ = 0;
};

}  // namespace

std::unique_ptr<Scene> makeIntro() { return std::make_unique<IntroScene>(); }

}  // namespace uri::rpg
