// しんか: 「おや？ ○○の ようすが…」→ シルエットが いったり きたり → ○○は △△に なった！
//   アニメの あいだ B を おしていると しんかを とめられる (つぎに レベルが あがったとき また きく)
#include <algorithm>
#include <cmath>

#include "../../core/console.h"
#include "battle.h"
#include "learn_prompt.h"
#include "scenes.h"
#include "ui.h"

namespace uri::rpg {

namespace {

constexpr int kAnimFrames = 300;   // シルエットが いれかわる じかん
constexpr int kFlashFrames = 40;   // さいごの まっしろ
constexpr int kScale = 3;
constexpr int kSpriteX = kScreenW / 2 - 16 * kScale;
constexpr int kSpriteY = 64;

const Sfx& jingle() {
    static const Sfx s = {
        {0, {0, 523.f, 0, 0.12f, 0.3f, Wave::Pulse50}},  {8, {0, 659.f, 0, 0.12f, 0.3f, Wave::Pulse50}},
        {8, {0, 784.f, 0, 0.12f, 0.3f, Wave::Pulse50}},  {8, {0, 1047.f, 0, 0.45f, 0.3f, Wave::Pulse50}},
        {0, {1, 392.f, 0, 0.12f, 0.15f, Wave::Pulse25}}, {8, {1, 523.f, 0, 0.12f, 0.15f, Wave::Pulse25}},
        {8, {1, 659.f, 0, 0.12f, 0.15f, Wave::Pulse25}}, {8, {1, 784.f, 0, 0.45f, 0.15f, Wave::Pulse25}},
    };
    return s;
}

class EvolveScene final : public Scene {
public:
    EvolveScene(const GameState& g, std::vector<int> who, FieldEvent ev) : g_(g), who_(std::move(who)), ev_(ev) {}

    void enter(Console& c) override {
        c.audio().stopMusic();
        begin(c);
    }

    void update(Console& c) override {
        ++t_;
        switch (phase_) {
            case Phase::Intro:
                box_.update(c);
                if (box_.justClosed()) {
                    phase_ = Phase::Anim;
                    anim_ = 0;
                }
                break;
            case Phase::Anim: updateAnim(c); break;
            case Phase::Flash:
                if (++anim_ >= kFlashFrames) {
                    phase_ = Phase::Result;
                    showNew_ = true;
                    c.audio().play(cry(cur().species));
                    c.audio().play(jingle());
                    box_.open(resultLines_, g_.name);
                }
                break;
            case Phase::Result:
                if (learn_.active()) {
                    learn_.update(c);
                    if (!learn_.active()) nextLearn(c);
                    break;
                }
                box_.update(c);
                if (box_.justClosed()) nextLearn(c);
                break;
            case Phase::Done: break;
        }
    }

    void draw(Console&, Screen& s) override {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0x283058), hex(0x7068A8));
        // まわる ひかりの つぶ
        for (int i = 0; i < 24; ++i) {
            const double a = i * 0.2618 + t_ * 0.02;
            const int r = 60 + (i % 3) * 14 + static_cast<int>(6 * std::sin(t_ * 0.05 + i));
            const int x = kScreenW / 2 + static_cast<int>(r * std::cos(a));
            const int y = kSpriteY + 48 + static_cast<int>(r * 0.7 * std::sin(a));
            if ((t_ / 6 + i) % 4) s.fillRect(x, y, 2, 2, hex(0xF8F0C0));
        }
        // あしもとの かげ
        for (int j = 0; j < 6; ++j) s.hline(kScreenW / 2 - 40 + j * 3, kSpriteY + 96 + j, 80 - j * 6, hex(0x403868));

        const Chibi& c = cur();
        if (phase_ == Phase::Anim) {
            drawChibi(s, showNew_ ? target_ : c.species, kSpriteX, kSpriteY, kScale, false, hex(0xF8F8FF));
        } else if (phase_ == Phase::Flash) {
            drawChibi(s, target_, kSpriteX, kSpriteY, kScale, false, hex(0xF8F8FF));
            const int t16 = std::clamp(16 - std::abs(anim_ - kFlashFrames / 2) * 16 / (kFlashFrames / 2), 0, 16);
            s.blendRect(0, 0, kScreenW, kScreenH, hex(0xFFFFFF), t16);
        } else {
            drawChibi(s, c.species, kSpriteX, kSpriteY, kScale, false, kClear, 1 << 20, c.kira);
        }
        if (learn_.active()) learn_.draw(s, t_);
        else box_.draw(s, t_);
    }

private:
    enum class Phase { Intro, Anim, Flash, Result, Done };

    Chibi& cur() { return g_.party[static_cast<size_t>(who_[idx_])]; }
    const Chibi& cur() const { return g_.party[static_cast<size_t>(who_[idx_])]; }

    void begin(Console& c) {
        phase_ = Phase::Intro;
        pending_.clear();
        showNew_ = false;
        target_ = cur().def().evolvesTo;
        c.audio().play(cry(cur().species));
        box_.open({"おや？ " + std::string(cur().name()) + "の\nようすが…！"}, g_.name);
    }

    void updateAnim(Console& c) {
        ++anim_;
        if (c.input().held(kB) && anim_ > 20) {
            // とめた
            showNew_ = false;
            phase_ = Phase::Result;
            box_.open({"あれ…？ " + std::string(cur().name()) + "の\nへんかが とまった！"}, g_.name);
            return;
        }
        // いれかわる はやさが だんだん あがる
        const int period = std::max(3, 36 - anim_ * 33 / kAnimFrames);
        if (anim_ % period == 0) {
            showNew_ = !showNew_;
            const float f = 300.f + anim_ * 3.f;
            c.audio().play(Sfx{{0, {1, f, f * 1.2f, 0.05f, 0.18f, Wave::Pulse25}}});
        }
        if (anim_ >= kAnimFrames) {
            Chibi& m = cur();
            const std::string before(m.name());
            evolve(m);
            g_.own(m);
            resultLines_ = {"おめでとう！ " + before + "は\n" + std::string(m.def().name) + "に しんかした！"};
            pending_.clear();
            for (const auto& l : m.def().learn)
                if (l.level == m.level) pending_.push_back(l.move);
            phase_ = Phase::Flash;
            anim_ = 0;
        }
    }

    // しんかした あとに おぼえる わざ (いっぱいなら どれを わすれるか きく)
    void nextLearn(Console& c) {
        while (!pending_.empty()) {
            const MoveId m = pending_.front();
            pending_.erase(pending_.begin());
            learn_.start(cur(), m, g_.name);
            if (learn_.active()) return;
        }
        next(c);
    }

    void next(Console& c) {
        if (idx_ + 1 < static_cast<int>(who_.size())) {
            ++idx_;
            begin(c);
            return;
        }
        phase_ = Phase::Done;
        c.goTo(makeField(g_, false, ev_), 2);
    }

    GameState g_;
    std::vector<int> who_;
    FieldEvent ev_;
    int idx_ = 0;
    Phase phase_ = Phase::Intro;
    int anim_ = 0;
    uint32_t t_ = 0;
    bool showNew_ = false;
    SpeciesId target_ = SpeciesId::None;
    Lines resultLines_;
    MessageBox box_;
    std::vector<MoveId> pending_;
    LearnPrompt learn_;
};

}  // namespace

std::unique_ptr<Scene> makeEvolve(const GameState& g, std::vector<int> who, FieldEvent ev) {
    return std::make_unique<EvolveScene>(g, std::move(who), ev);
}

}  // namespace uri::rpg
