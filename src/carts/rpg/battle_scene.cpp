// バトル画面: ターンせい バトル
#include <algorithm>
#include <cmath>
#include <deque>
#include <functional>

#include "../../core/console.h"
#include "battle.h"
#include "bond.h"
#include "learn_prompt.h"
#include "music.h"
#include "scenes.h"
#include "shade.h"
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
const Sfx& sparkle() {
    static const Sfx s = {
        {0, {0, 2093.f, 0, 0.07f, 0.25f, Wave::Pulse25}}, {4, {0, 2637.f, 0, 0.07f, 0.25f, Wave::Pulse25}},
        {4, {0, 3136.f, 0, 0.07f, 0.25f, Wave::Pulse25}}, {4, {0, 4186.f, 0, 0.30f, 0.25f, Wave::Pulse25}},
        {10, {1, 3136.f, 0, 0.30f, 0.15f, Wave::Pulse25}},
    };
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
    Status status = Status::None;
    bool kira = false;
    int age = 0;      // でてきてからの じかん (きらめきの えんしゅつ)
};

struct Ev {
    enum Kind { Msg, Hp, Exp, Faint, Send, Flash, Wait, Call, End, Withdraw, Toss, Munch, Hearts, Learn, Anim } kind;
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
        c.audio().playMusic(&battleSong(setup_.kind));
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
        if (shake_ > 0) --shake_;
        for (auto& d : disp_) {
            if (d.flash > 0) --d.flash;
            if (d.visible) ++d.age;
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
        if (anim_.on) drawMoveFx(s);
        if (shake_ > 0) shakeArea(s);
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
        d.status = c.status;
        if (d.kira != c.kira) d.age = 0;
        d.kira = c.kira;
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
        if (introT_ == 24 && !setup_.trainer && foe().kira) c.audio().play(bsfx::sparkle());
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
            msg((foe().kira ? "きらきらっ！\nきらめく " : "がさがさっ！\n") + std::string(foe().name()) + "が あらわれた！");
            if (foe().kira) msg("いろが ちがう！\nとても めずらしい ちびがみだ！");
        }
        msg("たのんだよ、" + std::string(me().name()) + "！");
        if (hearts(me()) >= kHeartMax) msg(std::string(me().name()) + "は きみの ために\nやるき まんまんだ！");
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
                    shake_ = e.value >= 2 ? 18 : e.value == 1 ? 10 : 0;
                    shakeBig_ = e.value >= 2;
                    break;
                case Ev::Anim:
                    anim_.on = true;
                    anim_.side = e.side;
                    anim_.type = static_cast<Type>(e.value & 0xFF);
                    anim_.power = (e.value >> 8) & 0xFF;
                    anim_.kind = (e.value >> 16) & 0xFF;
                    anim_.t = 0;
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
        // はやい えんしゅつ: 2ばいで すすむ
        const bool quick = g_.opt.battle == 1;
        if (quick && (e.kind == Ev::Hp || e.kind == Ev::Faint || e.kind == Ev::Send || e.kind == Ev::Flash || e.kind == Ev::Anim || e.kind == Ev::Wait ||
                      e.kind == Ev::Withdraw))
            ++evT_;
        bool done = false;
        switch (e.kind) {
            case Ev::Msg: {
                const int len = codepointCount(text_);
                const bool fast = c.input().held(kA) || c.input().held(kB);
                if (shown_ < len) {
                    shown_ += g_.opt.text == 2 ? len : fast || quick ? 3 : g_.opt.text == 0 && evT_ % 2 ? 0 : 1;
                    if (shown_ >= len) {
                        shown_ = len;
                        msgHold_ = 0;
                    }
                } else {
                    ++msgHold_;
                    // A で すすむ。おさなくても しばらくしたら すすむ
                    if (c.input().pressed(kA) || c.input().pressed(kB) || msgHold_ > (quick ? 28 : 70)) done = true;
                }
                break;
            }
            case Ev::Hp: {
                Disp& d = disp_[e.side];
                const int step = std::max(1, d.maxHp / (quick ? 16 : 40));
                if (d.hp > e.value) d.hp = std::max(e.value, d.hp - step);
                else if (d.hp < e.value) d.hp = std::min(e.value, d.hp + step);
                done = d.hp == e.value && evT_ > 6;
                break;
            }
            case Ev::Exp: {
                Disp& d = disp_[kMe];
                const int target = std::min(e.value, d.expMax);
                const int step = std::max(1, (d.expMax - d.expMin) / (quick ? 16 : 48));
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
            case Ev::Anim:
                anim_.t = evT_;
                done = evT_ >= anim_.length();
                if (done) anim_.on = false;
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
        const auto own = g_.ownedItems();
        const int n = static_cast<int>(own.size());
        bagSel_ = std::clamp(bagSel_, 0, std::max(0, n - 1));
        if (n > 1 && (in.repeat(kUp) || in.repeat(kDown))) {
            bagSel_ = (bagSel_ + (in.repeat(kUp) ? n - 1 : 1)) % n;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB) || (n == 0 && in.pressed(kA))) {
            c.audio().play(uri::sfx::cancel());
            phase_ = Phase::Command;
            return;
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        useItem(own[static_cast<size_t>(bagSel_)]);
    }

    void useItem(ItemId id) {
        if (isDango(id)) {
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
            offerDango(id);
            return;
        }
        if (id == ItemId::ChikaraMochi) {
            if (atkStage_[kMe] >= 6) {
                msg(std::string(me().name()) + "の こうげきは\nもう あがらない！");
                startEvents(Phase::Bag);
                return;
            }
            --g_.item(id);
            msg("{N}は " + std::string(me().name()) + "に\nちからもちを たべさせた！");
            push(Ev::Anim, kMe, static_cast<int>(Type::Normal) | (1 << 16));
            atkStage_[kMe] = std::min(6, atkStage_[kMe] + 2);
            call([this] { sfxQueue_ = &bsfx::statUp(); });
            msg(std::string(me().name()) + "の こうげきが\nぐーんと あがった！");
            foeTurn();
            return;
        }
        // くすり: だれに つかうか えらぶ
        itemTarget_ = static_cast<int>(id);
        swSel_ = me_;
        phase_ = Phase::Switch;
    }

    void useMedicine(int idx) {
        const auto id = static_cast<ItemId>(itemTarget_);
        Chibi& m = g_.party[static_cast<size_t>(idx)];
        std::string note;
        if (!applyMedicine(id, m, note)) {
            msg(note);
            startEvents(Phase::Switch);
            return;
        }
        itemTarget_ = -1;
        --g_.item(id);
        msg("{N}は " + std::string(itemDef(id).name) + "を\nつかった！");
        call([this] { sfxQueue_ = &bsfx::heal(); });
        if (idx == me_) {
            showStatus(kMe, m.status);
            push(Ev::Hp, kMe, m.hp);
        }
        msg(note);
        foeTurn();
    }

    // こちらが わざを つかわなかった ターン: あいてだけ うごく
    void foeTurn() {
        beginTurn();
        foeAct(chooseFoeMove());
        endTurn();
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    // おだんごを さしだす: よわっているほど なかまに なりやすい
    void offerDango(ItemId item) {
        Chibi& f = foe();
        const std::string n(f.name());
        const int mx = std::max(1, f.maxHp());
        int chance = 75 * (3 * mx - 2 * f.hp) / (3 * mx);           // まんたんで 25%、ぎりぎりで 75%
        chance += std::clamp((me().level - f.level) * 3, -15, 15);  // レベルの さ
        if (item == ItemId::TokuDango) chance = chance * 3 / 2;
        if (item == ItemId::KiwamiDango) chance = chance * 5 / 2;
        // じょうたいが わるいと たすけを もとめて なつきやすい
        if (f.status == Status::Sleep || f.status == Status::Chill) chance += 15;
        else if (f.status != Status::None) chance += 8;
        chance = std::clamp(chance, 5, 95);
        const bool ok = static_cast<int>(rand() % 100) < chance;
        const int bites = ok ? 3 : static_cast<int>(rand() % 3);

        msg("{N}は " + std::string(itemDef(item).name) + "を\nさしだした！");
        push(Ev::Toss, kFoe);
        for (int i = 0; i < bites; ++i) push(Ev::Munch, kFoe);
        if (ok) {
            push(Ev::Hearts, kFoe);
            msg(n + "は うれしそうに\nすりよってきた！");
            msg("やったね！\n" + n + "が なかまに なった！");
            call([this] { dango_ = 0; });
            f.cure();
            if (static_cast<int>(g_.party.size()) < kPartyMax) {
                g_.party.push_back(f);
            } else {
                g_.box.push_back(f);
                g_.box.back().heal();
                msg("てもちが いっぱい なので\n" + n + "は おやしろに おくられた！");
            }
            g_.own(f);
            over_ = true;
            result_ = Result::Caught;
            push(Ev::End, 0);
            startEvents(Phase::Done);
            return;
        }
        call([this] { dango_ = 0; });
        msg(bites == 0 ? n + "は ぷいっと\nそっぽを むいた！" : n + "は おだんごを たべると\nそっぽを むいた！");
        foeTurn();
    }

    // ------------------------------------------------------------ いれかえ
    void updateSwitch(Console& c) {
        Input& in = c.input();
        const int n = static_cast<int>(g_.party.size());
        if (in.repeat(kUp)) { swSel_ = (swSel_ + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kDown)) { swSel_ = (swSel_ + 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            phase_ = itemTarget_ >= 0 ? Phase::Bag : Phase::Command;
            itemTarget_ = -1;
            return;
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        if (itemTarget_ >= 0) {
            useMedicine(swSel_);
            return;
        }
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
        const Status st = pick.status;
        call([this, next, hp, st] {
            me_ = next;
            syncDisp(kMe);
            disp_[kMe].hp = hp; disp_[kMe].status = st;
            disp_[kMe].visible = true;
            disp_[kMe].drop = 0;
            disp_[kMe].appear = 1;
        });
        msg("たのんだよ、" + std::string(pick.name()) + "！");
        push(Ev::Send, kMe);
        atkStage_[kMe] = defStage_[kMe] = spdStage_[kMe] = 0;
        me_ = next;  // けいさん上は すぐ いれかえる
        foeTurn();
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
        const bool ok = speed(kMe) >= speed(kFoe) || static_cast<int>(rand() % 100) < 40 + runTries_ * 20;
        if (ok) {
            c.audio().play(bsfx::run());
            msg("そっと その ばを はなれた。");
            result_ = Result::Ran;
            push(Ev::End, 0);
            startEvents(Phase::Done);
        } else {
            msg("まわりこまれて しまった！");
            foeTurn();
        }
    }

    // ------------------------------------------------------------ たたかう
    // いま つかっても いみの ない わざ
    bool useless(int side, const MoveDef& m) {
        const Chibi& a = side == kMe ? me() : foe();
        const Chibi& d = side == kMe ? foe() : me();
        switch (m.effect) {
            case MoveEffect::Status: return d.status != Status::None || statusImmune(d.def().type, m.status);
            case MoveEffect::Heal: return a.hp * 10 > a.maxHp() * 7 || foeHeals_ >= 2;
            case MoveEffect::RaiseAtk: return atkStage_[side] >= 2;
            case MoveEffect::RaiseDef: return defStage_[side] >= 2;
            case MoveEffect::RaiseSpd: return spdStage_[side] >= 2;
            default: return false;
        }
    }

    MoveId chooseFoeMove() {
        const Chibi& f = foe();
        const int n = std::max(1, f.moveCount());
        if (setup_.trainer && rand() % 100 < 70) {
            // こうかの たかい わざを えらぶ。よゆうが あるときは じょうたいへんかも ねらう
            int best = 0, bestScore = -1;
            for (int i = 0; i < n; ++i) {
                const MoveDef& m = moveDef(f.moves[static_cast<size_t>(i)]);
                int score = 10;
                if (m.power > 0) {
                    score = m.power * effectiveness(m.type, me().def().type) / 100;
                    if (m.type == f.def().type) score = score * 3 / 2;
                    if (m.priority > 0 && me().hp * 5 <= me().maxHp()) score += 100;  // あと すこし なら さきに
                } else if (useless(kFoe, m)) {
                    score = 0;
                } else if (m.effect == MoveEffect::Status) {
                    score = me().hp * 2 > me().maxHp() ? 80 + static_cast<int>(rand() % 60) : 20;
                } else if (m.effect == MoveEffect::Heal) {
                    score = f.hp * 5 <= f.maxHp() * 2 ? 200 : 0;
                }
                if (score > bestScore) { bestScore = score; best = i; }
            }
            return f.moves[static_cast<size_t>(best)];
        }
        MoveId pick = f.moves[rand() % static_cast<uint32_t>(n)];
        for (int k = 0; k < 4 && useless(kFoe, moveDef(pick)); ++k) pick = f.moves[rand() % static_cast<uint32_t>(n)];
        return pick;
    }

    int speed(int side) {
        const Chibi& c = side == kMe ? me() : foe();
        int v = c.spd() * stageMul100(spdStage_[side]) / 100;
        if (c.status == Status::Chill) v /= 2;
        return std::max(1, v);
    }

    unsigned obiUsed_ = 0, bondUsed_ = 0;  // ふんばった こ (てもちの ばんごうの ビット)
    void beginTurn() { faintedThisTurn_ = downThisTurn_[0] = downThisTurn_[1] = false; }

    void doTurn(Console&, MoveId myMove) {
        const MoveId foeMove = chooseFoeMove();
        const int pm = moveDef(myMove).priority, pf = moveDef(foeMove).priority;
        const int sm = speed(kMe), sf = speed(kFoe);
        const bool meFirst = pm != pf ? pm > pf : sm > sf || (sm == sf && (rand() & 1));
        beginTurn();
        if (meFirst) {
            act(kMe, myMove);
            if (!over_ && !faintedThisTurn_) foeAct(foeMove);
        } else {
            foeAct(foeMove);
            if (!over_ && !faintedThisTurn_) act(kMe, myMove);
        }
        endTurn();
        startEvents(over_ ? Phase::Done : Phase::Command);
    }

    // あいての ばん。ボスは ピンチに なると いちどだけ くすりを つかう
    void foeAct(MoveId mid) {
        Chibi& f = foe();
        if (setup_.boss && !bossHealed_ && !f.fainted() && f.hp * 10 <= f.maxHp() * 3) {
            bossHealed_ = true;
            f.hp = std::min(f.maxHp(), f.hp + f.maxHp() / 2);
            f.cure();
            msg(setup_.trainerName + "は\nとっておきの くすりを つかった！");
            call([this] { sfxQueue_ = &bsfx::heal(); });
            showStatus(kFoe, Status::None);
            push(Ev::Hp, kFoe, f.hp);
            msg(foeLabel() + "は\nげんきを とりもどした！");
            return;
        }
        act(kFoe, mid);
    }

    // ターンの おわり: どく・やけど の ダメージ
    void endTurn() {
        for (int side : {kFoe, kMe}) {
            if (over_) return;
            Chibi& c = side == kMe ? me() : foe();
            if (downThisTurn_[side] || c.fainted()) continue;
            if (side == kMe && c.charm == CharmId::Tsuyu && c.hp < c.maxHp()) {
                c.hp = std::min(c.maxHp(), c.hp + std::max(1, c.maxHp() / 16));
                push(Ev::Hp, side, c.hp);
                msg(label(side) + "は\nいやしの つゆで かいふくした！");
            }
            if (side == kMe && c.status != Status::None && hearts(c) >= 3 && rand() % 5 == 0) {
                c.cure();
                call([this] { sfxQueue_ = &bsfx::heal(); });
                showStatus(kMe, Status::None);
                msg(label(side) + "は きみの こえで\nげんきを とりもどした！");
            }
            if (c.status != Status::Poison && c.status != Status::Burn) continue;
            const bool poison = c.status == Status::Poison;
            c.hp = std::max(0, c.hp - std::max(1, c.maxHp() / (poison ? 8 : 16)));
            call([this] { sfxQueue_ = &bsfx::weakHit(); });
            push(Ev::Flash, side, 0);
            push(Ev::Hp, side, c.hp);
            msg(label(side) + (poison ? "は\nどくで くるしそうだ…" : "は\nやけどが ひりひり いたむ…"));
            checkFaint(side);
        }
    }

    void showStatus(int side, Status st) {
        call([this, side, st] { disp_[side].status = st; });
    }

    // じょうたいを つける。quiet = ついでの こうか (だめでも なにも いわない)
    void inflict(int side, Status st, bool quiet) {
        Chibi& c = side == kMe ? me() : foe();
        if (c.fainted()) return;
        if (statusImmune(c.def().type, st)) {
            if (!quiet) msg(label(side) + "には\nこうかが ないようだ…");
            return;
        }
        if (c.status != Status::None) {
            if (!quiet) msg("しかし なにも おこらなかった！");
            return;
        }
        if (c.charm == CharmId::Fuda && rand() % 2 == 0) {
            if (!quiet) msg("まよけの ふだが\n" + label(side) + "を まもった！");
            return;
        }
        c.status = st;
        c.sleepTurns = st == Status::Sleep ? 2 + static_cast<int>(rand() % 2) : 0;  // 1〜2かい うごけない
        call([this] { sfxQueue_ = &bsfx::statDown(); });
        showStatus(side, st);
        static const char* const what[] = {"", "は\nどくに おかされた！", "は\nやけどを おった！", "は\nからだが しびれた！",
                                           "は\nぐっすり ねむってしまった！", "は\nさむくて こごえている！"};
        msg(label(side) + what[static_cast<int>(st)]);
    }

    void changeStage(int side, int* stage, int d, const char* what, int typeBits, int user) {
        int& st = stage[side];
        if ((d < 0 && st <= -6) || (d > 0 && st >= 6)) {
            msg(label(side) + "の " + what + "は\nもう " + (d < 0 ? "さがらない！" : "あがらない！"));
            return;
        }
        push(Ev::Anim, user, typeBits | ((d < 0 ? 2 : 1) << 16));
        st = std::clamp(st + d, -6, 6);
        call([this, d] { sfxQueue_ = d < 0 ? &bsfx::statDown() : &bsfx::statUp(); });
        msg(label(side) + "の\n" + what + "が " + (d < 0 ? "さがった！" : d > 1 ? "ぐーんと あがった！" : "あがった！"));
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
        if (a.status == Status::Sleep) {
            if (--a.sleepTurns > 0) {
                msg(label(side) + "は\nぐうぐう ねむっている…");
                return;
            }
            a.cure();
            showStatus(side, Status::None);
            msg(label(side) + "は\nめを さました！");
        } else if (a.status == Status::Shock && rand() % 4 == 0) {
            push(Ev::Flash, side, 0);
            msg(label(side) + "は からだが\nしびれて うごけない！");
            return;
        }
        msg(label(side) + "の\n" + std::string(m.name) + "！");

        if (static_cast<int>(rand() % 100) >= m.accuracy) {
            msg("でも あたらなかった！");
            return;
        }
        const int typeBits = static_cast<int>(m.type) & 0xFF;
        switch (m.effect) {
            case MoveEffect::LowerAtk: changeStage(other, atkStage_, -1, "こうげき", typeBits, side); return;
            case MoveEffect::LowerDef: changeStage(other, defStage_, -1, "ぼうぎょ", typeBits, side); return;
            case MoveEffect::RaiseDef: changeStage(side, defStage_, +1, "ぼうぎょ", typeBits, side); return;
            case MoveEffect::RaiseAtk: changeStage(side, atkStage_, +2, "こうげき", typeBits, side); return;
            case MoveEffect::RaiseSpd: changeStage(side, spdStage_, +2, "すばやさ", typeBits, side); return;
            case MoveEffect::Status:
                if (d.status == Status::None && !statusImmune(d.def().type, m.status))
                    push(Ev::Anim, side, typeBits | (2 << 16));
                inflict(other, m.status, false);
                return;
            case MoveEffect::Heal:
                if (a.hp >= a.maxHp()) {
                    msg("しかし なにも おこらなかった！");
                    return;
                }
                if (side == kFoe) ++foeHeals_;
                push(Ev::Anim, side, typeBits | (1 << 16));
                a.hp = std::min(a.maxHp(), a.hp + a.maxHp() / 2);
                call([this] { sfxQueue_ = &bsfx::heal(); });
                push(Ev::Hp, side, a.hp);
                msg(label(side) + "の\nHPが かいふくした！");
                return;
            case MoveEffect::Damage: break;
        }

        // ダメージ
        const int A = a.atk() * stageMul100(atkStage_[side]) / 100;
        const int D = std::max(1, d.defense() * stageMul100(defStage_[other]) / 100);
        int dmg = ((2 * a.level / 5 + 2) * m.power * A / D) / 50 + 2;
        if (m.type == a.def().type) dmg = dmg * 3 / 2;
        if (m.type == a.def().type && a.charm == CharmId::Magatama) dmg = dmg * 115 / 100;
        const int eff = effectiveness(m.type, d.def().type);
        dmg = dmg * eff / 100;
        if (a.status == Status::Burn) dmg = dmg * 2 / 3;  // やけどすると ちからが でない
        const bool keen = a.charm == CharmId::Kanzashi || (side == kMe && hearts(a) >= kHeartMax);
        const bool crit = rand() % (m.sharp ? (keen ? 3 : 5) : keen ? 8 : 16) == 0;
        if (crit) dmg = dmg * 3 / 2;
        dmg = dmg * (85 + static_cast<int>(rand() % 16)) / 100;
        dmg = std::max(1, dmg);
        // たおれそうな とき: おびか、なかよしの ちからで ふんばる
        int held = 0;
        if (dmg >= d.hp && d.hp > 1 && other == kMe) {
            const unsigned bit = 1u << me_;
            if (d.charm == CharmId::Obi && d.hp == d.maxHp() && !(obiUsed_ & bit)) {
                obiUsed_ |= bit;
                held = 1;
            } else if (hearts(d) >= 4 && !(bondUsed_ & bit) && rand() % 2 == 0) {
                bondUsed_ |= bit;
                held = 2;
            }
            if (held) dmg = d.hp - 1;
        }
        d.hp = std::max(0, d.hp - dmg);

        push(Ev::Anim, side, typeBits | (std::min(255, m.power) << 8));
        const Sfx* hit = eff > 100 ? &bsfx::superHit() : eff < 100 ? &bsfx::weakHit() : &bsfx::hit();
        call([this, hit] { sfxQueue_ = hit; });
        push(Ev::Flash, other, eff > 100 || crit ? 2 : 1);
        push(Ev::Hp, other, d.hp);
        if (crit) msg("いいところに はいった！");
        if (eff > 100) msg("とても よく きいている！");
        else if (eff < 100) msg("あまり きいていない…");
        if (held == 1) msg(label(other) + "は\nふんばりの おびで もちこたえた！");
        if (held == 2) msg(label(other) + "は きみを\nかなしませまいと ふんばった！");

        if (m.drain && a.hp < a.maxHp()) {
            a.hp = std::min(a.maxHp(), a.hp + std::max(1, dmg / 2));
            call([this] { sfxQueue_ = &bsfx::heal(); });
            push(Ev::Hp, side, a.hp);
            msg(label(side) + "は\nげんきを すいとった！");
        }
        if (checkFaint(other)) return;
        if (m.status != Status::None && static_cast<int>(rand() % 100) < m.statusChance) inflict(other, m.status, true);
    }

    bool checkFaint(int side) {
        Chibi& c = side == kMe ? me() : foe();
        if (!c.fainted()) return false;
        c.cure();
        faintedThisTurn_ = downThisTurn_[side] = true;
        push(Ev::Faint, side);
        msg(label(side) + "は\nめを まわした！");
        if (side == kFoe) onFoeFainted();
        else onMeFainted();
        return true;
    }

    void onFoeFainted() {
        // けいけんち: たたかった こは ぜんぶ、ほかの げんきな なかまは はんぶん
        int gain = foe().def().baseExp * foe().level / 5;
        if (setup_.trainer) gain = gain * 3 / 2;
        gain = std::max(1, gain);
        auto boosted = [this](int idx, int v) { return g_.party[static_cast<size_t>(idx)].charm == CharmId::Sumi ? v * 3 / 2 : v; };
        msg(std::string(me().name()) + "は " + std::to_string(boosted(me_, gain)) + " けいけんちを\nもらった！");
        giveExp(me_, boosted(me_, gain), true);
        const int share = std::max(1, gain / 2);
        bool told = false;
        for (int i = 0; i < static_cast<int>(g_.party.size()); ++i) {
            const Chibi& o = g_.party[static_cast<size_t>(i)];
            if (i == me_ || o.fainted() || o.level >= kMaxLevel) continue;
            if (!told) {
                msg("なかまの ちびがみも\n" + std::to_string(share) + " けいけんちを もらった！");
                told = true;
            }
            giveExp(i, boosted(i, share), false);
        }
        // いっしょに たたかうと なかよく なる
        for (int i = 0; i < static_cast<int>(g_.party.size()); ++i) {
            Chibi& o = g_.party[static_cast<size_t>(i)];
            if (!o.fainted() && gainBond(o, i == me_ ? 3 : 1)) {
                call([this] { sfxQueue_ = &bsfx::heal(); });
                msg(std::string(o.name()) + "と まえより\nもっと なかよく なった！");
            }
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
            atkStage_[kFoe] = defStage_[kFoe] = spdStage_[kFoe] = 0;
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
                const bool koban = std::any_of(g_.party.begin(), g_.party.end(), [](const Chibi& o) { return o.charm == CharmId::Koban; });
                const int reward = koban ? setup_.reward * 3 / 2 : setup_.reward;
                g_.money = std::min(kMoneyMax, g_.money + reward);
                msg("{N}は おれいに\n" + std::to_string(reward) + "もん もらった！");
            }
            if (!setup_.prizeLine.empty()) {
                call([this] { sfxQueue_ = &bsfx::levelUp(); });
                msg(setup_.prizeLine);
            }
            if (setup_.trainerId >= 0) g_.beaten.set(static_cast<size_t>(setup_.trainerId));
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
            const Status st = g_.party[i].status;
            call([this, next, hp, st] {
                me_ = next;
                syncDisp(kMe);
                disp_[kMe].hp = hp; disp_[kMe].status = st;
                disp_[kMe].visible = true;
                disp_[kMe].drop = 0;
                disp_[kMe].appear = 1;
            });
            msg("たのんだよ、" + std::string(g_.party[i].name()) + "！");
            push(Ev::Send, kMe);
            atkStage_[kMe] = defStage_[kMe] = spdStage_[kMe] = 0;
            me_ = next;
            return;
        }
        over_ = true;
        result_ = Result::Lost;
        if (setup_.rival || setup_.shade || setup_.zenos) {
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
        for (auto& m : g_.party)
            if (m.status == Status::Sleep) m.cure();  // ねむりは バトルが おわると さめる
        GameState g = g_;
        FieldEvent ev = FieldEvent::None;
        if (setup_.zenos) {
            ev = result_ == Result::Won ? FieldEvent::ZenosWon : FieldEvent::ZenosLost;
            g.healParty();
        } else if (setup_.shade) {
            ev = result_ == Result::Won ? FieldEvent::ShadowWon : FieldEvent::ShadowLost;
            g.healParty();
        } else if (setup_.rival) {
            ev = result_ == Result::Won ? FieldEvent::RivalWon : FieldEvent::RivalLost;
        } else if (setup_.tower > 0) {
            const bool won = result_ == Result::Won;
            ev = won ? FieldEvent::TowerWon : FieldEvent::TowerLost;
            if (won) {
                g.towerFloor = setup_.tower;
                g.towerBest = std::max(g.towerBest, setup_.tower);
                if (reviveLegends(g) > 0) ev = FieldEvent::TowerWonLegends;
            } else {
                g.healParty();
            }
        } else if (result_ == Result::Lost) {
            g.healParty();
            g.map = kRecoverMap;
            g.x = kRecoverX;
            g.y = kRecoverY;
            g.dir = Dir::Up;
            ev = FieldEvent::Blackout;
        }
        if (setup_.legendBit >= 0 && (result_ == Result::Won || result_ == Result::Caught))
            legendBeaten(g, setup_.legendBit);
        // レベルが あがって しんかできる ちびがみ (まけて やしろに もどる ときは しない)
        std::vector<int> evo;
        if (ev != FieldEvent::Blackout && ev != FieldEvent::TowerLost)
            for (int i : leveled_)
                if (i >= 0 && i < static_cast<int>(g.party.size()) && canEvolve(g.party[static_cast<size_t>(i)]))
                    evo.push_back(i);
        if (!evo.empty()) c.goTo(makeEvolve(g, evo, ev), 2);
        else c.goTo(makeField(g, false, ev), 2);
    }

    // ------------------------------------------------------------ 描画
    void drawField(Screen& s) const {
        if (setup_.shade || setup_.zenos) {
            drawShadeArena(s, static_cast<uint32_t>(t_), setup_.zenos);
            for (int k = 0; k < 9; ++k) {  // だいりせきの だい
                const int hw = static_cast<int>(50 * std::sqrt(1.0 - (k - 4) * (k - 4) / 20.0));
                s.hline(176 - hw, 102 + k, hw * 2, k < 2 ? kWhite : hex(0xC8D4E4));
                s.hline(66 - hw - 6, 183 + k, hw * 2 + 12, k < 2 ? kWhite : hex(0xC8D4E4));
            }
            return;
        }
        drawBattleBg(s, setup_.map, static_cast<uint32_t>(t_));
        if (setup_.map != MapId::Lake) drawTod(s, setup_.tod, {}, 0, 0, kScreenW, 200);  // みずうみは いつも つきよ
    }

    // きらめく ちびがみの まわりの ほし
    void drawKira(Screen& s, int x, int y, int age) const {
        const bool burst = age < 70;
        for (int i = 0; i < (burst ? 10 : 3); ++i) {
            const double a = i * 6.2832 / (burst ? 10 : 3) + t_ * 0.03;
            const double r = burst ? 10 + age * 0.55 : 30 + 4 * std::sin(t_ * 0.05 + i);
            if (((t_ / 5) + i) % 4 == 0) continue;
            const int px = x + 32 + static_cast<int>(r * std::cos(a)), py = y + 34 + static_cast<int>(r * 0.8 * std::sin(a));
            const Color c = i % 2 ? hex(0xFFFFFF) : hex(0xFFE040);
            s.hline(px - 2, py, 5, c);
            s.vline(px, py - 2, 5, c);
        }
    }

    void drawFoePerson(Screen& s, int x, int y) const {
        if (setup_.zenos) return drawKing(s, x, y - 14, 2);
        if (!setup_.shade) return drawPersonBig(s, setup_.trainerLook, x, y, 3, false);
        static thread_local Screen tmp;  // まっくろな じぶん
        tmp.clear(hex(0xFF00FF));
        drawPersonBig(tmp, setup_.trainerLook, 20, 20, 3, false);
        for (int j = 0; j < 70; ++j)
            for (int i = 0; i < 56; ++i) {
                if (tmp.get(16 + i, 16 + j) == hex(0xFF00FF)) continue;
                const bool rim = tmp.get(15 + i, 16 + j) == hex(0xFF00FF) || tmp.get(16 + i, 15 + j) == hex(0xFF00FF);
                s.pset(x - 4 + i, y - 4 + j, rim ? hex(0x9068D8) : hex(0x180C30));
            }
    }

    void drawMons(Screen& s) const {
        const int slide = phase_ == Phase::Intro ? std::max(0, 40 - introT_) * 5 : 0;
        // あいて (トレーナーは ちびがみを だす前と しょうぶの あと に うつる)
        if (setup_.trainer && !disp_[kFoe].visible && (!trainerOut_ || trainerBack_))
            drawFoePerson(s, 152 + slide, 30);
        // なかまに なるときは ぴょんぴょん はねる
        const int hop = heartsT_ > 0 ? -static_cast<int>(6 * std::fabs(std::sin(heartsT_ * 0.2f))) : 0;
        const int lf = lunge(kFoe);
        drawMon(s, disp_[kFoe], 144 + slide + wiggle_ - lf, 44 + hop + lf / 2, false);
        // みかた (ちびがみを だす前は しゅじんこうの うしろすがた)
        if (!disp_[kMe].visible && disp_[kMe].drop == 0) drawPersonBig(s, Look::Hero, 30 - slide, 120, 3, true);
        const int lm = lunge(kMe);
        drawMon(s, disp_[kMe], 34 + lm, 124 - lm / 2, true);
        drawStatusFx(s, disp_[kFoe], 176, 44);
        drawStatusFx(s, disp_[kMe], 66, 124);
    }

    // ------------------------------------------------------------ わざの えんしゅつ
    // つかった がわが あいてに むかって ふみこむ (ドット)
    int lunge(int side) const {
        if (!anim_.on || anim_.side != side || anim_.kind == 1) return 0;
        if (anim_.t >= 12) return 0;
        return static_cast<int>(12 * std::sin(3.14159f * static_cast<float>(anim_.t) / 12.f));
    }

    // こうげきを うけた ときの ゆれ: たたかいの ばめん (うえの ぶぶん) を よこに ずらす
    void shakeArea(Screen& s) const {
        const int amp = shakeBig_ ? 4 : 2;
        const int dx = ((shake_ / 2) % 2 ? amp : -amp) * (shake_ > 4 ? 1 : 0);
        if (dx == 0) return;
        for (int y = 0; y < 198; ++y) {
            if (dx > 0)
                for (int x = kScreenW - 1; x >= dx; --x) s.pset(x, y, s.get(x - dx, y));
            else
                for (int x = 0; x < kScreenW + dx; ++x) s.pset(x, y, s.get(x - dx, y));
        }
    }

    static uint32_t fxHash(uint32_t i) {
        i ^= i >> 16;
        i *= 0x7feb352d;
        i ^= i >> 15;
        i *= 0x846ca68b;
        i ^= i >> 16;
        return i;
    }
    // 0..1 の らんすう (i ばんめの つぶ、 k ばんめの あたい)
    static float fxRand(int i, int k) { return static_cast<float>(fxHash(static_cast<uint32_t>(i * 7919 + k * 104729 + 17)) % 1000) / 1000.f; }

    static void disc(Screen& s, int cx, int cy, int r, Color c) {
        for (int y = -r; y <= r; ++y) {
            const int w = static_cast<int>(std::sqrt(static_cast<float>(r * r - y * y)));
            s.hline(cx - w, cy + y, w * 2 + 1, c);
        }
    }
    static void blendDisc(Screen& s, int cx, int cy, int r, Color c, int t16) {
        for (int y = -r; y <= r; ++y) {
            const int w = static_cast<int>(std::sqrt(static_cast<float>(r * r - y * y)));
            s.blendRect(cx - w, cy + y, w * 2 + 1, 1, c, t16);
        }
    }
    static void ring(Screen& s, int cx, int cy, int r, Color c) {
        const int n = std::max(12, r * 6);
        for (int i = 0; i < n; ++i) {
            const float a = 6.2832f * static_cast<float>(i) / static_cast<float>(n);
            const int x = cx + static_cast<int>(std::cos(a) * r), y = cy + static_cast<int>(std::sin(a) * r);
            s.fillRect(x, y, 2, 2, c);
        }
    }
    static void thickLine(Screen& s, int x0, int y0, int x1, int y1, int w, Color c) {
        const int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
        for (int i = 0; i <= n; ++i) {
            const int x = x0 + (x1 - x0) * i / std::max(1, n), y = y0 + (y1 - y0) * i / std::max(1, n);
            s.fillRect(x - w / 2, y - w / 2, w, w, c);
        }
    }

    void drawMoveFx(Screen& s) const {
        const int t = anim_.t;
        // あいて (こうか を うける がわ) の まんなか
        const int target = anim_.kind == 1 ? anim_.side : 1 - anim_.side;
        const int cx = target == kFoe ? 176 : 66;
        const int cy = target == kFoe ? 80 : 160;
        if (anim_.kind == 1 || anim_.kind == 2) {  // のうりょくが あがる / さがる
            const bool up = anim_.kind == 1;
            const Color c = up ? hex(0xFFB040) : hex(0x5890F0);
            const Color c2 = up ? hex(0xFFF0A0) : hex(0xC0E0FF);
            const float u = static_cast<float>(t) / static_cast<float>(anim_.length());
            blendDisc(s, cx, cy, 30, c, static_cast<int>(7 * std::sin(u * 3.14f)));
            for (int i = 0; i < 5; ++i) {
                const int x = cx - 24 + i * 12;
                int y = static_cast<int>((t * 3 + i * 23) % 60);
                y = up ? cy + 28 - y : cy - 30 + y;
                // やじるし
                for (int k = 0; k < 5; ++k) {
                    const int kk = up ? k : 4 - k;
                    s.hline(x - kk, y + k, 1 + kk * 2, c2);
                }
                s.fillRect(x - 1, up ? y + 5 : y - 5, 3, 5, c2);
            }
            return;
        }
        // ダメージわざ: ふみこんだ あと (6フレームめ) から
        const int f = t - 6;
        if (f < 0) return;
        const int dur = anim_.length() - 6;
        const float u = static_cast<float>(f) / static_cast<float>(dur);  // 0..1
        const int n = 4 + anim_.power / 12;                                // いりょくで つぶの かず
        const float big = 0.8f + static_cast<float>(anim_.power) / 100.f;
        switch (anim_.type) {
            case Type::Fire: {
                for (int i = 0; i < n * 2; ++i) {
                    const float st = fxRand(i, 0) * 0.5f;
                    const float k = (u - st) / 0.5f;
                    if (k < 0 || k > 1) continue;
                    const int x = cx - 28 + static_cast<int>(fxRand(i, 1) * 56) + static_cast<int>(std::sin((k + i) * 6) * 3);
                    const int y = cy + 28 - static_cast<int>(k * 56 * big);
                    const int r = static_cast<int>((1 - k) * 5 * big) + 1;
                    disc(s, x, y, r, k < 0.3f ? hex(0xFFF0A0) : k < 0.6f ? hex(0xFFA030) : hex(0xE04020));
                }
                break;
            }
            case Type::Water: {
                for (int i = 0; i < n * 2; ++i) {
                    const float a = fxRand(i, 0) * 3.1416f;
                    const float sp = (20 + fxRand(i, 1) * 30) * big;
                    const int x = cx + static_cast<int>(std::cos(a) * sp * u * 1.2f);
                    const int y = cy + 10 - static_cast<int>(std::sin(a) * sp * u * 1.6f) + static_cast<int>(u * u * 60);
                    const int r = u < 0.8f ? 3 : 2;
                    disc(s, x, y, r, i % 3 ? hex(0x58A8F8) : hex(0xE0F4FF));
                }
                if (u < 0.4f) ring(s, cx, cy + 10, static_cast<int>(u * 70), hex(0xC0E4FF));
                break;
            }
            case Type::Grass: {
                for (int i = 0; i < n * 2 + 4; ++i) {
                    const float a = fxRand(i, 0) * 6.28f + u * 7;
                    const float r = (44 - u * 34) * big * (0.7f + fxRand(i, 1) * 0.5f);
                    const int x = cx + static_cast<int>(std::cos(a) * r);
                    const int y = cy + static_cast<int>(std::sin(a) * r * 0.7f);
                    s.fillRect(x - 3, y - 1, 7, 3, hex(0x58B848));
                    s.fillRect(x - 2, y - 2, 4, 1, hex(0x98E070));
                    s.fillRect(x - 1, y + 2, 3, 1, hex(0x387830));
                    s.pset(x + 4, y, hex(0x387830));
                }
                break;
            }
            case Type::Thunder: {
                if ((f / 3) % 2 == 0 && u < 0.7f) {
                    int x = cx + static_cast<int>(fxRand(f / 6, 0) * 10) - 5, y = 0;
                    while (y < cy + 10) {
                        const int nx = x + static_cast<int>(fxRand(y, f / 6) * 24) - 12;
                        const int ny = y + 12;
                        thickLine(s, x, y, nx, ny, 4 + anim_.power / 40, hex(0xFFF060));
                        thickLine(s, x, y, nx, ny, 2, hex(0xFFFFFF));
                        x = nx;
                        y = ny;
                    }
                    s.blendRect(0, 0, kScreenW, 198, hex(0xFFFFC0), 3);
                }
                if (u > 0.5f)
                    for (int i = 0; i < n; ++i) {
                        const float a = fxRand(i, 2) * 6.28f;
                        const int r = static_cast<int>((u - 0.5f) * 80);
                        s.fillRect(cx + static_cast<int>(std::cos(a) * r), cy + static_cast<int>(std::sin(a) * r), 3, 3, hex(0xFFE040));
                    }
                break;
            }
            case Type::Wind: {
                const int lines = 2 + anim_.power / 35;
                for (int i = 0; i < lines; ++i) {
                    const float st = static_cast<float>(i) / static_cast<float>(lines) * 0.6f;
                    const float k = (u - st) / 0.35f;
                    if (k < 0 || k > 1) continue;
                    const int off = (i - lines / 2) * 14;
                    const int x0 = cx - 40 + off, y0 = cy - 36, x1 = cx + 30 + off, y1 = cy + 34;
                    const int ex = x0 + static_cast<int>((x1 - x0) * k), ey = y0 + static_cast<int>((y1 - y0) * k);
                    const int sx = x0 + static_cast<int>((x1 - x0) * std::max(0.f, k - 0.4f));
                    const int sy = y0 + static_cast<int>((y1 - y0) * std::max(0.f, k - 0.4f));
                    thickLine(s, sx + 2, sy, ex + 2, ey, 5, hex(0x90D8B0));
                    thickLine(s, sx, sy, ex, ey, 3, hex(0xF8FFF8));
                }
                break;
            }
            case Type::Earth: {
                for (int i = 0; i < n + 2; ++i) {
                    const float st = fxRand(i, 0) * 0.5f;
                    const float k = (u - st) / 0.4f;
                    if (k < 0) continue;
                    const int x = cx - 30 + static_cast<int>(fxRand(i, 1) * 60);
                    const int r = static_cast<int>((3 + fxRand(i, 2) * 4) * big);
                    int y = static_cast<int>(-10 + k * (cy + 30));
                    if (k > 1) y = cy + 26 - static_cast<int>(std::sin(std::min(1.f, k - 1) * 3.14f) * 8);
                    if (k > 2) continue;
                    s.fillRect(x - r, y - r, r * 2, r * 2, hex(0x8A6038));
                    s.fillRect(x - r, y - r, r * 2, 2, hex(0xB88A58));
                    s.rect(x - r, y - r, r * 2, r * 2, hex(0x503418));
                }
                break;
            }
            case Type::Snow: {
                blendDisc(s, cx, cy, 40, hex(0xC8E8FF), std::min(6, f / 3));
                for (int i = 0; i < n * 2; ++i) {
                    const int x = cx - 36 + static_cast<int>(fxRand(i, 0) * 72) + static_cast<int>(std::sin(u * 8 + i) * 5);
                    const int y = cy - 40 + static_cast<int>(std::fmod(fxRand(i, 1) * 80 + u * 70, 80.f));
                    const Color c = hex(0xFFFFFF);
                    s.hline(x - 2, y, 5, c);
                    s.vline(x, y - 2, 5, c);
                    s.pset(x - 1, y - 1, c);
                    s.pset(x + 1, y + 1, c);
                    s.pset(x + 1, y - 1, c);
                    s.pset(x - 1, y + 1, c);
                }
                break;
            }
            case Type::Metal: {
                for (int i = 0; i < n + 4; ++i) {
                    const float a = fxRand(i, 0) * 6.28f;
                    const float st = fxRand(i, 1) * 0.4f;
                    const float k = (u - st) / 0.5f;
                    if (k < 0 || k > 1) continue;
                    const int r0 = static_cast<int>(k * 40 * big), r1 = r0 + 8;
                    thickLine(s, cx + static_cast<int>(std::cos(a) * r0), cy + static_cast<int>(std::sin(a) * r0),
                              cx + static_cast<int>(std::cos(a) * r1), cy + static_cast<int>(std::sin(a) * r1), 2,
                              i % 2 ? hex(0xFFFFFF) : hex(0xC0C8D8));
                }
                if (u < 0.25f) disc(s, cx, cy, static_cast<int>(10 - u * 30), hex(0xFFFFFF));
                break;
            }
            case Type::Light: {
                s.blendRect(0, 0, kScreenW, 198, hex(0xFFFFE0), static_cast<int>(6 * std::sin(u * 3.14f)));
                for (int k = 0; k < 3; ++k) {
                    const float v = u * 1.4f - k * 0.2f;
                    if (v < 0 || v > 1) continue;
                    ring(s, cx, cy, static_cast<int>(v * 44 * big), k == 0 ? hex(0xFFFFFF) : hex(0xFFE880));
                }
                for (int i = 0; i < n; ++i) {
                    const float a = fxRand(i, 0) * 6.28f + u * 2;
                    const int r = static_cast<int>(20 + fxRand(i, 1) * 24);
                    if ((f + i) % 6 < 3) s.fillRect(cx + static_cast<int>(std::cos(a) * r), cy + static_cast<int>(std::sin(a) * r), 2, 2, hex(0xFFFFFF));
                }
                break;
            }
            case Type::Night: {
                const int r = static_cast<int>(std::sin(u * 3.14f) * 40 * big);
                for (int y = -r; y <= r; ++y) {
                    const int w = static_cast<int>(std::sqrt(static_cast<float>(r * r - y * y)));
                    s.blendRect(cx - w, cy + y, w * 2 + 1, 1, hex(0x281838), 10);
                }
                for (int i = 0; i < n; ++i) {
                    const float a = fxRand(i, 0) * 6.28f - u * 4;
                    const int rr = static_cast<int>(r * 0.8f);
                    disc(s, cx + static_cast<int>(std::cos(a) * rr), cy + static_cast<int>(std::sin(a) * rr), 2, hex(0xA070D0));
                }
                break;
            }
            case Type::Spirit: {
                for (int i = 0; i < 3 + anim_.power / 30; ++i) {
                    const float a = u * 9 + static_cast<float>(i) * 6.28f / static_cast<float>(3 + anim_.power / 30);
                    const float r = 42 * (1 - u * 0.5f);
                    const int x = cx + static_cast<int>(std::cos(a) * r);
                    const int y = cy + static_cast<int>(std::sin(a) * r * 0.6f);
                    for (int k = 4; k >= 1; --k) {  // しっぽ
                        const float b = a - k * 0.25f;
                        disc(s, cx + static_cast<int>(std::cos(b) * r), cy + static_cast<int>(std::sin(b) * r * 0.6f), 1 + (4 - k) / 2,
                             hex(0x7058C8));
                    }
                    disc(s, x, y, 5, hex(0x98B8FF));
                    disc(s, x - 1, y - 1, 2, hex(0xFFFFFF));
                }
                break;
            }
            case Type::Normal:
            default: {
                // ほしがたの しょうげき
                const int hits = 1 + anim_.power / 45;
                for (int h = 0; h < hits; ++h) {
                    const float k = (u - h * 0.25f) / 0.45f;
                    if (k < 0 || k > 1) continue;
                    const int hx = cx + (h % 2 ? 12 : -8) * (h > 0), hy = cy + (h % 2 ? -10 : 8) * (h > 0);
                    const int r = static_cast<int>((6 + k * 18) * big);
                    for (int i = 0; i < 8; ++i) {
                        const float a = 6.2832f * static_cast<float>(i) / 8.f;
                        const int rr = i % 2 ? r / 2 : r;
                        thickLine(s, hx, hy, hx + static_cast<int>(std::cos(a) * rr), hy + static_cast<int>(std::sin(a) * rr), 3,
                                  k < 0.5f ? hex(0xFFFFFF) : hex(0xFFE070));
                    }
                }
                break;
            }
        }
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
        if (back) drawChibiBack(s, d.sp, x, y + d.drop + bob, 2, kClear, y + 64, d.kira);
        else if (setup_.shade) {  // かげえ (ふちだけ むらさき)
            drawChibi(s, d.sp, x - 2, y + d.drop + bob, 2, false, hex(0x9068D8), y + 64);
            drawChibi(s, d.sp, x, y + d.drop + bob, 2, false, hex(0x180C30), y + 64);
            if ((t_ / 40) % 5) for (int e : {24, 36}) s.fillRect(x + e, y + d.drop + bob + 28, 4, 4, hex(0xF0E0FF));
        }
        else drawChibi(s, d.sp, x, y + d.drop + bob, 2, false, kClear, y + 64, d.kira);
        if (d.kira && d.drop == 0) drawKira(s, x, y, d.age);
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
        // もっている ものだけ。4つずつ みせて スクロール
        ui::window(s, 4, y - 28, kScreenW - 8, h + 28);
        y -= 28;
        const auto own = g_.ownedItems();
        const int n = static_cast<int>(own.size());
        if (n == 0) {
            s.text(24, y + 14, "バッグは からっぽだ。", ui::kText, ui::kTextShadow);
            return;
        }
        const int sel = std::clamp(bagSel_, 0, n - 1);
        const int top = std::clamp(sel - 1, 0, std::max(0, n - 4));
        for (int k = 0; k < 4 && top + k < n; ++k) {
            const auto id = own[static_cast<size_t>(top + k)];
            const int cy = y + 12 + k * 15;
            s.text(24, cy, itemDef(id).name, ui::kText, ui::kTextShadow);
            const std::string c = "x" + std::to_string(g_.item(id));
            s.text(128 - Screen::textWidth(c), cy, c, ui::kText, ui::kTextShadow);
        }
        ui::cursor(s, 12, y + 12 + (sel - top) * 15, static_cast<uint32_t>(t_));
        if (top > 0) s.text(134, y + 12, "▲", hex(0xA08868), kClear);
        if (top + 4 < n) s.text(134, y + 57, "▼", hex(0xA08868), kClear);
        s.text(156, y + 12, "A:つかう", hex(0x808088), kClear);
        s.text(156, y + 28, "B:もどる", hex(0x808088), kClear);
        s.hline(12, y + 74, kScreenW - 24, hex(0xD8C8B0));
        s.text(16, y + 80, itemDef(own[static_cast<size_t>(sel)]).desc, ui::kText, kClear, 14);
    }

    void drawSwitch(Screen& s) const {
        const int n = static_cast<int>(g_.party.size());
        const int x = 8, y = 8, w = kScreenW - 16, h = n * 26 + 30;
        ui::window(s, x, y, w, h);
        s.text(x + 12, y + 8, itemTarget_ >= 0 ? "だれに つかう？" : "だれと いれかえる？", ui::kText, ui::kTextShadow);
        for (int i = 0; i < n; ++i) {
            const Chibi& m = g_.party[static_cast<size_t>(i)];
            const int cy = y + 26 + i * 26;
            if (i == swSel_) s.fillRect(x + 6, cy - 2, w - 12, 24, hex(0xFFF0C8));
            drawChibi(s, m.species, x + 20, cy - 10, 1, false, kClear, 1 << 20, m.kira);
            const Color tc = m.fainted() ? hex(0xA0A0A8) : ui::kText;
            s.text(x + 56, cy + 2, m.name(), tc, kClear);
            s.text(x + 120, cy + 2, "Lv" + std::to_string(m.level), tc, kClear);
            const std::string hp = m.fainted() ? "めを まわしている" : std::to_string(m.hp) + "/" + std::to_string(m.maxHp());
            s.text(x + w - 12 - Screen::textWidth(hp), cy + 12, hp, tc, kClear);
            if (i == me_) s.text(x + 120, cy + 12, "でている", hex(0x4878C8), kClear);
            ui::statusBadge(s, x + 56, cy + 11, m.status);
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
        if (d.kira) ui::star(s, x + 9 + Screen::textWidth(d.name), y + 5);
        s.text(x + w - 40, y + 6, "Lv" + std::to_string(d.level), ui::kText, ui::kTextShadow);
        drawHpBar(s, x + 14, y + 22, 72, d.hp, d.maxHp);
        ui::statusBadge(s, x + 6, y + h - 1, d.status);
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
        if (d.kira) ui::star(s, x + 9 + Screen::textWidth(d.name), y + 5);
        s.text(x + w - 40, y + 6, "Lv" + std::to_string(d.level), ui::kText, ui::kTextShadow);
        drawHpBar(s, x + 14, y + 20, 74, d.hp, d.maxHp);
        const std::string hpText = std::to_string(d.hp) + "/" + std::to_string(d.maxHp);
        s.text(x + w - 10 - Screen::textWidth(hpText), y + 31, hpText, ui::kText, ui::kTextShadow);
        ui::statusBadge(s, x + 8, y + 30, d.status);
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
        s.roundRect(rx + 11, y + 10, 54, 14, typeColor(md.type), mix(typeColor(md.type), 0, 6));
        s.text(rx + 38 - Screen::textWidth(typeName(md.type)) / 2, y + 13, typeName(md.type), kWhite, kClear);
        s.text(rx + 10, y + 30, "いりょく" + (md.power > 0 ? std::to_string(md.power) : std::string("ー")), ui::kText, ui::kTextShadow);
        // あいてへの きき ぐあい
        if (md.power > 0) {
            const int eff = effectiveness(md.type, disp_[kFoe].visible ? speciesDef(disp_[kFoe].sp).type : Type::Normal);
            if (eff > 100) s.text(rx + 10, y + 46, "◎ばつぐん", hex(0xD84830), kClear);
            else if (eff < 100) s.text(rx + 10, y + 46, "△いまいち", hex(0x5878B8), kClear);
            else s.text(rx + 10, y + 46, "○ふつう", hex(0x808088), kClear);
        }
        const std::string note = moveNote(md);
        if (!note.empty()) s.text(rx + 10, y + 62, note, md.status != Status::None ? statusColor(md.status) : hex(0x9A6A30), kClear);
    }

    // じょうたいへんかの しるし: ちびがみの まわりに ふわふわ でる
    void drawStatusFx(Screen& s, const Disp& d, int cx, int top) const {
        if (!d.visible || d.drop > 0 || d.status == Status::None || (d.appear > 0 && d.appear < 16)) return;
        const Color c = statusColor(d.status);
        for (int i = 0; i < 3; ++i) {
            const int t = (t_ + i * 24) % 72;
            const int x = cx - 24 + i * 22;
            switch (d.status) {
                case Status::Poison:  // あわ
                    blendDisc(s, x, top + 58 - t * 2 / 3, 2 + t / 24, c, 12 - t / 8);
                    break;
                case Status::Burn: {  // ひのこ
                    const int y = top + 60 - t / 2, w = 5 - t / 16;
                    if (w > 0) {
                        s.fillRect(x + (t / 6) % 3 - w / 2, y - w, w, w * 2, hex(0xF07030));
                        s.fillRect(x + (t / 6) % 3 - w / 4, y, std::max(1, w / 2), w, hex(0xFFE080));
                    }
                    break;
                }
                case Status::Shock:  // ぱちっと ひかる
                    if (t < 10) {
                        const int y = top + 10 + i * 18;
                        thickLine(s, x, y, x + 5, y + 6, 2, hex(0xFFE860));
                        thickLine(s, x + 5, y + 6, x, y + 8, 2, hex(0xFFE860));
                        thickLine(s, x, y + 8, x + 5, y + 15, 2, hex(0xFFE860));
                    }
                    break;
                case Status::Sleep: {  // Z Z Z
                    const int x2 = cx + 14 + t / 4, y = top + 12 - t / 3;
                    if (t < 60) s.text(x2, y, t < 24 ? "z" : "Z", hex(0x5060A0), kWhite);
                    break;
                }
                case Status::Chill: {  // ゆきの つぶ
                    const int y = top + t * 5 / 6, x2 = x + static_cast<int>(4 * std::sin(t * 0.15f));
                    s.fillRect(x2 - 2, y, 5, 1, hex(0xE8F8FF));
                    s.fillRect(x2, y - 2, 1, 5, hex(0xE8F8FF));
                    break;
                }
                default: break;
            }
        }
    }

    // ------------------------------------------------------------ メンバー
    GameState g_;
    BattleSetup setup_;
    std::vector<Chibi> foes_;
    int me_ = 0, foe_ = 0;
    Disp disp_[2];
    int atkStage_[2] = {0, 0}, defStage_[2] = {0, 0}, spdStage_[2] = {0, 0};
    bool downThisTurn_[2] = {false, false};  // この ターンに めを まわした がわ
    bool bossHealed_ = false;                // ボスが くすりを つかった
    int foeHeals_ = 0;                       // あいてが かいふくの わざを つかった かず
    int itemTarget_ = -1;                    // くすりを だれに つかうか えらんでいる (ItemId。-1 = いれかえ)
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
    int dango_ = 0, dangoBites_ = 0, tossT_ = 0, wiggle_ = 0, heartsT_ = 0;
    struct MoveAnim {
        bool on = false;
        int side = 0, power = 0, kind = 0, t = 0;  // kind: 0 ダメージ / 1 あがる (じぶん) / 2 さがる (あいて)
        Type type = Type::Normal;
        int length() const { return kind == 0 ? 46 : 36; }
    } anim_;
    int shake_ = 0;
    bool shakeBig_ = false;  // おだんごの アニメ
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
    static inline int alive = 0;
    BattleSceneWrapper(const GameState& g, BattleSetup s) : inner_(g, std::move(s)) { ++alive; }
    ~BattleSceneWrapper() override { --alive; }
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

bool battleActive() { return BattleSceneWrapper::alive > 0; }

const Song& battleSong(BattleKind k) {
    switch (k) {
        case BattleKind::Trainer: return music::trainerBattle();
        case BattleKind::Rival: return music::rival();
        case BattleKind::Magatsu: return music::magatsu();
        case BattleKind::Boss: return music::boss();
        case BattleKind::Legend: return music::legend();
        case BattleKind::Last: return music::lastBoss();
        default: return music::wildBattle();
    }
}

std::unique_ptr<Scene> makeBattle(const GameState& g, BattleSetup setup) {
    return std::make_unique<BattleSceneWrapper>(g, std::move(setup));
}

}  // namespace uri::rpg
