// しんかいの 曲と 効果音。(もとの Web 版には 音が ないので、ぜんぶ 書きおろし)
#pragma once
#include <algorithm>
#include "../../core/audio.h"

namespace uri::othello::sound {

// 4/4。どの トラックも 8 小節で そろえる
inline const Song title{76, true, {
    "@5 v10 q8 o5 l4 d2 f a | g2. e | f2 d c | d1 | a2 >c <a | g2 e g | f e d c | d1",
    "@5 v9 q7 o2 l8 [d a >d f d <a d a]2 <b- >f b- >d <b- f <b- >f a e a >c <a e <a >e"
    " [<f >c f a f c <f >c]1 g d g b- g d c g d a >d f d <a d a [d a >d f d <a d a]1",
    "v3 l4 [h r h r]8",
    "@1 v3 q8 o4 l16 [a r f r d r f r]4 [g r d r <b- r >d r]2 [e r c r <a r >c r]2"
    " [f r c r <a r >c r]2 [g r d r <b- r >d r]1 [g r e r c r e r]1 [a r f r d r f r]4"}};

inline const Song match{96, true, {
    "@1 v6 q7 o5 l8 d4 a g f4 e d | e4 c4 <a2 | >d4 f a g4 f e | d1 | "
    "f4 >c <b- a4 g f | g4 e4 c2 | d4 e f e4 c <a | >d1",
    "@5 v10 q6 o2 l8 [d d >d <d d a >d <a]1 [<a a >a <a a >e a e]1 [d d >d <d d a >d <a]2"
    " [<b- b- >b- <b- b- >f b- f]1 [c c >c <c c g >c <g]1 [<a a >a <a a >e a e]1 [d d >d <d d a >d <a]1",
    "v4 l8 [k h h h s h h h]8",
    "@0 v3 q4 o4 l16 [d a f a]4 [c a e a]4 [d a f a]8 [d b- f b-]4 [c g e g]4 [c a e a]4 [d a f a]4"}};

inline const Song nushi{126, true, {
    "@2 v6 q7 o4 l8 d4. e- d4 <a4 | >d4. f e-2 | g4. f e-4 d4 | c+2 <a2 | "
    ">a4. b- a4 f4 | g4. a- g4 e-4 | f e- d c+ d4 <a4 | >d1",
    "@5 v12 q5 o2 l8 [d d r d e- d r d]4 [d d r d e- d r d]2 [<a a r a b- a r a>]1 [d d r d e- d r d]1",
    "v6 l8 [k r k h s r h k]8",
    "@0 v3 q3 o4 l16 [d f a f]8 [e- g b- g]4 [c+ e a e]4 [d f a f]4 [e- g b- g]4 [c+ e a e]4 [d f a f]4"}};

inline const Song win{132, false, {
    "@1 v9 q7 o5 l8 d f a >d <a >d f4 | d2", "@5 v11 o3 l4 d a d <a | >d2", "", "@0 v4 o4 l8 f a >d f d f a4 | f2"}};
inline const Song lose{80, false, {
    "@5 v10 q8 o4 l4 a f e- d | c+2 d2", "@5 v10 o2 l2 d b- | a d"}};

// 石を おく「ぽちゃん」と、うらがえる 数だけ あがっていく あわの 音
inline void place(Audio& a, int flipped) {
    static constexpr float notes[] = {587, 698, 880, 1047, 1175, 1397, 1760, 2093};
    Sfx s{{0, {0, 320, 880, .09f, .30f, Wave::Triangle}}, {0, {2, 900, 300, .05f, .10f, Wave::Noise}}};
    for (int i = 0; i < std::min(flipped, 8); ++i)
        s.push_back({i ? 4 : 7, {1, notes[i], notes[i] * 1.06f, .10f, .17f, Wave::Pulse25}});
    a.play(s);
}
inline void pass(Audio& a) {
    a.play({{0, {0, 440, 330, .16f, .22f, Wave::Triangle}}, {10, {0, 330, 220, .22f, .22f, Wave::Triangle}}});
}
inline void dive(Audio& a) {
    a.play({{0, {2, 300, 1600, .55f, .13f, Wave::Noise}}, {0, {0, 180, 90, .6f, .22f, Wave::Triangle}},
            {12, {1, 500, 900, .07f, .12f, Wave::Triangle}}, {7, {1, 620, 1100, .07f, .12f, Wave::Triangle}},
            {6, {1, 740, 1300, .07f, .10f, Wave::Triangle}}});
}
inline void awaken(Audio& a) {
    a.play({{0, {0, 70, 55, 1.2f, .5f, Wave::Triangle}}, {0, {2, 120, 60, 1.f, .25f, Wave::Noise}},
            {40, {1, 147, 0, .9f, .26f, Wave::Pulse12}}, {16, {0, 156, 0, .9f, .26f, Wave::Pulse12}},
            {28, {1, 220, 880, 1.f, .22f, Wave::Pulse25}}});
}

}  // namespace uri::othello::sound
