// やおよろず: なまえを いれる がめん (しゅじんこうと ちびがみ)
#pragma once

#include <string>
#include <vector>

#include "../../core/console.h"
#include "creatures.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

// ---------------------------------------------------------------- なまえ入力
constexpr int kNameMax = 5;
constexpr int kCols = 10;
// ひらがな表 (1 行 10 文字。" " は空き)
inline const char* const kKana[] = {
    "あいうえおかきくけこ", "さしすせそたちつてと", "なにぬねのはひふへほ", "まみむめもやゆよわん",
    "らりるれろをー！？・", "がぎぐげござじずぜぞ", "だぢづでどばびぶべぼ", "ぱぴぷぺぽぁぃぅぇぉ",
    "っゃゅょゎ　　　　　",
};
constexpr int kRows = 9;
inline const char* const kCommands[] = {"カナ", "けす", "おわり"};

// 1 文字ずつ取り出す
inline std::vector<std::string> splitChars(std::string_view s) {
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
inline std::string toKatakana(const std::string& ch) {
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
        done_ = cancelled_ = false;
        who_ = nullptr;
        question_.clear();
    }
    // ちびがみに なまえを つける (なにも いれないと もとの なまえ、B で やめる)
    void resetFor(const Chibi& c) {
        reset();
        who_ = &c;
        kata_ = false;
        for (const auto& ch : splitChars(c.nick)) chars_.push_back(ch);
    }
    // ばしょの なまえなど (ひらがなから)
    void resetAsk(const std::string& question) {
        reset();
        kata_ = false;
        question_ = question;
    }
    bool cancelled() const { return cancelled_; }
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
            } else if (who_) {
                c.audio().play(uri::sfx::cancel());
                done_ = cancelled_ = true;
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
                if (chars_.empty() && !who_) {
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
        if (who_) {
            drawChibi(s, who_->species, 18, 20, 1, false, kClear, 1 << 20, who_->kira);
            s.text(60, 18, std::string(who_->def().name) + "の なまえは？", ui::kText, ui::kTextShadow);
            if (chars_.empty()) s.text(60, 57, "からっぽなら もとの なまえ", hex(0x908880), kClear);
        } else if (!question_.empty()) {
            drawHokora(s, 28, 26);
            s.text(60, 20, question_, ui::kText, ui::kTextShadow);
        } else {
            drawPortrait(s, Look::Hero, 18, 16, 2);
            s.text(60, 20, "あなたの なまえは？", ui::kText, ui::kTextShadow);
        }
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
    bool done_ = false, cancelled_ = false;
    const Chibi* who_ = nullptr;
    std::string question_;
};

}  // namespace uri::rpg
