#pragma once
#include "../../core/audio.h"
#include <algorithm>

namespace uri::gravity::sound {
// All tracks loop on a bar boundary. Song objects live as long as the audio cache.
inline const Song orbit{104,true,{
    "@1 v8 q6 o5 l8 e r b r >c4 <b a | g r e r d2 | e g b >d c4 <b g | a g e d e2",
    "@5 v10 q7 o2 l8 [c g >e <g d a >f+ <a e b >g <b a e >c <e]2",
    "v5 l8 [k r h r s r h h]4"}};
inline const Song flight{132,true,{
    "@1 v9 o4 l8 q5 e g b >e r d <b g | a >c e g e4 d <b | g b >d g r e d <b | a g f+ d e4 r4 | "
    "e g b >e r g e d | c e a g e d c <a | b >d g b a4 g d | e d <b a g4 e4",
    "@5 v11 o2 q6 l8 [e b >e <b e b >e <b c g >c <g c g >c <g g d >g <d g d >g <d d a >d <a d a >d <a]2",
    "v7 l8 [k h r h s h k h k h k h s r h h]4"}};
inline const Song danger{160,true,{
    "@0 v9 o5 l8 q4 [e r f e r b- a f]2 [d r e d r a g e]2",
    "@5 v12 o2 l8 [e e b e f e b e]2 [d d a d e d a d]2",
    "v8 l8 [k h k h s h k s]4"}};
inline const Song rush{174,true,{
    "@2 v8 o5 l8 q6 c e g >c <b g e d | e g b >e d c <b g | a >c e a g4 e c | d e g b >c4 <g4",
    "@5 v12 o2 l8 c g c g c g c g e b e b e b e b a e a e a e a e g d g d g d g d",
    "v8 l8 [k h s h k k s h]4"}};
inline const Song finish{146,false,{
    "@1 v10 o5 l16 c e g >c e8 g8 c2",
    "@5 v12 o3 l8 c g >c e g2"}};
inline void shift(Audio& a,bool clockwise) {
    float lo=clockwise?180.f:940.f, hi=1120.f-lo;
    a.play({{0,{0,lo,hi,.18f,.24f,Wave::Pulse25}},
            {2,{1,lo*.5f,hi*.5f,.20f,.18f,Wave::Triangle}},
            {0,{2,600,120,.12f,.09f,Wave::Noise}}});
}
inline void sparkle(Audio& a,int chain) {
    constexpr float notes[]={392,494,587,784,988,1175,1568,1976};
    float f=notes[std::clamp(chain-1,0,7)];
    a.play({{0,{0,f,0,.09f,.23f,Wave::Pulse25}},
            {4,{1,f*1.5f,0,.16f,.18f,Wave::Pulse12}}});
}
inline void fanfare(Audio& a) {
    Sfx tones;
    for (float f:{523.f,659.f,784.f,1047.f,1319.f,1568.f})
        tones.push_back({tones.empty()?0:4,{1,f,0,.18f,.28f,Wave::Pulse25}});
    a.play(tones);
}
}
