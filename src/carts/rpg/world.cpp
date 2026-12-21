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
Talk readRockSign(GameState&) {
    return {"この さき『ちびがみの もり』", "…がけくずれで いまは\nとおれないようだ。"};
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
        "TTTTTTTTTTTTTTTTTTTT",
        "TTTTTTToooooTTTTTTTT",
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
         {"この みちの さきは いわで\nふさがっておる。", "いつか とおれるように\nなるかも しれんな。"}, 120},
        {"はなつみの サクラ", 5, {{S::Donguri, 4}, {S::Chunpi, 5}},
         {"はなを つんでたら\nめが あっちゃったね！", "わたしの ちびがみとも\nあそんでいって！"},
         "サクラ「あらら、まけちゃった。」",
         {"ちびがみって それぞれ\nとくいな タイプが あるのよ。", "ひは くさに、くさは みずに、\nみずは ひに つよいの。"}, 100},
    };
    return defs[id];
}

bool northGateOpen(const GameState& g) { return g.has(kFlagGotStarter); }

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
    l.push_back("おばば「たりなくなったら また おいで。\nじぶんの めで せかいを みておいで！」");
    return l;
}

const MapDef& mapDef(MapId id) {
    static const MapDef maps[] = {makeTown(), makeHome(), makeNeighbor(), makeShrine(), makeRoute1()};
    return maps[static_cast<int>(id)];
}

}  // namespace uri::rpg
