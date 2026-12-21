#include "world.h"

namespace uri::rpg {

namespace {

// ---------------------------------------------------------------- 会話
Lines talkMom(GameState& g) {
    if (!g.has(kFlagTalkedMom)) {
        g.set(kFlagTalkedMom);
        return {
            "あら {N}、おはよう！\nよく ねむれた？",
            "そうそう、やしろの おばばさまが\n{N}を よんでいたわよ。",
            "やしろは むらの ひだりうえ。\nあかい とりいが めじるしよ。",
        };
    }
    if (!g.has(kFlagMetObaba)) return {"おばばさまの やしろは\nむらの ひだりうえよ。"};
    return {"ちびがみさまの ぎしき？\nまあ、たのしみね！", "きょうは はやく ねなさいね。"};
}

Lines talkObaba(GameState& g) {
    if (!g.has(kFlagMetObaba)) {
        g.set(kFlagMetObaba);
        return {
            "おお、{N}。よく きたねえ。",
            "この さとの やまや かわには\n『ちびがみ』が すんでいる。",
            "ひとと ちびがみは むかしから\nちからを あわせて くらしてきた。",
            "{N}も もう 10さい。\nじぶんの ちびがみと であう としだ。",
            "あした、やしろで『であいの ぎしき』を\nひらくとしよう。",
            "きょうは むらを ゆっくり\nみてまわると いい。",
        };
    }
    return {"あしたの ぎしき、\nわすれるでないよ。"};
}

Lines talkGuard(GameState& g) { return northGateLines(g); }

Lines talkKid(GameState&) {
    return {"ねえねえ、しってる？\nいけの ほとりで ちびがみを みたよ！",
            "ひかる たま みたいで\nすっごく きれいだったんだ！"};
}

Lines talkFarmer(GameState&) {
    return {"ことしも いい こめが\nとれそうだ。", "たんぼの ちびがみさまの\nおかげだなあ。"};
}

Lines talkMinamo(GameState& g) {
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

Lines readTownSign(GameState&) { return {"ここは ねっこむら\nーやまと たんぼの ちいさな さとー"}; }
Lines readShrineSign(GameState&) { return {"ねっこやしろ\nちびがみさまを まつる やしろ"}; }
Lines readHomeSign(GameState&) { return {"{N}の いえ"}; }
Lines readFarmSign(GameState&) { return {"ミナモの いえ\nとれたて やさい あります"}; }
Lines readMailbox(GameState& g) {
    if (!g.has(kFlagReadMailbox)) {
        g.set(kFlagReadMailbox);
        return {"ゆうびんうけを のぞいた。", "…からっぽだ。"};
    }
    return {"ゆうびんうけは からっぽだ。"};
}
Lines readHearth(GameState&) { return {"いろりの ひが\nぱちぱち もえている。"}; }
Lines readChest(GameState&) { return {"たんすの なかは\nきれいに たたまれた ふくで いっぱい。"}; }
Lines readAltar(GameState&) { return {"ちびがみさまへの おそなえものが\nならんでいる。"}; }
Lines readWindow(GameState&) { return {"まどの そとに\nあおい そらが みえる。"}; }

// ---------------------------------------------------------------- マップ
MapDef makeTown() {
    MapDef m;
    m.name = "ねっこむら";
    m.indoor = false;
    m.border = 'T';
    m.rows = {
        "TTTTTTTTTTTT\"\"TTTTTTTTTTTT",
        "TTTTTTTTTTT\"\"\"\"TTTTTTTTTTT",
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
        {8, 13, Dir::Down, Look::Kid, true, talkKid},
        {8, 19, Dir::Down, Look::Farmer, false, talkFarmer},
    };
    m.props = {
        {11, 5, PropKind::Sign, readTownSign},
        {7, 10, PropKind::Sign, readShrineSign},
        {17, 7, PropKind::Sign, readHomeSign},
        {20, 7, PropKind::Mailbox, readMailbox},
        {15, 17, PropKind::Sign, readFarmSign},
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
    m.npcs = {{3, 3, Dir::Right, Look::Girl, false, talkMinamo}};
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
    m.npcs = {{4, 2, Dir::Down, Look::Obaba, false, talkObaba}};
    m.props = {
        {3, 1, PropKind::Hidden, readAltar},
        {4, 1, PropKind::Hidden, readAltar},
        {5, 1, PropKind::Hidden, readAltar},
    };
    m.exits = {{4, 6, MapId::Town, 5, 7}};
    return m;
}

}  // namespace

Lines northGateLines(GameState& g) {
    if (!g.has(kFlagMetObaba)) {
        return {
            "おっと、まった！\nこの さきは『ささやきの こみち』だ。",
            "くさむらには やせいの ちびがみが\nでるから あぶないぞ。",
            "まずは やしろの おばばさまに\nあいさつ してきな。",
        };
    }
    return {
        "おばばさまに あったのか。\nでも ちびがみが いないと あぶない。",
        "ぎしきが おわったら\nまた おいで！",
    };
}

const MapDef& mapDef(MapId id) {
    static const MapDef maps[] = {makeTown(), makeHome(), makeNeighbor(), makeShrine()};
    return maps[static_cast<int>(id)];
}

}  // namespace uri::rpg
