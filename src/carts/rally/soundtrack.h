#pragma once
#include "../../core/audio.h"
#include "match.h"

namespace uri::rally::sound {
// 4/4. The E-G-A pickup comes back at the final and on the podium.
// Leave gaps in the lead so the racket transients stay in front.
inline const Song title{142,true,{
    "@1 v7 q5 o5 l8 e r g a b4 a g | e g r b >d4 <b4 | a r e g a4 b g | d e g e d4 r4 | "
    "e r g a b4 >d e | g4 e d <b4 g4 | a b >c4 <b a g e | d4 g4 r e d b",
    "v8 q6 o2 l8 [e e r b >e4 <b g | c c r g >d4 <g e | a a r >e a4 e <a | d4 a d g4 b d]2",
    "v4 l8 [k h s h r k s h | k r s h k h s16 s16 h]4"}};
inline const Song tour{106,true,{
    "@2 v4 q5 o4 l8 g4 b >d r e4 d | c4 <a4 r e g a | b4 g4 e r d e | g2 r4 d4 | "
    "g4 b >d r e4 g | a4 e4 d c <a g | e4 g a b4 a g | d2 r2",
    "v6 q6 o2 l8 [g4 >d r g4 d4 | <a4 >e r a4 e4 | <e4 b r >e4 <b4 | d4 a r >d4 <a4]2",
    "v2 l8 [k r h r r h s r]8"}};
inline const Song practice{122,true,{
    "@1 v4 q4 o4 l8 [r e g r a4 g e | d4 r g r e d4 | r c e g a4 >c4 | <b4 g4 r2]2",
    "v5 q6 o2 l8 [c4 g r >c4 <g4 | g4 >d r g4 d4 | <a4 >e r a4 e4 | <g4 >d r <b4 g4]2",
    "v3 l8 [k r h h s r h r | k h r h s r h h]4"}};
inline const Song match{144,true,{
    "@1 v4 q5 o4 l8 e r g b r a g e | r d g a b4 r4 | c e r g a4 g e | d4 r a r g d4 | "
    "e r g b r >d <b a | g4 d4 r e g a | b4 a g e4 d4 | r1 "
    "v3 [r b >e4 d4 <b4 | r a >d4 <b4 g4 | r e a4 g4 e4 | d4 r4 r2]2",
    "v6 q6 o2 l8 [e r b e >e4 <b r | g r >d <g b4 >d r | <c r g c >c4 <g r | d4 a r >d <a d r]4",
    "v3 l8 [k h r h s r k h | k r h k s h r h | k h r h s r k h | k r h r s h h h]4"}};
inline const Song finalMatch{158,true,{
    "@2 v5 q6 o4 l8 e r g a b4 >e4 | d4 <b a g4 d4 | e g a b >c4 e4 | d4 <a4 b4 r4 | "
    "e g a b >e4 g4 | a4 g e d4 <b4 | >c4 <b a g4 e4 | f+4 a4 b4 r4",
    "v7 q6 o2 l8 [e b >e <b e b g b | d a >d <a d a f+ a | c g >c <g c g e g | d a >d <a b4 f+4]2",
    "v4 l8 [k h s h k k s h | k r s k r h s h | k h s h r k s h | k k s h k h s16 s16 h]2"}};
inline const Song pressure{166,true,{
    "@0 v4 q4 o4 l8 [e e r b r e g r | f+ f+ r a r d f+ r | e e r g r c e r | d+4 f+4 b4 r4]2",
    "v7 q7 o2 l8 [e e r b e e r b | d d r a d d r a | c c r g c c r g | <b b r >f+ <b b >f+ b]2",
    "v3 l8 [k k r h s r h h | k k r h s h r h]4"}};
inline const Song victory{146,false,{
    "@1 v7 q7 o5 l8 e g a b >e4 d4 | e g b4 >c2",
    "v8 q7 o2 l8 c4 g4 d4 a4 | g4 >d4 c2",
    "v5 l8 k h s h k k s h | k s k4 k2"}};
inline const Song defeat{94,false,{
    "@2 v4 q7 o4 l8 b4 a g e4 d4 | e2 r2",
    "v6 q7 o2 g4 d4 c4 d4 | e2 r2",
    "v2 k4 r4 h4 r4 | k4 r2."}};

inline const Song* courtMusic(const Match& g) {
    if(g.over) return g.win?&victory:&defeat;
    if(!g.duel()) return &practice;
    if(g.matchPoint(true) || g.matchPoint(false) || g.tiebreak()) return &pressure;
    return g.finalCourt?&finalMatch:&match;
}

// String snap, resonance and air occupy separate voices. The opponent is farther away.
inline Sfx strike(const Match& g,bool just) {
    struct Hit { float snap,tail,body,air,seconds,gain; };
    static constexpr Hit hits[]={
        {690,185,285,2350,.080f,.32f}, // topspin
        {490,145,210,5100,.125f,.23f}, // slice
        {365,780,235,1250,.140f,.23f}, // lob
        {570, 85,205,3100,.155f,.42f}, // drive
        {960, 75,245,4200,.160f,.46f}, // smash
        {430,275,175,1050,.055f,.19f}, // drop
        {830,310,365,2600,.050f,.31f}  // volley
    };
    const Hit h=g.service?Hit{805,125,265,3550,.116f,.38f}:hits[g.shot.kind];
    float v=h.gain*(g.shot.incoming?.70f:1.f);
    Sfx s={{0,{0,h.snap,h.tail,h.seconds*.72f,v*.78f,Wave::Pulse25}},
           {0,{1,h.body,65,h.seconds,v*1.24f,Wave::Triangle}},
           {0,{2,h.air,420,h.seconds*.78f,v*.55f,Wave::Noise}}};
    if(just) s.push_back({4,{0,1175,1760,.095f,.16f,Wave::Pulse12}});
    return s;
}
inline Sfx bounce(Surface surface) {
    if(surface==Grass) return {{0,{1,205,90,.047f,.17f,Wave::Triangle}},
                               {0,{2,980,360,.04f,.07f,Wave::Noise}}};
    if(surface==Clay) return {{0,{1,245,95,.087f,.21f,Wave::Triangle}},
                              {0,{2,2150,530,.10f,.09f,Wave::Noise}}};
    return {{0,{1,330,105,.073f,.26f,Wave::Triangle}},
            {0,{2,3100,720,.024f,.09f,Wave::Noise}}};
}
inline void score(Audio& a,const Match& g,bool won,bool important) {
    if(!g.over) {
        if(won) a.play({{0,{0,659,0,.08f,.21f,Wave::Pulse25}},
                        {5,{0,988,0,.13f,.20f,Wave::Pulse25}}});
        else a.play({{0,{0,392,294,.09f,.18f,Wave::Triangle}},
                     {6,{0,247,196,.16f,.24f,Wave::Triangle}}});
        if(g.gameWon) a.play({{11,{0,won?1319.f:165.f,0,.25f,.19f,Wave::Pulse25}}});
    }
    if(!g.duel()) return;
    float v=g.over?.29f:g.gameWon || important?.21f:.105f;
    a.play({{1,{2,560,1800,.24f,v,Wave::Noise}},
            {9,{2,1700,850,.35f,v,Wave::Noise}},
            {13,{2,1150,440,.37f,v*.60f,Wave::Noise}}});
    if(g.over || g.gameWon)
        a.play({{37,{2,1320,520,.55f,v*.48f,Wave::Noise}}});
}
} // namespace uri::rally::sound
