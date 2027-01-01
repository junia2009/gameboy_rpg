// 音楽と 効果音
#pragma once
#include "../../core/audio.h"
#include "stage.h"

namespace uri::ray::sound {

// よっつの おと (ソ ド レ ミ → g >c d e) が レイの テーマ。どの ほしの 曲にも かくれている
inline const Song title{104, true, {
    "@2 v8 q7 o4 l8 g4 >c4 d4 e4 | g4. f+ e2 | d4 e d c4 <a4 | b2. r4 | g4 >c4 d4 e4 | a4. g e4 c4 | d4 c <b >d4 g4 | c1^4 r2.",
    "v8 q7 o2 l8 [c g >c <g]2 [c a >d <a]2 [<a >e a e]2 [<g >d g d]2 [c g >c <g]2 [<f >c f c]2 [<g >d g d]2 [c g >c <g]4",
    "v3 l8 [r2 r4 h h]7 [r1]2",
    "@1 v3 q6 o4 l8 [e g >c <g]2 [f+ a >d <a]2 [c e a e]2 [<b >d g d]2 [e g >c <g]2 [c f a f]2 [<b >d g d]2 [e g >c <g]4"}};
inline const Song map{96, true, {
    "@1 v5 q6 o5 l8 c4 e g f+4 d4 | e2 r4 <g >c | d4 f a g4 e4 | d2. r4 | e4 g >c <b4 g4 | a4 f+ d e4 c4 | <a >c d f e4 d4 | c2. r4",
    "v6 q6 o2 l4 [c >c <g >c <]2 [d >d <a >d <]1 [<g >g d g]1 c >c <g >c < d >d <a >d < <f >f c f c >c <g >c",
    "v2 l8 [r h r h r h h h]8"}};
inline const Song aegis{140, true, {
    "@1 v7 q5 o4 l8 r g >c d e4 g4 | f+ e d4 e4 r4 | r c e g a4 g e | d4. e d4 r4 | r <g >c d e4 g4 | a g e4 >c4 <r4 | b a g e d4 e4 | c2 r2 |"
    "r e f g a4 >c4 | <b a g4 e2 | r d e f g4 b4 | a4 g4 e2 | r <g >c d e4 g4 | a b >c <a g4 e4 | f4 e d c4 <b4 | >c2 r2",
    "v8 q5 o2 l8 [c >c < g >c <]4 [<a >a e a]2 [<g >g d g]2 [c >c < g >c <]2 [<f >f c f]2 [<g >g d g]2 [c >c < g >c <]2 "
    "[<f >f c f]2 [c >c < g >c <]2 [<g >g d g]2 [<a >a e a]2 [c >c < g >c <]2 [<f >f c f]2 [<g >g d g]2 [c >c < g >c <]2",
    "v4 l8 [k h s h k k s h]15 k h s h s s s s",
    "@0 v3 q4 o4 l8 [r e r e]4 [r c r c]2 [r <b r b >]2 [r e r e]2 [r c r c]2 [r <b r b >]2 [r e r e]2 [r c r c]2 [r e r e]2 [r <b r b >]2 [r c r c]2 [r e r e]2 [r c r c]2 [r <b r b >]2 [r e r e]2"}};
inline const Song nereis{118, true, {
    "@2 v6 q6 o4 l8 g4 >c d4 e r4 | g4 e c4 <a r4 | f4 a >c4 d r4 | <b2 r4 g4 | g4 >c d4 e r4 | a4 g e4 c r4 | d4 e f4 e d4 | c2 r2",
    "v7 q5 o2 l8 [c4 g >c <g4 r4 | <a4 >e a e4 r4 | <f4 >c f c4 r4 | <g4 >d g d4 r4]2",
    "v3 l8 [k r h s r h k h | k r h s r s h h]4",
    "@1 v3 q3 o4 l8 [r e g r e g r r | r c e r c e r r | r f a r f a r r | r d g r d g r r]2"}};
inline const Song yumeyuki{92, true, {
    "@1 v5 q7 o5 l8 g4 e c d4 e4 | <b2. r4 | >c4 <a f g4 a4 | e2. r4 | g4 >c d e4 g4 | f4 d <b >c4 <a4 | f4 a >c <b4 >d4 | c2. r4",
    "v6 q7 o2 l4 a >e a e | <e b >e <b | <f >c f c | c g >c <g | a >e a e | <d a >d <a | <g >d g d | c g >c <g",
    "v2 l8 [k r h r s r h r]8",
    "@0 v2 q6 o5 l8 [c e a e]2 [<b >e g e]2 [<a >c f c]2 [<g >c e c]2 [c e a e]2 [<a >d f d]2 [<b >d g d]2 [c e g e]2"}};
inline const Song hephais{150, true, {
    "@2 v6 q5 o4 l8 a r a >c r <a g e | g r g a r g e d | f r f a r >c <a f | e4 g+4 b4 r4 | a r a >c r <a >d c | <b r g b r >d <b g | >c <a f a g+ e g+ b | a4 r4 a r r4",
    "v8 q5 o2 l8 [a a >a <a]2 [g g >g <g]2 [f f >f <f]2 [e e >e <e]2 [a a >a <a]2 [g g >g <g]2 [f f >f <f e e >e <e]1 [a a >a <a]2",
    "v4 l8 [k k s h k h s s]8",
    "@0 v3 q3 o3 l16 [a r a r >c r c r e r e r c r c r <]1 [g r g r b r b r >d r d r <b r b r]1 [f r f r a r a r >c r c r <a r a r]1 [e r e r g+ r g+ r b r b r g+ r g+ r]1 [a r a r >c r c r e r e r c r c r <]1 [g r g r b r b r >d r d r <b r b r]1 [f r f r a r a r e r e r g+ r g+ r]1 [a r a r >c r c r e r e r c r c r <]1"}};
inline const Song nox{84, true, {
    "@2 v5 q7 o4 l8 e4 b4 a g4. | f+2 r2 | e4 >c4 <b a4. | b2 r2 | >d4 c <b a4 g4 | f+4 g a b4 d+4 | e4 g b >e4 d <b | e2 r2",
    "v7 q7 o2 l8 [e b >e <b]2 [<b >f+ b f+]2 [<a >e a e]2 [<b >f+ b f+]2 [c g >c <g]2 [<b >f+ b f+]2 [<a >e a e]1 [<b >f+ b f+]1 [e b >e <b]2",
    "v2 l8 [k r r h r r s r]8"}};
inline const Song memory{88, true, {
    "@2 v5 q7 o5 l4 g e d c | <a2 g2 | a >c d e | d1 | g e d c | <a2 >e2 | d c <b >d | c1",
    "v5 q8 o3 l2 c <g | f c | f a | g1 | >c <g | f >c | <f g | c1",
    "", "@1 v2 q5 o4 l8 [e g >c <g]2 [c f a f]2 [c f a f]2 [<b >d g d]2 [e g >c <g]2 [c f a f]2 [c f a f <b >d g d]1 [e g >c <g]2"}};
inline const Song elysion{126, true, {  // 第2部: まだ しらない ほしの うた
    "@2 v6 q7 o5 l8 e4 d <b g4 a4 | b4. a g2 | >c4 <b g e4 g4 | a2. r4 | >e4 d <b g4 a4 | b4 >d4 g4 f+ e | d4 c <b a4 >d4 | <g2. r4",
    "v7 q6 o2 l8 [g >d g d <]2 [<e >b >e <b]2 [c g >c <g]2 [<d >a >d <a]2 [g >d g d <]2 [<e >b >e <b]2 [<d >a >d <a]2 [g >d g d <]2",
    "v3 l8 [k h r h s h r h]8",
    "@1 v3 q4 o4 l8 [r g b g]2 [r e g e]2 [r e g e]2 [r f+ a f+]2 [r g b g]2 [r e g e]2 [r f+ a f+]2 [r g b g]2"}};
inline const Song brontes{146, true, {
    "@1 v7 q5 o4 l8 d d r f d r a4 | g f e f d4 r4 | d d r f a r >c4 | <a+ a g a f4 r4 | a+ a+ r a g r f4 | a g f e d4 a4 | g g f f e e c+ c+ | d4 r4 d2",
    "v8 q4 o2 l8 [d d >d <d]4 [d d >d <d]4 [<a+ a+ >a+ <a+ >]2 [d d >d <d]2 [<g g >g <g >]1 [<a a >a <a >]1 [d d >d <d]2",
    "v5 l8 [k r k s r k s r | k r k s s16 s16 s h h]4",
    "@0 v3 q3 o4 l16 [d r a r]8 [d r a r]8 [d r f r]4 [d r a r]4 [c+ r e r]4 [d r a r]4"}};
inline const Song labyrinth{100, true, {
    "@2 v5 q6 o4 l8 e4 g+4 a4 b4 | >c4 <b a g+2 | r4 a4 >c4 e4 | d+4 c <a b2 | e4 g+4 a4 b4 | >d4 c <b a4 f4 | e4 a g+ f4 d4 | e2 r2",
    "v6 q7 o2 l4 a >e a e < | e b >e <b | f >c f c < | e b >e <b | a >e a e < | d a >d <a | f >c <e b | a >e <a r",
    "v3 l8 [k r r h r h r r | s r r h r r h r]4",
    "@0 v2 q3 o5 l16 [e r r c r r <a r >]2 [e r r <b r r g+ r >]2 [f r r c r r <a r >]2 [e r r <b r r g+ r >]2 [e r r c r r <a r >]2 [f r r d r r <a r >]2 [f r r c r r <a r >]1 [e r r <b r r g+ r >]1 [e r r c r r <a r >]2"}};
inline const Song nightShield{152, true, {
    "@2 v7 q5 o4 l8 a4 e a >c4 <b a | g+4 e g+ b2 | f4 >c <a f4 a >c | <b2 r4 e4 | a4 e a >c4 d e | f4 e d c4 <a4 | b4 >c <b a4 g+4 | a2 r2",
    "v8 q4 o2 l8 [a a >a <a >c <a >a <a]1 [e e >e <e g+ e >e <e]1 [f f >f <f a f >f <f]1 [e e >e <e g+ e >e <e]1 [a a >a <a >c <a >a <a]1 [d d >d <d f d >d <d]1 [e e >e <e g+ e >e <e]1 [a a >a <a >c <a >a <a]1",
    "v5 l8 [k h k s k h s h]7 k k s k s s s16 s16 s",
    "@1 v3 q3 o4 l8 [r c e c]2 [r <b >e <b >]2 [r c f c]2 [r <b >e <b >]2 [r c e c]2 [r d f d]2 [r <b >e <b >]2 [r c e c]2"}};
inline const Song lastBoss{172, true, {  // よるの たて。さいごに ソ ド レ ミ が もどってくる
    "@2 v7 q5 o4 l8 a a r e a4 b4 | >c c <b a g+4 e4 | a a r e >c4 d4 | e d c <b >c4 <a4 | f f r a >c4 <a4 | g g r b >d4 <b4 | g4 >c4 d4 e4 | e d c <b g+ b e g+",
    "v8 q4 o2 l8 [a a >a <a]2 [e e >e <e]2 [a a >a <a]2 [a a >a <a]2 [f f >f <f]2 [g g >g <g]2 [c c >c <c]2 [e e >e <e]2",
    "v5 l8 [k k s k k s s h]7 k s k s s16 s16 s s s",
    "@1 v3 q3 o4 l8 [r c e c]2 [r <b >e <b >]2 [r c e c]2 [r c e c]2 [r c f c]2 [r d g d]2 [r e g e]2 [r <b >e <b >]2"}};
inline const Song boss{164, true, {
    "@2 v7 q5 o4 l8 e e r e g4 e4 | f f r f a4 f4 | e e r e b4 g4 | a+ a g f e4 r4 | e e r e g4 b4 | >c4 <b a g4 a4 | b4 g e f4 d+4 | e2 r e d+ e",
    "v8 q5 o2 l8 [e e >e <e e e >d <e]1 [f f >f <f f f >c <f]1 [e e >e <e e e >d <e]1 [f f >f <f e e >e <e]1 [e e >e <e e e >d <e]1 [a a >a <a a a >g <a]1 [b b >b <b b b >a <b]1 [e e >e <e e e e e]1",
    "v5 l8 [k k s k k k s h]7 k s k s s16 s16 s s s"}};
inline const Song echoBoss{158, true, {  // レイの テーマの うらがえし
    "@1 v7 q6 o5 l8 e4 d c <g4 a4 | b4 >c d <a4 r4 | >e4 d c <g4 >c4 | d4 e f e4 r4 | g4 f e c4 <a4 | >d4 c <a f4 a4 | b4 >d g f4 d4 | e4 c4 <a4 b4",
    "v8 q5 o2 l8 [a a >a <a a >a <a >a <]1 [f f >f <f f >f <f >f <]1 [c c >c <c c >c <c >c <]1 [g g >g <g g >g <g >g <]1 [a a >a <a a >a <a >a <]1 [d d >d <d d >d <d >d <]1 [g g >g <g g >g <g >g <]1 [e e >e <e e >e <e >e <]1",
    "v5 l8 [k h s h k k s h | k h s k k h s s16 s16]4",
    "@0 v3 q4 o4 l8 [r c e r c e r c]1 [r c f r c f r c]1 [r e g r e g r e]1 [r d g r d g r d]1 [r c e r c e r c]1 [r d f r d f r d]1 [r d g r d g r d]1 [r e g+ r e g+ r e]1"}};
// そらの たび: 前作 HOVER DODGE の フェーズ1 (WALLS) の アレンジ。テンポ100・Am F C G・2ぶおんぷの ベース・
// NEARで うかびあがる 16ぶの アルペジオは もとの まま。さいごに レイの テーマ (ソ ド レ ミ) が かさなる
inline const Song flight{100, true, {
    // アルペジオ → うた → うた2 → やまば
    "@1 v5 q6 l16 o4 a >c e a >c <a e c c e a >c e c <a e | o4 f a >c f a f c <a a >c f a >c <a f c | o5 c e g >c e c <g e e g >c e g e c <g | o4 g b >d g b g d <b b >d g b >d <b g d |"
    "@2 v7 q7 o5 l8 e4. a >c4 <b a | a4. g f4 c4 | e4. g >c4 <b g | d2. r4 |"
    "e4. a >c4 d e | c4. <a f4 a4 | g4 >c d e4. r | d4 <b g a4 b4 |"
    "@1 e a >c e4 d c <b | a4 f a >c4. r | <g >c d e g4 e4 | d4. <b g4 a b",
    "v8 q7 o2 l2 [a >e | <f >c | c g | <g >d <]2 q5 l8 [[a a a >a <]2 [f f f >f <]2 > [c c c >c <]2 < [g g g >g <]2]2",
    "v4 l8 [k h h h k h h h]7 k h h h k h s s [k h s h k h s h]7 k h s h s16 s16 s16 s16 s s",
    "@0 v3 q8 o4 l1 e | f | e | d | q5 l16 [o3 a >c e a >c <a e c c e a >c e c <a e | o3 f a >c f a f c <a a >c f a >c <a f c | o4 c e g >c e c <g e e g >c e g e c <g | o3 g b >d g b g d <b b >d g b >d <b g d]3"}};
inline const Song talk{88, true, {
    "@1 v4 q7 o5 l8 c4 e4 d c4. | <a4 >c4 <g2 | f4 a >c <b4 g4 | a2 g2",
    "v5 q8 o3 l2 c <a | f g | f g | f g", "v1 l4 [r h r h]4"}};
inline const Song ending{84, true, {
    "@2 v7 q8 o4 l4 g >c d e | g2 e2 | f e d c | d2. r4 | <g >c d e | a2 g2 | f e d g | c1 | e f g >c | <b2 g2 | a g f e | d2. r4 | <g >c d e | a2 >c2 | <b a g d | c1",
    "v7 q8 o3 l2 c <a | >c <a | f g | g b >| c <a | f >c | <f g | >c1 | c e | e <a | f f+ | g1 | >c <a | f a | g g | c1",
    "v2 l8 [r4 h h r4 h h]16",
    "@1 v3 q6 o4 l8 [e g >c <g c e a e]2 [c f a f <b >d g d]1 [<b >d g d d g b g]1 [e g >c <g c e a e]1 [c f a f e g >c <g]1 [c f a f <b >d g d]1 [e g >c <g]2 [e g >c <g e g b g]1 [e g b g c e a e]1 [c f a f c f+ a f+]1 [<b >d g d]2 [e g >c <g c e a e]1 [c f a f c e a e]1 [<b >d g d]2 [e g >c <g]2"}};
inline const Song clear{144, false, {"@1 v8 q6 o4 l8 g >c d e g4 e g | >c2.", "v8 q6 o2 l8 c4 g4 >c4 <g4 | c2.", "v5 l8 k h s h k s s s | k4 r2"}};

inline const Song* stageSong(int node) {
    if (node == bossOf(5)) return &echoBoss;
    if (node == bossOf(9)) return &lastBoss;
    if (isBossNode(node)) return &boss;
    static const Song* const songs[] = {&aegis, &nereis, &yumeyuki, &hephais, &nox, &memory, &elysion, &brontes, &labyrinth, &nightShield};
    return songs[worldOf(node)];
}

inline const Sfx& of(int id) {
    static const std::vector<Sfx> all = [] {
        std::vector<Sfx> v(kSnds);
        auto n = [](int ch, float f, float to, float d, float vol, Wave w = Wave::Pulse50) { return Tone{ch, f, to, d, vol, w}; };
        v[SJump] = {{0, n(0, 330, 720, .13f, .30f)}};
        v[SFlap] = {{0, n(2, 2400, 900, .07f, .22f, Wave::Noise)}, {0, n(0, 420, 620, .07f, .16f, Wave::Pulse25)}};
        v[SStomp] = {{0, n(0, 520, 180, .09f, .36f)}, {4, n(0, 700, 1050, .09f, .30f)}};
        v[SPulse] = {{0, n(1, 980, 220, .18f, .30f, Wave::Pulse25)}, {0, n(2, 5000, 900, .12f, .18f, Wave::Noise)}};
        v[SCharge] = {{0, n(1, 660, 0, .05f, .2f)}, {3, n(1, 990, 0, .08f, .24f)}};
        v[SHit] = {{0, n(0, 300, 160, .07f, .32f)}};
        v[SHurt] = {{0, n(0, 460, 110, .24f, .38f, Wave::Pulse75)}, {0, n(2, 900, 300, .12f, .28f, Wave::Noise)}};
        v[SSeed] = {{0, n(0, 1175, 0, .04f, .20f)}, {3, n(0, 1568, 0, .08f, .20f)}};
        v[SMedal] = {{0, n(0, 784, 0, .07f, .3f)}, {5, n(0, 1047, 0, .07f, .3f)}, {5, n(0, 1319, 0, .07f, .3f)}, {5, n(0, 1568, 0, .22f, .32f)}};
        v[SHeart] = {{0, n(0, 660, 0, .06f, .24f)}, {4, n(0, 880, 0, .06f, .24f)}, {4, n(0, 1175, 0, .12f, .24f)}};
        v[SBreak] = {{0, n(2, 1400, 300, .16f, .38f, Wave::Noise)}, {0, n(0, 200, 90, .1f, .24f)}};
        v[SSpring] = {{0, n(0, 260, 1200, .22f, .32f, Wave::Pulse25)}};
        v[SShot] = {{0, n(1, 880, 330, .09f, .22f, Wave::Pulse12)}};
        v[SDash] = {{0, n(2, 700, 4200, .26f, .34f, Wave::Noise)}, {0, n(1, 220, 700, .2f, .26f)}};
        v[SBubble] = {{0, n(1, 500, 900, .1f, .22f, Wave::Triangle)}, {6, n(1, 700, 1300, .14f, .24f, Wave::Triangle)}};
        v[SDawn] = {{0, n(1, 523, 0, .1f, .28f)}, {6, n(1, 784, 0, .1f, .28f)}, {6, n(1, 1047, 0, .1f, .28f)}, {6, n(1, 1568, 2093, .4f, .3f)}, {0, n(2, 6000, 800, .5f, .2f, Wave::Noise)}};
        v[SLevel] = {{0, n(0, 523, 0, .08f, .32f)}, {6, n(0, 659, 0, .08f, .32f)}, {6, n(0, 784, 0, .08f, .32f)}, {6, n(0, 1047, 0, .28f, .34f)}, {0, n(1, 659, 0, .28f, .24f)}};
        v[SCheck] = {{0, n(0, 784, 0, .08f, .28f)}, {6, n(0, 1175, 0, .2f, .3f)}};
        v[SGoal] = {{0, n(0, 1047, 2093, .3f, .3f)}};
        v[SKo] = {{0, n(0, 600, 100, .6f, .4f)}, {14, n(0, 300, 70, .5f, .3f)}};
        v[SBossHit] = {{0, n(0, 240, 130, .1f, .4f, Wave::Pulse25)}, {0, n(2, 3000, 1000, .06f, .24f, Wave::Noise)}};
        v[SBossDown] = {{0, n(2, 1200, 120, .9f, .5f, Wave::Noise)}, {0, n(0, 400, 50, .9f, .36f)}};
        v[SBump] = {{0, n(0, 150, 100, .06f, .26f)}};
        v[SSplash] = {{0, n(2, 3600, 700, .18f, .26f, Wave::Noise)}};
        v[SFreeze] = {{0, n(1, 1800, 2600, .08f, .2f, Wave::Pulse12)}, {4, n(1, 2400, 1600, .12f, .2f, Wave::Pulse12)}};
        v[SSleep] = {{0, n(1, 500, 250, .4f, .26f, Wave::Triangle)}, {16, n(1, 400, 180, .5f, .26f, Wave::Triangle)}};
        v[SPlink] = {{0, n(1, 1900, 0, .04f, .26f, Wave::Pulse25)}, {3, n(1, 2500, 0, .1f, .22f, Wave::Pulse25)}};
        v[SRadio] = {{0, n(1, 1200, 0, .03f, .16f)}, {5, n(1, 1500, 0, .04f, .16f)}};
        v[SSwitch] = {{0, n(1, 700, 1000, .06f, .2f)}};
        v[SNo] = {{0, n(1, 160, 0, .08f, .24f)}};
        v[SWarn] = {{0, n(1, 880, 0, .06f, .28f)}, {8, n(1, 880, 0, .06f, .28f)}};
        v[SGun] = {{0, n(1, 1320, 420, .06f, .22f, Wave::Pulse25)}, {0, n(2, 4200, 1600, .04f, .16f, Wave::Noise)}};
        v[SShotgun] = {{0, n(2, 2600, 300, .16f, .34f, Wave::Noise)}, {0, n(1, 300, 110, .1f, .26f)}};
        v[SRifle] = {{0, n(1, 2100, 260, .12f, .26f, Wave::Pulse12)}, {0, n(2, 6000, 900, .1f, .24f, Wave::Noise)}};
        v[SLaunch] = {{0, n(1, 180, 420, .1f, .32f)}, {0, n(2, 900, 400, .08f, .22f, Wave::Noise)}};
        v[SBlast] = {{0, n(2, 1100, 110, .36f, .42f, Wave::Noise)}, {0, n(1, 170, 45, .26f, .34f)}};
        v[SMissile] = {{0, n(2, 900, 3000, .2f, .2f, Wave::Noise)}, {0, n(1, 520, 880, .08f, .18f, Wave::Pulse25)}, {4, n(1, 620, 980, .08f, .18f, Wave::Pulse25)}};
        v[SRail] = {{0, n(1, 2600, 90, .34f, .32f, Wave::Pulse12)}, {0, n(2, 7000, 500, .3f, .3f, Wave::Noise)}};
        v[SBeat] = {{0, n(1, 1047, 0, .03f, .14f, Wave::Pulse25)}};
        v[SWarp] = {{0, n(1, 400, 1800, .16f, .24f, Wave::Triangle)}, {8, n(1, 1800, 700, .16f, .22f, Wave::Triangle)}};
        v[SGust] = {{0, n(2, 900, 2600, .34f, .14f, Wave::Noise)}};
        v[SThunder] = {{0, n(2, 5000, 200, .4f, .4f, Wave::Noise)}, {0, n(1, 220, 60, .3f, .26f)}};
        v[SEchoStep] = {{0, n(1, 784, 0, .05f, .2f, Wave::Triangle)}, {4, n(1, 1047, 0, .05f, .2f, Wave::Triangle)}, {4, n(1, 1319, 0, .12f, .2f, Wave::Triangle)}};
        return v;
    }();
    return all[static_cast<size_t>(id)];
}

}  // namespace uri::ray::sound
