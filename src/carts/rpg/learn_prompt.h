// わざを おぼえる ときの やりとり。
//   あいていれば そのまま おぼえる。4つ いっぱいなら「どれを わすれる？」を きいて えらばせる。
//   バトル と しんか の りょうほうで つかう。
#pragma once

#include <string>

#include "creatures.h"
#include "ui.h"

namespace uri {
class Console;
}

namespace uri::rpg {

class LearnPrompt {
public:
    // c が m を おぼえようとする。もう おぼえている ときは なにも しない (active() が false のまま)
    void start(Chibi& c, MoveId m, const std::string& playerName);
    bool active() const { return step_ != Step::Idle; }
    void update(Console& con);
    void draw(Screen& s, uint32_t frame) const;
    void place(int top, int height) { box_.place(top, height); }

private:
    enum class Step { Idle, Learned, Ask, Choose, GiveUpAsk, GaveUp, Forgot };
    void say(const Lines& l, bool ask, Step next);

    Chibi* c_ = nullptr;
    MoveId move_ = MoveId::None;
    std::string player_;
    Step step_ = Step::Idle;
    int sel_ = 0;
    MessageBox box_;
};

}  // namespace uri::rpg
