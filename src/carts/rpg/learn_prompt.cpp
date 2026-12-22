#include "learn_prompt.h"

#include "../../core/console.h"

namespace uri::rpg {

void LearnPrompt::say(const Lines& l, bool ask, Step next) {
    box_.open(l, player_, ask);
    step_ = next;
}

void LearnPrompt::start(Chibi& c, MoveId m, const std::string& playerName) {
    c_ = &c;
    move_ = m;
    player_ = playerName;
    step_ = Step::Idle;
    for (auto slot : c.moves)
        if (slot == m) return;
    const std::string name(c.name()), mv(moveDef(m).name);
    for (auto& slot : c.moves) {
        if (slot == MoveId::None) {
            slot = m;
            say({name + "は あたらしく\n" + mv + "を おぼえた！"}, false, Step::Learned);
            return;
        }
    }
    say({name + "は あたらしく\n" + mv + "を おぼえたい…", "しかし わざを 4つ おぼえていて\nいっぱいだ！",
         "ほかの わざを わすれさせて\n" + mv + "を おぼえさせる？"},
        true, Step::Ask);
}

void LearnPrompt::update(Console& con) {
    if (step_ == Step::Idle) return;
    const std::string name(c_->name()), mv(moveDef(move_).name);
    if (step_ == Step::Choose) {
        Input& in = con.input();
        if (in.repeat(kUp)) { sel_ = (sel_ + 4) % 5; con.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kDown)) { sel_ = (sel_ + 1) % 5; con.audio().play(uri::sfx::cursor()); }
        if (in.pressed(kB) || (in.pressed(kA) && sel_ == 4)) {
            con.audio().play(uri::sfx::cancel());
            say({mv + "を おぼえるのを\nあきらめる？"}, true, Step::GiveUpAsk);
        } else if (in.pressed(kA)) {
            con.audio().play(uri::sfx::confirm());
            MoveId& slot = c_->moves[static_cast<size_t>(sel_)];
            const std::string old(moveDef(slot).name);
            slot = move_;
            say({"1、2の… ポカン！", name + "は " + old + "の\nつかいかたを きれいに わすれた！",
                 "そして… " + name + "は あたらしく\n" + mv + "を おぼえた！"},
                false, Step::Forgot);
        }
        return;
    }
    box_.update(con);
    if (!box_.justClosed()) return;
    switch (step_) {
        case Step::Ask:
            if (box_.answerYes()) {
                step_ = Step::Choose;
                sel_ = 0;
            } else {
                say({mv + "を おぼえるのを\nあきらめる？"}, true, Step::GiveUpAsk);
            }
            break;
        case Step::GiveUpAsk:
            if (box_.answerYes()) say({name + "は " + mv + "を\nおぼえずに おわった。"}, false, Step::GaveUp);
            else say({"ほかの わざを わすれさせて\n" + mv + "を おぼえさせる？"}, true, Step::Ask);
            break;
        default: step_ = Step::Idle; break;
    }
}

void LearnPrompt::draw(Screen& s, uint32_t frame) const {
    if (step_ == Step::Idle) return;
    if (step_ == Step::Choose) {
        const int x = 8, y = 64, w = kScreenW - 16, h = 5 * 20 + 52;
        ui::window(s, x, y, w, h);
        s.text(x + 14, y + 10, "どの わざを わすれさせる？", ui::kText, ui::kTextShadow);
        for (int i = 0; i < 5; ++i) {
            const MoveId m = i < 4 ? c_->moves[static_cast<size_t>(i)] : move_;
            const MoveDef& d = moveDef(m);
            const int ry = y + 30 + i * 20 + (i == 4 ? 6 : 0);
            if (i == 4) s.hline(x + 10, ry - 5, w - 20, hex(0xD8C8B0));
            s.text(x + 26, ry, d.name, ui::kText, ui::kTextShadow);
            const int tw = Screen::textWidth(typeName(d.type)) + 10;
            s.roundRect(x + 128, ry - 2, tw, 12, typeColor(d.type), mix(typeColor(d.type), 0, 6));
            s.text(x + 133, ry, typeName(d.type), kWhite, kClear);
            const std::string pw = d.power > 0 ? std::to_string(d.power) : "ー";
            s.text(x + w - 14 - Screen::textWidth(pw), ry, pw, ui::kText, kClear);
            if (i == sel_) ui::cursor(s, x + 12, ry, frame);
        }
        s.text(x + 14, y + h - 18, "A:えらぶ  B:やめる", hex(0x8A7A68), kClear);
        return;
    }
    box_.draw(s, frame);
}

}  // namespace uri::rpg
