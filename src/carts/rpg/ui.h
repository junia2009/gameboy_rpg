// やおよろず: 会話ウィンドウ・メニューなどの UI 部品と効果音
#pragma once

#include <string>
#include <string_view>

#include "../../core/audio.h"
#include "../../core/theme.h"
#include "../../core/screen.h"
#include "world.h"

namespace uri {
class Console;
}

namespace uri::rpg {

namespace ui {
constexpr Color kFrame = hex(0x8A5A38);      // ウィンドウの わく (き の いろ)
constexpr Color kText = hex(0x404048);       // もじ
constexpr Color kTextShadow = hex(0xD0D0D8); // もじの かげ
constexpr Color kAccent = hex(0xD04830);     // カーソル など

void window(Screen& s, int x, int y, int w, int h);
void cursor(Screen& s, int x, int y, uint32_t frame);  // ▶
void star(Screen& s, int x, int y);  // きらめきの ほし (7x7)
void statusBadge(Screen& s, int x, int y, Status st);  // 「どく」などの ふだ (たかさ 11)
}  // namespace ui

// "{N}" を名前に置きかえる
std::string expandName(std::string_view text, const std::string& name);
int codepointCount(std::string_view s);
std::string_view firstCodepoints(std::string_view s, int n);

// 画面下の会話ウィンドウ (1 ページ 2 行、文字が 1 つずつ出る)
class MessageBox {
public:
    void open(const Lines& pages, const std::string& name, bool askYesNo = false);
    bool active() const { return active_; }
    // 閉じた直後の 1 フレームだけ true
    bool justClosed() const { return justClosed_; }
    bool answerYes() const { return answer_; }
    size_t page() const { return page_; }
    void update(Console& c);
    void draw(Screen& s, uint32_t frame) const;
    void labels(const std::string& yes, const std::string& no) { yes_ = yes; no_ = no; }  // open の あとに
    // ばしょを かえる (バトルの したの わく に あわせる とき)。top < 0 で もとに もどす
    static void setSpeed(int v) { speed_ = v; }  // 0 ゆっくり / 1 ふつう / 2 いっき
    static int speed() { return speed_; }
    void place(int top, int height) { top_ = top; height_ = height; }

private:
    static inline int speed_ = 1;
    int top_ = -1, height_ = 0;
    Lines pages_;
    size_t page_ = 0;
    int shown_ = 0;       // 表示した文字数
    int pageLen_ = 0;
    int tick_ = 0;
    bool active_ = false;
    bool justClosed_ = false;
    bool ask_ = false;
    bool choosing_ = false;
    int choice_ = 0;
    bool answer_ = false;
    std::string yes_ = "はい", no_ = "いいえ";
};

namespace sfx {
const Sfx& door();
const Sfx& bump();
const Sfx& jump();
const Sfx& save();
const Sfx& talk();
const Sfx& menuOpen();
const Sfx& exclaim();
}  // namespace sfx

}  // namespace uri::rpg
