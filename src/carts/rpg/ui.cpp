#include "ui.h"

#include "../../core/console.h"

namespace uri::rpg {

namespace ui {

void window(Screen& s, int x, int y, int w, int h) { s.window(x, y, w, h, kFrame); }

void cursor(Screen& s, int x, int y, uint32_t frame) {
    const int dx = (frame / 16) % 2;
    // ▶ を手描き (6x7)
    for (int j = 0; j < 7; ++j) {
        const int len = j < 4 ? j + 1 : 7 - j;
        s.hline(x + dx, y + j, len, kAccent);
    }
}

void star(Screen& s, int x, int y) {
    static const char* const a[] = {"...1...", "..121..", "1122211", ".12221.", "..121..", ".12.21.", "11...11"};
    for (int j = 0; j < 7; ++j)
        for (int i = 0; i < 7; ++i)
            if (a[j][i] != '.') s.pset(x + i, y + j, a[j][i] == '1' ? hex(0xD08800) : hex(0xFFE040));
}

void statusBadge(Screen& s, int x, int y, Status st) {
    if (st == Status::None) return;
    const auto n = statusName(st);
    s.roundRect(x, y, Screen::textWidth(n) + 6, 11, statusColor(st), mix(statusColor(st), 0, 6));
    s.text(x + 3, y + 2, n, kWhite, kClear);
}
}  // namespace ui

std::string expandName(std::string_view text, const std::string& name) {
    std::string out;
    size_t i = 0;
    while (i < text.size()) {
        if (text.compare(i, 3, "{N}") == 0) {
            out += name;
            i += 3;
        } else {
            out += text[i++];
        }
    }
    return out;
}

int codepointCount(std::string_view s) {
    int n = 0;
    for (unsigned char ch : s)
        if ((ch & 0xC0) != 0x80) ++n;
    return n;
}

std::string_view firstCodepoints(std::string_view s, int n) {
    size_t i = 0;
    int count = 0;
    while (i < s.size()) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) {
            if (count == n) break;
            ++count;
        }
        ++i;
    }
    return s.substr(0, i);
}

// ---------------------------------------------------------------- 会話ウィンドウ
namespace {
constexpr int kBoxX = 4;
constexpr int kBoxY = kScreenH - 60;
constexpr int kBoxW = kScreenW - 8;
constexpr int kBoxH = 56;
}  // namespace

void MessageBox::open(const Lines& pages, const std::string& name, bool askYesNo) {
    pages_.clear();
    for (const auto& p : pages) pages_.push_back(expandName(p, name));
    page_ = 0;
    shown_ = 0;
    tick_ = 0;
    pageLen_ = pages_.empty() ? 0 : codepointCount(pages_[0]);
    active_ = !pages_.empty();
    justClosed_ = false;
    ask_ = askYesNo;
    choosing_ = false;
    choice_ = 0;
    answer_ = false;
    yes_ = "はい";
    no_ = "いいえ";
}

void MessageBox::update(Console& c) {
    justClosed_ = false;
    if (!active_) return;
    Input& in = c.input();
    ++tick_;

    if (choosing_) {
        if (in.pressed(kUp) || in.pressed(kDown)) {
            choice_ ^= 1;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kA)) {
            answer_ = choice_ == 0;
            c.audio().play(uri::sfx::confirm());
            active_ = false;
            justClosed_ = true;
        } else if (in.pressed(kB)) {
            answer_ = false;
            c.audio().play(uri::sfx::cancel());
            active_ = false;
            justClosed_ = true;
        }
        return;
    }

    if (shown_ < pageLen_) {
        // 文字送り: ふつうは 2 フレームに 1 文字、A/B を押していると はやい
        const bool fast = in.held(kA) || in.held(kB);
        if (speed_ == 2) shown_ = pageLen_;
        if (fast || tick_ % (speed_ == 0 ? 4 : 2) == 0) ++shown_;
        if (fast) ++shown_;
        if (shown_ > pageLen_) shown_ = pageLen_;
        return;
    }
    if (in.pressed(kA) || in.pressed(kB)) {
        if (page_ + 1 < pages_.size()) {
            c.audio().play(sfx::talk());
            ++page_;
            shown_ = 0;
            pageLen_ = codepointCount(pages_[page_]);
        } else if (ask_) {
            choosing_ = true;
        } else {
            c.audio().play(sfx::talk());
            active_ = false;
            justClosed_ = true;
        }
    } else if (ask_ && page_ + 1 >= pages_.size()) {
        choosing_ = true;  // 質問は 文字が出きったら すぐ えらべる
    }
}

void MessageBox::draw(Screen& s, uint32_t frame) const {
    if (!active_) return;
    const int boxY = top_ >= 0 ? top_ : kBoxY;
    const int boxH = top_ >= 0 ? height_ : kBoxH;
    ui::window(s, kBoxX, boxY, kBoxW, boxH);
    const std::string_view text = firstCodepoints(pages_[page_], shown_);
    s.text(kBoxX + 12, boxY + 13, text, ui::kText, ui::kTextShadow, 18);
    if (shown_ >= pageLen_ && !choosing_ && !ask_) {
        // ▼ が ぴょこぴょこ
        const int bob = (frame / 10) % 2;
        const int ax = kBoxX + kBoxW - 18;
        const int ay = boxY + boxH - 15 + bob;
        for (int j = 0; j < 4; ++j) s.hline(ax + j, ay + j, 7 - j * 2, ui::kAccent);
    }
    if (choosing_) {
        const int w = std::max(56, std::max(Screen::textWidth(yes_), Screen::textWidth(no_)) + 32), h = 46;
        const int x = kScreenW - w - 6;
        const int y = boxY - h - 2;
        ui::window(s, x, y, w, h);
        s.text(x + 20, y + 11, yes_, ui::kText, ui::kTextShadow);
        s.text(x + 20, y + 27, no_, ui::kText, ui::kTextShadow);
        ui::cursor(s, x + 9, y + 11 + choice_ * 16, frame);
    }
}

// ---------------------------------------------------------------- 効果音
namespace sfx {

const Sfx& door() {
    static const Sfx s = {
        {0, {2, 900.f, 0, 0.06f, 0.25f, Wave::Noise}},
        {4, {0, 392.f, 523.f, 0.10f, 0.25f, Wave::Pulse25}},
    };
    return s;
}
const Sfx& bump() {
    static const Sfx s = {{0, {1, 110.f, 80.f, 0.08f, 0.35f, Wave::Pulse12}}};
    return s;
}
const Sfx& jump() {
    static const Sfx s = {{0, {1, 300.f, 900.f, 0.12f, 0.30f, Wave::Pulse25}}};
    return s;
}
const Sfx& save() {
    static const Sfx s = {
        {0, {0, 784.f, 0, 0.10f, 0.32f, Wave::Pulse50}},
        {8, {0, 659.f, 0, 0.10f, 0.32f, Wave::Pulse50}},
        {8, {0, 784.f, 0, 0.10f, 0.32f, Wave::Pulse50}},
        {8, {0, 1047.f, 0, 0.40f, 0.32f, Wave::Pulse50}},
        {0, {1, 523.f, 0, 0.40f, 0.15f, Wave::Pulse25}},
    };
    return s;
}
const Sfx& talk() {
    static const Sfx s = {{0, {0, 1175.f, 0, 0.03f, 0.22f, Wave::Pulse25}}};
    return s;
}
const Sfx& menuOpen() {
    static const Sfx s = {
        {0, {0, 880.f, 0, 0.03f, 0.25f, Wave::Pulse25}},
        {2, {0, 1320.f, 0, 0.05f, 0.25f, Wave::Pulse25}},
    };
    return s;
}
const Sfx& exclaim() {
    static const Sfx s = {
        {0, {0, 1568.f, 0, 0.05f, 0.30f, Wave::Pulse50}},
        {4, {0, 2093.f, 0, 0.12f, 0.30f, Wave::Pulse50}},
    };
    return s;
}

}  // namespace sfx

}  // namespace uri::rpg
