#include "world.h"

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
        return Talk({"{N}、おかえり！", "ちびがみと いっしょに\nすこし やすんでいきなさい。"}, Action::Heal);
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

Talk talkMerchant(GameState&) {
    return Talk({"だんごやの おじさん「へい らっしゃい！\nやきたての おだんごは いかが？」"}, Action::Shop);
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
    return Talk({"ちいさな おやしろが ある。", "ちびがみを あずけたり\nつれだしたり できる。"}, Action::Box);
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
Talk readBoxSign(GameState&) {
    return Talk({"ちびがみ あずかりどころ", "ちびがみを あずけたり\nつれだしたり できる。"}, Action::Box);
}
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
    m.buildings = {{4, 2, 6, 4, BuildingStyle::Shrine, 2, MapId::Trial, 4, 6}};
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
        {10, 6, PropKind::Sign, readBoxSign},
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
    };
    return m;
}

MapDef makeTrial() {
    MapDef m;
    m.name = "みずの やしろ";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwwWwWwww",
        "pffbbbffp",
        "fffffffff",
        "ftttttttf",
        "ftttttttf",
        "ftttttttf",
        "fffffffff",
        "ffffmffff",
    };
    m.npcs = {
        {4, 2, Dir::Down, Look::Guard, false, talkTrainer, nullptr, 8},
        {2, 5, Dir::Right, Look::Kid, false, talkTrainer, nullptr, 7},
    };
    m.props = {
        {3, 1, PropKind::Hidden, readTrialAltar},
        {4, 1, PropKind::Hidden, readTrialAltar},
        {5, 1, PropKind::Hidden, readTrialAltar},
    };
    m.exits = {{4, 7, MapId::Kawase, 6, 6}};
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
Talk readHinomotoSouth(GameState&) {
    return {"↓ ほのおの やま", "…やまくずれで いまは とおれない。"};
}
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
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTT"
    };
    m.buildings = {
        {4, 3, 7, 4, BuildingStyle::Shrine, 3, MapId::FireTrial, 4, 6},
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
    };
    m.props = {
        {12, 2, PropKind::Sign, readHinomotoSign},
        {9, 7, PropKind::Sign, readFireShrineSign},
        {11, 12, PropKind::Sign, readBoxSign},
        {16, 12, PropKind::Stall, readStall},
        {17, 12, PropKind::Hidden, readStall},
        {19, 12, PropKind::Stall, readMaskStall},
        {20, 12, PropKind::Hidden, readMaskStall},
        {12, 24, PropKind::Sign, readHinomotoSouth},
    };
    m.warps = {
        {13, 0, MapId::Inaho, 11, 32, Dir::Up},
        {14, 0, MapId::Inaho, 12, 32, Dir::Up},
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
        "wwwWwWwww",
        "pfhhhhhfp",
        "fffffffff",
        "ftttttttf",
        "ftttttttf",
        "ftttttttf",
        "fffffffff",
        "ffffmffff",
    };
    m.npcs = {
        {4, 2, Dir::Down, Look::Smith, false, talkTrainer, nullptr, kTrainerHomura},
        {6, 4, Dir::Left, Look::Kid, false, talkTrainer, nullptr, 12},
    };
    m.props = {{2, 1, PropKind::Hidden, readForge}, {3, 1, PropKind::Hidden, readForge},
               {5, 1, PropKind::Hidden, readForge}, {6, 1, PropKind::Hidden, readForge}};
    m.exits = {{4, 7, MapId::Hinomoto, 7, 7}};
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
        {SpeciesId::Donguri, 8, 11, 10},
        {SpeciesId::Moguchi, 9, 12, 8},
        {SpeciesId::Fukurasuzu, 12, 14, 4},
        {SpeciesId::Kashiwamori, 12, 14, 4},
    };
    return m;
}

// ---------------------------------------------------------------- マップ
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
        "TT..:.......::........*.TT",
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
    };
    m.props = {
        {11, 5, PropKind::Sign, readTownSign},
        {9, 3, PropKind::Stall, readStall},
        {10, 3, PropKind::Hidden, readStall},
        {7, 10, PropKind::Sign, readShrineSign},
        {17, 7, PropKind::Sign, readHomeSign},
        {20, 7, PropKind::Mailbox, readMailbox},
        {15, 17, PropKind::Sign, readFarmSign},
    };
    m.warps = {
        {12, 0, MapId::Route1, 9, 32, Dir::Up},
        {13, 0, MapId::Route1, 10, 32, Dir::Up},
    };
    m.triggers = {{12, 2, 2, 1, kTriggerNorthGate}};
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
        {0, 1, PropKind::Hidden, readBoxShrine},
        {8, 1, PropKind::Hidden, readBoxShrine},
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
    };
    return b;
}
int badgeCount(const GameState& g) {
    int n = 0;
    for (const auto& b : badges()) n += g.beat(b.trainer) ? 1 : 0;
    return n;
}

const MapDef& mapDef(MapId id) {
    static const MapDef maps[] = {makeTown(), makeHome(), makeNeighbor(), makeShrine(), makeRoute1(), makeForest(), makeKawase(), makeTrial(),
                                   makeInaho(),  makeHinomoto(), makeFireTrial()};
    return maps[static_cast<int>(id)];
}

}  // namespace uri::rpg
