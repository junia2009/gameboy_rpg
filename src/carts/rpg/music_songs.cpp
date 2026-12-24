#include "music.h"

// ちいきの きょく・ボスせん・イベントの きょく (すべて この ゲームの ための オリジナル)。
// トラック: メロディ / ベース / ドラム / ばんそう。1ぎょうは 2〜4しょうせつ。

namespace uri::rpg::music {

// ---------------------------------------------------------------- やしろの ぬし との しょうぶ
const Song& boss() {
    static const Song s{172, true, {
        "o5 l8 @2 v12 q6"
        "d8 a8 a4 g8 f8 e8 f8 | d4 f8 a8 >d4 c8< a8 | b-4 a8 g8 f8 g8 a8 b-8 | g4 e8 g8 >c4< b-8 g8 |"
        "a8 >d8 d4 c8 d8 f8 d8< | b-8 >d8 d4< b-8 a8 g8 b-8 | a4 >c+8< a8 e8 a8 >c+8 e8< | a2 r8 a8 g8 e8 |"
        "f4 a8 >c8 f4 e8 d8< | g4 >c8 e8 g4 e8 c8< | >d4< b-8 g8 b-4 a8 g8 | a8 f8 d8 f8 a4 f4 |"
        "b-8 a8 b-8 >d8 f4 d8< b-8 | >c8< b-8 >c8 e8 g4 e8 c8< | >c+4< a8 >c+8 e4 c+8< a8 | a8 a8 r8 a8 a4 r4 |",
        "v11"
        "o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 | o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 |"
        "o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 | o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 | o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |",
        "v9 [k8 k8 s8 h8 k8 k8 s8 h16 h16]16",
        "@1 v6 q5"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 |"
        "o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 | o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- まがつしゅう
const Song& magatsu() {
    static const Song s{144, true, {
        "o5 l8 @1 v12 q6"
        "e4. f8 e4 <b4> | a4 g8 f8 c4 f4 | e8 e8 r8 g8 b4 g8 e8 | f8 a8 >c8< a8 f4 r4 |"
        "e8 f8 a8 b8 >c4< b4 | a4 >c8< b8 a8 e8 c8 e8 | f4 a8 f8 c8 f8 a8 >c8< | b4. a8 g8 f8 e4 |"
        "a8 r8 a8 b8 >c4 e4< | >e8 c8< b8 a8 e4 a4 | f8 r8 f8 a8 >c4 f4< | >f8 e8 c8< a8 f2 |"
        "d4 f8 a8 >d4< a8 f8 | e4 a8 >c8 e4 c8< a8 | f8 a8 >c8 f8 e8 c8< a8 f8 | e4 g+8 b8 e4 r4 |",
        "v11"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 |"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 |"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 |"
        "o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |"
        "o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 | o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 |"
        "o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 | o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 |"
        "o3 d8 r8 d8 a8 d8 r8 a8 o4 d8 | o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 |"
        "o2 f8 r8 f8 o3 c8 o2 f8 r8 o3 c8 f8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |",
        "v7 [k8 h8 h8 k8 s8 h8 k8 h8]16",
        "@1 v6 q5"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 |"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 |"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 c8 r8 e8 r8 c8 r8 e8 |"
        "r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |"
        "r8 o4 c8 r8 e8 r8 c8 r8 e8 | r8 o4 c8 r8 e8 r8 c8 r8 e8 |"
        "r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 | r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 |"
        "r8 o4 f8 r8 a8 r8 f8 r8 a8 | r8 o4 c8 r8 e8 r8 c8 r8 e8 |"
        "r8 o4 a8 r8 o5 c8 r8 o4 a8 r8 o5 c8 | r8 o4 a-8 r8 b8 r8 a-8 r8 b8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ミナモの テーマ
const Song& rival() {
    static const Song s{156, true, {
        "o5 l8 @2 v12 q6"
        "b8 g8 d8 g8 b4 >d4< | a8 f+8 d8 f+8 a4 b8 a8 | g8 e8 b8 g8 >e4 d8< b8 | >c4< b8 a8 g4 e4 |"
        "d8 g8 b8 >d8 g4 f+8 e8< | >d4 c8< b8 a4 f+4 | e8 g8 >c8 e8 d8 c8< b8 g8 | a2 r8 d8 e8 f+8 |"
        "g4. a8 b4 g4 | f+4. g8 f+4 d4 | e8 f+8 g8 a8 >c4< b8 a8 | b4 g8 b8 >d2< |"
        ">c8 c8< b8 a8 e4 a4 | >d8 d8 c8< b8 a4 f+4 | g8 a8 b8 >d8 g4 d8< b8 | a4 f+8 a8 d4 r4 |",
        "v11"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 | o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 | o2 b8 o3 b8 o2 b8 o3 b8 o2 b8 o3 b8 o2 b8 o3 b8 |"
        "o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |",
        "v9 [k8 h8 s8 h8 k8 k8 s8 h8]16",
        "@1 v6 q5"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 | o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 |"
        "o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- でんせつの ちびがみ
const Song& legend() {
    static const Song s{132, true, {
        "o5 l8 @2 v12 q7"
        "a2 >e4 d8 c8< | >c4< b8 a8 e2 | f4 a8 >c8 f2< | >e4 d8 c8< b2 |"
        ">c4 e4 a4 e8 c8< | >d4 f4 a4 f8 d8< | >e2 d4 c4< | b1 |"
        ">c8 c8 r8 c8 f4 c8< a8 | >d8 d8 r8 d8 g4 d8< b8 | >e4 c8 e8 a4 g8 e8< | >c4< a4 e4 a4 |"
        "d8 f8 a8 >d8 f4 d8< a8 | f8 a8 >c8 f8 a4 f8 c8< | >e4 g+4 b4 g+8 e8< | >e2< r2 |",
        "v11"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 | o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 | o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 o3 d8 o4 d8 | o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 | o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |",
        "v9 [k8 k16 k16 s8 k8 k8 k8 s8 s8]16",
        "@1 v6 q5"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 |"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 |"
        "o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 | o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 | o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ヤソマガ
const Song& lastBoss() {
    static const Song s{176, true, {
        "o5 l8 @2 v12 q6"
        "c8 g8 >c8< g8 e-8 g8 c8 e-8 | a-8 >c8 e-8 c8< a-4 g8 a-8 | b-8 >d8 f8 d8< b-4 a-8 b-8 | g8 b8 >d8< b8 g4 d4 |"
        ">c8 c8< b-8 >c8 e-4 d8 c8< | >c8< a-8 f8 a-8 >c4 f4< | >d4< b8 g8 d8 g8 b8 >d8< | >g2< r8 g8 a-8 b8 |"
        ">c4 e-8 c8< a-8 >c8 e-8 a-8< | >d4 f8 d8< b-8 >d8 f8 b-8< | >g4 e-8 c8 g4 a-8 g8< | >e-8 d8 c8< g8 e-4 g4 |"
        ">f4 c8< a-8 f8 a-8 >c8 f8< | >e-4 c8< a-8 e-8 a-8 >c8 e-8< | >d8 d8 r8 d8 f4 d8< b8 | g8 g8 r8 g8 g4 r4 |",
        "v11"
        "o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 | o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 |"
        "o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 | o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 | o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 |"
        "o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 | o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 o3 c8 o4 c8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 | o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 o2 a-8 o3 a-8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |",
        "v9 [k8 k16 k16 s8 k8 k8 k8 s8 s8]16",
        "@1 v6 q5"
        "o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 | o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 |"
        "o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 | o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 |"
        "o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 | o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 |"
        "o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 | o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 |"
        "o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 | o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 o3 b-16 o4 d16 f16 b-16 |"
        "o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 | o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 o4 c16 e-16 g16 o5 c16 |"
        "o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 o4 f16 a-16 o5 c16 f16 | o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 o3 a-16 o4 c16 e-16 a-16 |"
        "o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 | o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 o3 g16 b16 o4 d16 g16 |",
    }};
    return s;
}

// ---------------------------------------------------------------- あさひの うた
const Song& ending() {
    static const Song s{84, true, {
        "o5 l8 @2 v11 q8"
        "c4 f4 a4. g8 | g4 e4 c2 | d4 f4 a4 >d4< | b-4 a8 g8 f2 |"
        "a4 >c4 f4. e8< | >d4< b-4 f4 b-4 | b-4 a8 g8 a4 b-4 | g2. r4 |"
        ">d4. c8< a4 f4 | >c4.< a8 e4 a4 | b-4 >d4 f4 d4< | >c2< a4 f4 |"
        "g4 b-4 >d4 c8< b-8 | >c4 e4 g4 e8 c8< | a4 g8 f8 c4 f4 | f2. r4 |",
        "v10"
        "o2 f2 o3 c2 | o3 c2 g2 |"
        "o3 d2 a2 | o2 b-2 o3 f2 |"
        "o2 f2 o3 c2 | o2 b-2 o3 f2 |"
        "o2 g2 o3 d2 | o3 c2 g2 |"
        "o3 d2 a2 | o2 a2 o3 e2 |"
        "o2 b-2 o3 f2 | o2 f2 o3 c2 |"
        "o2 g2 o3 d2 | o3 c2 g2 |"
        "o2 f2 o3 c2 | o2 f2 o3 c2 |",
        "v7 [k4 h8 h8 s4 h4]16",
        "@1 v6 q5"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 |"
        "o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- おまつりの まち
const Song& matsuri() {
    static const Song s{132, true, {
        "o5 l8 @1 v12 q6"
        "a8 a16 b16 a8 f+8 d4 f+4 | a8 b8 >d8< b8 a2 | b8 >d8 d8< b8 g4 b4 | a8 b8 a8 e8 a4 r4 |"
        "f+8 f+16 a16 a8 b8 >d4< a4 | b8 a8 f+8 d8 f+4 b4 | a8 e8 a8 b8 >e4< a4 | >d8 d8 r8 d8< a4 r4 |"
        "b4. a8 b8 >d8 d4< | a4. f+8 a8 b8 a4 | g8 e8 g8 b8 >e4 d8< b8 | a4 b8 a8 e4 r4 |"
        "f+8 b8 b4 >d8< b8 f+4 | g8 b8 >d4< b8 a8 g4 | e8 a8 a8 b8 >c+4 e4< | >d4< a8 b8 d4 r4 |",
        "v11"
        "o3 d4 a4 o4 d4 o3 a4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o2 g4 o3 d4 g4 d4 | o2 a4 o3 e4 a4 e4 |"
        "o3 d4 a4 o4 d4 o3 a4 | o2 b4 o3 f+4 b4 f+4 |"
        "o2 a4 o3 e4 a4 e4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o2 g4 o3 d4 g4 d4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o2 e4 b4 o3 e4 o2 b4 | o2 a4 o3 e4 a4 e4 |"
        "o2 b4 o3 f+4 b4 f+4 | o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 | o3 d4 a4 o4 d4 o3 a4 |",
        "v7 [k8 s16 s16 k8 s8 k8 k8 s8 h8]16",
        "@1 v6 q5"
        "r8 o4 f+8 r8 a8 r8 f+8 r8 a8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o3 b8 r8 o4 d8 r8 o3 b8 r8 o4 d8 | r8 o4 c+8 r8 e8 r8 c+8 r8 e8 |"
        "r8 o4 f+8 r8 a8 r8 f+8 r8 a8 | r8 o4 d8 r8 f+8 r8 d8 r8 f+8 |"
        "r8 o4 c+8 r8 e8 r8 c+8 r8 e8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o3 b8 r8 o4 d8 r8 o3 b8 r8 o4 d8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 c+8 r8 e8 r8 c+8 r8 e8 |"
        "r8 o4 d8 r8 f+8 r8 d8 r8 f+8 | r8 o3 b8 r8 o4 d8 r8 o3 b8 r8 o4 d8 |"
        "r8 o4 c+8 r8 e8 r8 c+8 r8 e8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ほのおの やま と とうげ
const Song& mountain() {
    static const Song s{126, true, {
        "o5 l8 @1 v12 q7"
        "d4 a8 g8 a4 f8 d8 | e4 g8 e8 c4 e4 | f8 g8 a8 >d8< a4 f4 | >c4< a8 f8 c4 f4 |"
        "g8 b-8 >d8< b-8 g4 b-4 | a4 f8 d8 a2 | g8 e8 c8 e8 g4 >c4< | a4 >c+4 e4 r4< |"
        ">c4.< a8 f8 a8 >c8 f8< | >e4 c8< g8 e4 g4 | >d4.< b-8 g8 b-8 >d8 g8< | >f4 d8< a8 f4 a4 |"
        "b-4 >d8 f8 d4< b-4 | >c4 e8 g8 e4 c4< | >d8 c8< a8 g8 a8 f8 e8 d8 | d2. r4 |",
        "v11"
        "o3 d4 a4 o4 d4 o3 a4 | o3 c4 g4 o4 c4 o3 g4 |"
        "o3 d4 a4 o4 d4 o3 a4 | o2 f4 o3 c4 f4 c4 |"
        "o2 g4 o3 d4 g4 d4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o3 c4 g4 o4 c4 o3 g4 | o2 a4 o3 e4 a4 e4 |"
        "o2 f4 o3 c4 f4 c4 | o3 c4 g4 o4 c4 o3 g4 |"
        "o2 g4 o3 d4 g4 d4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o2 b-4 o3 f4 b-4 f4 | o3 c4 g4 o4 c4 o3 g4 |"
        "o3 d4 a4 o4 d4 o3 a4 | o3 d4 a4 o4 d4 o3 a4 |",
        "v9 [k4 k8 k8 s4 k8 k8]16",
        "@1 v5 q7"
        "o4 f2 a2 | o4 e2 g2 |"
        "o4 f2 a2 | o4 a2 o5 c2 |"
        "o3 b-2 o4 d2 | o4 f2 a2 |"
        "o4 e2 g2 | o4 c+2 e2 |"
        "o4 a2 o5 c2 | o4 e2 g2 |"
        "o3 b-2 o4 d2 | o4 f2 a2 |"
        "o4 d2 f2 | o4 e2 g2 |"
        "o4 f2 a2 | o4 f2 a2 |",
    }};
    return s;
}

// ---------------------------------------------------------------- たたらの かなづち
const Song& mine() {
    static const Song s{118, true, {
        "o5 l8 @1 v12 q6"
        "e8 r8 e8 g8 e4 <b4> | e8 r8 g8 b8 a8 g8 e4 | a8 r8 a8 >c8< a4 e4 | g8 b8 g8 e8 b4 r4 |"
        "c8 e8 g8 >c8< g4 e4 | d8 f+8 a8 >d8< a4 f+4 | g8 e8 r8 e8 g8 a8 b4 | e2 r2 |"
        "b4 g8 b8 >d4< b4 | a4 f+8 a8 >d4< a4 | >c8< a8 e8 a8 >c4< a4 | b8 g8 e8 g8 b4 g4 |"
        ">c4< g8 e8 c4 g4 | >d4< a8 f+8 d4 a4 | b8 a8 g8 e8 g4 b4 | e4 r4 e4 r4 |",
        "v11"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |"
        "o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |"
        "o3 c8 r8 c8 g8 c8 r8 g8 o4 c8 | o3 d8 r8 d8 a8 d8 r8 a8 o4 d8 |"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |"
        "o2 g8 r8 g8 o3 d8 o2 g8 r8 o3 d8 g8 | o3 d8 r8 d8 a8 d8 r8 a8 o4 d8 |"
        "o2 a8 r8 a8 o3 e8 o2 a8 r8 o3 e8 a8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |"
        "o3 c8 r8 c8 g8 c8 r8 g8 o4 c8 | o3 d8 r8 d8 a8 d8 r8 a8 o4 d8 |"
        "o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 | o2 e8 r8 e8 b8 e8 r8 b8 o3 e8 |",
        "v7 [k8 h8 s8 h16 h16 k8 h8 s4]16",
        "@1 v6 q5"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |"
        "r8 o4 c8 r8 e8 r8 c8 r8 e8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |"
        "r8 o4 e8 r8 g8 r8 e8 r8 g8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |"
        "r8 o3 b8 r8 o4 d8 r8 o3 b8 r8 o4 d8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o4 c8 r8 e8 r8 c8 r8 e8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |"
        "r8 o4 e8 r8 g8 r8 e8 r8 g8 | r8 o4 f+8 r8 a8 r8 f+8 r8 a8 |"
        "r8 o4 g8 r8 b8 r8 g8 r8 b8 | r8 o4 g8 r8 b8 r8 g8 r8 b8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- かざはやの はら
const Song& wind() {
    static const Song s{140, true, {
        "o5 l8 @2 v11 q7"
        "g4. e8 g8 >c8 d4< | b4. g8 d4 g4 | >c4.< a8 e8 a8 >c8 e8< | >f4 e8 c8< a2 |"
        ">g4. e8 c4< g4 | >d4. c8< b4 g4 | a8 >c8 f8 e8 c4< a4 | g2. r4 |"
        ">e4 c8 e8 a4 e4< | >e4< b8 g8 b4 g4 | >c4< a8 >c8 f4 c4< | >e4 d8 c8< g4 >c4< |"
        "a4 >c8 d8 c4< a4 | g4 >c8 e8 d8 c8< g4 | f8 a8 >c8 f8 a4 f4< | >d4< b8 g8 g4 r4 |",
        "v11"
        "o3 c4 g4 o4 c4 o3 g4 | o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 | o2 f4 o3 c4 f4 c4 |"
        "o3 c4 g4 o4 c4 o3 g4 | o2 g4 o3 d4 g4 d4 |"
        "o2 f4 o3 c4 f4 c4 | o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 | o2 e4 b4 o3 e4 o2 b4 |"
        "o2 f4 o3 c4 f4 c4 | o3 c4 g4 o4 c4 o3 g4 |"
        "o2 f4 o3 c4 f4 c4 | o3 c4 g4 o4 c4 o3 g4 |"
        "o2 f4 o3 c4 f4 c4 | o2 g4 o3 d4 g4 d4 |",
        "v7 [k8 h8 s8 h8 k8 h8 s8 h8]16",
        "@1 v6 q5"
        "o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- しらゆき
const Song& snow() {
    static const Song s{80, true, {
        "o5 l8 @2 v9 q8"
        "a4 >c4 f2< | >e4 c4< g2 | f4 a4 >d4.< a8 | >c4< a4 e2 |"
        "d4 f4 b-4 >d4< | >c4< a4 f2 | g8 a8 b-4 a4 g4 | g2. r4 |"
        ">f2 e4 d4< | >e2 c4< a4 | >d4< b-4 f4 b-4 | a2 f4 c4 |"
        "b-4 a8 g8 d4 g4 | a4 >c4 e2< | >d4 c8< b-8 f4 b-4 | g2 e4 c4 |",
        "v10"
        "o2 f2 o3 c2 | o3 c2 g2 |"
        "o3 d2 a2 | o2 a2 o3 e2 |"
        "o2 b-2 o3 f2 | o2 f2 o3 c2 |"
        "o2 g2 o3 d2 | o3 c2 g2 |"
        "o3 d2 a2 | o2 a2 o3 e2 |"
        "o2 b-2 o3 f2 | o2 f2 o3 c2 |"
        "o2 g2 o3 d2 | o2 a2 o3 e2 |"
        "o2 b-2 o3 f2 | o3 c2 g2 |",
        "v7 [h4 r4 h4 h8 h8]16",
        "@1 v6 q5"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |"
        "o4 d8 a8 f8 a8 o5 d8 o4 a8 f8 a8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o3 g8 o4 d8 o3 b-8 o4 d8 g8 d8 o3 b-8 o4 d8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o3 b-8 o4 f8 d8 f8 b-8 f8 d8 f8 | o4 c8 g8 e8 g8 o5 c8 o4 g8 e8 g8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- つきみの よる
const Song& moon() {
    static const Song s{92, true, {
        "o5 l8 @2 v10 q7"
        "f+4. b8 >c+4 d4< | b4 g8 e8 b2 | >d4 c+8< b8 f+4 b4 | a4 f+8 a8 >c+2< |"
        "b4 >d4 g4 d4< | >f+4 d8< a8 f+2 | g4 b4 >e4.< b8 | >c+2< a4 r4 |"
        ">d4.< b8 g4 b4 | >c+4.< a8 e4 a4 | b4 >d4 f+4 d4< | b2 f+4 r4 |"
        "e4 g4 b4 >e4< | >d4< b4 g4 d4 | c+4 f+4 a4 f+4 | b2. r4 |",
        "v10"
        "o2 b2 o3 f+2 | o2 e2 b2 |"
        "o2 b2 o3 f+2 | o2 f+2 o3 c+2 |"
        "o2 g2 o3 d2 | o3 d2 a2 |"
        "o2 e2 b2 | o2 f+2 o3 c+2 |"
        "o2 g2 o3 d2 | o2 a2 o3 e2 |"
        "o2 b2 o3 f+2 | o2 b2 o3 f+2 |"
        "o2 e2 b2 | o2 g2 o3 d2 |"
        "o2 f+2 o3 c+2 | o2 b2 o3 f+2 |",
        "v7 [k4 h8 h8 s4 h4]16",
        "@1 v6 q5"
        "o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 | o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 |"
        "o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 | o4 f+8 o5 c+8 o4 a8 o5 c+8 f+8 c+8 o4 a8 o5 c+8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 | o4 f+8 o5 c+8 o4 a8 o5 c+8 f+8 c+8 o4 a8 o5 c+8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 | o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 |"
        "o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o4 f+8 o5 c+8 o4 a8 o5 c+8 f+8 c+8 o4 a8 o5 c+8 | o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- よみの さか
const Song& yomi() {
    static const Song s{72, true, {
        "o5 l8 @0 v9 q8"
        "a2 e2 | >c2< b4 a4 | f2 a4 >c4< | b2. r4 |"
        ">e2 c4< a4 | >f2 d4< a4 | g+2 b4 e4 | a2. r4 |",
        "v10"
        "o2 a2 o3 e2 | o2 a2 o3 e2 |"
        "o2 f2 o3 c2 | o2 e2 b2 |"
        "o2 a2 o3 e2 | o3 d2 a2 |"
        "o2 e2 b2 | o2 a2 o3 e2 |",
        "v7 [r1]8",
        "@1 v5 q7"
        "o4 c2 e2 | o4 c2 e2 |"
        "o4 a2 o5 c2 | o4 a-2 b2 |"
        "o4 c2 e2 | o4 f2 a2 |"
        "o4 a-2 b2 | o4 c2 e2 |",
    }};
    return s;
}

// ---------------------------------------------------------------- あさひの みや
const Song& dawn() {
    static const Song s{104, true, {
        "o5 l8 @2 v11 q7"
        "e4 g4 >c4. d8< | >c4< a8 f8 a2 | g4 e4 c4 e4 | d4 g4 b2 |"
        ">c4 e4 a4 g8 e8< | >e4< b4 g4 b4 | a4 >c4 f4 e8 d8< | >d2< b4 r4 |"
        ">c4.< a8 f4 a4 | >d4.< b8 g4 b4 | >e4.< b8 g4 b4 | >c4< a4 e4 a4 |"
        "a8 >c8 f8 a8 g4 f4< | >g4 d4< b4 >d4< | >e4 d8 c8< g4 e4 | c2. r4 |",
        "v11"
        "o3 c4 g4 o4 c4 o3 g4 | o2 f4 o3 c4 f4 c4 |"
        "o3 c4 g4 o4 c4 o3 g4 | o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 | o2 e4 b4 o3 e4 o2 b4 |"
        "o2 f4 o3 c4 f4 c4 | o2 g4 o3 d4 g4 d4 |"
        "o2 f4 o3 c4 f4 c4 | o2 g4 o3 d4 g4 d4 |"
        "o2 e4 b4 o3 e4 o2 b4 | o2 a4 o3 e4 a4 e4 |"
        "o2 f4 o3 c4 f4 c4 | o2 g4 o3 d4 g4 d4 |"
        "o3 c4 g4 o4 c4 o3 g4 | o3 c4 g4 o4 c4 o3 g4 |",
        "v7 [k8 h8 s8 h8 k8 h8 s8 h8]16",
        "@1 v5 q7"
        "o4 e2 g2 | o4 a2 o5 c2 |"
        "o4 e2 g2 | o3 b2 o4 d2 |"
        "o4 c2 e2 | o4 g2 b2 |"
        "o4 a2 o5 c2 | o3 b2 o4 d2 |"
        "o4 a2 o5 c2 | o3 b2 o4 d2 |"
        "o4 g2 b2 | o4 c2 e2 |"
        "o4 a2 o5 c2 | o3 b2 o4 d2 |"
        "o4 e2 g2 | o4 e2 g2 |",
    }};
    return s;
}

// ---------------------------------------------------------------- たかまがはら
const Song& heaven() {
    static const Song s{116, true, {
        "o5 l8 @2 v11 q7"
        "a4 f+8 a8 >d4 e4< | >c+4< a8 >c+8 e2< | >d4 c+8< b8 f+4 b4 | b4 >d4 g4 f+8 e8< |"
        ">f+4 d8 f+8 a4 f+4< | >e4 c+8 e8 a4 e4< | >d4< b8 g8 b4 >d4< | >c+2 e4 r4< |"
        ">f+4. d8< b4 >d4< | >c+4.< a8 f+4 a4 | b4 >d8 g8 d4< b4 | a4 >d8 f+8 a4 f+4< |"
        ">e4< b8 g8 e4 g4 | a4 >c+8 e8 a4 g4< | >f+4 e8 d8< a4 f+4 | d2. r4 |",
        "v11"
        "o3 d4 a4 o4 d4 o3 a4 | o2 a4 o3 e4 a4 e4 |"
        "o2 b4 o3 f+4 b4 f+4 | o2 g4 o3 d4 g4 d4 |"
        "o3 d4 a4 o4 d4 o3 a4 | o2 a4 o3 e4 a4 e4 |"
        "o2 g4 o3 d4 g4 d4 | o2 a4 o3 e4 a4 e4 |"
        "o2 b4 o3 f+4 b4 f+4 | o2 f+4 o3 c+4 f+4 c+4 |"
        "o2 g4 o3 d4 g4 d4 | o3 d4 a4 o4 d4 o3 a4 |"
        "o2 e4 b4 o3 e4 o2 b4 | o2 a4 o3 e4 a4 e4 |"
        "o3 d4 a4 o4 d4 o3 a4 | o3 d4 a4 o4 d4 o3 a4 |",
        "v7 [k4 h8 h8 s4 h4]16",
        "@1 v6 q5"
        "o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o3 b8 o4 f+8 d8 f+8 b8 f+8 d8 f+8 | o4 f+8 o5 c+8 o4 a8 o5 c+8 f+8 c+8 o4 a8 o5 c+8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |"
        "o4 e8 b8 g8 b8 o5 e8 o4 b8 g8 b8 | o3 a8 o4 e8 c+8 e8 a8 e8 c+8 e8 |"
        "o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 | o4 d8 a8 f+8 a8 o5 d8 o4 a8 f+8 a8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ためしの とう
const Song& tower() {
    static const Song s{160, true, {
        "o5 l8 @2 v12 q6"
        "a8 a8 >c8< a8 >e4 c4< | >e8 d8 c8< b8 a4 e4 | g8 b8 >d8< b8 g4 b4 | >d8 c8< b8 a8 g4 d4 |"
        "f8 a8 >c8 f8 e4 c4< | >c8< a8 f8 a8 >c4 f4< | >e4< b8 g+8 e4 g+4 | b8 b8 r8 b8 b4 r4 |",
        "v11"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 | o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 | o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 | o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 | o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |",
        "v9 [k8 h8 s8 h8 k8 k8 s8 h8]8",
        "@1 v6 q5"
        "o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 | o3 a8 o4 e8 c8 e8 a8 e8 c8 e8 |"
        "o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 | o3 g8 o4 d8 o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 |"
        "o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 | o4 f8 o5 c8 o4 a8 o5 c8 f8 c8 o4 a8 o5 c8 |"
        "o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 | o4 e8 b8 a-8 b8 o5 e8 o4 b8 a-8 b8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- かげの くに: たてごとの しらべ
const Song& shade() {
    static const Song s{112, true, {
        "l8 @1 v12 q4"
        "o5 e4 b8 >c8< b4 g8 a8 |"
        "o5 f4 a8 >c8< b8 a8 f4 |"
        "o5 g4 b8 >d8 e4 d8< b8 |"
        "o5 a8 g8 f8 e8 e2 |"
        "o5 a4 >c8 d8 e4 f8 e8 |"
        "o6 d4< b8 >c8 d4< b8 g8 |"
        "o5 f8 a8 >c8 f8 e8 c8< a8 f8 |"
        "o5 e2 r4 e8 g+8 |"
        "o5 b4 a8 g8 a4 b8 >c8 |"
        "o6 d4 c8< b8 a4 f4 |"
        "o5 g8 a8 b8 >d8 e4 g4 |"
        "o6 f8 e8 d8 c8< b2 |"
        "o5 a8 b8 >c8 e8 a4 g8 e8 |"
        "o6 f4 e8 d8 c4< a4 |"
        "o5 b8 >c8< b8 a8 g+8 f8 e8 g+8 |"
        "o5 e2. r4 |",
        "v11"
        "o2 e4 b4 o3 e4 o2 b4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 e4 b4 o3 e4 o2 b4 |"
        "o2 e4 b4 o3 e4 o2 b4 |"
        "o2 a4 o3 e4 a4 e4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 e4 b4 o3 e4 o2 g+4 |"
        "o2 e4 b4 o3 e4 o2 b4 |"
        "o2 d4 a4 o3 d4 o2 a4 |"
        "o2 e4 b4 o3 e4 o2 b4 |"
        "o2 d4 a4 o3 d4 o2 a4 |"
        "o2 a4 o3 e4 a4 e4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 e4 b4 o3 e4 o2 g+4 |"
        "o2 e4 b4 o3 e4 o2 b4 |",
        "v5 [k4 h8 h8 s4 h8 h8]16",
        "@0 v7 q4"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 e8 a8 o5 c8 e8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 d8 g8 b8 o5 d8 o4 b8 g8 b8 g8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 e8 g+8 b8 o5 e8 o4 b8 g+8 b8 g+8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 d8 f8 a8 o5 d8 o4 a8 f8 a8 f8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 d8 f8 a8 o5 d8 o4 a8 f8 a8 f8 |"
        "o4 e8 a8 o5 c8 e8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 e8 g+8 b8 o5 e8 o4 b8 g+8 b8 g+8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- もんばん ケルベ
const Song& shadeBoss() {
    static const Song s{168, true, {
        "l8 @2 v12 q6"
        "o5 e8 e8 f8 e8 g+8 f8 e8 f8 |"
        "o5 f8 f8 g+8 f8 a8 g+8 f8 g+8 |"
        "o5 b8 b8 >c8< b8 g+8 b8 >e8 d8< |"
        "o5 a8 f8 d8 f8 a4 g+8 f8 |"
        "o5 e8 e8 f8 e8 g+8 f8 e8 f8 |"
        "o5 a8 >c8 f8 c8< a8 f8 a8 >c8< |"
        "o5 b8 >d8 f8 d8< b8 g+8 f8 d8 |"
        "o5 e4 e8 e8 r8 e8 g+8 b8 |"
        "o5 >e4 c8< a8 >e8 d8 c8< b8 |"
        "o5 >d4< b8 g8 >d8 c8< b8 a8 |"
        "o5 >c4< a8 f8 >c8< b8 a8 g+8 |"
        "o5 b8 g+8 e8 g+8 b4 r4 |",
        "v11"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 o2 e8 o3 e8 |",
        "v9 [k8 h8 s8 h8 k8 k8 s8 h8]12",
        "@0 v7 q4"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 d8 f8 a8 o5 d8 o4 a8 f8 a8 f8 |"
        "o4 e8 g8 b8 o5 e8 o4 b8 g8 b8 g8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 d8 f8 a8 o5 d8 o4 a8 f8 a8 f8 |"
        "o4 e8 g+8 b8 o5 e8 o4 b8 g+8 b8 g+8 |"
        "o4 e8 a8 o5 c8 e8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 d8 g8 b8 o5 d8 o4 b8 g8 b8 g8 |"
        "o4 f8 a8 o5 c8 f8 c8 o4 a8 o5 c8 o4 a8 |"
        "o4 e8 g+8 b8 o5 e8 o4 b8 g+8 b8 g+8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- オリュンの みやこ: くもの うえの まち
const Song& shadeCity() {
    static const Song s{126, true, {
        "l8 @2 v12 q6"
        "o5 g4. >c8 e4 d8 c8 |"
        "o5 d4 b8 >c8 d2 |"
        "o5 a4. >c8 e4 d8 c8 |"
        "o5 a4 g8 f8 a2 |"
        "o5 g4. >c8 e4 g8 e8 |"
        "o6 f+4 e8 d8 c4 d4 |"
        "o6 d4. e8 d8 c8< b8 a8 |"
        "o5 b2. g4 |"
        "o6 c4. < a8 >f4 e8 c8 |"
        "o6 e4 c8 < g8 >c2 |"
        "o6 c8 d8 f8 a8 g4 f4 |"
        "o6 g4 d8 < b8 >d2 |"
        "o6 e4. d8 c4< a8 b8 |"
        "o6 c4 f4 e8 d8 c8 < a8 |"
        "o5 b8 >c8 d8 e8 f8 d8 < b8 >d8 |"
        "o6 c2. r4 |",
        "v11"
        "o2 c4 g4 o3 c4 o2 g4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 c4 g4 o3 c4 o2 g4 |"
        "o2 d4 a4 o3 d4 o2 a4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 c4 g4 o3 c4 o2 g4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 a4 o3 e4 a4 e4 |"
        "o2 f4 o3 c4 f4 c4 |"
        "o2 g4 o3 d4 g4 d4 |"
        "o2 c4 g4 o3 c4 o2 g4 |",
        "v7 [k8 h8 h8 h8 s8 h8 k8 h8]16",
        "@1 v6 q4"
        "o4 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 |"
        "o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 |"
        "o4 c16 e16 a16 o5 c16 e16 c16 o4 a16 e16 c16 e16 a16 o5 c16 e16 c16 o4 a16 e16 |"
        "o4 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 |"
        "o4 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 |"
        "o4 d16 f+16 a16 o5 d16 f+16 d16 o4 a16 f+16 d16 f+16 a16 o5 d16 f+16 d16 o4 a16 f+16 |"
        "o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 |"
        "o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 |"
        "o4 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 |"
        "o4 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 |"
        "o4 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 |"
        "o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 |"
        "o4 c16 e16 a16 o5 c16 e16 c16 o4 a16 e16 c16 e16 a16 o5 c16 e16 c16 o4 a16 e16 |"
        "o4 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 c16 f16 a16 o5 c16 f16 c16 o4 a16 f16 |"
        "o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 o3 b16 o4 d16 g16 b16 o5 d16 o4 b16 g16 d16 |"
        "o4 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 c16 e16 g16 o5 c16 e16 c16 o4 g16 e16 |",
    }};
    return s;
}

// ---------------------------------------------------------------- あけがたの とう: そらへ のぼる
const Song& shadeTower() {
    static const Song s{144, true, {
        "l8 @2 v12 q7"
        "o5 a8 >c8 e8 a8 g4 e4 |"
        "o6 f8 e8 d8 c8 d4 c4 |"
        "o5 b8 >d8 g8 b8 a4 g4 |"
        "o6 e2 r8 < b8 >d8 e8 |"
        "o5 a8 >c8 e8 a8 b4 >c4< |"
        "o6 a4 g8 f8 e4 d4 |"
        "o6 d8 e8 f8 a8 g8 f8 e8 d8 |"
        "o6 e4 g+4 b4 e4 |"
        "o6 a4. g8 f4 a4 |"
        "o6 b4. a8 g4 b4 |"
        "o7 c4 < b8 a8 g4 e4 |"
        "o6 a2 e4 c4 |"
        "o6 f4 a8 g8 f8 e8 d8 c8 |"
        "o6 d4 g8 f8 e8 d8 c8 < b8 |"
        "o6 c4 e4 a4 >c4< |"
        "o6 b2 g+4 e4 |",
        "v11"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 g8 g8 o3 g8 o2 g8 g8 g8 o3 g8 o2 g8 |"
        "o2 e8 e8 o3 e8 o2 e8 e8 e8 o3 e8 o2 e8 |"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 d8 d8 o3 d8 o2 d8 d8 d8 o3 d8 o2 d8 |"
        "o2 e8 e8 o3 e8 o2 e8 e8 e8 o3 e8 o2 e8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 g8 g8 o3 g8 o2 g8 g8 g8 o3 g8 o2 g8 |"
        "o2 c8 c8 o3 c8 o2 c8 c8 c8 o3 c8 o2 c8 |"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 g8 g8 o3 g8 o2 g8 g8 g8 o3 g8 o2 g8 |"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 e8 e8 o3 e8 o2 e8 e8 e8 o3 e8 o2 e8 |",
        "v7 [k8 h8 s8 h8 k8 k8 s8 h8]16",
        "@1 v6 q5"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o3 b8 o4 e8 g8 e8 o3 b8 o4 e8 g8 e8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o3 b8 o4 e8 g+8 e8 o3 b8 o4 e8 g+8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b8 o4 e8 g+8 e8 o3 b8 o4 e8 g+8 e8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- かえりみち: ユラの うたと いっしょに はしる
const Song& shadeHome() {
    static const Song s{176, true, {
        "l8 @1 v12 q7"
        "o5 a4. g8 f4 >c4< |"
        "o5 g4. f8 e4 c4 |"
        "o5 f4. g8 a4 >d4< |"
        "o5 >c2< a4 r4 |"
        "o5 b-4. a8 g4 >d4< |"
        "o5 >c4< a4 f4 a4 |"
        "o5 g4. a8 b4 >d4< |"
        "o5 >c2.< r4 |"
        "o6 c4. d8 c4< a4 |"
        "o5 g4 >c4 e4 d8 c8< |"
        "o6 d4. e8 f4 d4 |"
        "o6 c4< a4 >e2 |"
        "o6 d4. c8< b-4 >d4 |"
        "o6 c4. < b-8 a4 f4 |"
        "o5 g4 a4 b-4 g4 |"
        "o5 f2. r4 |",
        "v11"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 |"
        "o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 o2 g8 o3 g8 |"
        "o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 |"
        "o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 o2 d8 o3 d8 |"
        "o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 o2 a8 o3 a8 |"
        "o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 o2 b-8 o3 b-8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |"
        "o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 o2 c8 o3 c8 |"
        "o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 o2 f8 o3 f8 |",
        "v8 [k8 h8 s8 h8 k8 k8 s8 s8]16",
        "@1 v7 q5"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ユラの うた
const Song& yuraSong() {
    static const Song s{84, true, {
        "l8 @0 v11 q7"
        "o5 a4. g8 f4 >c4< |"
        "o5 g4. f8 e4 c4 |"
        "o5 f4. g8 a4 >d4< |"
        "o5 >c2< a4 r4 |"
        "o5 b-4. a8 g4 >d4< |"
        "o5 >c4< a4 f4 a4 |"
        "o5 g4. a8 b4 >d4< |"
        "o5 >c2.< r4 |"
        "o6 c4. d8 c4< a4 |"
        "o5 g4 >c4 e4 d8 c8< |"
        "o6 d4. e8 f4 d4 |"
        "o6 c4< a4 >e2 |"
        "o6 d4. c8< b-4 >d4 |"
        "o6 c4. < b-8 a4 f4 |"
        "o5 g4 a4 b-4 g4 |"
        "o5 f2. r4 |",
        "v11"
        "o2 f2 o3 f2 |"
        "o2 c2 o3 c2 |"
        "o2 d2 o3 d2 |"
        "o2 a2 o3 a2 |"
        "o2 b-2 o3 b-2 |"
        "o2 f2 o3 f2 |"
        "o2 g2 o3 g2 |"
        "o2 c2 o3 c2 |"
        "o2 f2 o3 f2 |"
        "o2 c2 o3 c2 |"
        "o2 d2 o3 d2 |"
        "o2 a2 o3 a2 |"
        "o2 b-2 o3 b-2 |"
        "o2 f2 o3 f2 |"
        "o2 c2 o3 c2 |"
        "o2 f2 o3 f2 |",
        "v3 [h4 h4 h4 h4]16",
        "@1 v6 q5"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- オリュンの まちを あるく
const Song& capital() {
    static const Song s{112, true, {
        "l8 @0 v11 q7"
        "o5 e4. g8 >c4< b8 a8 |"
        "o5 g2 d4 g4 |"
        "o5 a4. b8 >c4 e4 |"
        "o6 d4 c8 < a8 f2 |"
        "o5 g4 e4 g4 >c4< |"
        "o5 a4. g8 f4 a4 |"
        "o5 b4 >d4< g4 b4 |"
        "o6 c2. r4 |"
        "o5 e4. g8 >c4< b8 a8 |"
        "o5 g2 d4 g4 |"
        "o5 a4. b8 >c4 e4 |"
        "o6 d4 c8 < a8 f2 |"
        "o5 g4 e4 g4 >c4< |"
        "o5 a4. g8 f4 a4 |"
        "o5 b4 >d4< g4 b4 |"
        "o6 c2. r4 |",
        "v11"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 g4 o3 g4 o2 g4 o3 g4 |"
        "o2 a4 o3 a4 o2 a4 o3 a4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 g4 o3 g4 o2 g4 o3 g4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 g4 o3 g4 o2 g4 o3 g4 |"
        "o2 a4 o3 a4 o2 a4 o3 a4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 g4 o3 g4 o2 g4 o3 g4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |",
        "v4 [k4 h8 h8 s4 h8 h8]16",
        "@1 v6 q5"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- えんむすび
const Song& musubi() {
    static const Song s{92, true, {
        "l8 @0 v11 q7"
        "o5 c4 f4 a4 g8 f8 |"
        "o5 a2 f4 d4 |"
        "o5 d4 f4 b-4 a8 g8 |"
        "o5 g2. r4 |"
        "o5 e4 a4 >c4< b8 a8 |"
        "o5 >d2< a4 f4 |"
        "o5 g4 b-4 a4 g4 |"
        "o5 f2. r4 |"
        "o5 c4 f4 a4 g8 f8 |"
        "o5 a2 f4 d4 |"
        "o5 d4 f4 b-4 a8 g8 |"
        "o5 g2. r4 |"
        "o5 e4 a4 >c4< b8 a8 |"
        "o5 >d2< a4 f4 |"
        "o5 g4 b-4 a4 g4 |"
        "o5 f2. r4 |",
        "v11"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 d4 o3 d4 o2 d4 o3 d4 |"
        "o2 b-4 o3 b-4 o2 b-4 o3 b-4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 a4 o3 a4 o2 a4 o3 a4 |"
        "o2 d4 o3 d4 o2 d4 o3 d4 |"
        "o2 b-4 o3 b-4 o2 b-4 o3 b-4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |"
        "o2 d4 o3 d4 o2 d4 o3 d4 |"
        "o2 b-4 o3 b-4 o2 b-4 o3 b-4 |"
        "o2 c4 o3 c4 o2 c4 o3 c4 |"
        "o2 a4 o3 a4 o2 a4 o3 a4 |"
        "o2 d4 o3 d4 o2 d4 o3 d4 |"
        "o2 b-4 o3 b-4 o2 b-4 o3 b-4 |"
        "o2 f4 o3 f4 o2 f4 o3 f4 |",
        "v3 [h4 h4 h4 h8 h8]16",
        "@1 v6 q5"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ふたつの くにの おまつり
const Song& greatMatsuri() {
    static const Song s{150, true, {
        "l8 @1 v12 q7"
        "o5 a4. g8 f4 >c4< |"
        "o5 g4. f8 e4 c4 |"
        "o5 f4. g8 a4 >d4< |"
        "o5 >c2< a4 r4 |"
        "o5 b-4. a8 g4 >d4< |"
        "o5 >c4< a4 f4 a4 |"
        "o5 g4. a8 b4 >d4< |"
        "o5 >c2.< r4 |"
        "o6 c8 c8 d8 c8 < a8 >c8< a4 |"
        "o5 g8 g8 >c4 e8 d8 c4< |"
        "o6 d8 d8 e8 f8 d4 < a4 |"
        "o6 c8 c8 < a8 >c8 e2 |"
        "o6 d8 d8 c8 < b-8 >d4 f4 |"
        "o6 c8 < b-8 a8 g8 f4 a4 |"
        "o5 g8 a8 b-8 g8 >c4 e4 |"
        "o6 f4 c4 < a4 f4 |",
        "v11"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 c8 c8 o3 c8 o2 c8 c8 c8 o3 c8 o2 c8 |"
        "o2 d8 d8 o3 d8 o2 d8 d8 d8 o3 d8 o2 d8 |"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 b-8 b-8 o3 b-8 o2 b-8 b-8 b-8 o3 b-8 o2 b-8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 g8 g8 o3 g8 o2 g8 g8 g8 o3 g8 o2 g8 |"
        "o2 c8 c8 o3 c8 o2 c8 c8 c8 o3 c8 o2 c8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 c8 c8 o3 c8 o2 c8 c8 c8 o3 c8 o2 c8 |"
        "o2 d8 d8 o3 d8 o2 d8 d8 d8 o3 d8 o2 d8 |"
        "o2 a8 a8 o3 a8 o2 a8 a8 a8 o3 a8 o2 a8 |"
        "o2 b-8 b-8 o3 b-8 o2 b-8 b-8 b-8 o3 b-8 o2 b-8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |"
        "o2 c8 c8 o3 c8 o2 c8 c8 c8 o3 c8 o2 c8 |"
        "o2 f8 f8 o3 f8 o2 f8 f8 f8 o3 f8 o2 f8 |",
        "v9 [k8 h8 k8 k8 s8 h8 k8 s8]16",
        "@1 v7 q5"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o3 b8 o4 d8 g8 d8 o3 b8 o4 d8 g8 d8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 d8 f8 a8 f8 o4 d8 f8 a8 f8 |"
        "o4 c8 e8 a8 e8 o4 c8 e8 a8 e8 |"
        "o3 b-8 o4 d8 f8 d8 o3 b-8 o4 d8 f8 d8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |"
        "o4 c8 e8 g8 e8 o4 c8 e8 g8 e8 |"
        "o4 c8 f8 a8 f8 o4 c8 f8 a8 f8 |",
    }};
    return s;
}

}  // namespace uri::rpg::music
