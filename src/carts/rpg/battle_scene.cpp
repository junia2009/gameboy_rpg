// バトル画面: エメラルド風の ターンせい バトル
#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>

#include "../../core/console.h"
#include "battle.h"
#include "learn_prompt.h"
#include "music.h"
#include "scenes.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

Sfx cry(SpeciesId s) {
    const int i = static_cast<int>(s);
    const float base = 380.f + static_cast<float>((i * 137) % 420);
    const Wave w = (i % 2) ? Wave::Pulse25 : Wave::Pulse12;
    return {
        {0, {1, base, base * 1.6f, 0.08f, 0.32f, w}},
        {6, {1, base * 1.3f, base * 0.9f, 0.10f, 0.30f, w}},
        {7, {1, base * 1.1f, base * 1.5f, 0.12f, 0.26f, w}},
    };
}

namespace {

namespace bsfx {
const Sfx& hit() {
    static const Sfx s = {{0, {2, 600.f, 0, 0.10f, 0.40f, Wave::Noise}}, {3, {0, 220.f, 110.f, 0.08f, 0.3f, Wave::Pulse12}}};
    return s;
}
const Sfx& superHit() {
    static const Sfx s = {{0, {2, 300.f, 0, 0.16f, 0.50f, Wave::Noise}}, {2, {0, 330.f, 90.f, 0.14f, 0.35f, Wave::Pulse12}}};
    return s;
}
const Sfx& weakHit() {
    static const Sfx s = {{0, {2, 1400.f, 0, 0.06f, 0.30f, Wave::Noise}}};
    return s;
}
const Sfx& faint() {
    static const Sfx s = {{0, {0, 600.f, 120.f, 0.40f, 0.30f, Wave::Pulse25}}};
    return s;
}
const Sfx& statDown() {
    static const Sfx s = {{0, {0, 900.f, 300.f, 0.20f, 0.25f, Wave::Pulse50}}};
    return s;
}
const Sfx& statUp() {
    static const Sfx s = {{0, {0, 300.f, 900.f, 0.20f, 0.25f, Wave::Pulse50}}};
    return s;
}
const Sfx& levelUp() {
    static const Sfx s = {
        {0, {0, 784.f, 0, 0.08f, 0.3f, Wave::Pulse50}}, {5, {0, 988.f, 0, 0.08f, 0.3f, Wave::Pulse50}},
        {5, {0, 1175.f, 0, 0.08f, 0.3f, Wave::Pulse50}}, {5, {0, 1568.f, 0, 0.30f, 0.3f, Wave::Pulse50}},
        {0, {1, 784.f, 0, 0.30f, 0.15f, Wave::Pulse25}},
    };
    return s;
}
const Sfx& toss() {
    static const Sfx s = {{0, {2, 3000.f, 0, 0.04f, 0.15f, Wave::Noise}}, {3, {0, 500.f, 1100.f, 0.14f, 0.18f, Wave::Pulse50}}};
    return s;
}
const Sfx& munch() {
    static const Sfx s = {{0, {0, 330.f, 260.f, 0.05f, 0.25f, Wave::Pulse25}}, {6, {0, 300.f, 240.f, 0.05f, 0.25f, Wave::Pulse25}}};
    return s;
}
const Sfx& friendJingle() {
    static const Sfx s = {
        {0, {0, 784.f, 0, 0.10f, 0.3f, Wave::Pulse50}}, {8, {0, 659.f, 0, 0.10f, 0.3f, Wave::Pulse50}},
        {8, {0, 784.f, 0, 0.10f, 0.3f, Wave::Pulse50}}, {8, {0, 1047.f, 0, 0.10f, 0.3f, Wave::Pulse50}},
        {8, {0, 1319.f, 0, 0.45f, 0.3f, Wave::Pulse50}}, {0, {1, 523.f, 0, 0.45f, 0.18f, Wave::Pulse25}},
    };
    return s;
}
const Sfx& heal() {
    static const Sfx s = {{0, {0, 523.f, 0, 0.06f, 0.25f, Wave::Pulse50}}, {5, {0, 784.f, 0, 0.06f, 0.25f, Wave::Pulse50}},
                          {5, {0, 1047.f, 0, 0.12f, 0.25f, Wave::Pulse50}}};
    return s;
}
const Sfx& run() {
    static const Sfx s = {{0, {2, 2000.f, 0, 0.05f, 0.2f, Wave::Noise}}, {4, {2, 2400.f, 0, 0.05f, 0.2f, Wave::Noise}},
                          {4, {2, 2800.f, 0, 0.05f, 0.2f, Wave::Noise}}};
    return s;
}
}  // namespace bsfx

constexpr int kMe = 0;
constexpr int kFoe = 1;

// 画面に うつっている ようす (じっさいの数値とは べつに アニメーションする)
struct Disp {
    bool visible = false;
    SpeciesId sp = SpeciesId::Koromochi;
    std::string name;
    int level = 1;
    int hp = 0, maxHp = 1;
    int exp = 0, expMin = 0, expMax = 1;
    int drop = 0;     // たおれて しずむ
    int flash = 0;    // こうげきを うけて ちかちか
    int appear = 0;   // でてくる アニメ (0..16)
};

struct Ev {
    enum Kind { Msg, Hp, Exp, Faint, Send, Flash, Wait, Call, End, Withdraw, Toss, Munch, Hearts, Learn } kind;
    int side = 0;
    int value = 0;
    std::string text;
    std::function<void()> fn;
};

enum class Phase { Intro, Events, Command, Moves, Bag, Switch, Done };

class BattleScene final : public Scene {
public:
    BattleScene(const GameState& g, BattleSetup s) : g_(g), setup_(std::move(s)) {}

    void enter(Console& c) override {
        c.audio().playMusic(setup_.trainer ? &music::trainerBattle() : &music::wildBattle());
        rng_ ^= g_.playFrames * 2654435761u + 1;
        foes_ = setup_.enemies;
        me_ = firstAlive();
        // あいては はじめから うつす (トレーナーなら トレーナーの すがた)
        if (!setup_.trainer) showFoe();
        phase_ = Phase::Intro;
        introT_ = 0;
    }

    void update(Console& c) override {
        ++t_;
        for (auto& d : disp_) {
            if (d.flash > 0) --d.flash;
            if (d.appear > 0 && d.appear < 16) ++d.appear;
        }
        switch (phase_) {
            case Phase::Intro: updateIntro(c); break;
            case Phase::Events: updateEvents(c); break;
            case Phase::Command: updateCommand(c); break;
            case Phase::Moves: updateMoves(c); break;
            case Phase::Bag: updateBag(c); break;
            case Phase::Switch: updateSwitch(c); break;
            case Phase::Done: break;
        }
    }

    void draw(Console&, Screen& s) override {
        drawField(s);
        drawMons(s);
        if (phase_ != Phase::Intro || introT_ > 30) {
            if (disp_[kFoe].visible && disp_[kFoe].drop < 40) drawFoeBox(s);
            if (disp_[kMe].visible && disp_[kMe].drop < 40) drawMeBox(s);
        }
        drawDango(s);
        const bool learning = phase_ == Phase::Events && !q_.empty() && q_.front().kind == Ev::Learn;
        if (!learning) drawBottom(s);
        if (phase_ == Phase::Switch) drawSwitch(s);
        if (learning) learn_.draw(s, static_cast<uint32_t>(t_));
    }

private:
    // ------------------------------------------------------------ 準備
    int firstAlive() const {
        for (size_t i = 0; i < g_.party.size(); ++i)
            if (!g_.party[i].fainted()) return static_cast<int>(i);
        return 0;
    }
    Chibi& me() { return g_.party[static_cast<size_t>(me_)]; }
    const Chibi& me() const { return g_.party[static_cast<size_t>(me_)]; }
    Chibi& foe() { return foes_[static_cast<size_t>(foe_)]; }
    uint32_t rand() {
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        return rng_;
    }

    void syncDisp(int side) {
        const Chibi& c = side == kMe ? me() : foe();
        Disp& d = disp_[side];
        d.sp = c.species;
        d.name = std::string(c.name());
        d.level = c.level;
        d.hp = c.hp;
        d.maxHp = c.maxHp();
        d.expMin = expForLevel(c.level);
        d.expMax = expForLevel(c.level + 1);
        d.exp = c.exp;
    }
    void showFoe() {
        g_.see(foes_[static_cast<size_t>(foe_)].species);
        syncDisp(kFoe);
        disp_[kFoe].visible = true;
        disp_[kFoe].drop = 0;
        disp_[kFoe].appear = 16;
    }

    std::string foeLabel() const {
        const std::string n(foes_[static_cast<size_t>(foe_)].name());
        return std::string("あいての ") + n;
    }
    std::string label(int side) const {
        if (side == kFoe) return foeLabel();
        return std::string(g_.party[static_cast<size_t>(me_)].name());
    }

    // ------------------------------------------------------------ イベント
    void msg(std::string text) { q_.push_back({Ev::Msg, 0, 0, std::move(text), nullptr}); }
    void call(std::function<void()> fn) { q_.push_back({Ev::Call, 0, 0, "", std::move(fn)}); }
    void push(Ev::Kind k, int side, int value = 0) { q_.push_back({k, side, value, "", nullptr}); }

    void updateIntro(Console& c) {
        ++introT_;
        if (introT_ == 1 && !setup_.trainer) c.audio().play(cry(foe().species));
        if (introT_ < 40) return;
        // あいさつ
        if (setup_.trainer) {
            msg(setup_.trainerName + "が\nうでくらべを もうしこんできた！");
            call([this] { trainerOut_ = true; });
            push(Ev::Wait, 0, 20);
            call([this] { showFoe(); disp_[kFoe].appear = 1; });
            push(Ev::Send, kFoe);
            msg(setup_.trainerName + "は\n" + std::string(foe().name()) + "を よびだした！");
        } else {
            msg("がさがさっ！\n" + std::string(foe().name()) + "が あらわれた！");
        }
        msg("たのんだよ、" + std::string(me().name()) + "！");
        call([this] { syncDisp(kMe); disp_[kMe].visible = true; disp_[kMe].appear = 1; });
        push(Ev::Send, kMe);
        startEvents(Phase::Command);
    }

    void startEvents(Phase next) {
        afterEvents_ = next;
        phase_ = Phase::Events;
        evStarted_ = false;
    }

    void updateEvents(Console& c) {
        if (q_.empty()) {
            phase_ = afterEvents_;
            text_.clear();
            if (phase_ == Phase::Command) {
                text_ = std::string(me().name()) + "は\nどうする？";
                shown_ = 999;
            }
            return;
        }
        Ev& e = q_.front();
        if (!evStarted_) {
            evStarted_ = true;
            evT_ = 0;
            switch (e.kind) {
                case Ev::Msg:
                    text_ = expandName(e.text, g_.name);
                    shown_ = 0;
                    break;
                case Ev::Send:
                    c.audio().play(cry(disp_[e.side].sp));
                    break;
                case Ev::Faint:
                    c.audio().play(bsfx::faint());
                    break;
                case Ev::Flash:
                    disp_[e.side].flash = 24;
                    break;
                case Ev::Call:
                    if (e.fn) e.fn();
                    break;
                case Ev::Toss:
                    c.audio().play(bsfx::toss());
                    dango_ = 1;
                    dangoBites_ = 0;
                    break;
                case Ev::Munch:
                    c.audio().play(bsfx::munch());
                    break;
                case Ev::Hearts:
                    c.audio().stopMusic();
                    c.audio().play(bsfx::friendJingle());
                    break;
                case Ev::End:
                    finish(c);
                    return;
                case Ev::Learn:
                    text_.clear();
                    learn_.place(200, kScreenH - 204);
                    learn_.start(g_.party[static_cast<size_t>(e.side)], static_cast<MoveId>(e.value), g_.name);
                    break;
                default: break;
            }
        }
        ++evT_;
        bool done = false;
        switch (e.kind) {
            case Ev::Msg: {
                const int len = codepointCount(text_);
                const bool fast = c.input().held(kA) || c.input().held(kB);
                if (shown_ < len) {
                    shown_ += fast ? 3 : 1;
                    if (shown_ >= len) {
                        shown_ = len;
                        msgHold_ = 0;
                    }
                } else {
                    ++msgHold_;
                    // A で すすむ。おさなくても しばらくしたら すすむ
                    if (c.input().pressed(kA) || c.input().pressed(kB) || msgHold_ > 70) done = true;
                }
                break;
            }
            case Ev::Hp: {
                Disp& d = disp_[e.side];
                const int step = std::max(1, d.maxHp / 40);
                if (d.hp > e.value) d.hp = std::max(e.value, d.hp - step);
                else if (d.hp < e.value) d.hp = std::min(e.value, d.hp + step);
                done = d.hp == e.value && evT_ > 6;
                break;
            }
            case Ev::Exp: {
                Disp& d = disp_[kMe];
                const int target = std::min(e.value, d.expMax);
                const int step = std::max(1, (d.expMax - d.expMin) / 48);
                d.exp = std::min(target, d.exp + step);
                done = d.exp >= target;
                break;
            }
            case Ev::Faint:
                disp_[e.side].drop = std::min(48, evT_ * 3);
                done = evT_ >= 20;
                if (done) disp_[e.side].visible = false;
                break;
            case Ev::Send:
                done = evT_ >= 24;
                break;
            case Ev::Flash:
                done = evT_ >= 24;
                break;
            case Ev::Wait:
                done = evT_ >= e.value;
                break;
            case Ev::Call:
                done = true;
                break;
            case Ev::Learn:
                learn_.update(c);
                done = !learn_.active();
                break;
            case Ev::Withdraw:
                // ひかりに なって もどる
                disp_[e.side].drop = std::min(48, evT_ * 4);
                done = evT_ >= 14;
                if (done) disp_[e.side].visible = false;
                break;
            case Ev::Toss:
                tossT_ = evT_;
                done = evT_ >= 26;
                if (done) dango_ = 2;
                break;
            case Ev::Munch:
                wiggle_ = (evT_ / 4) % 2 ? 2 : -2;
                done = evT_ >= 32;
                if (done) {
                    wiggle_ = 0;
                    ++dangoBites_;
                }
                break;
            case Ev::Hearts:
                heartsT_ = evT_;
                done = evT_ >= 60;
                if (done) heartsT_ = 0;
                break;
            case Ev::End:
                break;
        }
        if (done) {
            q_.pop_front();
            evStarted_ = false;
        }
    }

    // ------------------------------------------------------------ コマンド
    void updateCommand(Console& c) {
        Input& in = c.input();
        int col = cmd_ % 2, row = cmd_ / 2;
        if (in.pressed(kLeft) || in.pressed(kRight)) col ^= 1;
        if (in.pressed(kUp) || in.pressed(kDown)) row ^= 1;
        if (col + row * 2 != cmd_) {
            cmd_ = col + row * 2;
            c.audio().play(uri::sfx::cursor());
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        switch (cmd_) {
            case 0:
                phase_ = Phase::Moves;
                moveSel_ = std::min(moveSel_, me().moveCount() - 1);
                break;
            case 1:
                if (aliveCount() > 1) {
                    phase_ = Phase::Switch;
                    swSel_ = me_;
                } else {
                    msg("ほかに たたかえる\nちびがみが いない！");
                    startEvents(Phase::Command);
                }
                break;
            case 2:
                phase_ = Phase::Bag;
                break;
            case 3: tryRun(c); break;
        }
    }

    void updateMoves(Console& c) {
        Input& in = c.input();
        const int n = me().moveCount();
        int col = moveSel_ % 2, row = moveSel_ / 2;
        if (in.pressed(kLeft) || in.pressed(kRight)) col ^= 1;
        if (in.pressed(kUp) || in.pressed(kDown)) row ^= 1;
        const int next = col + row * 2;
        if (next != moveSel_ && next < n) {
            moveSel_ = next;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            phase_ = Phase::Command;
            return;
        }
        if (in.pressed(kA)) {
            c.audio().play(uri::sfx::confirm());
            doTurn(c, me().moves[static_cast<size_t>(moveSel_)]);
        }
    }

    // ------------------------------------------------------------ どうぐ
    void updateBag(Console& c) {
        Input& in = c.input();
        if (in.repeat(kUp) || in.repeat(kDown)) {
            bagSel_ = (bagSel_ + 1) % kItemCount;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            phase_ = Phase::Command;
            return;
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        useItem(static_cast<ItemId>(bagSel_));
    }

    void useItem(ItemId id) {
        const std::string name = itemDef(id).name;
        if (g_.item(id) <= 0) {
            msg(name + "を もっていない！");
            startEvents(Phase::Bag);
            return;
        }
        if (id == ItemId::Dango) {
            if (setup_.trainer) {
                msg("ひとの ちびがみには\nさしだせない！");
                startEvents(Phase::Bag);
                return;
            }
            if (static_cast<int>(g_.party.size()) >= kPartyMax && static_cast<int>(g_.box.size()) >= kBoxMax) {
                msg("てもちも おやしろも いっぱいで\nもう つれていけない！");
                startEvents(Phase::Bag);
                return;
            }
            --g_.item(id);
            offerDango();
            return;
        }
        // やくそう
        Chibi& m = me();
        if (m.hp >= m.maxHp()) {
            msg(std::string(m.name()) + "は\nげんき いっぱいだ！");
            startEvents(Phase::Bag);
            return;
        }
        --g_.item(id);
        m.hp = std::min(m.maxHp(), m.hp + kYakusouHeal);
        msg("{N}は やくそうを つかった！");
        call([this] { sfxQueue_ = &bsfx::heal(); });
        push(Ev::Hp, kMe, m.hp);
        msg(std::string(m.name()) + "の\nHPが かいふくした！");
        faintedThisTurn_ = false;
        act(kFoe, chooseFoeMove());
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    // おだんごを さしだす: よわっているほど なかまに なりやすい
    void offerDango() {
        Chibi& f = foe();
        const std::string n(f.name());
        const int mx = std::max(1, f.maxHp());
        int chance = 75 * (3 * mx - 2 * f.hp) / (3 * mx);           // まんたんで 25%、ぎりぎりで 75%
        chance += std::clamp((me().level - f.level) * 3, -15, 15);  // レベルの さ
        chance = std::clamp(chance, 5, 95);
        const bool ok = static_cast<int>(rand() % 100) < chance;
        const int bites = ok ? 3 : static_cast<int>(rand() % 3);

        msg("{N}は おだんごを\nさしだした！");
        push(Ev::Toss, kFoe);
        for (int i = 0; i < bites; ++i) push(Ev::Munch, kFoe);
        if (ok) {
            push(Ev::Hearts, kFoe);
            msg(n + "は うれしそうに\nすりよってきた！");
            msg("やったね！\n" + n + "が なかまに なった！");
            call([this] { dango_ = 0; });
            if (static_cast<int>(g_.party.size()) < kPartyMax) {
                g_.party.push_back(f);
            } else {
                g_.box.push_back(f);
                g_.box.back().heal();
                msg("てもちが いっぱい なので\n" + n + "は おやしろに おくられた！");
            }
            g_.own(f.species);
            over_ = true;
            result_ = Result::Caught;
            push(Ev::End, 0);
            startEvents(Phase::Done);
            return;
        }
        call([this] { dango_ = 0; });
        msg(bites == 0 ? n + "は ぷいっと\nそっぽを むいた！" : n + "は おだんごを たべると\nそっぽを むいた！");
        faintedThisTurn_ = false;
        act(kFoe, chooseFoeMove());
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    // ------------------------------------------------------------ いれかえ
    void updateSwitch(Console& c) {
        Input& in = c.input();
        const int n = static_cast<int>(g_.party.size());
        if (in.repeat(kUp)) { swSel_ = (swSel_ + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kDown)) { swSel_ = (swSel_ + 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            phase_ = Phase::Command;
            return;
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        const Chibi& pick = g_.party[static_cast<size_t>(swSel_)];
        if (swSel_ == me_) {
            msg(std::string(pick.name()) + "は\nもう でている！");
            startEvents(Phase::Switch);
            return;
        }
        if (pick.fainted()) {
            msg(std::string(pick.name()) + "は\nめを まわしている！");
            startEvents(Phase::Switch);
            return;
        }
        msg("もどって、" + std::string(me().name()) + "！");
        push(Ev::Withdraw, kMe);
        const int next = swSel_;
        const int hp = pick.hp;
        call([this, next, hp] {
            me_ = next;
            syncDisp(kMe);
            disp_[kMe].hp = hp;
            disp_[kMe].visible = true;
            disp_[kMe].drop = 0;
            disp_[kMe].appear = 1;
        });
        msg("たのんだよ、" + std::string(pick.name()) + "！");
        push(Ev::Send, kMe);
        atkStage_[kMe] = defStage_[kMe] = 0;
        me_ = next;  // けいさん上は すぐ いれかえる
        faintedThisTurn_ = false;
        act(kFoe, chooseFoeMove());
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    int aliveCount() const {
        int n = 0;
        for (const auto& p : g_.party)
            if (!p.fainted()) ++n;
        return n;
    }

    void tryRun(Console& c) {
        if (setup_.trainer) {
            msg("うでくらべの さいちゅうに\nにげだすなんて できない！");
            startEvents(Phase::Command);
            return;
        }
        ++runTries_;
        const bool ok = me().spd() >= foe().spd() || static_cast<int>(rand() % 100) < 40 + runTries_ * 20;
        if (ok) {
            c.audio().play(bsfx::run());
            msg("そっと その ばを はなれた。");
            result_ = Result::Ran;
            push(Ev::End, 0);
            startEvents(Phase::Done);
        } else {
            msg("まわりこまれて しまった！");
            act(kFoe, chooseFoeMove());
            startEvents(Phase::Command);
        }
    }

    // ------------------------------------------------------------ たたかう
    MoveId chooseFoeMove() {
        const Chibi& f = foe();
        const int n = std::max(1, f.moveCount());
        if (setup_.trainer && rand() % 100 < 60) {
            // こうかの たかい わざを えらぶ
            int best = 0, bestScore = -1;
            for (int i = 0; i < n; ++i) {
                const MoveDef& m = moveDef(f.moves[static_cast<size_t>(i)]);
                int score = m.power * effectiveness(m.type, me().def().type) / 100;
                if (m.power == 0) score = 10;
                if (score > bestScore) { bestScore = score; best = i; }
            }
            return f.moves[static_cast<size_t>(best)];
        }
        return f.moves[rand() % static_cast<uint32_t>(n)];
    }

    void doTurn(Console&, MoveId myMove) {
        const MoveId foeMove = chooseFoeMove();
        const bool meFirst = me().spd() > foe().spd() || (me().spd() == foe().spd() && (rand() & 1));
        faintedThisTurn_ = false;
        if (meFirst) {
            act(kMe, myMove);
            if (!over_ && !faintedThisTurn_) act(kFoe, foeMove);
        } else {
            act(kFoe, foeMove);
            if (!over_ && !faintedThisTurn_) act(kMe, myMove);
        }
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    static int stageMul100(int s) { return s >= 0 ? 100 * (2 + s) / 2 : 100 * 2 / (2 - s); }

    // side が わざを つかう (けっかを すぐに けいさんし、見せかたを イベントに つむ)
    void act(int side, MoveId mid) {
        if (over_) return;
        Chibi& a = side == kMe ? me() : foe();
        Chibi& d = side == kMe ? foe() : me();
        const int other = 1 - side;
        if (a.fainted()) return;
        const MoveDef& m = moveDef(mid);
        msg(label(side) + "の\n" + std::string(m.name) + "！");

        if (static_cast<int>(rand() % 100) >= m.accuracy) {
            msg("でも あたらなかった！");
            return;
        }
        switch (m.effect) {
            case MoveEffect::LowerAtk:
            case MoveEffect::LowerDef: {
                int& st = (m.effect == MoveEffect::LowerAtk) ? atkStage_[other] : defStage_[other];
                const char* what = (m.effect == MoveEffect::LowerAtk) ? "こうげき" : "ぼうぎょ";
                if (st <= -6) {
                    msg(label(other) + "の " + what + "は\nもう さがらない！");
                } else {
                    --st;
                    call([this] { sfxQueue_ = &bsfx::statDown(); });
                    msg(label(other) + "の\n" + what + "が さがった！");
                }
                return;
            }
            case MoveEffect::RaiseDef: {
                if (defStage_[side] >= 6) {
                    msg(label(side) + "の ぼうぎょは\nもう あがらない！");
                } else {
                    ++defStage_[side];
                    call([this] { sfxQueue_ = &bsfx::statUp(); });
                    msg(label(side) + "の\nぼうぎょが あがった！");
                }
                return;
            }
            case MoveEffect::Damage: break;
        }

        // ダメージ
        const int A = a.atk() * stageMul100(atkStage_[side]) / 100;
        const int D = std::max(1, d.defense() * stageMul100(defStage_[other]) / 100);
        int dmg = ((2 * a.level / 5 + 2) * m.power * A / D) / 50 + 2;
        if (m.type == a.def().type) dmg = dmg * 3 / 2;
        const int eff = effectiveness(m.type, d.def().type);
        dmg = dmg * eff / 100;
        const bool crit = rand() % 16 == 0;
        if (crit) dmg = dmg * 3 / 2;
        dmg = dmg * (85 + static_cast<int>(rand() % 16)) / 100;
        dmg = std::max(1, dmg);
        d.hp = std::max(0, d.hp - dmg);

        const Sfx* hit = eff > 100 ? &bsfx::superHit() : eff < 100 ? &bsfx::weakHit() : &bsfx::hit();
        call([this, hit] { sfxQueue_ = hit; });
        push(Ev::Flash, other);
        push(Ev::Hp, other, d.hp);
        if (crit) msg("いいところに はいった！");
        if (eff > 100) msg("とても よく きいている！");
        else if (eff < 100) msg("あまり きいていない…");

        if (d.fainted()) {
            faintedThisTurn_ = true;
            push(Ev::Faint, other);
            msg(label(other) + "は\nめを まわした！");
            if (other == kFoe) onFoeFainted();
            else onMeFainted();
        }
    }

    void onFoeFainted() {
        // けいけんち: たたかった こは ぜんぶ、ほかの げんきな なかまは はんぶん
        int gain = foe().def().baseExp * foe().level / 5;
        if (setup_.trainer) gain = gain * 3 / 2;
        gain = std::max(1, gain);
        msg(std::string(me().name()) + "は " + std::to_string(gain) + " けいけんちを\nもらった！");
        giveExp(me_, gain, true);
        const int share = std::max(1, gain / 2);
        bool told = false;
        for (int i = 0; i < static_cast<int>(g_.party.size()); ++i) {
            const Chibi& o = g_.party[static_cast<size_t>(i)];
            if (i == me_ || o.fainted() || o.level >= kMaxLevel) continue;
            if (!told) {
                msg("なかまの ちびがみも\n" + std::to_string(share) + " けいけんちを もらった！");
                told = true;
            }
            giveExp(i, share, false);
        }

        // つぎの あいて
        for (size_t i = static_cast<size_t>(foe_) + 1; i < foes_.size(); ++i) {
            if (foes_[i].fainted()) continue;
            const int next = static_cast<int>(i);
            call([this, next] {
                foe_ = next;
                showFoe();
                disp_[kFoe].appear = 1;
            });
            push(Ev::Send, kFoe);
            msg(setup_.trainerName + "は\n" + std::string(foes_[i].name()) + "を よびだした！");
            atkStage_[kFoe] = defStage_[kFoe] = 0;
            foe_ = next;  // けいさん上は すぐ いれかえる
            return;
        }
        // かった
        over_ = true;
        result_ = Result::Won;
        call([this] { musicQueue_ = &music::victory(); });
        if (setup_.trainer) {
            call([this] { trainerOut_ = false; trainerBack_ = true; });
            msg(setup_.trainerName + "との\nうでくらべに かった！");
            if (!setup_.loseLine.empty()) msg(setup_.loseLine);
            if (setup_.reward > 0) {
                g_.money = std::min(kMoneyMax, g_.money + setup_.reward);
                msg("{N}は おれいに\n" + std::to_string(setup_.reward) + "もん もらった！");
            }
            if (!setup_.prizeLine.empty()) {
                call([this] { sfxQueue_ = &bsfx::levelUp(); });
                msg(setup_.prizeLine);
            }
            if (setup_.trainerId >= 0) g_.beaten |= 1u << setup_.trainerId;
        }
        push(Ev::End, 0);
    }

    // idx の なかまに けいけんち。active = いま たたかっている こ (ゲージを うごかす)
    void giveExp(int idx, int gain, bool active) {
        Chibi& m = g_.party[static_cast<size_t>(idx)];
        int exp = m.exp + gain;
        while (m.level < kMaxLevel && exp >= expForLevel(m.level + 1)) {
            if (active) push(Ev::Exp, kMe, expForLevel(m.level + 1));
            const int oldMax = m.maxHp();
            ++m.level;
            m.hp += m.maxHp() - oldMax;
            const int lv = m.level;
            const int hp = m.hp;
            if (active) {
                call([this, lv, hp] {
                    Disp& d = disp_[kMe];
                    d.level = lv;
                    d.maxHp = me().maxHp();
                    d.hp = hp;
                    d.expMin = expForLevel(lv);
                    d.expMax = expForLevel(lv + 1);
                    d.exp = d.expMin;
                    sfxQueue_ = &bsfx::levelUp();
                });
            } else {
                call([this] { sfxQueue_ = &bsfx::levelUp(); });
            }
            msg(std::string(m.name()) + "は\nレベル " + std::to_string(lv) + "に あがった！");
            for (const auto& l : m.def().learn) {
                if (l.level != lv) continue;
                push(Ev::Learn, idx, static_cast<int>(l.move));  // おぼえるか どうかは その ときに きく
            }
            if (std::find(leveled_.begin(), leveled_.end(), idx) == leveled_.end()) leveled_.push_back(idx);
        }
        m.exp = exp;
        if (active) push(Ev::Exp, kMe, exp);
    }

    void onMeFainted() {
        for (size_t i = 0; i < g_.party.size(); ++i) {
            if (g_.party[i].fainted()) continue;
            const int next = static_cast<int>(i);
            const int hp = g_.party[i].hp;
            call([this, next, hp] {
                me_ = next;
                syncDisp(kMe);
                disp_[kMe].hp = hp;
                disp_[kMe].visible = true;
                disp_[kMe].drop = 0;
                disp_[kMe].appear = 1;
            });
            msg("たのんだよ、" + std::string(g_.party[i].name()) + "！");
            push(Ev::Send, kMe);
            atkStage_[kMe] = defStage_[kMe] = 0;
            me_ = next;
            return;
        }
        over_ = true;
        result_ = Result::Lost;
        if (setup_.rival) {
            call([this] { trainerOut_ = false; trainerBack_ = true; });
            msg(setup_.trainerName + "との\nうでくらべに まけた…");
        } else {
            msg("{N}の ちびがみは\nみんな めを まわしてしまった！");
            msg("{N}は あわてて\nやしろへ かけもどった…");
        }
        push(Ev::End, 0);
    }

    // ------------------------------------------------------------ おわり
    enum class Result { None, Won, Lost, Ran, Caught };

    void finish(Console& c) {
        phase_ = Phase::Done;
        GameState g = g_;
        FieldEvent ev = FieldEvent::None;
        if (setup_.rival) {
            ev = result_ == Result::Won ? FieldEvent::RivalWon : FieldEvent::RivalLost;
        } else if (result_ == Result::Lost) {
            g.healParty();
            g.map = kRecoverMap;
            g.x = kRecoverX;
            g.y = kRecoverY;
            g.dir = Dir::Up;
            ev = FieldEvent::Blackout;
        }
        // レベルが あがって しんかできる ちびがみ (まけて やしろに もどる ときは しない)
        std::vector<int> evo;
        if (ev != FieldEvent::Blackout)
            for (int i : leveled_)
                if (i >= 0 && i < static_cast<int>(g.party.size()) && canEvolve(g.party[static_cast<size_t>(i)]))
                    evo.push_back(i);
        if (!evo.empty()) c.goTo(makeEvolve(g, evo, ev), 2);
        else c.goTo(makeField(g, false, ev), 2);
    }

    // ------------------------------------------------------------ 描画
    void drawField(Screen& s) const {
        s.gradientV(0, 0, kScreenW, 70, hex(0x90C8F8), hex(0xD8F0FF));
        // とおくの もり
        for (int x = 0; x < kScreenW; ++x) {
            const int h = 70 - static_cast<int>(8 + 5 * std::sin(x * 0.11) + 3 * std::sin(x * 0.31));
            s.vline(x, h, 74 - h, hex(0x5A9A68));
        }
        s.gradientV(0, 74, kScreenW, 124, hex(0xA8D880), hex(0x88C060));
        for (int y = 80; y < 196; y += 9)
            for (int x = ((y / 9) % 2) * 9; x < kScreenW; x += 18) s.hline(x, y, 4, hex(0x78B050));
        ellipse(s, 176, 104, 56, 12, hex(0x78B058), hex(0x5A9440));
        ellipse(s, 66, 186, 66, 14, hex(0x78B058), hex(0x5A9440));
    }

    static void ellipse(Screen& s, int cx, int cy, int rx, int ry, Color fill, Color edge) {
        for (int y = -ry; y <= ry; ++y) {
            const float f = 1.f - static_cast<float>(y * y) / static_cast<float>(ry * ry);
            const int w = static_cast<int>(rx * std::sqrt(std::max(0.f, f)));
            s.hline(cx - w, cy + y, w * 2 + 1, y < ry - 2 ? fill : edge);
        }
    }

    void drawMons(Screen& s) const {
        const int slide = phase_ == Phase::Intro ? std::max(0, 40 - introT_) * 5 : 0;
        // あいて (トレーナーは ちびがみを だす前と しょうぶの あと に うつる)
        if (setup_.trainer && !disp_[kFoe].visible && (!trainerOut_ || trainerBack_))
            drawPersonBig(s, setup_.trainerLook, 152 + slide, 30, 3, false);
        // なかまに なるときは ぴょんぴょん はねる
        const int hop = heartsT_ > 0 ? -static_cast<int>(6 * std::fabs(std::sin(heartsT_ * 0.2f))) : 0;
        drawMon(s, disp_[kFoe], 144 + slide + wiggle_, 44 + hop, false);
        // みかた (ちびがみを だす前は しゅじんこうの うしろすがた)
        if (!disp_[kMe].visible && disp_[kMe].drop == 0) drawPersonBig(s, Look::Hero, 30 - slide, 120, 3, true);
        drawMon(s, disp_[kMe], 34, 124, true);
    }

    void drawMon(Screen& s, const Disp& d, int x, int y, bool back) const {
        if (!d.visible) return;
        if (d.flash > 0 && (d.flash / 3) % 2 == 0) return;
        const int bob = (phase_ == Phase::Command || phase_ == Phase::Moves) && back ? ((t_ / 16) % 2) : 0;
        if (d.appear > 0 && d.appear < 16) {
            // ひかって でてくる
            const int sc = d.appear / 8 + 1;
            const int size = 32 * sc;
            if (back) drawChibiBack(s, d.sp, x + 32 - size / 2, y + 64 - size, sc, hex(0xFFFFFF));
            else drawChibi(s, d.sp, x + 32 - size / 2, y + 64 - size, sc, false, hex(0xFFFFFF));
            return;
        }
        // たおれるときは 下に しずみながら 台の線で きえる
        // みかたは うしろすがた (あいてを みている)、あいては こちらを むく
        if (back) drawChibiBack(s, d.sp, x, y + d.drop + bob, 2, kClear, y + 64);
        else drawChibi(s, d.sp, x, y + d.drop + bob, 2, false, kClear, y + 64);
    }

    // みたらし… ではなく さんしょく だんご
    // さんしょく だんご (ドット 1つ = 2x2)
    static void dangoSprite(Screen& s, int x, int y, int balls) {
        static const char* ball[] = {".111.", "12221", "13222", "12222", ".122."};
        s.fillRect(x, y + 4, 36, 2, hex(0x8A5A30));  // くし
        const Color cols[3] = {hex(0x78C060), hex(0xFFF8F0), hex(0xF8A0B8)};
        for (int i = 0; i < balls; ++i) {
            const int bx = x + 4 + i * 10;
            for (int j = 0; j < 5; ++j)
                for (int k = 0; k < 5; ++k) {
                    const char ch = ball[j][k];
                    if (ch == '.') continue;
                    const Color c = ch == '1' ? mix(cols[i], 0, 12) : ch == '3' ? hex(0xFFFFFF) : cols[i];
                    s.fillRect(bx + k * 2, y + j * 2, 2, 2, c);
                }
        }
    }

    void drawDango(Screen& s) const {
        if (dango_ == 0) return;
        int x = 176, y = 100;
        if (dango_ == 1) {
            // てまえから ふわっと なげる
            const float t = std::min(1.f, tossT_ / 26.f);
            x = static_cast<int>(60 + (176 - 60) * t);
            y = static_cast<int>(150 + (100 - 150) * t - 60 * std::sin(t * 3.14159f));
        }
        dangoSprite(s, x - 18, y - 5, std::max(0, 3 - dangoBites_));
        if (heartsT_ > 0) {
            for (int i = 0; i < 3; ++i) {
                const int hy = 70 - heartsT_ / 2 - i * 10;
                const int hx = 160 + i * 16 + ((heartsT_ / 6 + i) % 2) * 2;
                heart(s, hx, hy);
            }
        }
    }

    static void heart(Screen& s, int x, int y) {
        static const char* h[] = {".11.11.", "1221221", "1222221", ".12221.", "..121..", "...1..."};
        for (int j = 0; j < 6; ++j)
            for (int i = 0; i < 7; ++i) {
                const char ch = h[j][i];
                if (ch == '.') continue;
                s.fillRect(x + i * 2, y + j * 2, 2, 2, ch == '1' ? hex(0xC83858) : hex(0xF87898));
            }
    }

    void drawBag(Screen& s, int y, int h) const {
        ui::window(s, 4, y, kScreenW - 8, h);
        for (int i = 0; i < kItemCount; ++i) {
            const auto id = static_cast<ItemId>(i);
            const int cy = y + 12 + i * 16;
            s.text(24, cy, itemDef(id).name, ui::kText, ui::kTextShadow);
            const std::string n = "x" + std::to_string(g_.item(id));
            s.text(120 - Screen::textWidth(n), cy, n, ui::kText, ui::kTextShadow);
        }
        ui::cursor(s, 12, y + 12 + bagSel_ * 16, static_cast<uint32_t>(t_));
        s.text(140, y + 12, "A:つかう", hex(0x808088), kClear);
        s.text(140, y + 28, "B:もどる", hex(0x808088), kClear);
        s.hline(12, y + 44, kScreenW - 24, hex(0xD8C8B0));
        s.text(16, y + 50, itemDef(static_cast<ItemId>(bagSel_)).desc, ui::kText, kClear, 14);
    }

    void drawSwitch(Screen& s) const {
        const int n = static_cast<int>(g_.party.size());
        const int x = 8, y = 8, w = kScreenW - 16, h = n * 26 + 30;
        ui::window(s, x, y, w, h);
        s.text(x + 12, y + 8, "だれと いれかえる？", ui::kText, ui::kTextShadow);
        for (int i = 0; i < n; ++i) {
            const Chibi& m = g_.party[static_cast<size_t>(i)];
            const int cy = y + 26 + i * 26;
            if (i == swSel_) s.fillRect(x + 6, cy - 2, w - 12, 24, hex(0xFFF0C8));
            drawChibi(s, m.species, x + 20, cy - 10, 1);
            const Color tc = m.fainted() ? hex(0xA0A0A8) : ui::kText;
            s.text(x + 56, cy + 2, m.name(), tc, kClear);
            s.text(x + 120, cy + 2, "Lv" + std::to_string(m.level), tc, kClear);
            const std::string hp = m.fainted() ? "めを まわしている" : std::to_string(m.hp) + "/" + std::to_string(m.maxHp());
            s.text(x + w - 12 - Screen::textWidth(hp), cy + 12, hp, tc, kClear);
            if (i == me_) s.text(x + 120, cy + 12, "でている", hex(0x4878C8), kClear);
        }
        ui::cursor(s, x + 10, y + 28 + swSel_ * 26, static_cast<uint32_t>(t_));
    }

    void drawHpBar(Screen& s, int x, int y, int w, int hp, int maxHp) const {
        s.roundRect(x, y, w + 26, 7, hex(0x404048), hex(0x404048));
        s.text(x + 2, y - 1, "HP", hex(0xF8C048), kClear);
        const int bx = x + 18, bw = w + 6;
        s.fillRect(bx, y + 1, bw, 5, hex(0x303038));
        const int fill = maxHp > 0 ? bw * hp / maxHp : 0;
        Color c = hex(0x58D068);
        if (hp * 5 <= maxHp) c = hex(0xF05048);
        else if (hp * 2 <= maxHp) c = hex(0xF8C030);
        s.fillRect(bx, y + 1, fill, 5, c);
        s.hline(bx, y + 1, fill, mix(c, 0x7FFF, 6));
    }

    void drawFoeBox(Screen& s) const {
        const Disp& d = disp_[kFoe];
        const int x = 8, y = 12, w = 120, h = 36;
        s.roundRect(x, y, w, h, hex(0xF8F4E8), hex(0x404048));
        s.fillRect(x + 2, y + h - 3, w - 4, 2, hex(0xC8C0A8));
        s.text(x + 8, y + 6, d.name, ui::kText, ui::kTextShadow);
        s.text(x + w - 40, y + 6, "Lv" + std::to_string(d.level), ui::kText, ui::kTextShadow);
        drawHpBar(s, x + 14, y + 22, 72, d.hp, d.maxHp);
        // もう なかまに した ことが ある ちびがみ: おだんごの しるし
        {
            if (g_.hasCaught(foes_[static_cast<size_t>(foe_)].species)) {
                const int dx = x + w - 36, dy = y - 5;
                s.fillRect(dx - 2, dy + 4, 32, 2, hex(0x8A5A38));  // くし
                s.roundRect(dx + 2, dy, 9, 9, hex(0xF0A0B0), hex(0x704830));
                s.roundRect(dx + 10, dy, 9, 9, hex(0xF8F0D0), hex(0x704830));
                s.roundRect(dx + 18, dy, 9, 9, hex(0x90D070), hex(0x704830));
            }
        }
    }

    void drawMeBox(Screen& s) const {
        const Disp& d = disp_[kMe];
        const int x = 112, y = 132, w = 122, h = 56;
        s.roundRect(x, y, w, h, hex(0xF8F4E8), hex(0x404048));
        s.text(x + 8, y + 6, d.name, ui::kText, ui::kTextShadow);
        s.text(x + w - 40, y + 6, "Lv" + std::to_string(d.level), ui::kText, ui::kTextShadow);
        drawHpBar(s, x + 14, y + 20, 74, d.hp, d.maxHp);
        const std::string hpText = std::to_string(d.hp) + "/" + std::to_string(d.maxHp);
        s.text(x + w - 10 - Screen::textWidth(hpText), y + 31, hpText, ui::kText, ui::kTextShadow);
        // けいけんち
        const int ex = x + 8, ey = y + 47, ew = w - 16;
        s.fillRect(ex, ey, ew, 4, hex(0x404048));
        const int span = std::max(1, d.expMax - d.expMin);
        const int fill = std::clamp((d.exp - d.expMin) * (ew - 2) / span, 0, ew - 2);
        s.fillRect(ex + 1, ey + 1, fill, 2, hex(0x48A8F8));
    }

    void drawBottom(Screen& s) const {
        const int y = 200, h = kScreenH - y - 4;
        if (phase_ == Phase::Moves) {
            drawMoveMenu(s, y, h);
            return;
        }
        if (phase_ == Phase::Bag) {
            drawBag(s, y, h);
            return;
        }
        ui::window(s, 4, y, kScreenW - 8, h);
        if (phase_ == Phase::Command) {
            s.text(16, y + 16, std::string(me().name()) + "は\nどうする？", ui::kText, ui::kTextShadow, 18);
            const int bx = 124, bw = kScreenW - 4 - bx;
            ui::window(s, bx, y, bw, h);
            const char* items[] = {"わざ", "なかま", "どうぐ", "にげる"};
            for (int i = 0; i < 4; ++i) {
                const int cx = bx + 20 + (i % 2) * 52;
                const int cy = y + 20 + (i / 2) * 28;
                s.text(cx, cy, items[i], ui::kText, ui::kTextShadow);
            }
            ui::cursor(s, bx + 10 + (cmd_ % 2) * 52, y + 20 + (cmd_ / 2) * 28, static_cast<uint32_t>(t_));
            return;
        }
        if (!text_.empty()) {
            s.text(16, y + 16, firstCodepoints(text_, shown_), ui::kText, ui::kTextShadow, 18);
        }
    }

    void drawMoveMenu(Screen& s, int y, int h) const {
        const Chibi& m = me();
        const int lw = 152;
        ui::window(s, 4, y, lw, h);
        for (int i = 0; i < 4; ++i) {
            const int cx = 22 + (i % 2) * 70;
            const int cy = y + 20 + (i / 2) * 28;
            const MoveId id = m.moves[static_cast<size_t>(i)];
            s.text(cx, cy, id == MoveId::None ? "ー" : std::string(moveDef(id).name), ui::kText, ui::kTextShadow);
        }
        ui::cursor(s, 12 + (moveSel_ % 2) * 70, y + 20 + (moveSel_ / 2) * 28, static_cast<uint32_t>(t_));
        const int rx = 4 + lw;
        ui::window(s, rx, y, kScreenW - 4 - rx, h);
        const MoveDef& md = moveDef(m.moves[static_cast<size_t>(moveSel_)]);
        s.text(rx + 12, y + 14, "タイプ", ui::kText, ui::kTextShadow);
        s.roundRect(rx + 12, y + 30, 54, 14, typeColor(md.type), mix(typeColor(md.type), 0, 6));
        s.text(rx + 39 - Screen::textWidth(typeName(md.type)) / 2, y + 33, typeName(md.type), kWhite, kClear);
        s.text(rx + 12, y + 52, "いりょく", ui::kText, ui::kTextShadow);
        s.text(rx + 46, y + 64, md.power > 0 ? std::to_string(md.power) : "ー", ui::kText, ui::kTextShadow);
    }

    // ------------------------------------------------------------ メンバー
    GameState g_;
    BattleSetup setup_;
    std::vector<Chibi> foes_;
    int me_ = 0, foe_ = 0;
    Disp disp_[2];
    int atkStage_[2] = {0, 0}, defStage_[2] = {0, 0};
    std::deque<Ev> q_;
    Phase phase_ = Phase::Intro;
    Phase afterEvents_ = Phase::Command;
    std::vector<int> leveled_;
    LearnPrompt learn_;  // この バトルで レベルが あがった なかま (party の ばんごう)
    bool evStarted_ = false;
    int evT_ = 0;
    int t_ = 0, introT_ = 0;
    std::string text_;
    int shown_ = 0, msgHold_ = 0;
    int cmd_ = 0, moveSel_ = 0, runTries_ = 0, bagSel_ = 0, swSel_ = 0;
    int dango_ = 0, dangoBites_ = 0, tossT_ = 0, wiggle_ = 0, heartsT_ = 0;  // おだんごの アニメ
    bool over_ = false;
    bool faintedThisTurn_ = false;
    bool trainerOut_ = false, trainerBack_ = false;
    Result result_ = Result::None;
    uint32_t rng_ = 0x9E3779B9u;
    const Sfx* sfxQueue_ = nullptr;
    const Song* musicQueue_ = nullptr;

public:
    // 効果音は イベントの中から すぐ鳴らせないので、ここで まとめて鳴らす
    void flushSfx(Console& c) {
        if (sfxQueue_) {
            c.audio().play(*sfxQueue_);
            sfxQueue_ = nullptr;
        }
        if (musicQueue_) {
            c.audio().playMusic(musicQueue_);
            musicQueue_ = nullptr;
        }
    }
};

class BattleSceneWrapper final : public Scene {
public:
    BattleSceneWrapper(const GameState& g, BattleSetup s) : inner_(g, std::move(s)) {}
    void enter(Console& c) override { inner_.enter(c); }
    void update(Console& c) override {
        inner_.update(c);
        inner_.flushSfx(c);
    }
    void draw(Console& c, Screen& s) override { inner_.draw(c, s); }

private:
    BattleScene inner_;
};

}  // namespace

std::unique_ptr<Scene> makeBattle(const GameState& g, BattleSetup setup) {
    return std::make_unique<BattleSceneWrapper>(g, std::move(setup));
}

}  // namespace uri::rpg
