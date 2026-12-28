// よふかしデパートの きょくと こうかおん
#pragma once
#include "../../core/audio.h"
#include "game.h"

namespace uri::depart::sound {

// よるの デパート。1しょうせつ = 4ぶおんぷ 4つ。トラックの ながさは テストで そろっているか みている
inline const Song title{92, true, {
    "@2 v8 q6 o5 l8 e4 g b a4 g e | d4 e g e2 | c4 e a g4 e c | <b4 >d f+ d2 | "
    "e4 g b >c4 <b g | a4 b a g2 | f+4 a >c <b4 a f+ | e2 r2",
    "v8 q6 o2 l4 [e >e <b >e <]1 a >e <g >d | <a >e <e >c | <b >f+ <b >d+ | <e >e <c >c | <a >e <e >d | <f+ >e <b >d+ | <e >e <e r",
    "v3 l8 [h r h r h r h h]8",
    "@1 v4 q4 o4 l8 [r g r b r g r b]1 [r a r >c r <a r >c <]1 [r e r a r e r a]1 [r f+ r b r f+ r b]1 "
    "[r g r b r g r >c <]1 [r e r a r e r g]1 [r f+ r a r f+ r a]1 [r g r b r g r4]1"}};
inline const Song food{112, true, {
    "@1 v7 q5 o5 l8 c r e g a g e r | f r a >c <b a g r | e r g >c <b g e r | d e f d g4 r4 | "
    "c r e g a g e r | f a >c d c <a f r | e g >c <g f e d r | c4 e4 c4 r4",
    "v8 q5 o2 l8 [c r g r e r g r]1 [f r >c r <a r >c r <]1 [c r g r e r g r]1 [g r >d r <b r >d r <]1 "
    "[c r g r e r g r]1 [f r >c r <a r >c r <]1 [c r g r g r b r]1 [c r g r c4 r4]1",
    "v4 l8 [k h s h k h s h]7 k h s h k s s r"}};
inline const Song toys{126, true, {
    "@0 v7 q4 o5 l8 g g e c d d <b g | >c d e f g4 r4 | a a f d e e c <a | b >c d <b >c4 r4 | "
    "g e g e >c4 <g4 | f d f d a4 f4 | e c e g f d <b g | >c4 <g4 >c4 r4",
    "v8 q4 o2 l8 [c g e g]2 [c g e g]2 [d a f a]2 [g >d <b >d <]1 c g c r [c g e g]2 [d a f a]2 [c g e g]1 [g >d <b >d <]1 c g g g c4 r4",
    "v4 l8 [k h h s k h s h]7 k s k s k4 r4"}};
inline const Song wear{88, true, {
    "@2 v7 q7 o4 l8 a4 >c e d4 c <a | g+4 b >d c4 <b g+ | a4 >c f e4 c <a | b2 g+4 r4 | "
    ">e4 d c d4 c <a | f4 a >c <b4 a f | e4 g+ b >d4 <b g+ | a2 r2",
    "v8 q6 o2 l4 [a >e <]2 [e >e <]2 [a >e <]1 [f >c <]1 [e >e <]2 [a >e <]2 [d a]2 [e b]2 a >e <a r",
    "v3 l8 [k r h r s r h r]7 k r h r s h h r"}};
inline const Song volt{136, true, {
    "@1 v6 q4 o4 l8 e r e g r e b r | a r g e r d e r | e r e g r b >d r | <b a g f+ g a b r | "
    ">e r e d r <b a r | g r a b r g e r | d e f+ g a b >c <a | b4 r e r4 r4",
    "v8 q5 o2 l8 [e e >e <e e >e <e e]2 [c c >c <c c >c <c c]1 [d d >d <d d >d <d d]1 [e e >e <e e >e <e e]2 [c c >c <c d d >d <d]1 [e e >e <e e4 r4]1",
    "v4 l8 [k h k s h k s h]7 k h k s s s r r"}};
inline const Song antique{76, true, {
    "@2 v7 q7 o4 l8 d4 f a g4 f d | e4 g b- a2 | f4 a >d c4 <a f | e4 c+ e d4 r4",
    "v8 q7 o2 l4 d a d a | c g <a >e | d a f >c | <a >e <d r",
    "v3 l4 [k r s r]3 k r s s"}};
inline const Song boss{152, true, {
    "@1 v7 q5 o4 l8 a r a >c <a r e r | f r f a f r c r | d r d f a r >c r | <b g+ e g+ b4 r4 | "
    ">a r a g e r c r | f r f e c r <a r | b >c d e f d <b g+ | a4 >e4 <a4 r4",
    "v9 q5 o2 l8 [a a >a <a a a >a <a <]1 [>f f >f <f f f >f <f <]1 > [d d >d <d d d >d <d]1 [e e >e <e e e >e <e]1 "
    "[a a >a <a a a >a <a]1 [f f >f <f f f >f <f]1 [e e >e <e e e >e <e]1 a a >a <a a4 r4",
    "v5 l8 [k h s h k k s h]7 k k s k s s s s"}};
// ぬしとの たいけつ。おおどけいより すこし おどけた ちょうし
inline const Song nushi{144, true, {
    "@1 v7 q5 o5 l8 d r d f e d c+ e | d r <a r >d4 r4 | f r f a g f e g | f r c r f4 r4 | "
    "g r g b- a g f a | g f e d c+4 <a4 | >d <a >d f e c+ <a >e | d4 <a4 >d4 r4",
    "v9 q5 o2 l8 [d r a r f r a r]2 [f r >c r <a r >c r <]2 [g r >d r <b- r >d r <]1 [a r >e r c+ r e r <]2 d r a r d4 r4",
    "v5 l8 [k h s h k h s h]3 k h s h k s s s [k h s h k h s h]3 k k s s k4 s4"}};
inline const Song dawn{84, true, {
    "@2 v8 q7 o5 l4 c e g e | f a g2 | e g >c <b | a g f2 | e g c e | d f <b >d | c <a >f d | c2 r2",
    "v7 q7 o2 l4 c g >c <g | f >c <c g | c g e b | f >c <f >c | <c g <a >e | <g >d <g >d | <f >c <g >d | <c g c r",
    "v1 l4 [r r r r]8"}};

// ちいさな おみせ: なかまが ふえるほど にぎやかに きこえる ように みじかい くりかえしに
inline const Song home{104, true, {
    "@2 v7 q6 o5 l8 c4 e g e4 c4 | d4 f a f4 d4 | e g >c4 <b g e4 | d4 g4 c4 r4 | a4 >c <a g4 e4 | f4 a f e4 c4 | d e f d b4 g4 | >c4 <g4 c4 r4",
    "v8 q5 o2 l4 c >e <g >e < | d >f <a >f < | c >e <a >e < | g >d <c g | f >c <c >c < | f >c <a >e < | d a g b | c g c r",
    "v2 l8 [k r h r s r h h]8"}};

inline const Song* forFloor(int f) {
    static const Song* zone[] = {&food, &toys, &wear, &volt, &antique};
    return f >= kRoof ? &boss : zone[(f - 1) / 2];
}

inline Sfx make(Snd s) {
    const auto P = Wave::Pulse25, Q = Wave::Pulse50, N = Wave::Noise, T = Wave::Triangle;
    switch (s) {
        case Snd::Step: return {{0, {2, 900, 500, .025f, .05f, N}}};
        case Snd::Swing: return {{0, {2, 2400, 900, .06f, .14f, N}}};
        case Snd::Hit: return {{0, {2, 1400, 300, .09f, .34f, N}}, {0, {1, 320, 90, .09f, .4f, T}}};
        case Snd::Hurt: return {{0, {0, 420, 130, .16f, .36f, Q}}, {0, {2, 700, 200, .1f, .22f, N}}};
        case Snd::Kill: return {{0, {0, 520, 1040, .08f, .28f, P}}, {5, {0, 1040, 1560, .1f, .22f, P}}};
        case Snd::Pick: return {{0, {0, 784, 0, .06f, .28f, P}}, {4, {0, 1175, 0, .1f, .28f, P}}};
        case Snd::Coin: return {{0, {0, 988, 0, .05f, .28f, Q}}, {4, {0, 1319, 0, .16f, .28f, Q}}};
        case Snd::Eat: return {{0, {2, 1600, 700, .05f, .2f, N}}, {7, {2, 1600, 700, .05f, .2f, N}}, {8, {0, 660, 990, .14f, .26f, P}}};
        case Snd::Throw: return {{0, {0, 500, 1100, .12f, .18f, P}}};
        case Snd::Boom: return {{0, {2, 900, 80, .35f, .5f, N}}, {0, {1, 160, 45, .3f, .5f, T}}};
        case Snd::Flash: return {{0, {0, 1800, 2600, .12f, .22f, P}}, {3, {2, 6000, 3000, .15f, .16f, N}}};
        case Snd::Warp: return {{0, {0, 400, 1500, .14f, .22f, Q}}, {8, {0, 1500, 700, .14f, .18f, Q}}};
        case Snd::Level: return {{0, {0, 523, 0, .08f, .3f, P}}, {5, {0, 659, 0, .08f, .3f, P}}, {5, {0, 784, 0, .08f, .3f, P}}, {5, {0, 1047, 0, .3f, .32f, P}}};
        case Snd::Stairs: return {{0, {1, 392, 0, .09f, .3f, T}}, {7, {1, 494, 0, .09f, .3f, T}}, {7, {1, 587, 0, .09f, .3f, T}}, {7, {1, 784, 0, .2f, .3f, T}}};
        case Snd::Alarm: return {{0, {0, 440, 0, .14f, .3f, Q}}, {10, {0, 349, 0, .14f, .3f, Q}}, {10, {0, 440, 0, .14f, .3f, Q}}, {10, {0, 349, 0, .2f, .3f, Q}}};
        case Snd::Tick: return {{0, {0, 2093, 0, .03f, .26f, P}}, {8, {0, 1568, 0, .03f, .26f, P}}};
        case Snd::Tock: return {{0, {1, 110, 50, .28f, .55f, T}}, {0, {2, 600, 120, .2f, .36f, N}}};
        case Snd::Wind: return {{0, {2, 1200, 3800, .2f, .2f, N}}};
        case Snd::Craft: return {{0, {0, 880, 0, .05f, .24f, P}}, {5, {0, 1109, 0, .05f, .24f, P}}, {5, {0, 1319, 1760, .18f, .26f, P}}};
        case Snd::Miss: return {{0, {0, 900, 600, .07f, .14f, P}}};
        case Snd::Zap: return {{0, {0, 2400, 200, .1f, .22f, Wave::Pulse12}}, {4, {0, 2000, 300, .1f, .2f, Wave::Pulse12}}};
        case Snd::Reveal: return {{0, {0, 300, 1400, .1f, .32f, Q}}, {6, {0, 1400, 900, .2f, .26f, Q}}};
        case Snd::Join: return {{0, {0, 523, 0, .1f, .3f, P}}, {7, {0, 659, 0, .1f, .3f, P}}, {7, {0, 784, 0, .1f, .3f, P}}, {7, {0, 659, 0, .08f, .26f, P}}, {5, {0, 1047, 0, .4f, .34f, P}}};
        case Snd::StarUp: return {{0, {0, 784, 0, .06f, .3f, Q}}, {5, {0, 988, 0, .06f, .3f, Q}}, {5, {0, 1175, 0, .06f, .3f, Q}}, {5, {0, 1568, 0, .3f, .32f, Q}}};
        case Snd::Shiny: return {{0, {0, 2093, 0, .06f, .22f, Wave::Pulse12}}, {5, {0, 2637, 0, .06f, .22f, Wave::Pulse12}}, {5, {0, 3136, 0, .06f, .22f, Wave::Pulse12}}, {5, {0, 4186, 0, .3f, .22f, Wave::Pulse12}}};
        case Snd::Cutin: return {{0, {2, 400, 6000, .5f, .22f, N}}, {0, {1, 98, 392, .5f, .4f, T}}, {24, {0, 784, 0, .07f, .3f, P}}, {6, {0, 1047, 0, .07f, .3f, P}}, {6, {0, 1319, 0, .35f, .34f, P}}};
        case Snd::Burst: return {{0, {2, 1500, 60, .7f, .55f, N}}, {0, {1, 220, 35, .6f, .6f, T}}, {5, {0, 900, 120, .4f, .3f, Q}}};
    }
    return {};
}
// かんないほうそうの 「ピンポンパンポン」
inline const Sfx& chime() {
    static const Sfx s = {{0, {0, 659, 0, .4f, .26f, Wave::Triangle}}, {20, {0, 831, 0, .4f, .26f, Wave::Triangle}},
                          {20, {0, 988, 0, .4f, .26f, Wave::Triangle}}, {20, {0, 1319, 0, .7f, .26f, Wave::Triangle}}};
    return s;
}
inline const Sfx& over() {
    static const Sfx s = {{0, {0, 440, 0, .2f, .28f, Wave::Pulse50}}, {14, {0, 392, 0, .2f, .28f, Wave::Pulse50}},
                          {14, {0, 330, 0, .2f, .28f, Wave::Pulse50}}, {14, {0, 262, 196, .7f, .28f, Wave::Pulse50}}};
    return s;
}

}  // namespace uri::depart::sound
