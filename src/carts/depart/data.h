// よふかしデパート: どうぐ・しょうひん(てき)・とくぎ・あわせわざ の データ
#pragma once
#include <cstdint>

namespace uri::depart {

constexpr int kRoof = 10;  // おくじょう (さいごの かい)

// ---------------------------------------------------------------- どうぐ
enum Kind : int {
    None, Coin,
    Anpan, Coffee, BigPan, Morning, Stirfry,
    Firework, Marbles, Camera, Torch, Cloth, Radio, Ticket,
    Battery, Tape,
    Rocket, Cracker, Strobe, Search, Ninja, Rock,
    Leek, Umbrella, Pan, Club, Thunder, HotPan, HomeRun,
    Box, Jacket, SuperBox, Volt,
    KindCount
};
enum Class : int { Money, Food, Tool, Toss, Part, Hand, Body };

struct Stuff {
    const char* name;
    Class cls;
    int power;   // ぶきの こうげき / ふくの まもり / たべものの かいふく
    int price;
    const char* desc;  // 27もじ まで x 2ぎょう
};
inline constexpr Stuff stuff[KindCount] = {
    {"", Money, 0, 0, ""},
    {"コイン", Money, 0, 0, ""},
    {"あんパン", Food, 18, 60, "たいりょくを 18 かいふく。\nおなかも こころも ほっとする"},
    {"コーヒーぎゅうにゅう", Food, 4, 60, "ねむけを 60 へらす。\nよふかしの みかた"},
    {"おおきな あんパン", Food, 45, 160, "たいりょくを 45 かいふく。\nさいだいたいりょくも 3 ふえる"},
    {"モーニングセット", Food, 40, 170, "たいりょくを 40 かいふく。\nねむけが なくなる"},
    {"ネギいため", Food, 99, 220, "たいりょく ぜんかい。\nこうげきが ずっと 1 あがる"},
    {"はなび", Toss, 16, 90, "なげると 16 ダメージ。\nまっすぐ とんで いく"},
    {"ビーだま", Toss, 2, 70, "あたった まわりの しょうひんが\n5ターン ころんで うごけない"},
    {"カメラ", Tool, 0, 110, "フラッシュ! へやじゅうの\nしょうひんが 7ターン とまる"},
    {"かいちゅうでんとう", Tool, 0, 60, "この かいの つくりと\nかいだんの ばしょが わかる"},
    {"ふろしき", Tool, 0, 90, "かぶると 20ターン\nしょうひんに みつからない"},
    {"ラジカセ", Tool, 0, 110, "こもりうたで へやじゅうの\nしょうひんが ねむる"},
    {"エレベーターけん", Tool, 0, 150, "すぐに つぎの かいへ いける。\nおくじょうでは つかえない"},
    {"でんち", Part, 0, 70, "これだけでは つかえない。\nでんきの どうぐと あわせよう"},
    {"ガムテープ", Part, 0, 80, "つかうと そうびが 1 つよくなる。\nなにかと あわせても よい"},
    {"ロケットはなび", Tool, 26, 200, "へやじゅうの しょうひんに\n26 ダメージ"},
    {"かんしゃくだま", Toss, 20, 170, "なげると はじける。まわりに\n20 ダメージと あしどめ"},
    {"ストロボ", Tool, 0, 200, "ものすごい ひかり! この かいの\nぜんいんが 12ターン とまる"},
    {"サーチライト", Tool, 0, 160, "ちずが ぜんぶ わかる。へやの\nしょうひんは 6ターン とまる"},
    {"ニンジャセット", Tool, 0, 200, "とおくの へやへ ドロン!\n30ターン みつからない"},
    {"ロックンロール", Tool, 0, 220, "へやじゅう 10ターン おどりだす。\nおどると まいターン 3 ダメージ"},
    {"ネギ", Hand, 1, 40, "こうげき +1。かるい。\nりょうりにも つかえる"},
    {"かさ", Hand, 3, 100, "こうげき +3。\nでんちを つけると…?"},
    {"フライパン", Hand, 5, 160, "こうげき +5。\nあつく したいところ"},
    {"ゴルフクラブ", Hand, 7, 240, "こうげき +7。\nながもち させたい"},
    {"かみなりがさ", Hand, 6, 260, "こうげき +6。3かいに 1かい\nビリビリで しびれさせる"},
    {"あつあつフライパン", Hand, 9, 320, "こうげき +9。\nたべものには 2ばい きく"},
    {"ホームランクラブ", Hand, 10, 380, "こうげき +10。\nあいてを とおくへ ふっとばす"},
    {"ダンボール", Body, 2, 90, "まもり +2。\nほきょうすれば もっと かたい"},
    {"ダウンジャケット", Body, 4, 180, "まもり +4。\nぬくぬくで ちょっと ねむい"},
    {"スーパーダンボール", Body, 5, 240, "まもり +5。\nふきとばしと すいこみに つよい"},
    {"でんきジャケット", Body, 6, 340, "まもり +6。なぐった あいてに\n4 ダメージ かえす"},
};

// ---------------------------------------------------------------- あわせわざ
struct Recipe { Kind a, b, out; };
constexpr int kRecipes = 14;
inline constexpr Recipe recipes[kRecipes] = {
    {Anpan, Anpan, BigPan},   {Anpan, Coffee, Morning},   {Leek, Pan, Stirfry},
    {Firework, Tape, Rocket}, {Firework, Marbles, Cracker}, {Camera, Battery, Strobe},
    {Torch, Battery, Search}, {Cloth, Marbles, Ninja},    {Radio, Battery, Rock},
    {Umbrella, Battery, Thunder}, {Pan, Firework, HotPan}, {Club, Tape, HomeRun},
    {Box, Tape, SuperBox},    {Jacket, Battery, Volt},
};
inline int recipeOf(int a, int b) {
    for (int i = 0; i < kRecipes; ++i)
        if ((recipes[i].a == a && recipes[i].b == b) || (recipes[i].a == b && recipes[i].b == a)) return i;
    return -1;
}

// ---------------------------------------------------------------- しょうひん (てき)
enum FoeKind : int {
    Shrimp, Melon, Mochi,        // しょくひん
    Robot, Jack, Bear,           // おもちゃ
    Mannequin, Hanger, Heel,     // ふく
    Vacuum, Fan, Tv,             // かでん
    Armor,                       // さいじ
    Guard, Boss,
    FoeCount,
    Cake = 20, Train, Bride, Vision, Pony,  // うりばの ぬし (nushi.h)。なかまの ひょうには のらない
    BreedCount
};
inline bool huge(int k) { return k == Boss || k >= Cake; }  // おおきくて うごかせない あいて
struct Breed {
    const char* name;
    int hp, atk, def, exp;
    const char* desc;
};
inline constexpr Breed breeds[BreedCount] = {
    {"エビフライ", 8, 5, 0, 4, "げんきに はねてくる。\nサクサクで もろい"},
    {"ころがりメロン", 13, 5, 0, 6, "まっすぐ ならぶと ころがってくる。\n「!」が でたら よこへ にげろ"},
    {"おもち", 18, 7, 0, 6, "たたくと ちぎれて ふえる。\nいっぱつで たおすと ふえない"},
    {"ブリキロボ", 34, 17, 2, 13, "ちからもち だけど うごきは\n2ターンに 1かい"},
    {"びっくりばこ", 24, 13, 0, 13, "おちている どうぐの ふりを\nして まちぶせ している"},
    {"だっこグマ", 32, 13, 0, 12, "ぎゅっと だきついて はなさない。\nだかれると あるけない"},
    {"マネキン", 44, 24, 1, 20, "むいている あいだは うごかない。\nせなかを むけると…"},
    {"ハンガー", 30, 12, 0, 17, "どうぐを ひっかけて にげる。\nたおせば かえってくる"},
    {"ハイヒール", 32, 14, 0, 18, "1ターンに 2かい うごく。\nせまい ところで むかえうとう"},
    {"すいこみそうじき", 54, 21, 2, 28, "はなれていても まっすぐ ならぶと\nすいよせられる"},
    {"せんぷうき", 46, 17, 1, 26, "とおくから ふきとばす。\nかべに ぶつかると いたい"},
    {"すなあらしテレビ", 40, 15, 1, 28, "ザーッと でんぱを とばす。\nうけると ねむく なる"},
    {"よろいかぶと", 76, 29, 5, 45, "3れつを きりはらう ぶしょう。\nかたくて つよい"},
    {"よまわりさん", 220, 24, 4, 120, "おなじ かいに ながく いると くる。\nみつかったら にげよう"},
    {"おおどけい", 300, 27, 3, 0, "0じを まもる デパートの ぬし。\nあかい ゆかから はなれよう"},
    {}, {}, {}, {}, {},
    {"ごだんさま", 78, 7, 0, 18, ""},
    {"ひぐれごう", 120, 14, 1, 34, ""},
    {"まどべの ドレス", 160, 15, 1, 60, ""},
    {"おおがたテレビ", 200, 18, 2, 90, ""},
    {"もくばの シロ", 215, 20, 2, 110, ""},
};
inline bool edible(int k) { return k <= Mochi || k == Cake; }

// ---------------------------------------------------------------- なかま
constexpr int kTeam = 3;                  // いっしょに あるける かず
constexpr int kFriends = Guard + 1;       // なかまに なる しゅるい (おおどけいは さいごに くる)
constexpr int kNeeded = Armor + 1;        // おおどけいが あんしん するのに ひつような しゅるい
struct Talent {
    const char* skill;
    const char* desc;  // 26もじ
    int turns;         // たまる までの ターン
};
inline constexpr Talent talents[FoeCount] = {
    {"サクサクダッシュ", "まっすぐ かけぬけて\nぜんぶに ダメージ", 9},
    {"だいかいてん", "かべまで ころがって\nなぎたおし きぜつさせる", 12},
    {"もちもちバリア", "きみを かいふくして\nまわりを くっつける", 14},
    {"ロケットパンチ", "いちばん ちかい あいてに\nとくだい ダメージ", 11},
    {"びっくりショー", "みえている ぜんいんが\nこしを ぬかす", 13},
    {"ぎゅーっ", "きみと なかまを\nおおきく かいふく", 15},
    {"みがわりポーズ", "10ターン だれも\nきみを ねらわない", 16},
    {"ひったくり", "ダメージを あたえて\nどうぐを うばってくる", 12},
    {"れんぞくキック", "ちかくの あいてを\nつぎつぎ 5かい ける", 10},
    {"だいすいこみ", "あいてを ひきよせて\nゆかの どうぐも ひろう", 12},
    {"おおとっぷう", "みんな かべまで\nふきとばす", 11},
    {"ダンスばんぐみ", "みんな おどりだす。\nおどると ダメージ", 14},
    {"いっとうりょうだん", "まえの 3れつを\nまとめて きる", 13},
    {"まわれ みぎ!", "みえている ぜんいんが\nながく うごけなくなる", 18},
    {"", "", 99},
};
// がったいわざ: ふたり とも いっしょに あるいていて、ちからが たまると だせる
struct Combo { int a, b; const char* name; const char* desc; };
constexpr int kCombos = 10;
inline constexpr Combo combos[kCombos] = {
    {Shrimp, Fan, "てんぷらハリケーン", "へやじゅうが あぶらの うずまき。\nとくだい ダメージ"},
    {Melon, Vacuum, "メロンバズーカ", "すいこんで はっしゃ! 3れつを\nまとめて ふきとばす"},
    {Mochi, Bear, "ふかふかベッド", "ぜんいん ぜんかいふく。\nあいては ぐっすり ねむる"},
    {Robot, Armor, "がったい ロボむしゃ", "12ターン きょだいに へんしん!\nこうげき 3ばい"},
    {Jack, Tv, "ホラーナイト", "この かい ぜんぶの あいてが\nふるえて うごけない"},
    {Mannequin, Heel, "ファッションショー", "みとれて みんな おどりだす。\nきみは みつからない"},
    {Hanger, Vacuum, "ごっそり おかいもの", "この かいに おちている どうぐが\nぜんぶ とんでくる"},
    {Shrimp, Mochi, "あつあつ てんむす", "ぜんかいふくして めも さめる。\nもう ひとりの ちからも まんたん"},
    {Melon, Heel, "メロンシュート", "けった メロンが はねまわる。\n12れんぱつ"},
    {Robot, Jack, "びっくりロケット", "あいての まんなかで だいばくはつ。\nまわりも まきこむ"},
};

// ---------------------------------------------------------------- とくぎ (2レベルごとに 3つから えらぶ)
enum Perk : int { Bomber, Chain, Echo, Cheer, Sweet, Twin, Feast, Sneak, Flash, Circle, Lucky, Guts, PerkCount };
struct Skill { const char* name; const char* desc; };
inline constexpr Skill skills[PerkCount] = {
    {"なんでも ばくだん", "なげた ものが ぜんぶ ばくはつする"},
    {"れんさ ばくはつ", "たおすと まわりを まきこんで はじける"},
    {"みんな やるき", "なかまが 1ターンに 2かい こうげき"},
    {"おうえんだん", "なかまの ちからが 2ばい はやく たまる"},
    {"あまい ごほうび", "たおすたびに たいりょくが かいふく"},
    {"にとうりゅう", "きみの こうげきが 2かいに なる"},
    {"みんなで ごはん", "たべると なかまの ちからも まんたん"},
    {"ふいうち", "とまっている あいてに 4ばい ダメージ"},
    {"とまらない", "たおした ターンは あいてが うごけない"},
    {"てつなぎ", "となりの なかまが ダメージを へらす"},
    {"きらきらの め", "ひかる こに 3ばい であいやすい"},
    {"ねるまえに もう1かい", "1かいに 1ど だけ たおれても おきあがる"},
};

// ---------------------------------------------------------------- おみせの せつび
constexpr int FacilityCount = 6;
struct Works { const char* name; const char* desc[3]; int cost[3]; };
inline constexpr Works works[FacilityCount] = {
    {"おおきな カート", {"カートに 3たい のせられる", "カートに 4たい のせられる", "カートに 6たい のせられる"}, {80, 220, 450}},
    {"よびりん", {"なかまを 1たい つれていける", "2たい つれていける", "3たい つれていける"}, {60, 260, 600}},
    {"ふかふか ベッド", {"たいりょく +8 で でかける", "たいりょく +16 で でかける", "たいりょく +26 で でかける"}, {80, 200, 420}},
    {"こうぐばこ", {"とくぎを 1つ もって でかける", "もう 1つ とくぎを もつ", "ぶきが フライパンに なる"}, {150, 380, 600}},
    {"ちいさな キッチン", {"おべんとう: あんパン 2つ", "モーニングセットも もつ", "ネギいためも もつ"}, {60, 180, 380}},
    {"まねきランタン", {"なかまに なりやすい", "ひかる こに あいやすい", "ひかる こに もっと あいやすい"}, {100, 260, 520}},
};
enum FacilityAt : int { AtCart, AtBell, AtBed, AtTools, AtKitchen, AtLantern };  // works の ならび

// ---------------------------------------------------------------- かいごとの うりばと ほうそう
inline constexpr const char* floorNames[kRoof + 1] = {
    "", "しょくりょうひん", "わがし・だいどころ", "おもちゃ", "ぬいぐるみ・ぶんぐ", "ふじんふく",
    "くつ・かばん", "せいかつかでん", "テレビ・おんきょう", "さよなら てんらんかい", "おくじょう ゆうえんち"};
inline int zoneOf(int floor) { return (floor - 1) / 2; }  // 0=しょくりょう 1=おもちゃ 2=ふく 3=かでん 4=てんらんかい 5=おくじょう

// うりばの コーナー。へや 1つが コーナー 1つ。すんでいる こも おちている どうぐも たなの しなものも ここで きまる
struct Corner { const char* name; int foe; Kind goods[3]; };
enum CornerAt : int { Deli, Fruit, Bakery, Wagashi, Kitchen, Tin, Sparks, Magic, Plush, Pens, Sports, Dress, Coat, Hats, Shoes, Bags, Vacuums, Fans, Cameras, Tvs, Audio, Lamps, Samurai, OldToys, Photos, StaffRoom, CornerCount };
inline constexpr Corner corners[CornerCount] = {
    {"おそうざい", Shrimp, {Leek, Anpan, Leek}}, {"くだもの", Melon, {Leek, Coffee, Leek}}, {"パン・のみもの", Shrimp, {Anpan, Coffee, Anpan}},
    {"わがし", Mochi, {Anpan, Anpan, Coffee}}, {"だいどころようひん", Shrimp, {Pan, Leek, Pan}},
    {"ブリキの おもちゃ", Robot, {Battery, Marbles, Battery}}, {"はなび・だがし", Robot, {Firework, Firework, Marbles}}, {"てじな グッズ", Bear, {Cloth, Marbles, Firework}},
    {"ぬいぐるみ", Bear, {Marbles, Cloth, Marbles}}, {"ぶんぼうぐ", Robot, {Tape, Box, Tape}}, {"スポーツ", Robot, {Club, Marbles, Firework}},
    {"ドレス", Mannequin, {Cloth, Jacket, Cloth}}, {"コート", Hanger, {Jacket, Jacket, Cloth}}, {"ぼうし・かさ", Hanger, {Umbrella, Umbrella, Cloth}},
    {"くつ", Heel, {Box, Box, Cloth}}, {"かばん", Hanger, {Cloth, Umbrella, Box}},
    {"そうじき", Vacuum, {Battery, Tape, Battery}}, {"せんぷうき", Fan, {Battery, Torch, Battery}}, {"カメラ", Fan, {Camera, Camera, Battery}},
    {"テレビ", Tv, {Battery, Radio, Camera}}, {"ラジカセ", Tv, {Radio, Radio, Battery}}, {"しょうめい", Fan, {Torch, Battery, Torch}},
    {"ぶしょうの よろい", Armor, {Club, Box, Umbrella}}, {"むかしの おもちゃ", Robot, {Firework, Marbles, Battery}}, {"おもいで しゃしんてん", Tv, {Camera, Camera, Ticket}},
    {"きゅうけいしつ", -1, {Tape, Ticket, Box}},
};
inline constexpr int layout[kRoof][3] = {
    {}, {Deli, Fruit, Bakery}, {Wagashi, Kitchen, Fruit}, {Tin, Sparks, Magic}, {Plush, Pens, Sports}, {Dress, Coat, Hats},
    {Shoes, Bags, Dress}, {Vacuums, Fans, Cameras}, {Tvs, Audio, Lamps}, {Samurai, OldToys, Photos}};
// その こが はじめて いる かい (0 = うりばには いない)
inline int homeFloor(int kind) {
    if (kind == Jack) return 3;
    for (int f = 1; f < kRoof; ++f)
        for (int c : layout[f])
            if (corners[c].foe == kind) return f;
    return 0;
}
inline bool lives(int kind, int floor) {
    if (floor < 1 || floor >= kRoof) return false;
    if (kind == Jack) return zoneOf(floor) == 1;
    for (int c : layout[floor])
        if (corners[c].foe == kind) return true;
    return false;
}

// かたって いるのは おおどけい。むかえを まちながら みんなを まもって いる つもり
inline constexpr const char* news[kRoof + 1] = {
    "",
    "ほんじつは へいてん しました。\n1かい しょくりょうひん うりば。\nしょうひんの みなさまは\nたなへ おもどり ください。",
    "2かい わがしと だいどころ。\nおきゃくさま、しょうひんを\nつれださないで ください。\nその こたちは まちあわせちゅう。",
    "3かい おもちゃうりば。\nむかし いちばん にぎやかでした。\nおちている どうぐに にせものが\nまざって います。ごちゅういを。",
    "4かい ぬいぐるみと ぶんぼうぐ。\nまいごの おしらせです。\n…いいえ。まいごは わたしたちの\nほう かもしれません。",
    "5かい ふじんふく うりば。\nマネキンに せなかを むけないで。\nあのこは みて もらえるのを\n30ねん まって います。",
    "6かい くつと かばん。\nあさには トラックが きます。\nですから、あさは きません。\nわたしが こさせません。",
    "7かい せいかつかでん。\nきいろく ひかる ゆかから\nはなれて ください。\n…しんぱい している わけでは。",
    "8かい テレビと おんきょう。\nむかいの みせに あかりが…\nあれは あの ひとの みせ。\nもどって きたのですか?",
    "9かい さよなら てんらんかい。\n50ねんの おもいでを あつめました。\nどうぞ ごゆっくり。\nできれば いつまでも。",
    "ボーン… ボーン…\n\nやくそくの ひとが くるまで\nよるは おわらせない!"};

}  // namespace uri::depart
