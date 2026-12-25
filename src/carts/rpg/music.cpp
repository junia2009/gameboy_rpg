#include "music.h"

// きょくは すべて この ゲームの ための オリジナル。
// 1しょうせつ = 4ぶおんぷ 4つ。「|」は しょうせつの くぎり (みやすさ のため)。
// ベースの わおん (C_ など) は おなじ オクターブで はじまり おなじ オクターブで おわる。

namespace uri::rpg::music {

// ---------------------------------------------------------------- ねっこむら
// のんびり あかるい さとやまの むら。ドレミソラ の ごおんおんかい。
#define VC "c4 g4 e4 g4 |"
#define VAm "<a4 >e4 c4 e4 |"
#define VF "<f4 >c4 <a4 >c4 |"
#define VG "<g4 >d4 <b4 >d4 |"
const Song& village() {
    static const Song s{108, true, {
        "o5 l8 @1 v12 q7"
        "e8 g8 a4 g8 e8 d4 | e8 g8 a8 >c8< a4 g4 | a8 g8 e8 d8 c4 d8 e8 | d2. r4 |"
        "e8 g8 a4 g8 e8 d4 | e8 g8 a8 >c8< a4 g4 | a8 >c8 d8 c8< a4 g8 e8 | g2. r4 |"
        "a4 >c4 d4 c8< a8 | g4 e8 g8 a2 | >c4< a4 g8 e8 d8 e8 | g2 r2 |"
        "a4 >c4 d4 e8 d8 | c4< a8 g8 e4 g4 | a8 g8 e8 d8 e8 d8 c8 d8 | c2. r4 |",
        "o3 v12"
        VC VAm VF VG VC VAm VF VG
        VF VC VF VG VF VC VG VC,
        "v8 [k8 h8 s8 h8 k8 h8 s8 h8]16",
    }};
    return s;
}

// ---------------------------------------------------------------- いえ
// やわらかい こもりうた ふう
#define HC "c2 g2 |"
#define HAm "<a2 >e2 |"
#define HF "<f2 >c2 |"
#define HG "<g2 >d2 |"
const Song& home() {
    static const Song s{88, true, {
        "o5 l4 @2 v9 q7"
        "c4 e4 g4 e4 | a4 g4 e2 | f4 a4 g4 e4 | d2. r4 |"
        "c4 e4 g4 a4 | >c4< a4 g2 | a4 g8 e8 d4 e4 | c2. r4 |",
        "o3 v10" HC HAm HF HG HC HF HG HC,
        "[r1]8",
    }};
    return s;
}

// ---------------------------------------------------------------- やしろ
// しずかで ふしぎな じんじゃ。みやこぶし ふうの ひびき
const Song& shrine() {
    static const Song s{76, true, {
        "o5 @1 v10 q8"
        "a4. g8 f4 d4 | f4 g4 a2 | >c4< a4 g4. f8 | g2. r4 |"
        "a4. >c8 d4 c4< | a4 g4 f2 | g4 f8 d8 c4 d4 | d2. r4 |",
        "o3 v10 d1 d1 f1 g1 f1 d1 c1 d1",
        "v6 [r2 h4 r4]8",
    }};
    return s;
}

// ---------------------------------------------------------------- タイトル
#define TDm "d2 a2 |"
#define TF "f2 >c2< |"
#define TC "c2 g2 |"
const Song& title() {
    static const Song s{92, true, {
        "o5 @2 v11 q7"
        "d4. f8 g4 a4 | >c2< a4 g4 | a4. g8 f4 d4 | f2. r4 |"
        "d4. f8 g4 a4 | >c4 d4 c4< a4 | g4. f8 d4 f4 | d2. r4 |",
        "o3 v11" TDm TF TDm TF TDm TF TC TDm,
        "v7 [k4 r4 h4 r4]8",
    }};
    return s;
}

// ---------------------------------------------------------------- ささやきの こみち
// てくてく あるく げんきな みち。ソラシレミ
#define RG "<g8 >d8 g8 d8 <g8 >d8 g8 d8 |"
#define RC "c8 g8 >c8< g8 c8 g8 >c8< g8 |"
#define RD "d8 a8 >d8< a8 d8 a8 >d8< a8 |"
#define REm "e8 b8 >e8< b8 e8 b8 >e8< b8 |"
const Song& route() {
    static const Song s{138, true, {
        "o5 l8 @1 v12 q6"
        "d8 e8 g8 a8 b4 a8 g8 | e8 g8 a4 r8 g8 e8 d8 | d8 e8 g8 a8 b8 >d8< b8 a8 | g4. e8 d4 r4 |"
        "b8 >d8 e8 d8< b4 a8 g8 | a8 b8 a8 g8 e4 d8 e8 | g8 a8 b8 a8 g8 e8 d8 e8 | g2. r4 |"
        "e8 g8 e8 d8 e4 g4 | a8 g8 a8 b8 a4 r4 | b8 a8 g8 e8 d8 e8 g8 a8 | b2 a4 r4 |"
        "e8 g8 e8 d8 e4 g4 | a8 b8 >d8 e8 d4< b4 | a8 g8 e8 g8 a8 b8 a8 b8 | g2. r4 |",
        "o3 v11"
        RG RC RG RD RG RC RD RG
        REm RC RG RD REm RG RD RG,
        "v8 [k8 h8 s8 h8 k8 k8 s8 h8]16",
    }};
    return s;
}

// ---------------------------------------------------------------- のやまの ちびがみ との バトル
#define BAm "a8 >a8< a8 >a8< a8 >a8< a8 >a8< |"
#define BE "e8 >e8< e8 >e8< e8 >e8< e8 >e8< |"
#define BF "f8 >f8< f8 >f8< f8 >f8< f8 >f8< |"
#define BDm "d8 >d8< d8 >d8< d8 >d8< d8 >d8< |"
const Song& wildBattle() {
    static const Song s{152, true, {
        "o5 l8 @1 v12 q6"
        "a8 a8 >c8< a8 >e8 d8 c8< b8 | a8 a8 >c8< a8 b4 g4 | a8 a8 >c8< a8 >e8 f8 e8 d8 | e4 c8< b8 a4 r4 |"
        "f8 e8 d8 c8 d8 e8 f8 g8 | a4 g8 f8 e4 c4 | d8 e8 f8 e8 d8 c8 <b8 >c8 | <b4 >e4 e4 r4 |",
        "o3 v12" BAm BAm BAm BE BF BAm BDm BE,
        "v9 [k8 h8 s8 h8 k8 k8 s8 h16 h16]8",
    }};
    return s;
}

// ---------------------------------------------------------------- うでくらべ
#define WDm "d8 >d8< d8 >d8< d8 >d8< d8 >d8< |"
#define WBb "<b-8 >b-8 <b-8 >b-8 <b-8 >b-8 <b-8 >b-8 |"
#define WA "<a8 >a8 <a8 >a8 <a8 >a8 <a8 >a8 |"
#define WC "c8 >c8< c8 >c8< c8 >c8< c8 >c8< |"
const Song& trainerBattle() {
    static const Song s{164, true, {
        "o5 l8 @2 v12 q6"
        "d8 f8 a8 >d8 c8< a8 g8 a8 | f4 d4 e8 f8 g4 | d8 f8 a8 >d8 c8< a8 >d8 e8< | f4 e8 d8 c4 <a4> |"
        "b-8 a8 g8 f8 g4 a4 | a8 g8 f8 e8 f4 d4 | e8 f8 g8 a8 b-8 a8 g8 f8 | e4 c+4 d4 r4 |",
        "o3 v12" WDm WBb WDm WA WBb WDm WC WA,
        "v9 [k8 h8 s8 k8 h8 k8 s8 h8]8",
    }};
    return s;
}

// ---------------------------------------------------------------- かった!
const Song& victory() {
    static const Song s{140, false, {
        "o5 l8 @2 v12 q7 c8 e8 g8 >c4.< g8 >c8 | e2 d4 c4 | c2. r4 |",
        "o3 v12 c4 g4 c4 g4 | <g4 >d4 <g4 >d4 | c2. r4 |",
        "v8 k8 h8 s8 h8 k8 h8 s8 h8 | k8 h8 s8 h8 k8 h8 s8 h8 | k4 s4 k4 r4 |",
    }};
    return s;
}

// ---------------------------------------------------------------- ちびがみの もり
// しんと した ふかい もり。みやこぶし (ミ ファ ラ シ ド) で すこし ふしぎに
const Song& forest() {
    static const Song s{96, true, {
        "o5 l8 @2 v11 q7"
        "e4 f8 a8 b4 a4 | >c4.< b8 a2 | a4 b8 a8 f4 e4 | f2. r4 |"
        "e4 f8 a8 b4 >c4< | >e4. d8 c2< | b4 a8 f8 e4 f4 | e2. r4 |",
        "o3 v11"
        "a2 e2 | f2 c2 | d2 a2 | e2 <b2> | a2 e2 | f2 c2 | d2 e2 | a1 |",
        "v6 [k4 h8 h8 s4 h8 h8]8",
    }};
    return s;
}

const Song& forMap(MapId id) {
    switch (id) {
        case MapId::Town: return village();
        case MapId::Home:
        case MapId::Neighbor: return home();
        case MapId::Shrine: return shrine();
        case MapId::Route1: return route();
        case MapId::Forest: return forest();
        case MapId::Kawase: return village();
        case MapId::Trial: return shrine();
        case MapId::Inaho: return matsuri();
        case MapId::Hinomoto: return matsuri();
        case MapId::FireTrial: return shrine();
        case MapId::FireMt: return mountain();
        case MapId::Pass: return mountain();
        case MapId::Narukami: return village();
        case MapId::ThunderTrial: return shrine();
        case MapId::Mine: return mine();
        case MapId::Tatara: return mine();
        case MapId::MetalTrial: return shrine();
        case MapId::Kazahaya: return wind();
        case MapId::Tsumuji: return wind();
        case MapId::WindTrial: return shrine();
        case MapId::Kakehashi: return heaven();
        case MapId::Iwayado: return yomi();
        case MapId::Takama: return heaven();
        case MapId::Asahi: return dawn();
        case MapId::LightTrial: return shrine();
        case MapId::Tsukimi: return moon();
        case MapId::Lake: return moon();
        case MapId::Yomi: return yomi();
        case MapId::NightTrial: return shrine();
        case MapId::Shirayuki: return snow();
        case MapId::Yukimi: return snow();
        case MapId::SnowTrial: return shrine();
        case MapId::Tower: return tower();
        case MapId::Olyun: return capital();
        case MapId::Sato: return village();
        case MapId::Count: break;
    }
    return village();
}

std::vector<const Song*> all() {
    return {&title(), &village(), &home(), &shrine(), &route(), &forest(), &wildBattle(), &trainerBattle(), &victory(),
            &boss(), &magatsu(), &rival(), &legend(), &lastBoss(), &ending(), &matsuri(), &mountain(), &mine(), &wind(), &snow(), &moon(), &yomi(), &dawn(), &heaven(), &tower(), &shade(), &shadeCity(), &shadeTower(), &shadeHome(), &yuraSong(), &capital(), &musubi(), &greatMatsuri(), &shadeBoss()};
}

}  // namespace uri::rpg::music
