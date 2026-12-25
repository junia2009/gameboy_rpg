#include "musubi.h"
#include "sato.h"
#include "world.h"
#include "shade.h"

#include "extras.h"

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- 会話
Talk talkMom(GameState& g) {
    if (!g.has(kFlagTalkedMom)) {
        g.set(kFlagTalkedMom);
        return {
            "あら {N}、おはよう！\nよく ねむれた？",
            "そうそう、やしろの おばばさまが\n{N}を よんでいたわよ。",
            "やしろは むらの ひだりうえ。\nあかい とりいが めじるしよ。",
        };
    }
    if (g.has(kFlagGotStarter))
        return Talk({g.tod == Tod::Morning ? "おはよう、{N}！" : g.tod == Tod::Night ? "{N}、おそくまで おつかれさま！" : "{N}、おかえり！", "ちびがみと いっしょに\nすこし やすんでいきなさい。"}, Action::Heal);
    if (g.has(kFlagDay2))
        return {"おはよう！ きょうは ぎしきの ひね。", "おばばさまが やしろで まってるわ。\nいってらっしゃい！"};
    if (g.has(kFlagMetObaba))
        return {"あしたは いよいよ ぎしきね！", "きょうは はやく ねなさい。\n{N}の ふとんは まどの したよ。"};
    return {"おばばさまの やしろは\nむらの ひだりうえよ。"};
}

Talk talkObaba(GameState& g) {
    // さきに ねて 2にちめに なっていたら、そのまま ぎしきを はじめる
    if (!g.has(kFlagMetObaba) && g.has(kFlagDay2)) g.set(kFlagMetObaba);
    if (!g.has(kFlagMetObaba)) {
        g.set(kFlagMetObaba);
        return {
            "おお、{N}。よく きたねえ。",
            "この さとの やまや かわには\n『ちびがみ』が すんでいる。",
            "ひとと ちびがみは むかしから\nちからを あわせて くらしてきた。",
            "{N}も もう 10さい。\nじぶんの ちびがみと であう としだ。",
            "あした、やしろで『であいの ぎしき』を\nひらくとしよう。",
            "きょうは むらを ゆっくり みて\nはやめに ねるんだよ。",
        };
    }
    if (Talk t = satoObaba(g); !t.lines.empty()) return t;  // さとづくり: ふるい にっき
    if (g.has(kFlagGotStarter)) return Talk({"おや、つかれているね。\nやすんでいきな。"}, Action::Supply);
    if (g.has(kFlagDay2)) {
        return Talk({"おはよう {N}。\nミナモも きているね。", "では『であいの ぎしき』を\nはじめるとしよう。",
                     "さいだんの みっつの たまには\nちびがみが ねむっている。", "{N}、ひとつ えらびなさい。"},
                    Action::ChooseStarter);
    }
    return {"あしたの ぎしき、\nわすれるでないよ。"};
}

Talk talkGuard(GameState& g) { return Talk(northGateLines(g), Action::None); }

Talk talkKid(GameState&) {
    return {"ねえねえ、しってる？\nいけの ほとりで ちびがみを みたよ！",
            "ひかる たま みたいで\nすっごく きれいだったんだ！"};
}

Talk talkFarmer(GameState&) {
    return {"ことしも いい こめが\nとれそうだ。", "たんぼの ちびがみさまの\nおかげだなあ。"};
}

Talk talkMinamo(GameState& g) {
    if (g.has(kFlagGotStarter)) {
        if (g.has(kFlagBeatRival))
            return {"つぎは ぜったい まけないからね！", "こみちで ちびがみを\nいっぱい みつけようね！"};
        return {"えへへ、さいしょの うでくらべは\nわたしの かち！", "こみちで ちびがみを\nいっぱい みつけようね！"};
    }
    if (!g.has(kFlagMetMinamo)) {
        g.set(kFlagMetMinamo);
        return {
            "あ、{N}！ おはよう！",
            "あしたは ぎしきだね！\nどんな ちびがみに であえるかな？",
            "わたし、みずの ちびがみが いいなあ。\n{N}は？",
        };
    }
    return {"あしたは どっちが はやく\nやしろに つくか きょうそうね！"};
}

Talk talkMinamoShrine(GameState&) { return {"{N}、おそいよ！\nわたし ずっと まってたんだから。"}; }

Talk talkMerchant(GameState& g) {
    return Talk({"だんごやの おじさん「" + std::string(todGreeting(g.tod)) + "\nやきたての おだんごは いかが？」"}, Action::Shop);
}
Talk readStall(GameState&) { return {"あまい しょうゆの\nいい においが する…"}; }
Talk talkTrainer(GameState&) { return {}; }  // じっさいの かいわは trainerDef

Talk talkHiker(GameState&) {
    return {"くさむらに はいると\nちびがみが とびだしてくるよ！",
            "よわってきたら むらに もどって\nおばばに みてもらうと いい。"};
}

bool minamoAtHome(const GameState& g) { return !(g.has(kFlagDay2) && !g.has(kFlagGotStarter)); }
bool minamoAtShrine(const GameState& g) { return g.has(kFlagDay2) && !g.has(kFlagGotStarter); }

Talk readTownSign(GameState&) { return {"ここは ねっこむら\nーやまと たんぼの ちいさな さとー"}; }
Talk readShrineSign(GameState&) { return {"ねっこやしろ\nちびがみさまを まつる やしろ"}; }
Talk readHomeSign(GameState&) { return {"{N}の いえ"}; }
Talk readFarmSign(GameState&) { return {"ミナモの いえ\nとれたて やさい あります"}; }
Talk readMailbox(GameState& g) {
    if (!g.has(kFlagReadMailbox)) {
        g.set(kFlagReadMailbox);
        return {"ゆうびんうけを のぞいた。", "…からっぽだ。"};
    }
    return {"ゆうびんうけは からっぽだ。"};
}
Talk readHearth(GameState&) { return {"いろりの ひが\nぱちぱち もえている。"}; }
Talk readChest(GameState&) { return {"たんすの なかは\nきれいに たたまれた ふくで いっぱい。"}; }
Talk readBoxShrine(GameState&) {
    return Talk({"ちびがみの おやしろ", "ちびがみを あずけたり\nつれだしたり できる。"}, Action::Box);
}
Talk readAltar(GameState& g) {
    if (g.has(kFlagGotStarter)) return {"ちびがみさまへの おそなえものが\nならんでいる。"};
    return {"みっつの ひかる たまが\nならんでいる。"};
}
Talk readWindow(GameState&) { return {"まどの そとに\nあおい そらが みえる。"}; }
Talk readFuton(GameState& g) {
    // ぎしきの まえの よる: ねると 2にちめの あさに なる (おばばに あう まえでも ねられる)
    if (!g.has(kFlagDay2))
        return Talk({"ふかふかの ふとん。", "ねむりますか？"}, Action::Sleep, true);
    // そのあとは ひとやすみして なかまを かいふくできる
    if (g.has(kFlagGotStarter))
        return Talk({"ふかふかの ふとん。", "すこし やすみますか？"}, Action::Heal, true);
    return {"ふかふかの ふとん。\nいまは ねむくない。"};
}
Talk readRouteSign(GameState&) { return {"ささやきの こみち\n↑ ちびがみの もり  ↓ ねっこむら"}; }
Talk readRockSign(GameState& g) {
    if (rocksCleared(g)) return {"この さき『ちびがみの もり』", "がけくずれの いわは\nきれいに どかされている。"};
    return {"この さき『ちびがみの もり』", "…がけくずれで いまは\nとおれないようだ。"};
}

// ---------------------------------------------------------------- ちびがみの もり
Talk readForestSign(GameState&) { return {"ちびがみの もり\nー ふかい もりには ふるい かみが ねむる ー"}; }
Talk readHokora(GameState&) {
    return Talk({"こけむした ちいさな いしの ほこら。", "てを あわせますか？"}, Action::Heal, true);
}
Talk readDeepSign(GameState&) { return {"← にし かわせの さと\n   やしろの しれんが うけられます"}; }
Talk talkElder(GameState&) {
    return {"おや、こんな おくまで よく きたね。",
            "この もりの いちばん おくには\n『くくのち』さまが ねむっておる。",
            "すべての きの おやがみさまじゃ。\nいつか あえると いいねえ。",
            "ほこらに てを あわせると\nちびがみが げんきに なるよ。"};
}

// ---------------------------------------------------------------- かわせの さと
Talk readKawaseSign(GameState&) { return {"かわせの さと\nー かわの せせらぎと しれんの さと ー"}; }
Talk readTrialSign(GameState&) {
    return {"みずの やしろ", "ここで しれんを のりこえた ものに\n『みずの しるし』を さずける。"};
}
Talk readSouthSign(GameState&) { return {"↓ みなみ いなほの あぜみち\n   その さき ひのもと まち"}; }
Talk talkHealer(GameState&) {
    return Talk({"くすしの ババ「たびの おかた、\nちびがみを やすませて いくかい？」"}, Action::Heal, true);
}
Talk talkRiverKid(GameState&) {
    return {"かわに きゅうりを うかべておくと\nかわっぱが よってくるんだって！",
            "あと、みずの ちびがみには\nいかずちの わざが よく きくよ。"};
}
Talk talkFisher(GameState& g) {
    if (g.beat(kTrainerMizuki))
        return {"しるしを もらったのかい！ たいしたもんだ。",
                "かんぬしさまの はなしでは、うみの\nずっと おくに『わたつみ』さまが いるとか。"};
    return {"やしろの かんぬしさまは\nみずの ちびがみの つかいてだ。", "ひや つちの ちびがみでは\nちょっと くろうするかもな。"};
}
Talk readTrialAltar(GameState&) { return {"しずかに みずが ながれる\nちいさな いけが ある。"}; }

// ---------------------------------------------------------------- だい9しょう: クリアの あとの でんせつ
bool showPostGame(const GameState& g) { return g.beat(kClearBit); }
// ---- かげの まき (shade.h)
bool showShade(const GameState& g) { return g.beat(kClearBit) && g.beat(kShadeIntroBit); }
Talk talkShadeYasomaga(GameState& g) {
    if (g.beat(kDawnBit))
        return {"ヤソマガ「ふりかえらずに あるくのは\nわすれる ことでは なかった。」", "ヤソマガ「…ありがとう、{N}。\nこの かげは もう こわくない。」"};
    if (g.beat(kTowerBit))
        return {"ヤソマガ「もんは わたしが ささえる！\nユラの てを はなすな！」"};
    if (g.beat(kShadowBit))
        return {"ヤソマガ「『あけがたの とう』…\nそこに ユラが いるのだな。」", "ヤソマガ「こんどは わたしも いくぞ。」"};
    if (g.beat(kCityStageBit))
        return {"ヤソマガ「じぶんの かげと むきあうか…\nおまえなら できる。」", "ヤソマガ「かげは おまえと おなじ\nちびがみを つかう。くふう しろ。」"};
    if (g.beat(kShadeStageBit))
        return {"ヤソマガ「…ユラの なまえに\nむねを いためた むすめが いた、と？」", "ヤソマガ「つぎは『オリュンの みやこ』。\nもんは もう ひらいて いる。」"};
    return {"ヤソマガ「…きたか、{N}。\nおまえも かげを とられたな。」", "ヤソマガ「この もんの さきは\n『かげの くに』。」",
            "ヤソマガ「われらの しらない\nかみがみが すむ くにだ。」", "ヤソマガ「わたしの いもうと ユラも\nむかし かげを おって あちらへ いった。」",
            "ヤソマガ「つれもどす とちゅう、わたしは\nいちどだけ ふりかえって しまった…」", "ヤソマガ「もんは もう わたしを\nとおしては くれぬ。」",
            "ヤソマガ「たのむ、{N}。\nユラを さがして くれ。」"};
}
bool showDawn(const GameState& g) { return g.beat(kDawnBit); }
Talk talkZenos(GameState&) {
    return {"ゼノス「かげの ある ひるさがりとは\nよい ものだな。」", "ゼノス「この むらの おだんごを\nみやこにも もって かえりたい。」", "ゼノス「また もんを くぐるが よい。\nいつでも かんげいしよう。」"};
}
Talk readShadeGate(GameState& g) {
    if (g.party.empty()) return {"いしの もんは しずまりかえっている。"};
    return Talk({"しろい いしの もん。 みたことの ない\nもじが きざまれている。", "もんの むこうへ いきますか？"}, Action::Shade, true);
}
bool showOokuni(const GameState& g) { return g.beat(kClearBit) && g.caught.count() >= 150; }
Talk talkLegendKagutsuchi(GameState&) { return {"ちの そこから ごうごうと\nほのおが ふきあがる…", "かぐつち「…わが ほのおに\nたえられるか？」"}; }
Talk talkLegendWatatsumi(GameState&) { return {"かわの みずが うずを まいて\nもりあがった！", "わたつみ「…うみから かわを\nさかのぼって きた。 ためさせて もらおう」"}; }
Talk talkLegendKukunochi(GameState&) { return {"もりの きぎが いっせいに\nざわめいた…", "くくのち「…よく きたね。\nもりの こどもたちが せわに なった」"}; }
Talk talkLegendOoyamatsu(GameState&) { return {"じめんが ゆっくりと\nもちあがった…！", "おおやまつ「…ふわぁ。 よく ねた。\nさて、ひとつ あそぼうか」"}; }
Talk talkLegendFuuji(GameState&) { return {"はらっぱに おおかぜが\nふきあれる！", "ふうじ「かぜの ふくろが\nうずうず しとる！ いくぞ！」"}; }
Talk talkLegendRaiji(GameState&) { return {"そらで たいこが\nどんどこ なりひびく！", "らいじ「どんどこ どーん！\nかみなりさまの おでましだ！」"}; }
Talk talkLegendShirahime(GameState&) { return {"ふぶきの なかに しろい\nひめが たって いる…", "しらひめ「…さむかった でしょう。\nでも てかげんは しませんよ」"}; }
Talk talkLegendKanayama(GameState&) { return {"こうざんの おくで\nなにかが きらりと ひかった…", "かなやま「…てつの こえが きこえる。\nそなたの こころは かたいか？」"}; }
Talk talkLegendTsukuyo(GameState&) { return {"みずうみに まんげつが\nうつって いる…", "つくよ「…あねうえを たすけて\nくれたのですね。 おれいに しょうぶを」"}; }
Talk talkLegendYomotsu(GameState&) { return {"さかの そこから\nつめたい かぜが…", "よもつ「…いきた ものが ここまで\nくるとは。 ちからを みせよ」"}; }
Talk talkLegendOokuni(GameState&) { return {"しろい うさぎを つれた\nおおきな かみさまが いる…", "おおくに「ちびがみたちと\nたくさん えんを むすんだね。 さあ、さいごの えんを！」"}; }
Talk talkLegendSage(GameState& g) {
    int seen = 0;
    for (int i = 0; i < 12; ++i) seen += g.beat(kLegendBit + i) ? 1 : 0;
    Lines l = {"ものしり「たびを おえた おまえに\nでんせつの うわさを おしえよう」",
            "「ほのおの やま、かわせ、もりの おく、\nかざはや、かみなり とうげ…」",
            "「しらゆきの いただき、こうざんの おく、\nつくよの みずうみ、よみの そこ」",
            "「たかまがはらにも ねむる かみが いる。\nそして ちびがみを 150 なかまに すると…」",
            "「いままでに あった でんせつは\n" + std::to_string(seen) + "/12 じゃ。」"};
    const auto miss = missingLegends(g, false);
    if (miss.empty()) {
        l.push_back("「なんと！ でんせつの ちびがみ\nみんなと えんを むすんだか！」");
        return Talk(l, Action::None);
    }
    l.push_back("「まだ なかまに して いないのは…」");
    for (size_t i = 0; i < miss.size(); i += 4) {  // 1ページに 4つ
        std::string p;
        for (size_t k = i; k < std::min(miss.size(), i + 4); ++k)
            p += (k == i ? "" : k == i + 2 ? "\n" : "・") + std::string(speciesDef(miss[k]).name);
        l.push_back(p);
    }
    if (!missingLegends(g, true).empty()) {
        l.push_back("「たおして しまった ものも おるな。\nなに、あんずるな。」");
        l.push_back("「ためしの とうで 1かい かつか\nさかきで あさひを もういちど みれば」");
        l.push_back("「もとの ばしょに\nもどって くるぞ。」");
    }
    return Talk(l, Action::None);
}

MapDef makeKawase() {
    MapDef m;
    m.name = "かわせの さと";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TTTT..................TTTT",
        "TT.........,............TT",
        "TT............*.........TT",
        "TT......................TT",
        "TT......................TT",
        "TT.,..:...............*.TT",
        "TT....:.................TT",
        "TT....:.................TT",
        "TT....::::::::::::::::::::",
        "TT....::::::::::::::::::::",
        "TT.*........::..=======.TT",
        "TT..........::..=======.TT",
        "TT~~~~~~~~~~HH~~~~~~~~~~TT",
        "TT~~~~~~~~~~HH~~~~~~~~~~TT",
        "TT..........::..........TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"*\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT........*.::.....,....TT",
        "TTTTTTTTTTTT::TTTTTTTTTTTT"
    };
    m.buildings = {{4, 2, 6, 4, BuildingStyle::Shrine, 2, MapId::Trial, 7, 21}};
    m.toriis = {{5, 6}};
    m.npcs = {
        {11, 6, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 6, Dir::Down, Look::Merchant, false, talkMerchant},
        {8, 12, Dir::Down, Look::Kid, true, talkRiverKid},
        {19, 15, Dir::Up, Look::Farmer, false, talkFisher},
    };
    m.props = {
        {15, 5, PropKind::Stall, readStall},
        {16, 5, PropKind::Hidden, readStall},
        {21, 8, PropKind::Sign, readKawaseSign},
        {10, 6, PropKind::Hokora, readBoxShrine},
        {8, 7, PropKind::Sign, readTrialSign},
        {11, 20, PropKind::Sign, readSouthSign},
    };
    m.warps = {
        {25, 9, MapId::Forest, 1, 3, Dir::Right},
        {25, 10, MapId::Forest, 1, 4, Dir::Right},
        {12, 21, MapId::Inaho, 12, 1, Dir::Down},
        {13, 21, MapId::Inaho, 13, 1, Dir::Down},
    };
    m.encounters = {
        {SpeciesId::Kawappa, 11, 14, 30},
        {SpeciesId::Shijimin, 11, 14, 25},
        {SpeciesId::Gorosuke, 11, 14, 15},
        {SpeciesId::Hotarukko, 11, 13, 15},
        {SpeciesId::Houhou, 11, 13, 15},
        {SpeciesId::Shitoshito, 11, 14, 12}, {SpeciesId::Kamekko, 12, 14, 8}, {SpeciesId::Tsurubekko, 11, 14, 10},
    };
    m.legends = {{5, 12, SpeciesId::Watatsumi, 70, kLegendBit + 1, talkLegendWatatsumi, showPostGame}};
    return m;
}

MapDef makeTrial() {
    MapDef m;
    m.name = "みずの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xfff~~fff~~fffx",
        "xfffssfffccfffx",
        "x~c~~~~i~~~~i~x",
        "x~c~~~~i~~~~i~x",
        "xvff~~fff~~vffx",
        "xfff~~fffiifffx",
        "x~c~~~~~~~~~c~x",
        "x~c~~~~~~~~~c~x",
        "xjff~~jff~~fffx",
        "xfffaafffeefffx",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Guard, false, talkTrainer, nullptr, 8},
        {4, 5, Dir::Right, Look::Kid, false, talkTrainer, nullptr, 7},
    };
    m.props = {{6, 1, PropKind::Hidden, readTrialAltar}, {7, 1, PropKind::Hidden, readTrialAltar}, {8, 1, PropKind::Hidden, readTrialAltar}};
    m.exits = {{7, 22, MapId::Kawase, 6, 6}};
    m.warps = {{1, 19, MapId::Trial, 2, 1, Dir::Down}, {2, 0, MapId::Trial, 1, 20, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい1しょう: いなほの あぜみち・ひのもと まち
Talk readInahoSign(GameState&) { return {"いなほの あぜみち", "↑ かわせの さと   ↓ ひのもと まち"}; }
Talk readScarecrow(GameState&) {
    return {"かかしが たっている。", "…なんだか こちらを\nみている きが する。"};
}
Talk talkPaddyGranny(GameState& g) {
    if (g.beat(11))
        return {"あの くろい はおりの ひとたち…\nまがつしゅう と いうんだって。",
                "やおよろずの かみさまの ちからを\nあつめて なにを する きだろうね。"};
    return {"このごろ おひさまが\nすこし くらい きが しないかい？", "いねの そだちも わるくてねえ…"};
}
bool showGrunt1(const GameState& g) { return !g.beat(11); }

MapDef makeInaho() {
    MapDef m;
    m.name = "いなほの あぜみち";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTT",
        "TT..........::......TT",
        "TT.====.....::..====TT",
        "TT.====.....::..====TT",
        "TT.====.\"\"..::\"\"====TT",
        "TT......\"\"..::\"\"....TT",
        "TT::::::::::::......TT",
        "TT::...*.,.........*TT",
        "TT::.\"\"\"\"\"\"\".=====..TT",
        "TT::.\"\"\"\"\"\"\".=====..TT",
        "TT::.........=====..TT",
        "TT::::::::::::::::..TT",
        "TT...=====......::..TT",
        "TT...=====..*...::..TT",
        "TT.\"\"=====\"\"\"\"\"\"::..TT",
        "TT.\"\"\"\"\"\"\"\"\"\"\"\"\"::..TT",
        "TT..............::..TT",
        "TT~~~~~~~~~~~~~~HH~~TT",
        "TT~~~~~~~~~~~~~~HH~~TT",
        "TT..............::..TT",
        "TT.====.\"\"\"\"\"\"\".::..TT",
        "TT.====.\"\"\"\"\"\"\".::..TT",
        "TT.====.........::..TT",
        "TT::::::::::::::::..TT",
        "TT::...*....====....TT",
        "TT::.\"\"\"\"...====.,..TT",
        "TT::.\"\"\"\"...====....TT",
        "TT::................TT",
        "TT:::::::::::.......TT",
        "TT.........::..===..TT",
        "TT..\"\"\"\"...::..===..TT",
        "TT..\"\"\"\"...::.......TT",
        "TT.........::.......TT",
        "TTTTTTTTTTT::TTTTTTTTT"
    };
    m.npcs = {
        {9, 12, Dir::Down, Look::Farmer, false, talkTrainer, nullptr, 9},
        {6, 19, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 10},
        {16, 16, Dir::Right, Look::Magatsu, false, talkTrainer, showGrunt1, 11},
        {18, 26, Dir::Left, Look::Obaba, false, talkPaddyGranny},
    };
    m.props = {
        {14, 2, PropKind::Sign, readInahoSign},
        {7, 3, PropKind::Hidden, readScarecrow},
        {14, 27, PropKind::Sign, readInahoSign},
    };
    m.warps = {
        {12, 0, MapId::Kawase, 12, 20, Dir::Up},
        {13, 0, MapId::Kawase, 13, 20, Dir::Up},
        {11, 33, MapId::Hinomoto, 13, 1, Dir::Down},
        {12, 33, MapId::Hinomoto, 14, 1, Dir::Down},
    };
    m.encounters = {
        {SpeciesId::Inahokko, 14, 17, 25}, {SpeciesId::Doronko, 14, 17, 20}, {SpeciesId::Tsururin, 14, 17, 15},
        {SpeciesId::Kuruppo, 14, 17, 15},  {SpeciesId::Hiyokko, 14, 17, 10}, {SpeciesId::Teruteru, 15, 17, 10},
        {SpeciesId::Kawappa, 15, 17, 5},
    };
    return m;
}

Talk readHinomotoSign(GameState&) { return {"ひのもと まち", "ー かじと まつりの まち ー"}; }
Talk readFireShrineSign(GameState&) {
    return {"ひの やしろ", "かじやの ホムラが\nひの しれんを うけつけます。"};
}
Talk readHinomotoSouth(GameState&) { return {"↓ ほのおの やま", "その さき かみなり とうげ・なるかみの さと"}; }
Talk talkRockWorker(GameState&) {
    return {"やまくずれの あとしまつ ちゅうだ。", "ホムラさんの『ひの しるし』を もっている\nひとなら とおして いいって いわれてるんだが…"};
}
bool showRockWorker(const GameState& g) { return !g.beat(kTrainerHomura); }
Talk readMaskStall(GameState&) {
    return {"おめんやさん の やたい。", "きつね・ひょっとこ・おにの めん…\nどれも いまにも うごきだしそう。"};
}
Talk talkApprentice(GameState&) {
    return {"でしの ヒノキ「たいへんだ！\nやしろの『ひだね』が ぬすまれた！」",
            "「くろい はおりの やつが\nまちの ひがしの ほうへ…」",
            "「ひだねが ないと ししょうは\nしれんが できないんだ！」"};
}
bool showApprentice(const GameState& g) { return !g.beat(kTrainerHidane); }
bool showGrunt2(const GameState& g) { return !g.beat(kTrainerHidane); }
Talk talkFestivalGirl(GameState& g) {
    if (g.beat(kTrainerHomura))
        return {"ひの しるし、おめでとう！", "ホムラさん、まがつしゅうが\nかみさまの たからを ねらってるって。"};
    return {"もうすぐ ひのまつり！", "ちょうちんの ちびがみが\nたくさん あつまってくるの。"};
}
Talk talkSmithKid(GameState&) {
    return {"ホムラさんの ひの ちびがみは\nすごく あついよ！", "みずか つちの ちびがみで\nいどむと いいかもね。"};
}

MapDef makeHinomoto() {
    MapDef m;
    m.name = "ひのもと まち";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTT::TTTTTTTTTTTTT",
        "TT...........::...........TT",
        "TT........*..::...........TT",
        "TT...........::...........TT",
        "TT...........::.........*.TT",
        "TT...........::..,........TT",
        "TT...........::...........TT",
        "TT.....:.....::.....:.....TT",
        "TT.....:.....::.....:.....TT",
        "TT.....:.....::.....:.....TT",
        "TT::::::::::::::::::::::::TT",
        "TT::::::::::::::::::::::::TT",
        "TT...........::.......:...TT",
        "TT.*.........::...........TT",
        "TT.........*.::.......:...TT",
        "TT...........::..~~~~.:..*TT",
        "TT...,.......::..~~~~.:...TT",
        "TT...........::..~~~~.:...TT",
        "TT:::::::::::::.......:...TT",
        "TT...........::.......:...TT",
        "TT.\"\"\"\"\"\"....::..*....:...TT",
        "TT.\"\"\"\"\"\"....::.......:...TT",
        "TT.\"\"\"\"\"\"....:::::::::::::TT",
        "TT.\"\"\"\"\"\"....::...........TT",
        "TT...........::...........TT",
        "TTTTTTTTTTTTT::TTTTTTTTTTTTT"
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::FireTrial, 7, 24},
        {17, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
        {3, 13, 5, 4, BuildingStyle::Farm, 2, MapId::Count, 0, 0},
    };
    m.npcs = {
        {7, 7, Dir::Down, Look::Kid, false, talkApprentice, showApprentice},
        {10, 12, Dir::Down, Look::Obaba, false, talkHealer},
        {17, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 19, Dir::Left, Look::Lass, true, talkFestivalGirl},
        {9, 19, Dir::Down, Look::Kid, true, talkSmithKid},
        {24, 22, Dir::Left, Look::Magatsu, false, talkTrainer, showGrunt2, kTrainerHidane},
        {13, 24, Dir::Up, Look::Hiker, false, talkRockWorker, showRockWorker},
        {14, 24, Dir::Up, Look::Hiker, false, talkRockWorker, showRockWorker},
    };
    m.props = {
        {12, 2, PropKind::Sign, readHinomotoSign},
        {9, 7, PropKind::Sign, readFireShrineSign},
        {11, 12, PropKind::Hokora, readBoxShrine},
        {16, 12, PropKind::Stall, readStall},
        {17, 12, PropKind::Hidden, readStall},
        {19, 12, PropKind::Stall, readMaskStall},
        {20, 12, PropKind::Hidden, readMaskStall},
        {12, 24, PropKind::Sign, readHinomotoSouth},
    };
    m.warps = {
        {13, 0, MapId::Inaho, 11, 32, Dir::Up},
        {14, 0, MapId::Inaho, 12, 32, Dir::Up},
        {13, 25, MapId::FireMt, 10, 1, Dir::Down},
        {14, 25, MapId::FireMt, 11, 1, Dir::Down},
    };
    m.encounters = {
        {SpeciesId::Kamadon, 17, 20, 25}, {SpeciesId::Chouchibi, 17, 20, 25}, {SpeciesId::Omenko, 17, 20, 20},
        {SpeciesId::Manekikko, 17, 20, 15}, {SpeciesId::Komakko, 17, 20, 15},
    };
    return m;
}

Talk readForge(GameState&) { return {"まっかな ほのおが\nごうごうと もえている。"}; }

MapDef makeFireTrial() {
    MapDef m;
    m.name = "ひの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffhhhffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "RfffffffFfffffR",
        "RdRRRRRRRRRRRfR",
        "RfffffRfflRfffR",
        "RfRRRfRfRRRfRRR",
        "RfflRfRfffffffR",
        "RRRRRfRyRRRRRfR",
        "RfffffRfffffffR",
        "RdRfRRRfRfRfRRR",
        "RfRlRfffRfRfRfR",
        "RfRRRfRRRfRfRfR",
        "RfffRfflRfRfRfR",
        "RfRdRyRRRfRfRdR",
        "RlRfffBfffRfffR",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Smith, false, talkTrainer, nullptr, kTrainerHomura},
        {10, 5, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 12},
    };
    m.props = {{6, 1, PropKind::Hidden, readForge}, {7, 1, PropKind::Hidden, readForge}, {8, 1, PropKind::Hidden, readForge}};
    m.exits = {{7, 25, MapId::Hinomoto, 7, 7}};
    m.warps = {{1, 22, MapId::FireTrial, 2, 1, Dir::Down}, {2, 0, MapId::FireTrial, 1, 23, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい2しょう: ほのおの やま・かみなり とうげ・なるかみの さと
SpeciesId playerStarter(const GameState& g) {
    if (g.hasCaught(SpeciesId::Shizumaru)) return SpeciesId::Shizumaru;
    if (g.hasCaught(SpeciesId::Mebuki)) return SpeciesId::Mebuki;
    return SpeciesId::Honoko;
}
Talk readFireMtSign(GameState&) { return {"ほのおの やま", "ようがんに ちかづかない こと！"}; }
Talk readDeepHeat(GameState&) {
    return {"おくから ものすごい ねつが\nながれてくる…", "いまは とても\nちかづけそうに ない。"};
}
Talk readPassSign(GameState&) { return {"かみなり とうげ", "↑ ほのおの やま   ↓ なるかみの さと"}; }
Talk readPassStone(GameState&) {
    return {"ふるい いしぶみが ある。", "『くもの うえに たいこを うつ かみ\nかぜの ふくろを かつぐ かみ あり』"};
}
bool showMinamoFor(const GameState& g, SpeciesId mine) { return playerStarter(g) == mine; }
bool showMinamoA(const GameState& g) { return showMinamoFor(g, SpeciesId::Honoko); }
bool showMinamoB(const GameState& g) { return showMinamoFor(g, SpeciesId::Shizumaru); }
bool showMinamoC(const GameState& g) { return showMinamoFor(g, SpeciesId::Mebuki); }

MapDef makeFireMt() {
    MapDef m;
    m.name = "ほのおの やま";
    m.indoor = false;
    m.border = 'R';
    m.rows = {
        "RRRRRRRRRRrrRRRRRRRRRR",
        "RRRRRRRRRrrrrrRRRRRRRR",
        "RRRRRRRRRrrrrrRRRRRRRR",
        "RRRRRRRRRrrrorRRRRRRRR",
        "RRrrrrrrrrrrrrRRRRRRRR",
        "RRrLLLLLrQQQQrrrrrrrRR",
        "RRrLLLLLrQQQQrrrrrrrRR",
        "RRrLLLLLrQQQQrrrrrrrRR",
        "RRrrrrrrrQQQQrLLLLrrRR",
        "RRrrrrrrrrrrrrLLLLrrRR",
        "RRQQQQQrrrrrrrrrrrrrRR",
        "RRQQQQQrrrRRRRRRRRRRRR",
        "RRQQQQQrrrRRRRRRRRRRRR",
        "RRQQQQQrrrrrrrrrrorrRR",
        "RRrrrorrrrrrrQQQQQQQRR",
        "RRRRRRRRRRrrrQQQQQQQRR",
        "RRRRRRRRRRrrrQQQQQQQRR",
        "RRrrrrrrrrrrrQQQQQQQRR",
        "RRrrrrrrrrrrrrrrrrrrRR",
        "RRrrrrLLLLLrooorrrrrRR",
        "RRrrrrLLLLLroooQQQQQRR",
        "RRrrrrLLLLLrrrrQQQQQRR",
        "RRrrrrrrrrrrrrrQQQQQRR",
        "RRrrrrrrrorrrrrQQQQQRR",
        "RRRRRRRRRRRrrrrQQQQQRR",
        "RRRRRRRRRRRrrrrrrrrrRR",
        "RRrQQQQQQrrrrrrrrrrrRR",
        "RRrQQQQQQrrrrrLLLLLrRR",
        "RRrQQQQQQrrrrrLLLLLrRR",
        "RRrQQQQQQrrrroLLLLLrRR",
        "RRrrrrrrrrrrrrrrrrrrRR",
        "RRRRRRRRRRrrRRRRRRRRRR",
    };
    m.npcs = {
        {10, 9, Dir::Down, Look::Magatsu, false, talkTrainer, nullptr, 15},
        {13, 22, Dir::Left, Look::Magatsu, false, talkTrainer, nullptr, 16},
        {5, 18, Dir::Right, Look::Hiker, false, talkTrainer, nullptr, 17},
    };
    m.props = {
        {12, 1, PropKind::Sign, readFireMtSign},
        {2, 22, PropKind::Hidden, readDeepHeat},
        {2, 21, PropKind::Hidden, readDeepHeat},
    };
    m.warps = {
        {10, 0, MapId::Hinomoto, 13, 24, Dir::Up},
        {11, 0, MapId::Hinomoto, 14, 24, Dir::Up},
        {10, 31, MapId::Pass, 10, 1, Dir::Down},
        {11, 31, MapId::Pass, 11, 1, Dir::Down},
    };
    m.encounters = {
        {SpeciesId::Chibimagu, 20, 23, 25}, {SpeciesId::Hiuchikko, 20, 23, 25}, {SpeciesId::Koroishi, 20, 23, 20},
        {SpeciesId::Fuigon, 21, 23, 15},    {SpeciesId::Kamadon, 21, 23, 10},   {SpeciesId::Dondobi, 22, 24, 5},
    };
    m.legends = {{3, 21, SpeciesId::Kagutsuchi, 70, kLegendBit + 0, talkLegendKagutsuchi, showPostGame}};
    return m;
}

MapDef makePass() {
    MapDef m;
    m.name = "かみなり とうげ";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTT::TTTTTTTTTT",
        "TT........::.*......TT",
        "TT.\"\"\"\"\"..::..\"\"\"\"\"\"TT",
        "TT.\"\"\"\"\"..::..\"\"\"\"\"\"TT",
        "TT.\"\"\"\"\"..::..\"\"\"\"\"\"TT",
        "TT.\"\"\"\"\"..::........TT",
        "TT........::........TT",
        "TT..::::::::::::::..TT",
        "TT..::..............TT",
        "TT.*::..ooooo.\"\"\"\"\"\"TT",
        "TT..::..o\"\"\"o.\"\"\"\"\"\"TT",
        "TT..::..o\"\"\"o.\"\"\"\"\"\"TT",
        "TT..::..ooooo.\"\"\"\"\"\"TT",
        "TT..::........\"\"\"\"\"\"TT",
        "TT..::::::::::::::..TT",
        "TT..............::..TT",
        "TT____________..::.*TT",
        "TT____________..::..TT",
        "TT..............::..TT",
        "TT.\"\"\"\"\"\"\"\"\"\"\"..::..TT",
        "TT.\"\"\"\"\"\"\"\"\"\"\"..::..TT",
        "TT.\"\"\"\"\"\"\"\"\"\"\"..::..TT",
        "TT.\"\"\"\"\"\"\"\"\"\"\"..::..TT",
        "TT..................TT",
        "TT...:::::::::::::..TT",
        "TT...::.............TT",
        "TT...::.\"\"\"\"\"\".oooooTT",
        "TT*..::.\"\"\"\"\"\".o\"\"\"oTT",
        "TT...::.\"\"\"\"\"\".o\"\"\"oTT",
        "TT...::.\"\"\"\"\"\".o\"\"\"oTT",
        "TT...::........oooooTT",
        "TT...:::::::........TT",
        "TT........::..*.....TT",
        "TTTTTTTTTT::TTTTTTTTTT",
    };
    m.npcs = {
        {12, 7, Dir::Down, Look::Hiker, false, talkTrainer, nullptr, 18},
        {10, 14, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 19},
        {15, 19, Dir::Right, Look::Girl, false, talkTrainer, showMinamoA, kTrainerMinamo2},
        {15, 19, Dir::Right, Look::Girl, false, talkTrainer, showMinamoB, kTrainerMinamo2 + 1},
        {15, 19, Dir::Right, Look::Girl, false, talkTrainer, showMinamoC, kTrainerMinamo2 + 2},
        {9, 24, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 20},
    };
    m.props = {
        {12, 1, PropKind::Sign, readPassSign},
        {12, 32, PropKind::Sign, readPassSign},
        {3, 7, PropKind::Hidden, readPassStone},
    };
    m.warps = {
        {10, 0, MapId::FireMt, 10, 30, Dir::Up},
        {11, 0, MapId::FireMt, 11, 30, Dir::Up},
        {10, 33, MapId::Narukami, 12, 1, Dir::Down},
        {11, 33, MapId::Narukami, 13, 1, Dir::Down},
    };
    m.encounters = {
        {SpeciesId::Biriko, 22, 25, 20},  {SpeciesId::Takoppi, 22, 25, 20}, {SpeciesId::Raiten, 22, 25, 15},
        {SpeciesId::Shideppi, 22, 25, 15}, {SpeciesId::Kuruppo, 22, 24, 15}, {SpeciesId::Kumobiri, 24, 26, 8},
        {SpeciesId::Hesotori, 24, 26, 7},
    };
    m.legends = {{5, 1, SpeciesId::Raiji, 70, kLegendBit + 5, talkLegendRaiji, showPostGame}};
    return m;
}

Talk readNarukamiSign(GameState&) { return {"なるかみの さと", "ー たいこと かみなりの さと ー"}; }
Talk readThunderShrineSign(GameState&) {
    return {"いかずちの やしろ", "たいこうちの ライゾウが\nいかずちの しれんを うけつけます。"};
}
Talk readDrum(GameState&) { return {"おおきな たいこが ある。", "どん！ …おなかに ひびく。"}; }
Talk talkNarukamiElder(GameState& g) {
    if (g.beat(kTrainerRaizou))
        return {"まがつしゅうの やつら、ひがしの\n『くろがね こうざん』に あつまって いるらしい。",
                "あそこの おくには むかしから\nかみさまの かがみが まつられて いてな…"};
    return {"このさとでは かみなりは\nめぐみの しるし。", "かみなりが なると いねが よく みのるんじゃ。"};
}
Talk talkDrumKid(GameState&) {
    return {"ライゾウさんの いかずちは\nみずと かぜに よく きくよ！", "つちの ちびがみなら\nへっちゃら かもね。"};
}
Talk readEastRoad(GameState&) { return {"→ ひがし くろがね こうざん", "その さき たたらの まち"}; }
Talk talkMineGuard(GameState&) {
    return {"この さきは くろがね こうざん。\nあぶないから とおせないよ。", "ライゾウさんに みとめられた\nつよい ひと なら べつ だけど…"};
}
bool showMineGuard(const GameState& g) { return !g.beat(kTrainerRaizou); }

MapDef makeNarukami() {
    MapDef m;
    m.name = "なるかみの さと";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TT..........::..........TT",
        "TT..........::........*.TT",
        "TT.*........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT::::::::::::::::::::::::",
        "TT::::::::::::::::::::::::",
        "TT..........::..........TT",
        "TT........*.::..........TT",
        "TT.\"\"\"\"\"\"\"..::..........TT",
        "TT.\"\"\"\"\"\"\"..::..~~~~~...TT",
        "TT.\"\"\"\"\"\"\"..::..~~~~~...TT",
        "TT.\"\"\"\"\"\"\"..::..~~~~~...TT",
        "TT..........::..........TT",
        "TT...*......::.......*..TT",
        "TT..........::..........TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::ThunderTrial, 7, 22},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.npcs = {
        {10, 12, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 12, Dir::Left, Look::Farmer, false, talkNarukamiElder},
        {6, 19, Dir::Down, Look::Kid, true, talkDrumKid},
        {23, 10, Dir::Left, Look::Miner, false, talkMineGuard, showMineGuard},
        {23, 11, Dir::Left, Look::Miner, false, talkMineGuard, showMineGuard},
    };
    m.props = {
        {11, 2, PropKind::Sign, readNarukamiSign},
        {9, 7, PropKind::Sign, readThunderShrineSign},
        {11, 12, PropKind::Hokora, readBoxShrine},
        {15, 12, PropKind::Stall, readStall},
        {16, 12, PropKind::Hidden, readStall},
        {22, 9, PropKind::Sign, readEastRoad},
        {3, 7, PropKind::Hidden, readDrum},
    };
    m.warps = {
        {12, 0, MapId::Pass, 10, 32, Dir::Up},
        {13, 0, MapId::Pass, 11, 32, Dir::Up},
        {25, 10, MapId::Mine, 1, 10, Dir::Right},
        {25, 11, MapId::Mine, 1, 11, Dir::Right},
    };
    m.encounters = {
        {SpeciesId::Bekokko, 25, 27, 30}, {SpeciesId::Korodaruma, 25, 27, 30}, {SpeciesId::Gorosuke, 25, 27, 20},
        {SpeciesId::Biriko, 25, 27, 20},
    };
    return m;
}

// ---------------------------------------------------------------- だい3しょう: くろがね こうざん・たたらの まち
Talk readMineSign(GameState&) { return {"くろがね こうざん", "らくばんに ちゅうい！"}; }
Talk readMineDeep(GameState&) {
    return {"レールが くらやみの おくへ\nつづいている…", "おくから ふしぎな ちからを かんじる。\nいまは まだ いけそうに ない。"};
}
Talk talkTiredMiner(GameState& g) {
    if (g.beat(kTrainerMukuro)) return {"まがつしゅうが いなくなって\nやっと しごとに もどれるよ。", "ありがとうな！"};
    return {"まがつしゅうの れんちゅうが\nこうざんを のっとっちまった。", "おくの かんぶが『やたの かがみ』を\nもちだそうと してるんだ！"};
}
bool showMukuro(const GameState& g) { return !g.beat(kTrainerMukuro); }

MapDef makeMine() {
    MapDef m;
    m.name = "くろがね こうざん";
    m.indoor = false;
    m.border = 'R';
    m.rows = {
        "RRRRRRRRRRRRRRnRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRnRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRnRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRnRRRRRRVRRRRRRRR",
        "RRRRRRRRRRRRRRnRRRnnnVnnnnnnRR",
        "RRnnnnnnnRRRRRnRRRnnnVnnUnnnRR",
        "RRngggggnRnnnnnnnnnngVgggggnRR",
        "RRngggggnRnnUnnnnnnngVgggggnRR",
        "RRngggggnRnnnnnnnnnngVgggggnRR",
        "RRngggggnRRRRRRRRRnngVgggggnRR",
        "nnnnnnnnnRRRRRRRRRnngYgggggnRR",
        "nnnnnnnnnRRRRRRRRRnnnYnnnnnnRR",
        "RRnnnUnnnRRRRRRRRRnnnVnnnnnnRR",
        "RRnUnnnnnnnnnnnnnnnnnVnnnnUnRR",
        "RRngggggnnUnnnnnnnnnnVnnnnnnRR",
        "RRngggggYYYYYYYYYYYYYnnnnnnnRR",
        "RRngggggYYYYYYYYYYYYYnnnnnnnRR",
        "RRngggggnnnnnnnnnnnnnngggggnRR",
        "RRnnnnnnnnnggggggggnnngggggnRR",
        "RRRRRRRRRnnggggggggUnngggggnRR",
        "RRRRRRRRRnnggggggggnnngggggnRR",
        "RRRRRRRRRRRRRRRRRRRRRnnnnUnnRR",
        "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRRRRRRRRRRRRRR",
    };
    m.npcs = {
        {8, 6, Dir::Down, Look::Miner, false, talkTiredMiner},
        {6, 13, Dir::Right, Look::Miner, false, talkTrainer, nullptr, 27},
        {12, 17, Dir::Up, Look::Magatsu, false, talkTrainer, nullptr, 28},
        {20, 12, Dir::Left, Look::Magatsu, false, talkTrainer, nullptr, 29},
        {16, 7, Dir::Left, Look::Magatsu, false, talkTrainer, nullptr, 30},
        {14, 3, Dir::Down, Look::Kanbu, false, talkTrainer, showMukuro, kTrainerMukuro},
    };
    m.props = {
        {3, 12, PropKind::Sign, readMineSign},
        {21, 3, PropKind::Hidden, readMineDeep},
        {25, 21, PropKind::Hidden, readMineDeep},
    };
    m.warps = {
        {0, 10, MapId::Narukami, 24, 10, Dir::Left},
        {0, 11, MapId::Narukami, 24, 11, Dir::Left},
        {14, 0, MapId::Tatara, 12, 20, Dir::Up},
    };
    m.encounters = {
        {SpeciesId::Kogatana, 27, 30, 18}, {SpeciesId::Kagamikko, 27, 30, 15}, {SpeciesId::Kobankko, 27, 29, 10},
        {SpeciesId::Kabutokko, 28, 30, 10}, {SpeciesId::Haniwakko, 27, 30, 17}, {SpeciesId::Namazun, 27, 30, 15},
        {SpeciesId::Koumorin, 27, 30, 15},
    };
    m.legends = {{22, 4, SpeciesId::Kanayama, 70, kLegendBit + 7, talkLegendKanayama, showPostGame}};
    return m;
}

Talk readTataraSign(GameState&) { return {"たたらの まち", "ー てつと ほのおの まち ー"}; }
Talk readMetalShrineSign(GameState&) {
    return {"かねの やしろ", "たたらしの カナエが\nかねの しれんを うけつけます。"};
}
Talk readNorthWind(GameState&) { return {"↑ きた かざはやの はら", "かざぐるまの まわる ひろい のはら"}; }
Talk talkWindGuard(GameState&) {
    return {"う… かぜが つよすぎて\nとても すすめないよ…", "かねの しるしを もつ ほどの\nつよい ひと なら、あるいは…"};
}
bool showWindGuard(const GameState& g) { return !g.beat(kTrainerKanae); }
Talk talkMirrorPriest(GameState& g) {
    if (g.beat(kTrainerMukuro))
        return {"『やたの かがみ』を とりもどして\nくれたのかい！", "まがつしゅうは かがみで\nひかりを とじこめる つもり だったらしい…",
                "かがみは やしろに おさめておくよ。\nほんとうに ありがとう！"};
    return {"こうざんの やしろから\nかがみが ぬすまれて しまった…"};
}
Talk talkTataraKid(GameState&) {
    return {"カナエさんの かねの ちびがみは\nとっても かたいんだ。", "ひの わざなら よく とおるよ！"};
}
Talk talkTataraSmith(GameState&) {
    return {"たたらは ふいごで かぜを おくって\nてつを とかす やりかた なんだ。", "ひと と かぜ と ほのおの\nちからを あわせるんだよ。"};
}
Talk readAnvil(GameState&) { return {"おおきな かなとこ。", "かーん！ …いい おとが する。"}; }

MapDef makeTatara() {
    MapDef m;
    m.name = "たたらの まち";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TT..........::..........TT",
        "TT.*........::..........TT",
        "TT..........::........*.TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT::::::::::::::::::::::TT",
        "TT::::::::::::::::::::::TT",
        "TT..........::..........TT",
        "TT........*.::..........TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT..........::..........TT",
        "TT..*.......::.......*..TT",
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::MetalTrial, 7, 25},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.npcs = {
        {10, 13, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 13, Dir::Left, Look::Guard, false, talkMirrorPriest},
        {6, 20, Dir::Down, Look::Kid, true, talkTataraKid},
        {19, 19, Dir::Left, Look::Smith, false, talkTataraSmith},
        {12, 1, Dir::Down, Look::Hiker, false, talkWindGuard, showWindGuard},
        {13, 1, Dir::Down, Look::Hiker, false, talkWindGuard, showWindGuard},
    };
    m.props = {
        {11, 20, PropKind::Sign, readTataraSign},
        {9, 7, PropKind::Sign, readMetalShrineSign},
        {11, 2, PropKind::Sign, readNorthWind},
        {11, 13, PropKind::Hokora, readBoxShrine},
        {15, 13, PropKind::Stall, readStall},
        {16, 12, PropKind::Hidden, readStall},
        {17, 19, PropKind::Hidden, readAnvil},
    };
    m.warps = {
        {12, 21, MapId::Mine, 14, 1, Dir::Down},
        {13, 21, MapId::Mine, 14, 1, Dir::Down},
        {12, 0, MapId::Kazahaya, 16, 26, Dir::Up},
        {13, 0, MapId::Kazahaya, 17, 26, Dir::Up},
    };
    m.encounters = {
        {SpeciesId::Chagamaru, 31, 33, 25}, {SpeciesId::Suzurin, 31, 33, 25}, {SpeciesId::Houkikko, 31, 33, 25},
        {SpeciesId::Warashikko, 31, 33, 15}, {SpeciesId::Kobankko, 31, 33, 10},
    };
    return m;
}

// ---------------------------------------------------------------- だい4しょう: かざはやの はら・つむじの さと
Talk readKazahayaSign(GameState&) { return {"かざはやの はら", "→ ひがし つむじの さと   ↓ たたらの まち"}; }
Talk readSnowNorth(GameState&) { return {"↑ きた しらゆき やま", "ゆきやまの さきに ゆきみの ゆ"}; }
Talk talkSnowGuard(GameState&) {
    return {"この さきは ふぶきが ひどくて\nとても のぼれないよ。", "かぜの しるしを もつ ひと なら\nかぜを よめるかも しれないね。"};
}
bool showSnowGuard(const GameState& g) { return !g.beat(kTrainerSoramaru); }
Talk talkWindRumor(GameState& g) {
    if (g.beat(kTrainerSoramaru))
        return {"かぜが おだやかに なったね。", "くもの うえには ふうじんさまと\nらいじんさまが いるって きいたよ。"};
    return {"この はらの かぜが あれてるのは\nふうじんさまの かぜぶくろが やぶれたから…", "って、てんぐさまが いってたよ。"};
}
Talk talkWindmillMan(GameState&) {
    return {"かざぐるまは かぜの かみさまへの\nおそなえ なんだ。", "くるくる まわると\nかみさまが よろこぶのさ。"};
}

MapDef makeKazahaya() {
    MapDef m;
    m.name = "かざはやの はら";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTTTTT::TTTTTTTTTTTTTTTT",
        "TTTTTTTTTTTTTTTT::TTTTTTTTTTTTTTTT",
        "TT..............................TT",
        "TT.......\"\"\"\"\"\"\"................TT",
        "TT.......\"\"\"\"\"\"\"...*..........Z.TT",
        "TT..............................TT",
        "TT....::::::::::::::::::::::::::::",
        "TT....::::::::::::::::::::::::::::",
        "TT....::..................::....TT",
        "TT\"\"\".::..\"\"\"\"\"\"\"\"\"\"\"\"\"Z..::....TT",
        "TT\"\"\".::..\"\"\"\"\"\"\"\"\"\"\"\"\"...::\"\"\"\"TT",
        "TT\"\"\".::..\"\"\"\"\"\"\"\"\"\"\"\"\"...::\"\"\"\"TT",
        "TT\"\"\".::..\"\"\"\"\"\"\"\"\"\"\"\"\"...::\"\"\"\"TT",
        "TT\"\"\".::*.........Z.......::\"\"\"\"TT",
        "TT\"\"\".::.\"\"\"\"\"\"\"...\"\"\"\"\"..::\"\"\"\"TT",
        "TT\"\"\".::.\"\"\"\"\"\"\"...\"\"\"\"\"..::\"\"\"\"TT",
        "TT\"\"\".::.\"\"\"\"\"\"\"...\"\"\"\"\"..::\"\"\"\"TT",
        "TT\"\"\".::.\"\"\"\"\"\"\"...\"\"\"\"\"..::....TT",
        "TT\"\"\".::.\"\"\"\"\"\"\"..........::....TT",
        "TT....::....Z............*::....TT",
        "TT....::::::::::::::::::::::....TT",
        "TT..............::..............TT",
        "TT..Z....\"\"\"\"\"\".::..\"\"\"\"\"\"...Z..TT",
        "TT.......\"\"\"\"\"\".::..\"\"\"\"\"\"......TT",
        "TT.*.....\"\"\"\"\"\".::..\"\"\"\"\"\"......TT",
        "TT.......\"\"\"\"\"\".::..\"\"\"\"\"\".....*TT",
        "TT..............::..............TT",
        "TTTTTTTTTTTTTTTT::TTTTTTTTTTTTTTTT",
    };
    m.npcs = {
        {16, 21, Dir::Right, Look::Hiker, false, talkTrainer, nullptr, 35},
        {8, 14, Dir::Down, Look::Magatsu, false, talkTrainer, nullptr, 36},
        {25, 13, Dir::Left, Look::Magatsu, false, talkTrainer, nullptr, 37},
        {20, 8, Dir::Down, Look::Lass, false, talkTrainer, nullptr, 38},
        {4, 21, Dir::Down, Look::Farmer, false, talkWindmillMan},
        {29, 9, Dir::Left, Look::Kid, true, talkWindRumor},
        {16, 2, Dir::Down, Look::Hiker, false, talkSnowGuard, showSnowGuard},
        {17, 2, Dir::Down, Look::Hiker, false, talkSnowGuard, showSnowGuard},
    };
    m.props = {
        {18, 26, PropKind::Sign, readKazahayaSign},
        {15, 2, PropKind::Sign, readSnowNorth},
    };
    m.warps = {
        {16, 27, MapId::Tatara, 12, 1, Dir::Down},
        {17, 27, MapId::Tatara, 13, 1, Dir::Down},
        {33, 6, MapId::Tsumuji, 1, 11, Dir::Right},
        {33, 7, MapId::Tsumuji, 1, 12, Dir::Right},
        {16, 0, MapId::Shirayuki, 11, 38, Dir::Up},
        {17, 0, MapId::Shirayuki, 12, 38, Dir::Up},
    };
    m.encounters = {
        {SpeciesId::Soyorin, 32, 35, 20}, {SpeciesId::Kururin, 32, 35, 20}, {SpeciesId::Tsurukko, 33, 35, 15},
        {SpeciesId::Takenokko, 32, 35, 15}, {SpeciesId::Tsubomin, 32, 34, 15}, {SpeciesId::Odorikko, 34, 36, 10},
        {SpeciesId::Kuruppo, 32, 34, 5},
    };
    m.legends = {{25, 3, SpeciesId::Fuuji, 70, kLegendBit + 4, talkLegendFuuji, showPostGame}};
    return m;
}

bool showMinamo3For(const GameState& g, SpeciesId mine, int id) { return playerStarter(g) == mine && !g.beat(id); }
bool showMinamo3A(const GameState& g) { return showMinamo3For(g, SpeciesId::Honoko, kTrainerMinamo3); }
bool showMinamo3B(const GameState& g) { return showMinamo3For(g, SpeciesId::Shizumaru, kTrainerMinamo3 + 1); }
bool showMinamo3C(const GameState& g) { return showMinamo3For(g, SpeciesId::Mebuki, kTrainerMinamo3 + 2); }
Talk readTsumujiSign(GameState&) { return {"つむじの さと", "ー てんぐの すむ やまの さと ー"}; }
Talk readWindShrineSign(GameState&) {
    return {"かぜの やしろ", "てんぐの ソラマルが\nかぜの しれんを うけつけます。"};
}
Talk readEastMoon(GameState&) { return {"→ ひがし つきみの さと", "つきが きれいに みえる さと"}; }
Talk talkFogGuard(GameState&) {
    return {"きりが こくて\nさきが ぜんぜん みえない…", "ゆきの しるしを もつ ひとなら\nこの きりを はらえるかも。"};
}
bool showFogGuard(const GameState& g) { return !g.beat(kTrainerShizuri); }
Talk talkTsumujiElder(GameState& g) {
    if (g.beat(kTrainerSoramaru))
        return {"ソラマルさまが ふうじんさまの\nかぜぶくろを ぬいなおして くださった。", "これで はらの かぜも おさまるじゃろう。"};
    return {"まがつしゅうが ふうじんさまの\nかぜぶくろを やぶって いったのじゃ…", "ソラマルさまが なんとか して\nくださると いいのじゃが。"};
}
Talk talkTsumujiKid(GameState&) {
    return {"ソラマルさまの ちびがみは\nいかずちと ゆきに よわいんだって。", "…あ、ないしょ だよ！"};
}

MapDef makeTsumuji() {
    MapDef m;
    m.name = "つむじの さと";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TT......................TT",
        "TT.*..................*.TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT..T..:....::....:.....TT",
        "::::T:::::::::....:...::::",
        "::::::::::::::::::::::::::",
        "TT..........::..........TT",
        "TT........*.::..........TT",
        "TT.\"\"\"\"\"\"\"..::..........TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT..........::..........TT",
        "TT...*......::.......*..TT",
        "TT......................TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::WindTrial, 7, 23},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.npcs = {
        {4, 12, Dir::Left, Look::Girl, false, talkTrainer, showMinamo3A, kTrainerMinamo3},
        {4, 12, Dir::Left, Look::Girl, false, talkTrainer, showMinamo3B, kTrainerMinamo3 + 1},
        {4, 12, Dir::Left, Look::Girl, false, talkTrainer, showMinamo3C, kTrainerMinamo3 + 2},
        {10, 13, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 13, Dir::Left, Look::Farmer, false, talkTsumujiElder},
        {6, 21, Dir::Down, Look::Kid, true, talkTsumujiKid},
        {23, 11, Dir::Left, Look::Hiker, false, talkFogGuard, showFogGuard},
        {23, 12, Dir::Left, Look::Hiker, false, talkFogGuard, showFogGuard},
    };
    m.props = {
        {11, 3, PropKind::Sign, readTsumujiSign},
        {9, 7, PropKind::Sign, readWindShrineSign},
        {11, 13, PropKind::Hokora, readBoxShrine},
        {15, 13, PropKind::Stall, readStall},
        {16, 12, PropKind::Hidden, readStall},
        {22, 10, PropKind::Sign, readEastMoon},
    };
    m.warps = {
        {0, 11, MapId::Kazahaya, 32, 6, Dir::Left},
        {0, 12, MapId::Kazahaya, 32, 7, Dir::Left},
        {25, 11, MapId::Tsukimi, 1, 11, Dir::Right},
        {25, 12, MapId::Tsukimi, 1, 12, Dir::Right},
    };
    m.encounters = {
        {SpeciesId::Karasukko, 36, 38, 30}, {SpeciesId::Soyorin, 36, 38, 25}, {SpeciesId::Takoppi, 36, 38, 25},
        {SpeciesId::Kururin, 36, 38, 20},
    };
    return m;
}

Talk readFan(GameState&) { return {"おおきな やつでの うちわが\nかざられている。", "ひと あおぎで やまが ゆれそうだ。"}; }

MapDef makeWindTrial() {
    MapDef m;
    m.name = "かぜの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "x+++++fff+++++x",
        "x+R+++++++++++x",
        "x+++++fff+++++x",
        "x+++++++++++++x",
        "xR+++fff++++++x",
        "x++++ff?++++++x",
        "x++++++++++f?+x",
        "x++fff+++++ff+x",
        "x++f?f++5+++++x",
        "x+++++++fff+f?x",
        "x+R+++++fff+ffx",
        "x++++f?fff++++x",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Tengu, false, talkTrainer, nullptr, kTrainerSoramaru},
        {4, 4, Dir::Right, Look::Hiker, false, talkTrainer, nullptr, 43},
        {10, 6, Dir::Left, Look::Hiker, false, talkTrainer, nullptr, 42},
    };
    m.props = {{6, 1, PropKind::Hidden, readFan}, {7, 1, PropKind::Hidden, readFan}, {8, 1, PropKind::Hidden, readFan}};
    m.exits = {{7, 24, MapId::Tsumuji, 7, 7}};
    m.warps = {{1, 21, MapId::WindTrial, 2, 1, Dir::Down}, {2, 0, MapId::WindTrial, 1, 22, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい5しょう: しらゆき やま・ゆきみの ゆ
Talk readShirayukiSign(GameState&) { return {"しらゆき やま", "→ ひがし ゆきみの ゆ"}; }
Talk readPeak(GameState&) {
    return {"↑ いただき", "…ふぶきの むこうに\nだれかの けはいが する。"};
}
Talk talkFrozenHiker(GameState& g) {
    if (g.beat(kTrainerShizuri)) return {"ふぶきが すこし やんだよ。", "いただきには ゆきの めがみさまが\nいるって いいつたえが あるんだ。"};
    return {"さむい… まがつしゅうが\nいただきで なにか していたんだ。", "あいつらが とおってから\nふぶきが ひどく なった…"};
}

MapDef makeShirayuki() {
    MapDef m;
    m.name = "しらゆき やま";
    m.indoor = false;
    m.border = 'P';
    m.rows = {
        "PPPPPPPPPPPPPPPPPPPPPPPP",
        "PPSSSSSSSSSGGSSSSSSSSSPP",
        "PPJJJJJJJPSGGSJJJJJPJSPP",
        "PPJJJJJJJSSGGSJJJJJJJSPP",
        "PPJJJJJJJSSGGSJJJJJJJSPP",
        "PPSSSSSSSSSGGSSSSSSSSSPP",
        "PPSSSSGGGGGGGGGGGGGGGGGG",
        "PPSSSSGGGGGGGGGGGGGGGGGG",
        "PPSSSSGGSSSSSSSSSSSSSSPP",
        "PPSSPSGGSJJJJJJPSSSJJJPP",
        "PPSSSSGGSJJJJJJJSSSJJJPP",
        "PPSSSSGGSJJJJJJJSSSJJJPP",
        "PPSSSSGGSSPSSSSSSSSJJJPP",
        "PPSSSSGGGGGGGGGGGGGSSSPP",
        "PPSSSSGGGGGGGGGGGGGSSSPP",
        "PPJJJSSSSSSSSSSSSGGSSSPP",
        "PPJJJSSSSJJJJJJJSGGSPSPP",
        "PPJJJSSSSJJJJIIJSGGSSSPP",
        "PPJJJSSPSJJJJJJJSGGSSSPP",
        "PPJJJSSSSJJJJJJJSGGSSSPP",
        "PPJJJSSSSJJJJJJJSGGSSPPP",
        "PPSSSSSSSSSSSSSSSGGSSSPP",
        "PPSSGGGGGGGGGGGGGGGSSSPP",
        "PPSSGGGGGGGGGGGGGGGSSSPP",
        "PPSPGGSSSSSSSSSSSSSJJJPP",
        "PPSSGGSJJJJJJIIJSSSJJJPP",
        "PPSSGGSJJJJJJJJJPSSJJJPP",
        "PPSSGGSJJJJJJJJJSSSJJJPP",
        "PPSSGGSJJJJJJJJJSSSJJJPP",
        "PPSSGGSJJJJJJJJJSSSJJJPP",
        "PPSSGGSSSSSSSSSSSSSJJJPP",
        "PPSSGGGGGGGGGSSPSSSSSSPP",
        "PPSSGGGGGGGGGSSSSSSSSSPP",
        "PPSSSSSSSIIGGSJJJJJJJSPP",
        "PPJJJJJJPJSGGSJJJJJJJSPP",
        "PPJJJJJJJJSGGSJJJJJJJSPP",
        "PPJJJJJJJJSGGSJJJJJJJSPP",
        "PPJJJJJJJJSGGSJJJJJJJSPP",
        "PPSSSSSSSSSGGSSSSSSSSSPP",
        "PPPPPPPPPPPGGPPPPPPPPPPP",
    };
    m.npcs = {
        {13, 31, Dir::Left, Look::Hiker, false, talkTrainer, nullptr, 45},
        {6, 27, Dir::Down, Look::Magatsu, false, talkTrainer, nullptr, 46},
        {16, 18, Dir::Left, Look::Magatsu, false, talkTrainer, nullptr, 47},
        {8, 9, Dir::Down, Look::Kid, false, talkTrainer, nullptr, 48},
        {3, 30, Dir::Right, Look::Hiker, false, talkFrozenHiker},
    };
    m.props = {
        {13, 38, PropKind::Sign, readShirayukiSign},
        {13, 1, PropKind::Sign, readPeak},
        {11, 0, PropKind::Hidden, readPeak},
        {12, 0, PropKind::Hidden, readPeak},
    };
    m.warps = {
        {11, 39, MapId::Kazahaya, 16, 1, Dir::Down},
        {12, 39, MapId::Kazahaya, 17, 1, Dir::Down},
        {23, 6, MapId::Yukimi, 1, 11, Dir::Right},
        {23, 7, MapId::Yukimi, 1, 12, Dir::Right},
    };
    m.encounters = {
        {SpeciesId::Yukinko, 37, 40, 20}, {SpeciesId::Tsuraran, 37, 40, 18}, {SpeciesId::Yukidarukko, 37, 40, 15},
        {SpeciesId::Yukiusa, 37, 39, 17}, {SpeciesId::Shimobashira, 38, 41, 10}, {SpeciesId::Yukimushi, 38, 41, 10},
        {SpeciesId::Shirousagi, 40, 42, 5}, {SpeciesId::Yukiwarashi, 40, 42, 5},
    };
    m.legends = {{5, 1, SpeciesId::Shirahime, 70, kLegendBit + 6, talkLegendShirahime, showPostGame}};
    return m;
}

Talk readYukimiSign(GameState&) { return {"ゆきみの ゆ", "ー ゆきを みながら つかる おんせん ー"}; }
Talk readSnowShrineSign(GameState&) {
    return {"ゆきの やしろ", "ゆきおんなの シズリが\nゆきの しれんを うけつけます。"};
}
Talk readOnsen(GameState& g) {
    g.healParty();
    return {"あたたかい おんせんだ。", "ちびがみと いっしょに つかると\nからだの しんまで あたたまった！"};
}
Talk talkOnsenKeeper(GameState& g) {
    if (g.beat(kTrainerShizuri))
        return {"まがつしゅうは ひがしの\nつくよの みずうみに いる らしい。", "つむじの さとの きりも\nあいつらの しわざ かもしれないね。"};
    return {"ゆけむりの むこうに\nまがつしゅうが いたよ。", "シズリさまの ところへ\nむかったみたいだ…"};
}
Talk talkYukimiKid(GameState&) {
    return {"シズリさまの ゆきの ちびがみは\nひと かねの わざに よわいよ。", "おんせんに つかると\nげんきに なるよ！"};
}

MapDef makeYukimi() {
    MapDef m;
    m.name = "ゆきみの ゆ";
    m.indoor = false;
    m.border = 'P';
    m.rows = {
        "PPPPPPPPPPPPPPPPPPPPPPPPPP",
        "PPSSSSSSSSSSSSSSSSSSSSSSPP",
        "PPSSSSSSSSSSSSSSSSSSSSPSPP",
        "PPSPSSSSSSSSSSSSSSSSSSSSPP",
        "PPSSSSSSSSSSGGSSSSSSSSSSPP",
        "PPSSSSSSSSSSGGSSSSSSSSSSPP",
        "PPSSSSSSSSSSGGSSSSSSSSSSPP",
        "PPSSSSSGSSSSGGSSSSGSSSSSPP",
        "PPSSSSSGSSSSGGSSSSGSSSSSPP",
        "PPSSSSSGSSSSGGSSSSGSSSSSPP",
        "PPSSSSSGSSSSGGSSSSGSSSSSPP",
        "GGGGGGGGGGGGGGGGGGGGGGGGPP",
        "GGGGGGGGGGGGGGGGGGGGGGGGPP",
        "PPSSSSSSSSSSGGSSSSSSSSSSPP",
        "PPSSSSSSSSPSGGSSSSSSSSSSPP",
        "PPSKKKKKKSSSGGSSJJJJJJJSPP",
        "PPSKKKKKKGGSGGSSJJJJJJJSPP",
        "PPSKKKKKKGGSGGSSJJJJJJJSPP",
        "PPSKKKKKKSSSGGSSJJJJJJJSPP",
        "PPSSSSSSSSSSGGSSSSSSSSSSPP",
        "PPSSSPSSSSSSGGSSSSSSSPSSPP",
        "PPPPPPPPPPPPPPPPPPPPPPPPPP",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::SnowTrial, 7, 23},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.npcs = {
        {10, 13, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {9, 15, Dir::Down, Look::Farmer, false, talkOnsenKeeper},
        {20, 20, Dir::Down, Look::Kid, true, talkYukimiKid},
        {18, 10, Dir::Down, Look::Magatsu, false, talkTrainer, nullptr, 49},
    };
    m.props = {
        {11, 10, PropKind::Sign, readYukimiSign},
        {9, 7, PropKind::Sign, readSnowShrineSign},
        {11, 13, PropKind::Hokora, readBoxShrine},
        {15, 13, PropKind::Stall, readStall},
        {16, 12, PropKind::Hidden, readStall},
        {8, 16, PropKind::Hidden, readOnsen},
        {8, 17, PropKind::Hidden, readOnsen},
    };
    m.warps = {
        {0, 11, MapId::Shirayuki, 22, 6, Dir::Left},
        {0, 12, MapId::Shirayuki, 22, 7, Dir::Left},
    };
    m.encounters = {
        {SpeciesId::Chibimizuchi, 41, 43, 35}, {SpeciesId::Pokapo, 41, 43, 35}, {SpeciesId::Yukiusa, 41, 43, 20},
        {SpeciesId::Hinatan, 42, 44, 10},
    };
    return m;
}

Talk readIceMirror(GameState&) { return {"こおりの かがみが ある。", "じぶんの いきが しろく うつる。"}; }

MapDef makeSnowTrial() {
    MapDef m;
    m.name = "ゆきの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xPPPPPPSPPPPPPx",
        "xIPIIIIIIIIIIIx",
        "xIPIIIIIIPPPIIx",
        "xIIIIIIIIPIIPIx",
        "xIIIIIIIIIIIIIx",
        "xIIIIII;IIPIIIx",
        "xPIIIIIIIIIIIIx",
        "xSSI6IIIIPIIIIx",
        "xIP6IPIPIIII6Ix",
        "xIIIIIIIIPIIIIx",
        "xIIIIIIIIPIIIIx",
        "xPPPSSSSS7SPPPx",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Yukionna, false, talkTrainer, nullptr, kTrainerShizuri},
        {4, 4, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 51},
        {10, 6, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 50},
    };
    m.props = {{6, 1, PropKind::Hidden, readIceMirror}, {7, 1, PropKind::Hidden, readIceMirror}, {8, 1, PropKind::Hidden, readIceMirror}};
    m.exits = {{7, 24, MapId::Yukimi, 7, 7}};
    m.warps = {{1, 21, MapId::SnowTrial, 2, 1, Dir::Down}, {2, 0, MapId::SnowTrial, 1, 22, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい6しょう: つきみの さと・つくよの みずうみ・よみの さか
Talk readTsukimiSign(GameState&) { return {"つきみの さと", "ー すすきと おつきさまの さと ー"}; }
Talk readNightShrineSign(GameState&) {
    return {"よるの やしろ", "つきよみの ヨイが\nよるの しれんを うけつけます。"};
}
Talk talkNightApprentice(GameState&) {
    return {"ヨイさまは いま みずうみの\nまがつしゅうに こころを いためて おられる…", "みずうみの アジトを なんとか しないと\nしれんどころでは ないのです。"};
}
bool showNightApprentice(const GameState& g) { return !g.beat(kTrainerYodomi); }
Talk talkTsukimiElder(GameState& g) {
    if (g.beat(kTrainerYoi))
        return {"ひがしの あさひの みやに\nさいごの しるしが あるそうじゃ。", "みこの アサヒさまが\nまって おられるよ。"};
    return {"きたの つくよの みずうみに\nまがつしゅうが すみついて しもうた。", "つきの かみさまの たから\n『やさかにの まがたま』を ねらって おる…"};
}
Talk talkTsukimiKid(GameState&) {
    return {"ヨイさまの よるの ちびがみは\nひかりの わざが にがて なんだって。", "あと さとの わざも よく きくよ！"};
}
Talk talkAsahiGuard(GameState&) {
    return {"この さきは あさひの みや。", "よるの しるしを もつ かた だけ\nおとおし できます。"};
}
bool showAsahiGuard(const GameState& g) { return !g.beat(kTrainerYoi); }
Talk readMoonDango(GameState&) { return {"おつきみの だんごが\nそなえて ある。", "…ひとつ たべたく なった。"}; }

MapDef makeTsukimi() {
    MapDef m;
    m.name = "つきみの さと";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.*........::........*.TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "::::::::::::::::::::::::::",
        "::::::::::::::::::::::::::",
        "TT......................TT",
        "TT........*.............TT",
        "TT.EEEEEEE......EEEEEEE.TT",
        "TT.EEEEEEE......EEEEEEE.TT",
        "TT.EEEEEEE......EEEEEEE.TT",
        "TT.EEEEEEE......EEEEEEE.TT",
        "TT.EEEEEEE......EEEEEEE.TT",
        "TT...*...............*..TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::NightTrial, 7, 23},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.npcs = {
        {7, 7, Dir::Down, Look::Tsukuyomi, false, talkNightApprentice, showNightApprentice},
        {10, 13, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 13, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 13, Dir::Left, Look::Farmer, false, talkTsukimiElder},
        {6, 21, Dir::Down, Look::Kid, true, talkTsukimiKid},
        {23, 11, Dir::Left, Look::Miko, false, talkAsahiGuard, showAsahiGuard},
        {23, 12, Dir::Left, Look::Miko, false, talkAsahiGuard, showAsahiGuard},
    };
    m.props = {
        {11, 2, PropKind::Sign, readTsukimiSign},
        {9, 7, PropKind::Sign, readNightShrineSign},
        {11, 13, PropKind::Hokora, readBoxShrine},
        {15, 13, PropKind::Stall, readStall},
        {16, 12, PropKind::Hidden, readStall},
        {21, 10, PropKind::Hidden, readMoonDango},
    };
    m.warps = {
        {0, 11, MapId::Tsumuji, 24, 11, Dir::Left},
        {0, 12, MapId::Tsumuji, 24, 12, Dir::Left},
        {12, 0, MapId::Lake, 13, 24, Dir::Up},
        {13, 0, MapId::Lake, 14, 24, Dir::Up},
        {25, 11, MapId::Asahi, 1, 17, Dir::Right},
        {25, 12, MapId::Asahi, 1, 18, Dir::Right},
    };
    m.encounters = {
        {SpeciesId::Tsukiusa, 44, 46, 25}, {SpeciesId::Bakukko, 44, 46, 25}, {SpeciesId::Mukaebi, 44, 46, 25},
        {SpeciesId::Tsukimidan, 45, 47, 10}, {SpeciesId::Hoshikuzu, 44, 46, 15},
    };
    return m;
}

Talk readLakeSign(GameState&) { return {"つくよの みずうみ", "→ ひがし よみの さか"}; }
Talk readHideout(GameState& g) {
    if (g.beat(kTrainerYodomi)) return {"まがつしゅうの アジトの あと。", "もう だれも いない…"};
    return {"まがつしゅうの アジト。", "なかから ひくい こえが きこえる…"};
}
bool showYodomi(const GameState& g) { return !g.beat(kTrainerYodomi); }

MapDef makeLake() {
    MapDef m;
    m.name = "つくよの みずうみ";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TT~~~~~~~~~~~~~~~~~~~~~~~~~~TT",
        "TT.....~~~~~~~~~~~~~~~~...*.TT",
        "TT.*...~~~~~~~~~~~~~~~~.....TT",
        "TT.....~~~~...::...~~~~.::::::",
        "TT.....~~~~...::...~~~~.::::::",
        "TT.....~~~~...::...~~~~.::..TT",
        "TT.....~~~..::::::..~~~.::..TT",
        "TT..::.~~~..::::::..~~~.::EETT",
        "TT..::HHHH..::::::..~~~.::EETT",
        "TTEE::.~~~..::::::..~~~.::EETT",
        "TTEE::.~~~..::::::..~~~.::EETT",
        "TTEE::.~~~.*......*.~~~.::EETT",
        "TTEE::.~~~~~~~~~~~~~~~~.::EETT",
        "TTEE::.~~~~~~~~~~~~~~~~.::EETT",
        "TTEE::.~~~~~~~~~~~~~~~~.::EETT",
        "TTEE::.~~~~~~~~~~~~~~~~.::EETT",
        "TTEE::.~~~~~~~~~~~~~~~~.::..TT",
        "TT..::.~~~~~~~~~~~~~~~~.::..TT",
        "TT..::::::::::::::::::::::..TT",
        "TT...........::.............TT",
        "TTEEEEEEEE...::...EEEEEEEEE.TT",
        "TTEEEEEEEE...::...EEEEEEEEE.TT",
        "TTEEEEEEEE...::...EEEEEEEEE.TT",
        "TT*..........::............*TT",
        "TTTTTTTTTTTTT::TTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {12, 3, 6, 3, BuildingStyle::Farm, 2, MapId::Count, 0, 0},
    };
    m.npcs = {
        {8, 19, Dir::Right, Look::Magatsu, false, talkTrainer, nullptr, 53},
        {4, 12, Dir::Down, Look::Magatsu, false, talkTrainer, nullptr, 54},
        {11, 9, Dir::Right, Look::Magatsu, false, talkTrainer, nullptr, 55},
        {24, 14, Dir::Down, Look::Lass, false, talkTrainer, nullptr, 56},
        {14, 7, Dir::Down, Look::Kanbu, false, talkTrainer, showYodomi, kTrainerYodomi},
    };
    m.props = {
        {15, 24, PropKind::Sign, readLakeSign},
        {16, 6, PropKind::Hidden, readHideout},
    };
    m.warps = {
        {13, 25, MapId::Tsukimi, 12, 1, Dir::Down},
        {14, 25, MapId::Tsukimi, 13, 1, Dir::Down},
        {29, 4, MapId::Yomi, 1, 3, Dir::Right},
        {29, 5, MapId::Yomi, 1, 4, Dir::Right},
    };
    m.encounters = {
        {SpeciesId::Hoshikuzu, 45, 48, 20}, {SpeciesId::Chibimizuchi, 45, 48, 20}, {SpeciesId::Karakasakko, 45, 48, 20},
        {SpeciesId::Hirahira, 45, 48, 20}, {SpeciesId::Kiraboshi, 47, 50, 10}, {SpeciesId::Kawappa, 45, 47, 10},
    };
    m.legends = {{15, 10, SpeciesId::Tsukuyo, 70, kLegendBit + 9, talkLegendTsukuyo, showPostGame}};
    return m;
}

Talk readYomiSign(GameState&) { return {"よみの さか", "…これより した、くだる べからず"}; }
Talk readYomiBottom(GameState&) {
    return {"さかの そこから つめたい\nかぜが ふいてくる…", "いまは まだ おりては いけない\nきが する。"};
}

MapDef makeYomi() {
    MapDef m;
    m.name = "よみの さか";
    m.indoor = false;
    m.border = 'R';
    m.rows = {
        "RRRRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRRRR",
        "RRRRRRRRRRRRRRRRRRRR",
        "nnnnnnnnnnRRRRRRRRRR",
        "nnnnnnnnnnRRRRRRRRRR",
        "RRRRRRRXnnnnXRRRRRRR",
        "RREEEEEEnnnnRRRRRRRR",
        "RREEEEEEnnnnRRRRRRRR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RRRRnnnnnnnnnnnnEERR",
        "RRRXnnnnnnnnnnnnXERR",
        "RRRRnnnnnnnnnnnnRRRR",
        "RREEEEEEnnnnRRRRRRRR",
        "RREEEEEEnnnnRRRRRRRR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RREEEEEEnnnnEEEEEERR",
        "RRRRRRRRnnnnEEEEEERR",
        "RRRRnnnnnnnnnnnnEERR",
        "RRRRnnnXnnnnXnnnRRRR",
        "RRRRRRnnnnnnnnRRRRRR",
        "RRRRRRnnnnnnnnRRRRRR",
        "RRRRRRRRXnnXRRRRRRRR",
        "RRRRRRRRRRRRRRRRRRRR",
    };
    m.npcs = {
        {9, 13, Dir::Down, Look::Obaba, false, talkTrainer, nullptr, 58},
        {10, 24, Dir::Up, Look::Kanbu, false, talkTrainer, nullptr, 59},
    };
    m.props = {
        {7, 3, PropKind::Sign, readYomiSign},
        {9, 28, PropKind::Hidden, readYomiBottom},
        {10, 28, PropKind::Hidden, readYomiBottom},
    };
    m.warps = {
        {0, 3, MapId::Lake, 28, 4, Dir::Left},
        {0, 4, MapId::Lake, 28, 5, Dir::Left},
    };
    m.encounters = {
        {SpeciesId::Bakezouri, 46, 50, 20}, {SpeciesId::Nopperan, 46, 50, 20}, {SpeciesId::Hitodama, 46, 49, 15},
        {SpeciesId::Onibi, 47, 51, 15}, {SpeciesId::Mukaebi, 46, 49, 15}, {SpeciesId::Karakasamaru, 48, 52, 10},
        {SpeciesId::Mitama, 50, 52, 5},
    };
    m.legends = {{10, 27, SpeciesId::Yomotsu, 70, kLegendBit + 10, talkLegendYomotsu, showPostGame}};
    return m;
}

Talk readMoonMirror(GameState&) { return {"みずかがみに まんげつが\nうつって いる。", "しずかで きれいだ…"}; }

MapDef makeNightTrial() {
    MapDef m;
    m.name = "よるの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "x88888fff88888x",
        "x8888888888888x",
        "x8888888R88888x",
        "x88888888888R8x",
        "x88R888R888888x",
        "x8888888888888x",
        "xff888R88888ffx",
        "xff8888888888fx",
        "x8888R88888888x",
        "x888888888888fx",
        "x8888888R88888x",
        "x8888fffff8888x",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Tsukuyomi, false, talkTrainer, nullptr, kTrainerYoi},
        {4, 4, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 61},
        {10, 6, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 60},
    };
    m.props = {{6, 1, PropKind::Hidden, readMoonMirror}, {7, 1, PropKind::Hidden, readMoonMirror}, {8, 1, PropKind::Hidden, readMoonMirror}};
    m.exits = {{7, 24, MapId::Tsukimi, 7, 8}};
    m.warps = {{1, 21, MapId::NightTrial, 2, 1, Dir::Down}, {2, 0, MapId::NightTrial, 1, 22, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい7しょう: あさひの みや
bool showMinamo4For(const GameState& g, SpeciesId mine, int id) { return playerStarter(g) == mine && !g.beat(id); }
bool showMinamo4A(const GameState& g) { return showMinamo4For(g, SpeciesId::Honoko, kTrainerMinamo4); }
bool showMinamo4B(const GameState& g) { return showMinamo4For(g, SpeciesId::Shizumaru, kTrainerMinamo4 + 1); }
bool showMinamo4C(const GameState& g) { return showMinamo4For(g, SpeciesId::Mebuki, kTrainerMinamo4 + 2); }
Talk readAsahiSign(GameState&) { return {"あさひの みや", "ー ひかりの かみを まつる やしろ ー"}; }
Talk readLightShrineSign(GameState&) {
    return {"ひかりの やしろ", "みこの アサヒが\nひかりの しれんを うけつけます。"};
}
Talk readBridgeNorth(GameState& g) {
    if (g.beat(kTrainerAsahi)) return {"↑ たかまの かけはし", "しるしを もつ ものだけが\nわたれる という。"};
    return {"↑ たかまの かけはし", "…しるしが 8つ そろわないと\nわたれない という。"};
}
Talk talkAsahiPriest(GameState& g) {
    if (g.beat(kTrainerAsahi))
        return {"ヤソマガは たかまの かけはしを\nわたって いきました。", "かけはしの さきに 天の いわやどが あります。\nどうか… あまてるさまを！"};
    return {"そらが どんどん くらく なって\nいきます…", "まがつしゅうの かしら ヤソマガが\nこの みやを とおって いったのです。"};
}
Talk talkAsahiKid(GameState&) {
    return {"アサヒさまの ひかりの ちびがみは\nよると たまの わざが にがて だよ。", "おみくじ ひいたら だいきち だった！"};
}
Talk talkBridgeGuard(GameState& g) {
    return {"たかまの かけはしは しるしを\n8つ もつ ものだけが わたれます。",
            "いまの あなたの しるしは " + std::to_string(badgeCount(g)) + "つ…\nまだ おとおし できません。"};
}
bool showBridgeGuard(const GameState& g) { return badgeCount(g) < 8; }
Talk readOmikuji(GameState&) { return {"おみくじが むすんで ある。", "…だいきち！ いい ことが ありそうだ。"}; }

MapDef makeAsahi() {
    MapDef m;
    m.name = "あさひの みや";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.*........::........*.TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:....::....:.....TT",
        "TT.....:::::::....:.....TT",
        "TT..........::..........TT",
        "TT..........::..\"\"\"\"\"\"\".TT",
        "TT.*........::..\"\"\"\"\"\"\".TT",
        "TT........*.::..\"\"\"\"\"\"\".TT",
        "TT..........::..........TT",
        "TT..T.......::..........TT",
        "::::T:::::::::::::::::::TT",
        "::::::::::::::::::::::::TT",
        "TT..........::..........TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT.\"\"\"\"\"\"\"..::..\"\"\"\"\"\"\".TT",
        "TT...*......::.......*..TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::LightTrial, 7, 23},
        {15, 3, 6, 4, BuildingStyle::House, 3, MapId::Count, 0, 0},
    };
    m.toriis = {{11, 13}};
    m.npcs = {
        {4, 18, Dir::Left, Look::Girl, false, talkTrainer, showMinamo4A, kTrainerMinamo4},
        {4, 18, Dir::Left, Look::Girl, false, talkTrainer, showMinamo4B, kTrainerMinamo4 + 1},
        {4, 18, Dir::Left, Look::Girl, false, talkTrainer, showMinamo4C, kTrainerMinamo4 + 2},
        {14, 21, Dir::Left, Look::Miko, false, talkTrainer, nullptr, 63},
        {11, 7, Dir::Right, Look::Guard, false, talkTrainer, nullptr, 64},
        {10, 19, Dir::Down, Look::Obaba, false, talkHealer},
        {16, 19, Dir::Down, Look::Merchant, false, talkMerchant},
        {20, 16, Dir::Left, Look::Farmer, false, talkAsahiPriest},
        {6, 24, Dir::Down, Look::Kid, true, talkAsahiKid},
        {12, 1, Dir::Down, Look::Miko, false, talkBridgeGuard, showBridgeGuard},
        {13, 1, Dir::Down, Look::Miko, false, talkBridgeGuard, showBridgeGuard},
    };
    m.props = {
        {11, 16, PropKind::Sign, readAsahiSign},
        {9, 7, PropKind::Sign, readLightShrineSign},
        {11, 2, PropKind::Sign, readBridgeNorth},
        {11, 19, PropKind::Hokora, readBoxShrine},
        {15, 19, PropKind::Stall, readStall},
        {16, 18, PropKind::Hidden, readStall},
        {21, 11, PropKind::Hidden, readOmikuji},
    };
    m.warps = {
        {0, 17, MapId::Tsukimi, 24, 11, Dir::Left},
        {0, 18, MapId::Tsukimi, 24, 12, Dir::Left},
        {12, 0, MapId::Kakehashi, 9, 32, Dir::Up},
        {13, 0, MapId::Kakehashi, 10, 32, Dir::Up},
    };
    m.encounters = {
        {SpeciesId::Asahikko, 50, 52, 35}, {SpeciesId::Daikichi, 50, 52, 20}, {SpeciesId::Hiyokko, 50, 52, 20},
        {SpeciesId::Teruteru, 50, 52, 15}, {SpeciesId::Goraikou, 52, 54, 5}, {SpeciesId::Nagonaki, 51, 53, 5},
    };
    return m;
}

Talk readSunMirror(GameState&) { return {"おおきな かがみに\nあさひが うつって いる。", "まぶしくて めを ほそめた。"}; }

MapDef makeLightTrial() {
    MapDef m;
    m.name = "ひかりの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xfffffff9fffffx",
        "x!!!!!!!!!!!!!x",
        "x!!!!!!!!!!!!!x",
        "xfffffffffffffx",
        "xfff@fffffR!fRx",
        "xfffff!f@ffff@x",
        "x!!!!!!!!!!!!!x",
        "x!!!!!!!!!!!!!x",
        "xfffffffffffffx",
        "xfffffffff$fffx",
        "{ffff%ffff&ff%x",
        "xffffffff7ffffx",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Miko, false, talkTrainer, nullptr, kTrainerAsahi},
        {4, 4, Dir::Right, Look::Miko, false, talkTrainer, nullptr, 69},
        {10, 6, Dir::Left, Look::Guard, false, talkTrainer, nullptr, 68},
    };
    m.props = {{6, 1, PropKind::Hidden, readSunMirror}, {7, 1, PropKind::Hidden, readSunMirror}, {8, 1, PropKind::Hidden, readSunMirror}};
    m.exits = {{7, 24, MapId::Asahi, 7, 7}};
    m.warps = {{1, 21, MapId::LightTrial, 2, 1, Dir::Down}, {2, 0, MapId::LightTrial, 1, 22, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

// ---------------------------------------------------------------- だい8しょう: たかまの かけはし・あまの いわやど・たかまがはら
Talk readKakehashiSign(GameState&) { return {"たかまの かけはし", "くもの うえの みち。\nおちないように きを つけて。"}; }

MapDef makeKakehashi() {
    MapDef m;
    m.name = "たかまの かけはし";
    m.indoor = false;
    m.border = 'C';
    m.rows = {
        "CCCCCCCCCNNCCCCCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCNNNNNNNNNNCCC",
        "CCCCCCCNNNNNNNNNNCCC",
        "CCCCCCCNNNNNNNNNNCCC",
        "CCCCCCCNNNNNNNNNNCCC",
        "CCCCCCCNNNNNNNNNNCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCNNNNNNNNNNCCCCCCC",
        "CCCNNNNNNNNNNCCCCCCC",
        "CCCNNNNNNNNNNCCCCCCC",
        "CCCNNNNNNNNNNCCCCCCC",
        "CCCNNNNNNNNNNCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCNNNNNNNNNNCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
        "CCCCCCCCCAACCCCCCCCC",
    };
    m.npcs = {
        {11, 28, Dir::Left, Look::Guard, false, talkTrainer, nullptr, 71},
        {8, 19, Dir::Right, Look::Miko, false, talkTrainer, nullptr, 72},
        {11, 10, Dir::Left, Look::Tengu, false, talkTrainer, nullptr, 73},
        {8, 3, Dir::Right, Look::Yukionna, false, talkTrainer, nullptr, 74},
    };
    m.props = {{11, 32, PropKind::Sign, readKakehashiSign}};
    m.warps = {
        {9, 33, MapId::Asahi, 12, 1, Dir::Down},
        {10, 33, MapId::Asahi, 13, 1, Dir::Down},
        {9, 0, MapId::Iwayado, 10, 18, Dir::Up},
        {10, 0, MapId::Iwayado, 11, 18, Dir::Up},
    };
    return m;
}

Talk readIwayado(GameState& g) {
    if (g.beat(kLegendAmateru)) return {"あまの いわやどが ひらいて いる。", "なかから あたたかい ひかりが\nあふれて くる…"};
    return {"あまの いわやど。", "おおきな いわで かたく\nとざされて いる…"};
}
Talk talkMukuroEnd(GameState&) {
    return {"ムクロ「…ヤソマガさまを とめて くれ。」", "「おれたちは もう… ついて いけない。」"};
}
Talk talkYodomiEnd(GameState&) {
    return {"ヨドミ「ヤソマガさまは ほんとうは\nやさしい ひと なの。」", "「どうか… すくって あげて。」"};
}
bool showYasomaga(const GameState& g) { return !g.beat(kTrainerYasomaga); }
bool showAmateru(const GameState& g) { return g.beat(kTrainerYasomaga); }
Talk talkAmateru(GameState&) {
    return {"いわやどの おくから\nまばゆい ひかりが…", "あまてる「…よくぞ ここまで。\nそなたの ちからを みせて おくれ」"};
}

MapDef makeIwayado() {
    MapDef m;
    m.name = "あまの いわやど";
    m.indoor = false;
    m.border = 'R';
    m.rows = {
        "RRRRRRRRRRnRRRRRRRRRRR",
        "RRRRRRRRRRnRRRRRRRRRRR",
        "RRRRRRRRRRnRRRRRRRRRRR",
        "RRRRRRRRRRnRRRRRRRRRRR",
        "RRRRGGGGG:::GGGGGGRRRR",
        "RRRRGGGGG:::GGGGGGRRRR",
        "RRGGMGGGG:::GGGGGMGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGMGGGG:::GGGGGMGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRGGMGGGG:::GGGGGMGGRR",
        "RRGGGGGGG:::GGGGGGGGRR",
        "RRRRRRRRRRGGRRRRRRRRRR",
    };
    m.npcs = {
        {10, 4, Dir::Down, Look::Yasomaga, false, talkTrainer, showYasomaga, kTrainerYasomaga},
        {7, 9, Dir::Right, Look::Kanbu, false, talkMukuroEnd},
        {14, 9, Dir::Left, Look::Kanbu, false, talkYodomiEnd},
    };
    m.props = {{9, 3, PropKind::Hidden, readIwayado}, {11, 3, PropKind::Hidden, readIwayado}};
    m.legends = {{10, 3, SpeciesId::Amateru, 70, kLegendAmateru, talkAmateru, showAmateru}};
    m.warps = {
        {10, 19, MapId::Kakehashi, 9, 1, Dir::Down},
        {11, 19, MapId::Kakehashi, 10, 1, Dir::Down},
        {10, 0, MapId::Takama, 12, 22, Dir::Up},
    };
    return m;
}

bool showMinamo5For(const GameState& g, SpeciesId mine, int id) { return playerStarter(g) == mine && !g.beat(id); }
bool showMinamo5A(const GameState& g) { return showMinamo5For(g, SpeciesId::Honoko, kTrainerMinamo5); }
bool showMinamo5B(const GameState& g) { return showMinamo5For(g, SpeciesId::Shizumaru, kTrainerMinamo5 + 1); }
bool showMinamo5C(const GameState& g) { return showMinamo5For(g, SpeciesId::Mebuki, kTrainerMinamo5 + 2); }
bool beatMinamo5(const GameState& g) {
    return g.beat(kTrainerMinamo5) || g.beat(kTrainerMinamo5 + 1) || g.beat(kTrainerMinamo5 + 2);
}
Talk readSakaki(GameState& g) {
    if (!beatMinamo5(g)) return {"たかまの さかき。", "ひかりの はが ゆれて いる…"};
    if (g.beat(kClearBit))
        return Talk({"たかまの さかき。", "…もう いちど あの あさひを\nみに いこうか？"}, Action::Ending, true);
    return Talk({"たかまの さかきに\nそっと てを ふれた…", "あまてるの ひかりが\nたかまがはらを つつみこむ！"}, Action::Ending);
}
Talk talkMinamoEnd(GameState& g) {
    if (g.beat(kClearBit))
        return Talk({"ミナモ「{N}！ あれから わたしも\nいっぱい しゅぎょう したんだ！」", "ミナモ「ねえ、もういちど\nほんきで しょうぶ しない？」"}, Action::RematchMinamo, true);
    return {"ミナモ「さかきに さわって ごらんよ。\nきっと なにかが おこるよ！」"};
}
bool showMinamoEnd(const GameState& g) { return beatMinamo5(g); }
Talk readTakamaSign(GameState&) { return {"たかまがはら", "ー かみさまたちの ふるさと ー"}; }

MapDef makeTakama() {
    MapDef m;
    m.name = "たかまがはら";
    m.indoor = false;
    m.border = 'C';
    m.rows = {
        "CCCCCCCCCCCCCCCCCCCCCCCCCC",
        "CC......................CC",
        "CC......::::::::::......CC",
        "CC......::::::::::......CC",
        "CC......::::::::::......CC",
        "CC......::::::::::......CC",
        "CC..........::..........CC",
        "CC..........::..........CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC..........::..........CC",
        "CCTTTTTTTTTT:TTTTTTTTTTTCC",
        "CC..........::..........CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC.******...::...******.CC",
        "CC..........::..........CC",
        "CCCCCCCCCCCC::CCCCCCCCCCCC",
    };
    m.toriis = {{11, 6}};
    m.npcs = {
        {12, 14, Dir::Down, Look::Girl, false, talkTrainer, showMinamo5A, kTrainerMinamo5},
        {12, 14, Dir::Down, Look::Girl, false, talkTrainer, showMinamo5B, kTrainerMinamo5 + 1},
        {12, 14, Dir::Down, Look::Girl, false, talkTrainer, showMinamo5C, kTrainerMinamo5 + 2},
        {14, 4, Dir::Left, Look::Girl, false, talkMinamoEnd, showMinamoEnd},
        {6, 14, Dir::Down, Look::Obaba, false, talkHealer},
    };
    m.props = {
        {14, 21, PropKind::Sign, readTakamaSign},
        {12, 2, PropKind::Hidden, readSakaki},
        {13, 2, PropKind::Hidden, readSakaki},
    };
    m.warps = {
        {12, 23, MapId::Iwayado, 10, 1, Dir::Down},
        {13, 23, MapId::Iwayado, 10, 1, Dir::Down},
    };
    m.legends = {{20, 3, SpeciesId::Ooyamatsu, 70, kLegendBit + 3, talkLegendOoyamatsu, showPostGame}};
    return m;
}

MapDef makeMetalTrial() {
    MapDef m;
    m.name = "かねの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffhhhffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xfff>fffffffffx",
        "xfff|fffffffffx",
        "xf(/[/(/(/)/(fx",
        "xf|f|f|f|f|f|fx",
        "xf(/(/(/)/)/)<x",
        "xf|f|f|f|f|f|fx",
        "xf)/(/(/)/(/(fx",
        "xfffffffffffffx",
        "x!!!!!!!!!-!!!x",
        "xfffffffff|fffx",
        "x<(/(fffff)/)fx",
        "xf|f|fffff|fffx",
        "xf(/)/)/)/(fffx",
        "xfffffffffffffx",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Smith, false, talkTrainer, nullptr, kTrainerKanae},
        {4, 4, Dir::Right, Look::Miner, false, talkTrainer, nullptr, 33},
        {10, 6, Dir::Left, Look::Smith, false, talkTrainer, nullptr, 32},
    };
    m.props = {{6, 1, PropKind::Hidden, readAnvil}, {7, 1, PropKind::Hidden, readAnvil}, {8, 1, PropKind::Hidden, readAnvil}};
    m.exits = {{7, 26, MapId::Tatara, 7, 7}};
    m.warps = {{1, 23, MapId::MetalTrial, 2, 1, Dir::Down}, {2, 0, MapId::MetalTrial, 1, 24, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

MapDef makeThunderTrial() {
    MapDef m;
    m.name = "いかずちの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwDwwwWwWwwwwww",
        "xpffffbbbffffpx",
        "xfffffffffffffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfftttttttttffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xpfffffffffffpx",
        "xfffffffffzfffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xpfffffffffffpx",
        "xfffzfffffffffx",
        "xfffffffffffffx",
        "wwwwwwwqwwwwwww",
        "xpfffffffffffpx",
        "xfffffffffzfffx",
        "xfffffffffffffx",
        "wwwwwwwfwwwwwww",
        "wDwwwwwfwwwwwww",
        "xfffffffffffffx",
        "xpfffffffffffpx",
        "wwwwwwwmwwwwwww"
    };
    m.npcs = {
        {7, 2, Dir::Down, Look::Guard, false, talkTrainer, nullptr, kTrainerRaizou},
        {4, 4, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 25},
        {10, 6, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 24},
    };
    m.props = {{6, 1, PropKind::Hidden, readDrum}, {7, 1, PropKind::Hidden, readDrum}, {8, 1, PropKind::Hidden, readDrum}};
    m.exits = {{7, 23, MapId::Narukami, 7, 7}};
    m.warps = {{1, 20, MapId::ThunderTrial, 2, 1, Dir::Down}, {2, 0, MapId::ThunderTrial, 1, 21, Dir::Down}};  // しれんを こえると ひらく わきの とびら
    return m;
}

MapDef makeForest() {
    MapDef m;
    m.name = "ちびがみの もり";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTTTTTTTTTTTT",
        "TTTTTTTTT.o.TTTTTTTTTT",
        "TTTTTTT..*...*.TTTTTTT",
        ":::::...........TTTTTT",
        "::::::..........TTTTTT",
        "TTTTTTT...::...TTTTTTT",
        "TTTTTTTT..::..TTTTTTTT",
        "TTT\"\"\"\"\"..::..\"\"\"\"\"TTT",
        "TTT\"\"\"\"\"..::..\"\"\"\"\"TTT",
        "TTT\"\"\"\"\"......\"\"\"\"\"TTT",
        "TT.........::.......TT",
        "TT~~~~.....::.....*.TT",
        "TT~~~~..TT.::.TT....TT",
        "TT~~~...TT.::.TT\"\"\"TTT",
        "TT..*...TT.::.TT\"\"\"TTT",
        "TT______TT.::.TT\"\"\"TTT",
        "TT......TT.::.......TT",
        "TT\"\"\"\"\"....::....,..TT",
        "TT\"\"\"\"\"....::.......TT",
        "TT\"\"\"\"\"TTTT::TTTT\"\"\"TT",
        "TT\"\"\"\"\"TTTT::TTTT\"\"\"TT",
        "TT.........::.......TT",
        "TT..\"\"\"\"\"\".::.\"\"\"\"..TT",
        "TT..\"\"\"\"\"\".::.\"\"\"\"..TT",
        "TT..\"\"\"\"\"\".::.\"\"\"\"..TT",
        "TT.........::...*...TT",
        "TTTTT......::......TTT",
        "TTTTTT\"\"\"\".::.\"\"\"\"TTTT",
        "TTTTTT\"\"\"\".::.\"\"\"\"TTTT",
        "TTTTTT\"\"\"\"....\"\"\"\"TTTT",
        "TT*.......::........TT",
        "TT........::..TTTTTTTT",
        "TTTT\"\"\"...::...~~~~TTT",
        "TTTT\"\"\"...::...~~~~TTT",
        "TTTT\"\"\"...::...~~~TTTT",
        "TTTTTTT...::...TTTTTTT",
        "TTTTTTTT..::..TTTTTTTT",
        "TTTTTTTTT.::.TTTTTTTTT",
        "TTTTTTTTTT::TTTTTTTTTT",
        "TTTTTTTTTT::TTTTTTTTTT"
    };
    m.npcs = {
        {13, 3, Dir::Down, Look::Farmer, false, talkElder},
        {13, 6, Dir::Left, Look::Guard, false, talkTrainer, nullptr, 6},
        {6, 10, Dir::Right, Look::Hiker, false, talkTrainer, nullptr, 5},
        {15, 17, Dir::Left, Look::Lass, false, talkTrainer, nullptr, 4},
        {7, 21, Dir::Right, Look::Kid, false, talkTrainer, nullptr, 3},
    };
    m.props = {
        {10, 1, PropKind::Hidden, readHokora},
        {8, 2, PropKind::Sign, readDeepSign},
        {12, 36, PropKind::Sign, readForestSign},
    };
    m.warps = {
        {10, 39, MapId::Route1, 9, 1, Dir::Down},
        {11, 39, MapId::Route1, 10, 1, Dir::Down},
        {0, 3, MapId::Kawase, 24, 9, Dir::Left},
        {0, 4, MapId::Kawase, 24, 10, Dir::Left},
    };
    m.encounters = {
        {SpeciesId::Uribo, 8, 11, 16},
        {SpeciesId::Ponpoko, 8, 11, 14},
        {SpeciesId::Houhou, 8, 11, 14},
        {SpeciesId::Karasukko, 8, 11, 12},
        {SpeciesId::Hotarukko, 9, 11, 10},
        {SpeciesId::Hitodama, 9, 12, 8},
        {SpeciesId::Matsubokkun, 8, 11, 10},
        {SpeciesId::Donguri, 8, 11, 10},
        {SpeciesId::Moguchi, 9, 12, 8},
        {SpeciesId::Fukurasuzu, 12, 14, 4},
        {SpeciesId::Kashiwamori, 12, 14, 4},
    };
    m.legends = {{11, 2, SpeciesId::Kukunochi, 70, kLegendBit + 2, talkLegendKukunochi, showPostGame}};
    return m;
}

// ---------------------------------------------------------------- マップ
Talk readSatoSign(GameState& g) {
    if (g.sato.name.empty()) return {"『この さき もり』", "うらに きえかけた じが ある。\n『…の さと ひとりで いくべからず』"};
    return Talk(satoSay(g, {"『この さき {S}の さと』 まあたらしい いたに きれいな じで かいて ある。"}), Action::None);
}
bool showSato(const GameState& g) { return satoOpen(g); }

MapDef makeTown() {
    MapDef m;
    m.name = "ねっこむら";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TTTTTTTTTTTT::TTTTTTTTTTTT",
        "TT.,........::......,...TT",
        "TT.*........::..........TT",
        "TT..........::.......*..TT",
        "TT..........::..........TT",
        "TT..........::..........TT",
        "TT...:......::....:.....TT",
        "TT.*.:......::....:..*..TT",
        "TT...:......::.._______.TT",
        "TT...::::::::::.........TT",
        "TT.,........::..........TT",
        "TT..........::..........TT",
        "TT.~~~~~....::..........TT",
        "TT.~~~~~....::..........TT",
        "TT..~~~.....::..........TT",
        "TT,.........::....:.....TT",
        "TT..::::::::::::::::::..TT",
        ":::::.......::........*.TT",
        "TT.====.===.::.,........TT",
        "TT.====.===.::....o.....TT",
        "TT.====.===.::......*...TT",
        "TT..........::..........TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    m.buildings = {
        {3, 3, 6, 4, BuildingStyle::Shrine, 2, MapId::Shrine, 4, 6},
        {16, 3, 5, 4, BuildingStyle::House, 2, MapId::Home, 4, 5},
        {16, 13, 6, 4, BuildingStyle::Farm, 2, MapId::Neighbor, 5, 5},
    };
    m.toriis = {{4, 8}};
    m.npcs = {
        {14, 3, Dir::Left, Look::Guard, false, talkGuard},
        {10, 4, Dir::Down, Look::Merchant, false, talkMerchant},
        {8, 13, Dir::Down, Look::Kid, true, talkKid},
        {8, 19, Dir::Down, Look::Farmer, false, talkFarmer},
        {5, 13, Dir::Right, Look::Hiker, false, talkLegendSage, showPostGame},
        {15, 21, Dir::Down, Look::Yasomaga, false, talkShadeYasomaga, showShade},
        {14, 21, Dir::Down, Look::Yura, false, talkYura, showDawn},
        {19, 22, Dir::Left, Look::Zenos, false, talkZenos, showDawn},
    };
    m.props = {
        {11, 5, PropKind::Sign, readTownSign},
        {9, 3, PropKind::Stall, readStall},
        {10, 3, PropKind::Hidden, readStall},
        {7, 10, PropKind::Sign, readShrineSign},
        {17, 7, PropKind::Sign, readHomeSign},
        {20, 7, PropKind::Mailbox, readMailbox},
        {15, 17, PropKind::Sign, readFarmSign},
        {3, 17, PropKind::Sign, readSatoSign, -1, showSato},
        {16, 21, PropKind::Gate, readShadeGate, -1, showShade},
    };
    m.warps = {
        {0, 19, MapId::Sato, 26, 13, Dir::Left},
        {12, 0, MapId::Route1, 9, 32, Dir::Up},
        {13, 0, MapId::Route1, 10, 32, Dir::Up},
    };
    m.triggers = {{12, 2, 2, 1, kTriggerNorthGate}};
    m.legends = {{21, 13, SpeciesId::Ookuni, 70, kLegendBit + 11, talkLegendOokuni, showOokuni}};
    return m;
}

MapDef makeHome() {
    MapDef m;
    m.name = "{N}の いえ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwWwwwwWww",
        "bftttttfpf",
        "fftthttfuf",
        "fftttttfff",
        "ffffffffff",
        "ffffmfffff",
    };
    m.npcs = {{6, 4, Dir::Left, Look::Mom, false, talkMom}};
    m.props = {
        {4, 2, PropKind::Hidden, readHearth},
        {0, 1, PropKind::Hidden, readChest},
        {2, 0, PropKind::Hidden, readWindow},
        {7, 0, PropKind::Hidden, readWindow},
        {8, 2, PropKind::Hidden, readFuton},
    };
    m.exits = {{4, 5, MapId::Town, 18, 7}};
    return m;
}

MapDef makeNeighbor() {
    MapDef m;
    m.name = "ミナモの いえ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwWwwwwWww",
        "pfffffffbb",
        "fftttttfff",
        "ffttkttfff",
        "fftttttfpf",
        "fffffmffff",
    };
    m.npcs = {{3, 3, Dir::Right, Look::Girl, false, talkMinamo, minamoAtHome}};
    m.props = {
        {8, 1, PropKind::Hidden, readChest},
        {9, 1, PropKind::Hidden, readChest},
        {2, 0, PropKind::Hidden, readWindow},
        {7, 0, PropKind::Hidden, readWindow},
    };
    m.exits = {{5, 5, MapId::Town, 18, 17}};
    return m;
}

MapDef makeShrine() {
    MapDef m;
    m.name = "ねっこやしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwwWwWwww",
        "pffbbbffp",
        "fffffffff",
        "ftttttttf",
        "ftttttttf",
        "fffffffff",
        "ffffmffff",
    };
    m.npcs = {
        {4, 2, Dir::Down, Look::Obaba, false, talkObaba},
        {6, 3, Dir::Left, Look::Girl, false, talkMinamoShrine, minamoAtShrine},
    };
    m.props = {
        {1, 1, PropKind::Hokora, readBoxShrine},
        {3, 1, PropKind::Hidden, readAltar},
        {4, 1, PropKind::Hidden, readAltar},
        {5, 1, PropKind::Hidden, readAltar},
    };
    m.exits = {{4, 6, MapId::Town, 5, 7}};
    return m;
}

MapDef makeRoute1() {
    MapDef m;
    m.name = "ささやきの こみち";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTT::TTTTTTTTT",
        "TTTTTTToOOOoTTTTTTTT",
        "TTTTTT.::::.TTTTTTTT",
        "TT\"\"\"\"\".:::.\"\"\"\"TTTT",
        "TT\"\"\"\"\".::...\"\"\"\"TTT",
        "TT\"\"\"\"\"..::..\"\"\"\"TTT",
        "TT..*....::......*TT",
        "TT.......::.......TT",
        "TTTT.....::....TTTTT",
        "TTTT\"\"\"\".::..\"\"\"\"TTT",
        "TTTT\"\"\"\".::..\"\"\"\"TTT",
        "TT..\"\"\"\".::..\"\"\"\"\".T",
        "TT.......::........T",
        "TT_______::______..T",
        "TT.......::........T",
        "TT\"\"\"\"...::.\"\"\"\"\".TT",
        "TT\"\"\"\"...::.\"\"\"\"\".TT",
        "TT\"\"\"\"...::.\"\"\"\"\".TT",
        "TT.......::......*TT",
        "TTTT.o...::...TTTTTT",
        "TTTT.....::...TTTTTT",
        "TT..*\"\"\"\"::\"\"\"..TTTT",
        "TT...\"\"\"\"::\"\"\"....TT",
        "TT...\"\"\"\"::\"\"\"....TT",
        "TT.......::.......TT",
        "TTTTTT...::...TTTTTT",
        "TTTTTT...::...TTTTTT",
        "TTTTTTT..::..TTTTTTT",
        "TTTTTTTT.::.TTTTTTTT",
        "TTTTTTTT.::.TTTTTTTT",
        "TTTTTTTTT::TTTTTTTTT",
        "TTTTTTTTT::TTTTTTTTT",
        "TTTTTTTTT::TTTTTTTTT",
        "TTTTTTTTT::TTTTTTTTT"
    };
    m.npcs = {
        {14, 12, Dir::Left, Look::Kid, false, talkHiker},
        {6, 7, Dir::Right, Look::Kid, false, talkTrainer, nullptr, 0},
        {13, 20, Dir::Left, Look::Hiker, false, talkTrainer, nullptr, 1},
        {4, 24, Dir::Right, Look::Lass, false, talkTrainer, nullptr, 2},
    };
    m.props = {
        {6, 2, PropKind::Sign, readRockSign},
        {8, 28, PropKind::Sign, readRouteSign},
    };
    m.warps = {
        {9, 33, MapId::Town, 12, 1, Dir::Down},
        {10, 33, MapId::Town, 13, 1, Dir::Down},
        {9, 0, MapId::Forest, 10, 38, Dir::Up},
        {10, 0, MapId::Forest, 11, 38, Dir::Up},
    };
    m.encounters = {
        {SpeciesId::Chunpi, 2, 4, 40},
        {SpeciesId::Koromochi, 2, 4, 30},
        {SpeciesId::Donguri, 3, 4, 20},
        {SpeciesId::Moguchi, 3, 5, 10},
        {SpeciesId::Tsuchikoro, 3, 5, 10}, {SpeciesId::Michibata, 3, 5, 8},
    };
    return m;
}

}  // namespace

const TrainerDef& trainerDef(int id) {
    using S = SpeciesId;
    static const TrainerDef defs[] = {
        {"わんぱくの ケンタ", 4, {{S::Koromochi, 4}, {S::Chunpi, 4}},
         {"あっ！ ちびがみ つれてる！", "おれと うでくらべ しようぜ！"},
         "ケンタ「ちぇーっ！ つよいなあ…」",
         {"つぎは まけないからな！", "くさむらで なかまを ふやして\nきたえなおすんだ！"}, 80},
        {"やまがえりの ゴロウ", 3, {{S::Moguchi, 5}, {S::Donguri, 5}},
         {"おう ぼうず！ やまで きたえた\nわしの ちびがみを みせてやろう！"},
         "ゴロウ「がっはっは！ まいった まいった！」",
         {"この みちの さきは がけくずれで\nふさがっておる。",
          "こみちの うでじまん みんなに\nかてたら、わしが いわを どかしてやろう！"}, 120},
        {"はなつみの サクラ", 5, {{S::Donguri, 4}, {S::Chunpi, 5}},
         {"はなを つんでたら\nめが あっちゃったね！", "わたしの ちびがみとも\nあそんでいって！"},
         "サクラ「あらら、まけちゃった。」",
         {"ちびがみって それぞれ\nとくいな タイプが あるのよ。", "ひは きに、きは みずに、\nみずは ひに つよいの。"}, 100},
        // ---- ちびがみの もり
        {"むしとりの タロウ", 4, {{S::Hotarukko, 9}, {S::Chunpi, 10}},
         {"もりで いちばん すばしっこい\nちびがみを つかまえたんだ！"},
         "タロウ「うわー！ にげられちゃった きぶん…」",
         {"ちびがみは レベルが あがると\nすがたが かわることが あるんだって！"}, 150},
        {"みこの アヤメ", 4, {{S::Hitodama, 11}, {S::Koromochi, 12}},
         {"もりの かみさまに ささげる\nまいの おけいこ ちゅうなの。", "あいてを してくださる？"},
         "アヤメ「まあ… おみごとです。」",
         {"しんかの とちゅうで Bを おすと\nしんかを とめられるそうですよ。"}, 200},
        {"きこりの ゲンジ", 5, {{S::Uribo, 12}, {S::Kashiwamori, 13}},
         {"きを きる まえには\nかならず もりに あいさつ するんだ。", "おまえさんの ちからも みせてみな！"},
         "ゲンジ「いい うでだ！ まいった！」",
         {"かしわもりは どんぐりんが\nそだった すがたなんだぜ。"}, 260},
        {"もりの まもりびと ハヤテ", 3, {{S::Houhou, 13}, {S::Ponpoko, 13}, {S::Karasukko, 15}},
         {"ここから さきは もりの おく。", "ちからを たしかめさせて もらう！"},
         "ハヤテ「…みとめよう。 とおるが いい。」",
         {"おくの ほこらで やすんでいくと いい。", "もりの かみさまが\nみまもってくださる。"}, 320},
        // ---- みずの やしろ
        {"みならいの コウ", 3, {{S::Gorosuke, 13}, {S::Kawappa, 14}},
         {"かんぬしさまに いどむなら\nまず ぼくを たおしてからだ！"},
         "コウ「うう… しゅぎょうが たりない…」",
         {"かんぬしさまは とっても つよいよ。", "いかずちか きの ちびがみが\nいると いいかもね。"}, 220},
        {"かんぬしの ミズキ", 0, {{S::Shijimin, 14}, {S::Kawappa, 15}, {S::Hamagurime, 17}},
         {"ようこそ みずの やしろへ。", "わたしは かんぬしの ミズキ。\nながれる みずの ように…",
          "あなたと ちびがみの こころ、\nためさせて いただきます！"},
         "ミズキ「…みごとです。 あなたの かちです。」",
         {"しれんを のりこえた あかしに\n『みずの しるし』を さずけましょう。",
          "この さとより さきは まだ\nだれも しらない みち。",
          "いつか うみの おくに ねむる\n『わたつみ』さまにも あえるかも しれませんね。"}, 600,
         "{N}は『みずの しるし』を\nさずかった！"},
        // ---- いなほの あぜみち
        {"のうかの タゴサク", 3, {{S::Inahokko, 15}, {S::Doronko, 16}},
         {"たんぼの ちびがみは\nねばりづよいぞ！"},
         "タゴサク「いやあ まいった まいった」",
         {"かかしの くえびこさまは\nせかいの ことを なんでも しっているそうだ。"}, 280},
        {"とりずきの ツグミ", 3, {{S::Kuruppo, 16}, {S::Hiyokko, 17}},
         {"とりの ちびがみって\nかわいいでしょ！ しょうぶ！"},
         "ツグミ「とりさんたち おつかれさま…」",
         {"ひよっこは おおきくなると\nおひさまを よぶ ながなきに なるのよ。"}, 300},
        {"まがつしゅうの したっぱ", 4, {{S::Hitodama, 17}, {S::Omenko, 18}},
         {"おっと、ここは とおさないぜ。", "おれたちは まがつしゅう。\nやおよろずの かみの ちからを あつめている。",
          "じゃまを するなら\nいたい めを みせてやる！"},
         "したっぱ「くっ… ヤソマガさまに\nいいつけてやる！」",
         {"…"}, 360},
        // ---- ひのもと まち
        {"でしの カエン", 3, {{S::Chouchibi, 19}, {S::Kamadon, 19}},
         {"ししょうに いどむ まえに\nおれの ほのおを うけてみろ！"},
         "カエン「あちち… まけた！」",
         {"ししょうの へっついは\nほんとうに あついぞ。"}, 400},
        {"かじやの ホムラ", 0, {{S::Kamadon, 20}, {S::Chouchibi, 21}, {S::Hettsui, 23}},
         {"ひだねを とりもどして くれたんだってな。 ありがとよ！",
          "おれは かじやの ホムラ。\nこの まちの ひの しれんを まかされている。",
          "ほのおは きたえる ちから！\nおまえの こころ、うちきたえて やる！"},
         "ホムラ「…まいった！ いい ほのおだ！」",
         {"それが『ひの しるし』だ。 だいじに しな。",
          "まがつしゅうの やつら、ひだねの ほかにも\nかみさまの たからを ねらっている らしい。",
          "みなみの ほのおの やまにも\nうろついて いるって うわさだ。 きを つけな。"}, 900,
         "{N}は『ひの しるし』を\nさずかった！"},
        {"まがつしゅうの したっぱ", 3, {{S::Hitodama, 19}, {S::Omenko, 19}, {S::Doronko, 20}},
         {"この ひだねは まがつしゅうが いただいた！", "ひの ちからは ヤソマガさまの ものだ。\nかえして ほしければ かかってきな！"},
         "したっぱ「ひだねを とられた… ヤソマガさまに おこられる…」",
         {"…"}, 450},
        // ---- ほのおの やま (15〜17)
        {"まがつしゅうの したっぱ", 3, {{S::Hitodama, 21}, {S::Chibimagu, 22}},
         {"ひの やまの ちからは\nまがつしゅうが いただく！", "ヤソマガさまの ねがいの ために！"},
         "したっぱ「あつい… まけた…」",
         {"ヤソマガさまは おっしゃった。\n『ひかりが あるから かげが できる』と…"}, 420},
        {"まがつしゅうの したっぱ", 3, {{S::Omenko, 22}, {S::Hiuchikko, 22}, {S::Doronko, 23}},
         {"ひだねを とりかえした やつか！", "こんどは そうは いかないぞ！"},
         "したっぱ「くそっ… また まけた！」",
         {"おれたちは ひがしの こうざんで\nかみの たからを さがしている。 …あっ、いっちまった！"}, 450},
        {"いしやの イワオ", 3, {{S::Koroishi, 22}, {S::Iwakura, 24}},
         {"かたい いしは きたえた ちびがみの あかし！"},
         "イワオ「いしより かたい こころ だな」",
         {"いわくらには かみさまが やどるんだ。"}, 380},
        // ---- かみなり とうげ (18〜23)
        {"やまぶしの ゲン", 3, {{S::Takoppi, 23}, {S::Shideppi, 24}},
         {"とうげを こえるなら\nわしを こえて いけ！"},
         "ゲン「みごと！ とおるが よい」",
         {"いしぶみの かみさま…\nふうじさま と らいじさま の ことじゃろう。"}, 420},
        {"たこあげの ソウタ", 4, {{S::Takoppi, 24}, {S::Yakkodako, 26}},
         {"ここは かぜが よく ふくんだ！\nぼくの たこ、みてて！"},
         "ソウタ「たこが おちちゃった…」",
         {"たこっぴは つよい かぜが すきなんだ。"}, 400},
        {"みこの シズク", 3, {{S::Shideppi, 25}, {S::Teruteru, 25}, {S::Biriko, 26}},
         {"しでは いなずまの かたち。\nかみなりは かみさまの おとずれ です。"},
         "シズク「おはらい… しっぱい です」",
         {"なるかみの さとは すぐ そこですよ。"}, 440},
        {"ミナモ", 2, {{S::Mikumaru, 27}, {S::Kuruppo, 24}, {S::Tsururin, 25}},
         {"{N}！ やっと おいついた！", "わたしも しるしを あつめてるの。\nどれくらい つよく なったか しょうぶ！"},
         "ミナモ「くやしい〜！ また まけた！」",
         {"まがつしゅうって きいた？\nかみさまの ちからを あつめてるんだって。", "そらが くらいのも そのせい かな…\nわたし、さきに いってるね！"}, 800},
        {"ミナモ", 2, {{S::Kodamaru, 27}, {S::Kuruppo, 24}, {S::Chouchibi, 25}},
         {"{N}！ やっと おいついた！", "わたしも しるしを あつめてるの。\nどれくらい つよく なったか しょうぶ！"},
         "ミナモ「くやしい〜！ また まけた！」",
         {"まがつしゅうって きいた？\nかみさまの ちからを あつめてるんだって。", "そらが くらいのも そのせい かな…\nわたし、さきに いってるね！"}, 800},
        {"ミナモ", 2, {{S::Homurako, 27}, {S::Kuruppo, 24}, {S::Doronko, 25}},
         {"{N}！ やっと おいついた！", "わたしも しるしを あつめてるの。\nどれくらい つよく なったか しょうぶ！"},
         "ミナモ「くやしい〜！ また まけた！」",
         {"まがつしゅうって きいた？\nかみさまの ちからを あつめてるんだって。", "そらが くらいのも そのせい かな…\nわたし、さきに いってるね！"}, 800},
        // ---- いかずちの やしろ (24〜26)
        {"たいこの でし ドン", 3, {{S::Biriko, 26}, {S::Raiten, 27}},
         {"どん！ どん！\nたいこの リズムで しょうぶだ！"},
         "ドン「リズムが くるった〜」",
         {"ライゾウさんの たいこは\nかみなりを よぶんだ。"}, 480},
        {"たいこの でし ポン", 3, {{S::Kumobiri, 27}, {S::Shideppi, 27}},
         {"ぽん！ こんどは わたしの ばん！"},
         "ポン「ぽん… まけちゃった」",
         {"つちの ちびがみには\nいかずちが きかないのよ。"}, 480},
        {"たいこうちの ライゾウ", 0, {{S::Inazuma, 27}, {S::Kumobiri, 28}, {S::Raijuu, 30}},
         {"よう きたな！ わしは たいこうちの ライゾウ。", "わしの たいこが なりひびけば\nそらから いかずちが おちてくる！",
          "その みみで、その からだで\nいかずちを うけてみろ！"},
         "ライゾウ「…どーん！ まいった！」",
         {"それが『いかずちの しるし』じゃ。",
          "ひがしの くろがね こうざんに\nまがつしゅうが あつまっている らしい。",
          "こうざんの おくには『やたの かがみ』と いう\nかみさまの たからが ある。 たのんだぞ！"}, 1200,
         "{N}は『いかずちの しるし』を\nさずかった！"},
        // ---- くろがね こうざん (27〜31)
        {"こうふの テツジ", 3, {{S::Haniwakko, 28}, {S::Kogatana, 28}},
         {"まがつしゅうに こうざんを\nとられて むしゃくしゃ してるんだ！", "ちょっと あいて してくれ！"},
         "テツジ「すっきり したぜ」",
         {"おくに すすむなら\nきを つけろよ。"}, 520},
        {"まがつしゅうの したっぱ", 3, {{S::Koumorin, 28}, {S::Omenko, 28}, {S::Doronko, 29}},
         {"ここから さきは\nまがつしゅうの なわばりだ！"},
         "したっぱ「くらがりで まけるとは…」",
         {"かんぶの ムクロさまは\nもっと つよいぞ！"}, 500},
        {"まがつしゅうの したっぱ", 3, {{S::Hiuchikko, 29}, {S::Namazun, 29}},
         {"かがみは もう ムクロさまの もの！\nかえして ほしけりゃ かってみろ！"},
         "したっぱ「ひぇ〜っ！」",
         {"ヤソマガさまは かがみで\nなにかを とじこめる おつもり らしい…"}, 520},
        {"まがつしゅうの したっぱ", 3, {{S::Kagamikko, 29}, {S::Koumorin, 29}, {S::Hitodama, 30}},
         {"ちびがみの ひかりなんて\nいらないんだよ！"},
         "したっぱ「…まぶしい」",
         {"…そらが くらいのは\nおれたちの しわざ さ。"}, 540},
        {"まがつしゅう かんぶの ムクロ", 1, {{S::Yorunotobari, 30}, {S::Haniwahei, 31}, {S::Oonamazu, 32}},
         {"…ここまで きたか、ちいさな たびびと。", "わたしは まがつしゅうの かんぶ ムクロ。\nこの かがみは ヤソマガさまに ささげる。",
          "ひかりが あるから かげが できる。\nその ことわりを おしえて やろう。"},
         "ムクロ「…ひかりが、まぶしい」",
         {"かがみは かえそう。\nだが、ヤソマガさまは とまらない。", "いずれ そらの ひかりは\nすべて いわやどに とじられる…"}, 1100,
         "{N}は『やたの かがみ』を\nとりもどした！"},
        // ---- かねの やしろ (32〜34)
        {"かじの でし トンテン", 3, {{S::Fuigon, 31}, {S::Chagamaru, 32}},
         {"とんてん かん！\nきたえた うでを みせてやる！"},
         "トンテン「まだまだ しゅぎょう だ…」",
         {"カナエさんは この まちで\nいちばんの たたらし なんだ。"}, 560},
        {"こうふの アカネ", 3, {{S::Kobankko, 31}, {S::Kabutokko, 32}},
         {"かねの ちびがみは かたいよ！\nひの わざ もってる？"},
         "アカネ「かたさで まけた〜」",
         {"かがみを とりもどして くれて\nありがとうね。"}, 560},
        {"たたらしの カナエ", 0, {{S::Tachimaru, 33}, {S::Masokagami, 34}, {S::Mahitotsu, 36}},
         {"よく きたね。 あたしは たたらしの カナエ。", "かがみを とりもどして くれた こと\nきいて いるよ。 ありがとう。",
          "でも しれんは しれん！\nかねは きたえるほど つよく なる。 いくよ！"},
         "カナエ「…いい てごたえ だった！」",
         {"それが『かねの しるし』さ。",
          "きたの かざはやの はらは\nいま かぜが あれくるっている。",
          "まがつしゅうが かぜの かみさまに\nなにか したのかも しれないね。"}, 1400,
         "{N}は『かねの しるし』を\nさずかった！"},
        // ---- かざはやの はら (35〜38)
        {"たびびとの ハヤテ", 3, {{S::Tsurukko, 33}, {S::Yakkodako, 34}},
         {"この はらの かぜは\nたびびとの せなかを おすんだ！"},
         "ハヤテ「おいかぜが やんだ…」",
         {"つむじの さとは この はらの\nひがしの はずれ だよ。"}, 600},
        {"まがつしゅうの したっぱ", 3, {{S::Koumorin, 33}, {S::Kururin, 33}, {S::Omenko, 34}},
         {"ふうじんの かぜぶくろは\nもう やぶって やったぜ！"},
         "したっぱ「かぜに とばされる〜」",
         {"かぜが あれれば たびびとは\nとおれない。 それが ねらい さ。"}, 600},
        {"まがつしゅうの したっぱ", 3, {{S::Hitodama, 34}, {S::Namazun, 34}},
         {"じゃまを するなら\nふきとばして やる！"},
         "したっぱ「ぐぬぬ…」",
         {"ヤソマガさまは つぎは\nゆきの やまに ようが ある らしい。"}, 620},
        {"まいこの ヒラリ", 3, {{S::Odorikko, 34}, {S::Tsubomin, 33}, {S::Hanabira, 35}},
         {"かぜに あわせて\nひらひら おどりましょ！"},
         "ヒラリ「おどり つかれちゃった」",
         {"おどりっこが おおきく なると\nうずめさまに なるのよ。", "うずめさまの おどりは\nくらやみを わらいで はらうんですって。"}, 600},
        // ---- つむじの さとの ミナモ (39〜41)
        {"ミナモ", 2, {{S::Mizuhame, 38}, {S::Yahatabato, 35}, {S::Kazurahime, 36}, {S::Manekineko, 35}},
         {"{N}！ ここで あえると おもってた！", "しるし 4つ なんて すごいね。\nでも わたしだって まけてないよ！",
          "この やまの かぜみたいに\nぜんりょくで いくからね！"},
         "ミナモ「…もう！ ぜんぜん おいつけない！」",
         {"ねえ {N}。 まがつしゅうの ヤソマガって\nひと、てんの いわやどを ねらってるんだって。",
          "いわやどに おひさまの かみさまを\nとじこめたら… せかいは ずっと よる。",
          "そんなの いやだよね。\nわたし、もっと つよく なる！"}, 1600},
        {"ミナモ", 2, {{S::Himorogi, 38}, {S::Yahatabato, 35}, {S::Matsuribi, 36}, {S::Manekineko, 35}},
         {"{N}！ ここで あえると おもってた！", "しるし 4つ なんて すごいね。\nでも わたしだって まけてないよ！",
          "この やまの かぜみたいに\nぜんりょくで いくからね！"},
         "ミナモ「…もう！ ぜんぜん おいつけない！」",
         {"ねえ {N}。 まがつしゅうの ヤソマガって\nひと、てんの いわやどを ねらってるんだって。",
          "いわやどに おひさまの かみさまを\nとじこめたら… せかいは ずっと よる。",
          "そんなの いやだよね。\nわたし、もっと つよく なる！"}, 1600},
        {"ミナモ", 2, {{S::Ukanobi, 38}, {S::Yahatabato, 35}, {S::Dorotabou, 36}, {S::Manekineko, 35}},
         {"{N}！ ここで あえると おもってた！", "しるし 4つ なんて すごいね。\nでも わたしだって まけてないよ！",
          "この やまの かぜみたいに\nぜんりょくで いくからね！"},
         "ミナモ「…もう！ ぜんぜん おいつけない！」",
         {"ねえ {N}。 まがつしゅうの ヤソマガって\nひと、てんの いわやどを ねらってるんだって。",
          "いわやどに おひさまの かみさまを\nとじこめたら… せかいは ずっと よる。",
          "そんなの いやだよね。\nわたし、もっと つよく なる！"}, 1600},
        // ---- かぜの やしろ (42〜44)
        {"やまぶしの コノハ", 3, {{S::Karasuten, 36}, {S::Tsumuji, 37}},
         {"てんぐさまの もとで\nしゅぎょう ちゅう！"},
         "コノハ「しゅぎょうが たりぬ…」",
         {"ソラマルさまの うちわは\nひと あおぎで あらしを よぶ。"}, 640},
        {"やまぶしの イブキ", 3, {{S::Kazaguruma, 37}, {S::Sennezuru, 36}},
         {"かぜを よむ めを\nためさせて もらう！"},
         "イブキ「かぜが かわった…」",
         {"いかずちの わざが あると\nらくに なるぞ。"}, 640},
        {"てんぐの ソラマル", 0, {{S::Karasuten, 37}, {S::Yakkodako, 37}, {S::Kazaguruma, 38}, {S::Ootengu, 40}},
         {"かっかっか！ よう きた、ちいさき もの。\nわしは この やまの てんぐ、ソラマル。",
          "まがつしゅうの こぞうが ふうじんどのの\nかぜぶくろを やぶりおってな。",
          "その はなしは あとじゃ。 まずは\nおぬしの かぜを みせて もらおうか！"},
         "ソラマル「…かっかっか！ みごとな かぜじゃ！」",
         {"それが『かぜの しるし』じゃ。",
          "かぜタイプの ちびがみが おれば\nのって そらを ひとっとび！",
          "メニューの『ひとっとび』で\nいった ばしょへ もどれるぞ。",
          "かぜぶくろも ぬいなおした。\nはらの かぜも じき おさまろう。",
          "まがつしゅうは きたの しらゆき やまへ\nむかった。 ふぶきが やめば みちも ひらく。",
          "ゆきの かみに なにか されては かなわん。\nたのんだぞ！"}, 1700,
         "{N}は『かぜの しるし』を\nさずかった！"},
        // ---- しらゆき やま (45〜48)
        {"やまおとこの ゴウ", 3, {{S::Shimobashira, 38}, {S::Yukidarukko, 38}, {S::Iwakura, 39}},
         {"ゆきやまを なめるなよ！"},
         "ゴウ「ゆきに うもれちまった…」",
         {"ふかい ゆきの なかには\nちびがみが ひそんでいるぞ。"}, 700},
        {"まがつしゅうの したっぱ", 3, {{S::Yorunotobari, 39}, {S::Yukimushi, 39}},
         {"さむい… でも しごとだ！\nじゃまは させない！"},
         "したっぱ「はなみずが こおった…」",
         {"いただきで ゆきの めがみの\nちからを うばう つもり だったんだ。"}, 720},
        {"まがつしゅうの したっぱ", 3, {{S::Oonamazu, 39}, {S::Tsuraran, 39}, {S::Hitodama, 40}},
         {"ふぶきを よんだのは おれたちさ！"},
         "したっぱ「…さむい」",
         {"ヤソマガさまは つきの みずうみで\nまっている…"}, 740},
        {"そりあそびの ユキト", 4, {{S::Yukiusa, 38}, {S::Yukinko, 39}},
         {"いっしょに あそぼう！\nちびがみで！"},
         "ユキト「ゆきだま まけた〜」",
         {"いただきには まだ いけないんだ。\nふぶきが すごくて。"}, 680},
        // ---- ゆきみの ゆ (49)
        {"まがつしゅうの したっぱ", 3, {{S::Koumorin, 40}, {S::Haratsuzumi, 40}, {S::Namazun, 41}},
         {"シズリの ところへは いかせない！"},
         "したっぱ「ゆけむりで まえが みえない…」",
         {"…まあ いい。 ほんたいは もう\nつくよの みずうみに いる。"}, 760},
        // ---- ゆきの やしろ (50〜52)
        {"ゆきあそびの コユキ", 3, {{S::Shirousagi, 41}, {S::Yukiwarashi, 42}},
         {"シズリさまの おでし だよ！\nつめたい わざを くらえ〜！"},
         "コユキ「とけちゃった…」",
         {"シズリさまは ほんとうは\nとっても やさしいんだよ。"}, 780},
        {"ゆきみの シラネ", 3, {{S::Kamakura, 41}, {S::Hyouka, 42}},
         {"ゆきの ように しずかに\nまいりましょう。"},
         "シラネ「…おみごと」",
         {"ひの わざを もっていると\nらくに なりますよ。"}, 780},
        {"ゆきおんなの シズリ", 0, {{S::Hyouka, 43}, {S::Kamakura, 43}, {S::Hakutogami, 44}, {S::Shirayuki, 45}},
         {"…よく きましたね、ちいさな たびびと。\nわたしは ゆきおんなの シズリ。",
          "まがつしゅうは いただきで しらひめさまの\nちからを うばおうと しました。",
          "なんとか おいかえしたけれど…\nあなたの ちからも みせて ください。"},
         "シズリ「…あたたかい ちから ですね」",
         {"それが『ゆきの しるし』です。",
          "まがつしゅうは ひがしの\nつくよの みずうみに あつまっています。",
          "つむじの さとの ひがしの きりも\nもう はれた はず。 きを つけて。"}, 1900,
         "{N}は『ゆきの しるし』を\nさずかった！"},
        // ---- つくよの みずうみ (53〜57)
        {"まがつしゅうの したっぱ", 3, {{S::Hoshikuzu, 45}, {S::Okuribi, 46}},
         {"ここは まがつしゅうの\nだいにの アジト だ！"},
         "したっぱ「みずに おちる〜」",
         {"かんぶの ヨドミさまは\nしまの おくに いる。"}, 800},
        {"まがつしゅうの したっぱ", 3, {{S::Karakasamaru, 46}, {S::Yorunotobari, 46}},
         {"つきの たからは\nもう すぐ おれたちの ものだ！"},
         "したっぱ「…つきが まぶしい」",
         {"かがみ、まがたま、つるぎ。\nみっつ そろえば いわやどが とじられる…"}, 820},
        {"まがつしゅうの したっぱ", 3, {{S::Ittanmomen, 46}, {S::Mizuchi, 47}, {S::Hitodama, 46}},
         {"はしを わたらせる ものか！"},
         "したっぱ「はしが ゆれる〜」",
         {"ヤソマガさまは もう\nたかまの かけはしの さきに いる。"}, 840},
        {"つりびとの ミオ", 3, {{S::Kawanonushi, 45}, {S::Chibimizuchi, 46}, {S::Hamagurime, 46}},
         {"みずうみが にごって\nつりに ならないの！ もう！"},
         "ミオ「あーあ、つれないなあ」",
         {"まんげつの よるには\nみずうみに つきの かみさまが\nおりてくるって いうよ。"}, 760},
        {"まがつしゅう かんぶの ヨドミ", 1, {{S::Mizuchi, 47}, {S::Ittanmomen, 47}, {S::Yorunotobari, 48}, {S::Okuribi, 49}},
         {"あら… ムクロを たおした こ ね。\nわたしは まがつしゅうの かんぶ ヨドミ。",
          "この『やさかにの まがたま』は\nヤソマガさまに おとどけ するの。",
          "よるは やさしいわ。 みんなを\nおなじ やみで つつんで くれる…"},
         "ヨドミ「…こんな はずじゃ」",
         {"まがたまは かえすわ。\nでも、もう おそいの。",
          "ヤソマガさまは さいごの たから\n『くさなぎの つるぎ』を てに いれた。",
          "あさひの みやの さきで\nいわやどを とじる おつもりよ…"}, 1500,
         "{N}は『やさかにの まがたま』を\nとりもどした！"},
        // ---- よみの さか (58〜59)
        {"いたこの オソレ", 3, {{S::Nopperan, 48}, {S::Bakezouri, 48}, {S::Mitama, 50}},
         {"この さかは あのよへ つづく みち…\nたましいの こえを きくがいい。"},
         "オソレ「…ごせんぞさまが わらって おる」",
         {"さかの いちばん したには\nよみの かみが おられる。 いまは まだ ゆけぬ。"}, 900},
        {"まがつしゅうの ぬけにん", 3, {{S::Okuribi, 49}, {S::Haratsuzumi, 49}, {S::Yumekui, 50}},
         {"…おれは まがつしゅうを ぬけた。\nでも うでは なまって いない！"},
         "ぬけにん「…つよく なったな」",
         {"ヤソマガは ほんとうは\nだれかを うしなった かなしみから\nやみを ねがうように なったんだ…"}, 920},
        // ---- よるの やしろ (60〜62)
        {"よるの でし ホタル", 3, {{S::Kiraboshi, 47}, {S::Tsukiusa, 47}},
         {"ヨイさまの まえに\nまずは わたしと！"},
         "ホタル「…ひかりが きえた」",
         {"よるの ちびがみは\nひかりに よわいのよ。"}, 860},
        {"よるの でし ツキミ", 3, {{S::Bakukko, 47}, {S::Tsukimidan, 48}},
         {"おつきみの よるに\nしょうぶ しましょう。"},
         "ツキミ「だんごが ころがった〜」",
         {"ヨイさまの さいごの こは\nとても はやいわ。"}, 860},
        {"つきよみの ヨイ", 0, {{S::Yumekui, 47}, {S::Tsukinousagi, 48}, {S::Haratsuzumi, 48}, {S::Mikaboshi, 50}},
         {"…まがたまを とりもどして\nくれたのですね。 ありがとう。",
          "わたしは つきよみの ヨイ。\nよるを まもる ものです。",
          "よるは やすらぎ。 でも ひかりが あってこその\nよる。 それを しれんで おみせします。"},
         "ヨイ「…あなたの ひかり、たしかに」",
         {"それが『よるの しるし』です。",
          "さいごの しるしは ひがしの\nあさひの みやに あります。",
          "ヤソマガは いわやどを とじようと しています。\nいそいで ください…"}, 2100,
         "{N}は『よるの しるし』を\nさずかった！"},
        // ---- あさひの みや (63〜64)
        {"みこの アカリ", 3, {{S::Asahikko, 50}, {S::Hiyokko, 50}, {S::Teruterusama, 51}},
         {"ひかりの みやへ ようこそ。\nおてあわせ ねがいます。"},
         "アカリ「…まぶしい ちから」",
         {"アサヒさまは ひかりの みこ。\nとても おつよいですよ。"}, 960},
        {"しんかんの コウ", 3, {{S::Daikichi, 51}, {S::Komainu, 51}, {S::Aunjishi, 52}},
         {"ここから さきは しんいき。\nこころして すすまれよ。"},
         "コウ「…おみごと」",
         {"たかまの かけはしは\nしるし 8つで ひらく。"}, 980},
        // ---- あさひの みやの ミナモ (65〜67)
        {"ミナモ", 2, {{S::Mizuhame, 54}, {S::Yahatabato, 51}, {S::Kazurahime, 52}, {S::Manekineko, 51}, {S::Uzume, 52}},
         {"{N}！ とうとう ここまで きたね。", "わたしも しるし 7つ あつめたよ！\nさいごの しるしの まえに… しょうぶ！",
          "いままでで いちばんの\nわたしを みせて あげる！"},
         "ミナモ「…やっぱり {N}は すごいや」",
         {"ヤソマガの こと、きいたよ。\nたかまの かけはしの さきに いるって。",
          "{N}なら きっと とめられる。\nわたし、しんじてるから！",
          "…おわったら、いっしょに\nまつりに いこうね！"}, 2400},
        {"ミナモ", 2, {{S::Himorogi, 54}, {S::Yahatabato, 51}, {S::Matsuribi, 52}, {S::Manekineko, 51}, {S::Uzume, 52}},
         {"{N}！ とうとう ここまで きたね。", "わたしも しるし 7つ あつめたよ！\nさいごの しるしの まえに… しょうぶ！",
          "いままでで いちばんの\nわたしを みせて あげる！"},
         "ミナモ「…やっぱり {N}は すごいや」",
         {"ヤソマガの こと、きいたよ。\nたかまの かけはしの さきに いるって。",
          "{N}なら きっと とめられる。\nわたし、しんじてるから！",
          "…おわったら、いっしょに\nまつりに いこうね！"}, 2400},
        {"ミナモ", 2, {{S::Ukanobi, 54}, {S::Yahatabato, 51}, {S::Dorotabou, 52}, {S::Manekineko, 51}, {S::Uzume, 52}},
         {"{N}！ とうとう ここまで きたね。", "わたしも しるし 7つ あつめたよ！\nさいごの しるしの まえに… しょうぶ！",
          "いままでで いちばんの\nわたしを みせて あげる！"},
         "ミナモ「…やっぱり {N}は すごいや」",
         {"ヤソマガの こと、きいたよ。\nたかまの かけはしの さきに いるって。",
          "{N}なら きっと とめられる。\nわたし、しんじてるから！",
          "…おわったら、いっしょに\nまつりに いこうね！"}, 2400},
        // ---- ひかりの やしろ (68〜70)
        {"しんかんの ヒカル", 3, {{S::Goraikou, 51}, {S::Ohisamaru, 52}},
         {"ひかりを うける かくごは\nありますか！"},
         "ヒカル「ひかりが かげった…」",
         {"よるや たまの わざが\nよく ききますよ。"}, 1000},
        {"みこの ヨウコ", 3, {{S::Hikaribotaru, 51}, {S::Uzume, 52}},
         {"おどりの ように\nかろやかに まいります！"},
         "ヨウコ「おどり つかれました…」",
         {"アサヒさまの さいごの こは\nあさひ そのものです。"}, 1000},
        {"みこの アサヒ", 0, {{S::Teruterusama, 52}, {S::Hikaribotaru, 52}, {S::Uzume, 53}, {S::Ohisamaru, 53}, {S::Goraikou, 55}},
         {"よく ここまで…。 わたしは みこの アサヒ。\nあまてるさまに おつかえ する ものです。",
          "ヤソマガは くさなぎの つるぎを もって\nたかまの かけはしを わたりました。",
          "あなたに ほんとうに いわやどを まもる\nちからが あるか… たしかめさせて ください！"},
         "アサヒ「…ひかりは、あなたの なかに」",
         {"それが さいごの『ひかりの しるし』です。",
          "しるし 8つで たかまの かけはしが\nひらきます。",
          "どうか ヤソマガを とめて…\nあまてるさまを おまもり ください！"}, 3000,
         "{N}は『ひかりの しるし』を\nさずかった！"},
        // ---- たかまの かけはし (71〜74)
        {"たかまの もんばん ヤマト", 3, {{S::Aunjishi, 57}, {S::Gooujishi, 57}, {S::Iwanagame, 58}},
         {"しるし 8つ… たしかに みとめた。\nだが ちからも みせて もらおう！"},
         "ヤマト「…とおるが よい」",
         {"いわやどは この さきの くもの うえ。"}, 1400},
        {"たかまの もんばん サクヤ", 3, {{S::Sakuyahime, 57}, {S::Kazurahime, 57}, {S::Kuebiko, 58}},
         {"はなの ように まい、\nはなの ように ちりなさい！"},
         "サクヤ「…きれいな たたかいでした」",
         {"ヤソマガは ひとりで\nいわやどへ むかいました。"}, 1400},
        {"たかまの もんばん ハヤテ", 3, {{S::Shinatobe, 58}, {S::Ootengu, 58}, {S::Raiten, 58}},
         {"かぜと かみなりを\nしのいで みよ！"},
         "ハヤテ「…はやいな」",
         {"くもの うえでは かぜが\nきまぐれ だぞ。"}, 1450},
        {"たかまの もんばん ミユキ", 3, {{S::Shirayuki, 58}, {S::Futsunomitama, 58}, {S::Mikaboshi, 59}},
         {"さいごの もんばん です。\nこころを しずめて… まいります。"},
         "ミユキ「…どうか、ぶじで」",
         {"いわやどの まえで ヤソマガが\nまって います。"}, 1500},
        // ---- あまの いわやど (75)
        {"まがつしゅうの かしら ヤソマガ", 1,
         {{S::Hannyamen, 60}, {S::Yorunotobari, 60}, {S::Masokagami, 61}, {S::Okuribi, 61}, {S::Futsunomitama, 62},
          {S::Mikaboshi, 63}},
         {"…きたか、ちいさき たびびと。", "わたしは ヤソマガ。 かつて ひかりの したで\nたいせつな ものを うしなった。",
          "ひかりが あるから かげが うまれ、\nかなしみが うまれる。",
          "ならば あまてるを いわやどに とじこめ、\nせかいを やさしい やみで つつもう！"},
         "ヤソマガ「…これが ひかりの ちから か」",
         {"…わたしの まけだ。 くさなぎの つるぎは\nかえそう。",
          "そなたの ちびがみたちは… あたたかいな。",
          "いわやどの おくへ ゆけ。\nあまてるが まって いる。"}, 6000,
         "{N}は『くさなぎの つるぎ』を\nとりもどした！"},
        // ---- たかまがはらの ミナモ (76〜78)
        {"ミナモ", 2, {{S::Mizuhame, 65}, {S::Yahatabato, 61}, {S::Kazurahime, 62}, {S::Manekineko, 61}, {S::Uzume, 62},
                       {S::Takaokami, 63}},
         {"{N}… やっぱり きたね。", "ヤソマガを とめて くれたんだ。\nほんとうに すごいよ。",
          "でも さいごに もういちど だけ…\nわたしと ほんきの しょうぶを して！"},
         "ミナモ「…ありがとう、{N}」",
         {"{N}と たびが できて\nほんとうに よかった！",
          "さあ、たかまの さかきに\nさわって ごらんよ。"}, 5000},
        {"ミナモ", 2, {{S::Himorogi, 65}, {S::Yahatabato, 61}, {S::Matsuribi, 62}, {S::Manekineko, 61}, {S::Uzume, 62},
                       {S::Takaokami, 63}},
         {"{N}… やっぱり きたね。", "ヤソマガを とめて くれたんだ。\nほんとうに すごいよ。",
          "でも さいごに もういちど だけ…\nわたしと ほんきの しょうぶを して！"},
         "ミナモ「…ありがとう、{N}」",
         {"{N}と たびが できて\nほんとうに よかった！",
          "さあ、たかまの さかきに\nさわって ごらんよ。"}, 5000},
        {"ミナモ", 2, {{S::Ukanobi, 65}, {S::Yahatabato, 61}, {S::Dorotabou, 62}, {S::Manekineko, 61}, {S::Uzume, 62},
                       {S::Takaokami, 63}},
         {"{N}… やっぱり きたね。", "ヤソマガを とめて くれたんだ。\nほんとうに すごいよ。",
          "でも さいごに もういちど だけ…\nわたしと ほんきの しょうぶを して！"},
         "ミナモ「…ありがとう、{N}」",
         {"{N}と たびが できて\nほんとうに よかった！",
          "さあ、たかまの さかきに\nさわって ごらんよ。"}, 5000},
    };
    return defs[id];
}

bool northGateOpen(const GameState& g) { return g.has(kFlagGotStarter); }

bool rocksCleared(const GameState& g) { return g.beat(0) && g.beat(1) && g.beat(2); }

Lines northGateLines(GameState& g) {
    if (northGateOpen(g)) return {"ちびがみと いっしょなら あんしんだ。\nきをつけて いってきな！"};
    if (!g.has(kFlagMetObaba)) {
        return {
            "おっと、まった！\nこの さきは『ささやきの こみち』だ。",
            "くさむらには のやまの ちびがみが\nでるから あぶないぞ。",
            "まずは やしろの おばばさまに\nあいさつ してきな。",
        };
    }
    return {
        "おばばさまに あったのか。\nでも ちびがみが いないと あぶない。",
        "ぎしきが おわったら\nまた おいで！",
    };
}

SpeciesId rivalStarterFor(SpeciesId mine) {
    switch (mine) {
        case SpeciesId::Honoko: return SpeciesId::Shizumaru;
        case SpeciesId::Shizumaru: return SpeciesId::Mebuki;
        default: return SpeciesId::Honoko;
    }
}

Lines starterChosenLines(SpeciesId mine) {
    const std::string rival(speciesDef(rivalStarterFor(mine)).name);
    return {
        "ミナモ「じゃあ わたしは\nこの こに する！」",
        "ミナモは " + rival + "を\nなかまに した！",
        "ミナモ「ねえ {N}！\nさっそく うでくらべ しよう！」",
    };
}

Lines afterRivalLines(bool won) {
    Lines l;
    if (won) l.push_back("ミナモ「うう… まけちゃった。\nでも すっごく たのしかった！」");
    else l.push_back("ミナモ「やったー！ わたしの かち！」");
    l.push_back("おばば「ふたりとも みごとだったよ。\nどれ、やすませてあげよう。」");
    l.push_back("おばば「ちびがみは たたかうほど\nつよく なっていく。」");
    l.push_back("おばば「きたの『ささやきの こみち』には\nのやまの ちびがみが すんでいる。」");
    l.push_back("おばば「それと、これを もっていきな。」");
    l.push_back("{N}は おだんごを 5こと\nやくそうを 3こ もらった！");
    l.push_back("おばば「のやまの ちびがみに おだんごを\nさしだすと なかまに なってくれる。」");
    l.push_back("おばば「げんきな うちは しらんぷり。\nすこし よわらせてから さしだすんだよ。」");
    l.push_back("おばば「てもちが いっぱいの ときは\nやしろの おやしろに あずけるんだよ。」");
    l.push_back("おばば「たりなくなったら また おいで。\nじぶんの めで せかいを みておいで！」");
    return l;
}

const std::vector<BadgeDef>& badges() {
    static const std::vector<BadgeDef> b = {
        {kTrainerMizuki, "みず", Type::Water},
        {kTrainerHomura, "ひ", Type::Fire},
        {kTrainerRaizou, "いかずち", Type::Thunder},
        {kTrainerKanae, "かね", Type::Metal},
        {kTrainerSoramaru, "かぜ", Type::Wind},
        {kTrainerShizuri, "ゆき", Type::Snow},
        {kTrainerYoi, "よる", Type::Night},
        {kTrainerAsahi, "ひかり", Type::Light},
    };
    return b;
}
int badgeCount(const GameState& g) {
    int n = 0;
    for (const auto& b : badges()) n += g.beat(b.trainer) ? 1 : 0;
    return n;
}

bool legendGone(const GameState& g, int bit) { return g.beat(bit) && !((g.legendBack >> (bit - kLegendBit)) & 1u); }
void legendBeaten(GameState& g, int bit) {
    g.beaten.set(static_cast<size_t>(bit));
    g.legendBack &= ~(1u << (bit - kLegendBit));
}
std::vector<SpeciesId> missingLegends(const GameState& g, bool gone) {
    std::vector<SpeciesId> v;
    for (int m = 0; m < static_cast<int>(MapId::Count); ++m)
        for (const auto& L : mapDef(static_cast<MapId>(m)).legends)
            if (!g.hasCaught(L.species) && (!gone || legendGone(g, L.bit))) v.push_back(L.species);
    return v;
}
int reviveLegends(GameState& g) {
    int n = 0;
    for (int m = 0; m < static_cast<int>(MapId::Count); ++m)
        for (const auto& L : mapDef(static_cast<MapId>(m)).legends)
            if (!g.hasCaught(L.species) && legendGone(g, L.bit)) {
                g.legendBack |= 1u << (L.bit - kLegendBit);
                ++n;
            }
    return n;
}

const MapDef& mapDef(MapId id) {
    static const std::vector<MapDef> maps = [] {
        std::vector<MapDef> v = {makeTown(), makeHome(), makeNeighbor(), makeShrine(), makeRoute1(), makeForest(), makeKawase(), makeTrial(),
                                   makeInaho(),  makeHinomoto(), makeFireTrial(), makeFireMt(), makePass(),
                                   makeNarukami(), makeThunderTrial(), makeMine(), makeTatara(), makeMetalTrial(),
                                   makeKazahaya(), makeTsumuji(), makeWindTrial(), makeShirayuki(), makeYukimi(), makeSnowTrial(), makeTsukimi(), makeLake(), makeYomi(), makeNightTrial(), makeAsahi(), makeLightTrial(), makeKakehashi(), makeIwayado(), makeTakama()};
        addExtras(v);  // おねがいの ひと・つづら・とう
        addMusubi(v);  // みやこの まち・おまつり
        v.push_back(makeSato());  // もりの おくの さと
        return v;
    }();
    return maps[static_cast<size_t>(id)];
}

// たびの じゅん。みちや もりは はじめて はいる いりぐちに おりる (いわあなの なかへは とべない)
const std::vector<FlySpot>& flySpots() {
    static const std::vector<FlySpot> v = {
        {MapId::Town, 13, 16, -1, true},
        {MapId::Sato, 24, 13, -2, true},
        {MapId::Route1, 9, 32, kTrainerMizuki, false},
        {MapId::Forest, 10, 38, kTrainerMizuki, false},
        {MapId::Kawase, 11, 7, kTrainerMizuki, true},
        {MapId::Inaho, 12, 1, kTrainerHomura, false},
        {MapId::Hinomoto, 10, 13, kTrainerHomura, true},
        {MapId::FireMt, 10, 1, kTrainerRaizou, false},
        {MapId::Pass, 10, 1, kTrainerRaizou, false},
        {MapId::Narukami, 10, 13, kTrainerRaizou, true},
        {MapId::Tatara, 10, 14, kTrainerKanae, true},
        {MapId::Kazahaya, 16, 26, kTrainerSoramaru, false},
        {MapId::Tsumuji, 10, 14, kTrainerSoramaru, true},
        {MapId::Shirayuki, 11, 38, kTrainerShizuri, false},
        {MapId::Yukimi, 12, 14, kTrainerShizuri, true},
        {MapId::Tsukimi, 10, 14, kTrainerYoi, true},
        {MapId::Lake, 13, 24, kTrainerYoi, false},
        {MapId::Asahi, 10, 20, kTrainerAsahi, true},
        {MapId::Kakehashi, 9, 32, kClearBit, false},
        {MapId::Takama, 6, 15, kClearBit, true},
    };
    return v;
}

MapPos worldPos(MapId id) {
    switch (id) {
        case MapId::Town: case MapId::Home: case MapId::Neighbor: case MapId::Shrine: return {10, 94};
        case MapId::Route1: return {10, 79};
        case MapId::Forest: return {10, 64};
        case MapId::Kawase: case MapId::Trial: return {10, 49};
        case MapId::Inaho: return {10, 34};
        case MapId::Hinomoto: case MapId::FireTrial: return {10, 18};
        case MapId::FireMt: return {36, 6};
        case MapId::Pass: return {36, 22};
        case MapId::Narukami: case MapId::ThunderTrial: return {36, 38};
        case MapId::Mine: return {36, 54};
        case MapId::Tatara: case MapId::MetalTrial: return {36, 70};
        case MapId::Kazahaya: return {44, 88};
        case MapId::Shirayuki: return {70, 96};
        case MapId::Yukimi: case MapId::SnowTrial: return {88, 84};
        case MapId::Tsumuji: case MapId::WindTrial: return {62, 70};
        case MapId::Tsukimi: case MapId::NightTrial: return {62, 52};
        case MapId::Lake: return {86, 58};
        case MapId::Yomi: return {88, 42};
        case MapId::Asahi: case MapId::LightTrial: case MapId::Tower: return {62, 34};
        case MapId::Kakehashi: return {62, 18};
        case MapId::Iwayado: return {76, 6};
        case MapId::Takama: return {90, 18};
        case MapId::Sato: return {2, 84};
        case MapId::Olyun: case MapId::Count: break;
    }
    return {};
}

std::vector<Habitat> habitatsOf(SpeciesId s) {
    std::vector<Habitat> v;
    for (int m = 0; m < static_cast<int>(MapId::Count); ++m) {
        int when = 0;
        for (int t = 0; t < 4; ++t)
            for (const auto& e : encountersAt(static_cast<MapId>(m), static_cast<Tod>(t)))
                if (e.species == s && e.weight > 0) when |= 1 << t;
        if (when) v.push_back({static_cast<MapId>(m), when});
    }
    return v;
}

}  // namespace uri::rpg
