#include "extras.h"

#include "bond.h"

#include <algorithm>
#include <array>
#include <utility>

namespace uri::rpg {

namespace {
using S = SpeciesId;

bool caughtOne(const GameState& g, S s) { return g.hasCaught(s); }
int partyOfType(const GameState& g, Type t) {
    int n = 0;
    for (const auto& c : g.party) n += c.def().type == t;
    return n;
}
int partyMaxLevel(const GameState& g) {
    int n = 0;
    for (const auto& c : g.party) n = std::max(n, c.level);
    return n;
}
bool always(const GameState&) { return true; }

std::string gotLine(ItemId it, int n, int money) {
    std::string s = "{N}は ";
    if (n > 0) s += std::string(itemDef(it).name) + "を " + std::to_string(n) + "こ";
    if (n > 0 && money > 0) s += " と\n";
    if (money > 0) s += std::to_string(money) + "もん";
    return s + (n > 0 && money > 0 ? " もらった！" : "\nもらった！");
}
void give(GameState& g, ItemId it, int n, int money) {
    if (n > 0) g.item(it) = std::min(kItemMax, g.item(it) + n);
    g.money = std::min(kMoneyMax, g.money + money);
}
}  // namespace

// ---------------------------------------------------------------- おねがいごと
const std::vector<QuestDef>& quests() {
    static const std::vector<QuestDef> q = {
        {"しろくて まるい こ", "ころもちを なかまに する", MapId::Town, 11, 13, Dir::Right, Look::Lass,
         {"ねえ、しろくて まるい\n『ころもち』って しってる？", "いちどで いいから みてみたいの。\nささやきの こみちに いるんだって！"},
         {"ころもち、まだかなあ。\nささやきの こみちに いるはずよ。"},
         {"わあっ！ この こが ころもち！\nふわふわで おもちみたい！", "みせてくれて ありがとう！\nこれ、おれいに どうぞ。"},
         {"ころもちの ゆめを みたの。\nふかふかの ふとんに なってた！"},
         [](const GameState& g) { return caughtOne(g, S::Koromochi); }, ItemId::Dango, 0, ItemId::Dango, 5, 100},
        {"かわの かいがら", "しじみんを なかまに する", MapId::Kawase, 14, 11, Dir::Down, Look::Kid,
         {"かわの そこに ぱくぱく する\nちびがみが いるんだよ！", "『しじみん』って いうんだ。\nつれてきて くれたら いいもの あげる！"},
         {"しじみんは さとの みなみの\nくさむらに いるよ。"},
         {"ぱくぱくしてる！ かわいい！", "やくそく どおり、これ あげるね！"},
         {"しじみんと にらめっこ したら\nまけちゃった。"},
         [](const GameState& g) { return caughtOne(g, S::Shijimin); }, ItemId::Dango, 0, ItemId::Yakusou, 5, 200},
        {"こしの いたい おじさん", "やくそうを 3こ わたす", MapId::Inaho, 11, 22, Dir::Left, Look::Farmer,
         {"あいたたた… いねを かっていたら\nこしを いためて しまった。", "すまないが『やくそう』を 3こ\nわけて くれないか？"},
         {"やくそうが 3こ あれば\nらくに なるんだが…"},
         {"おお、ありがたい！\nすうっと いたみが ひいていく。", "おれいじゃ、とっておきを\nもっていきなさい。"},
         {"おかげで こしは ぴんぴんじゃ！\nことしは ほうさくだぞ。"},
         always, ItemId::Yakusou, 3, ItemId::Dango, 10, 500},
        {"はらぺこの たびびと", "おだんごを 3こ わたす", MapId::Hinomoto, 15, 12, Dir::Down, Look::Hiker,
         {"ぐううう… はらが へって\nいっぽも うごけん…", "『おだんご』を 3こ… いや\n4こ… いや 3こで いい…"},
         {"おだんご… 3こ…\nぐううう…"},
         {"もぐもぐ… うまい！\nいきかえった！", "おんは わすれん。 たびの とちゅうで\nひろった これを やろう。"},
         {"はらが へったら いくさは できぬ。\nちびがみも おなじだぞ。"},
         always, ItemId::Dango, 3, ItemId::Kitsuke, 3, 600},
        {"ひかる おしりの こ", "ほたるっこを なかまに する", MapId::Narukami, 14, 12, Dir::Down, Look::Kid,
         {"いもうとが くらいのを こわがるんだ。", "『ほたるっこ』が いてくれたら\nよるも へいきだと おもうんだけど…"},
         {"ほたるっこは ちびがみの もりとか\nかわせの さとに いるんだって。"},
         {"ぴかぴか ひかってる！\nいもうとが わらったよ！", "ありがとう！\nこれ、ぼくの たからもの！"},
         {"いもうとったら もう よるが\nだいすきに なっちゃった。"},
         [](const GameState& g) { return caughtOne(g, S::Hotarukko); }, ItemId::Dango, 0, ItemId::TokuDango, 5, 800},
        {"つよい あいぼう", "Lv40の ちびがみを つれてくる", MapId::Tatara, 14, 10, Dir::Down, Look::Miner,
         {"おれは つよい ちびがみを みると\nちからが わいて くるんだ！", "Lv40 いじょうの ちびがみを\nつれて きてくれ！"},
         {"Lv40の ちびがみ、まってるぜ！"},
         {"うおおお！ なんて りっぱな！\nちからが みなぎって きた！", "ほらよ、げんばの さしいれだ！"},
         {"よーし、きょうも ほるぞー！"},
         [](const GameState& g) { return partyMaxLevel(g) >= 40; }, ItemId::Dango, 0, ItemId::ChikaraMochi, 5, 1000},
        {"かぜの がくだん", "かぜの ちびがみを 2たい つれる", MapId::Tsumuji, 14, 11, Dir::Down, Look::Lass,
         {"かぜの ちびがみが あつまると\nすてきな おとが するんだって。", "てもちに かぜの ちびがみを 2たい\nいれて きて くれない？"},
         {"かぜの ちびがみを 2たい\nてもちに いれて きてね。"},
         {"ひゅう… ひゅるる…\nほんとうだ、うたってる みたい！", "すてきな えんそうの おれいよ。"},
         {"いまの きょく、ふえで\nれんしゅう してるの。"},
         [](const GameState& g) { return partyOfType(g, Type::Wind) >= 2; }, ItemId::Dango, 0, ItemId::OoYakusou, 5, 1200},
        {"ゆきぐにの だんろ", "ひの ちびがみを つれてくる", MapId::Yukimi, 13, 11, Dir::Down, Look::Mom,
         {"だんろの ひが きえて しまって\nへやが こおりそう なの。", "ひの ちびがみを つれて きて\nくれないかしら？"},
         {"ひの ちびがみを てもちに いれて\nきて ちょうだい。 さむい…"},
         {"ぼうっ！ …ああ、あたたかい！\nたすかったわ！", "これで おなべも できるわね。\nすこし わけて あげる。"},
         {"だんろの まえで みんな\nうとうと しているわ。"},
         [](const GameState& g) { return partyOfType(g, Type::Fire) >= 1; }, ItemId::Dango, 0, ItemId::Kitsuke, 5, 1500},
        {"よるの やくそく", "よる (19じから) に はなす", MapId::Tsukimi, 14, 10, Dir::Down, Look::Tsukuyomi,
         {"わたしは ほしを よむ もの。\nほしは よるにしか かたらぬ。", "ほんものの よるが きたら\nもういちど ここへ おいで。"},
         {"まだ ほしが みえぬ。\nよるの 7じを すぎたら おいで。"},
         {"…みえる。 きみの ほしは\nひときわ つよく ひかっている。", "ほしの かけらを ねりこんだ\nだんごを さずけよう。"},
         {"こんやも よい ほしぞらだ。\nきらめく ちびがみに あえるかもな。"},
         [](const GameState& g) { return g.tod == Tod::Night; }, ItemId::Dango, 0, ItemId::KiwamiDango, 3, 1500},
        {"あさの おつとめ", "あさ (5じ〜9じ) に はなす", MapId::Asahi, 14, 13, Dir::Down, Look::Miko,
         {"あさの おつとめを いっしょに\nしてくれる ひとを さがしています。", "あさ 5じから 9じの あいだに\nここへ きて くださいね。"},
         {"おつとめは あさの 5じから 9じ。\nはやおき できますか？"},
         {"おはようございます！\nさあ、ごいっしょに… ぱん、ぱん！", "きもちの いい あさですね。\nおそなえの おすそわけです。"},
         {"はやおきは さんもんの とく、\nですよ！"},
         [](const GameState& g) { return g.tod == Tod::Morning; }, ItemId::Dango, 0, ItemId::Mannouyaku, 3, 1500},
        {"きらめきの うわさ", "きらめく ちびがみを なかまに する", MapId::Asahi, 11, 13, Dir::Down, Look::Guard,
         {"いろの ちがう『きらめく ちびがみ』が\nいると いう うわさを しっているか？", "もし なかまに したら\nぜひ おがませて くれ！"},
         {"くさむらを あるきつづければ\nいつか きっと であえるはずだ。"},
         {"ま、まぶしい！ これが うわさの\nきらめく ちびがみ…！", "いきてて よかった…！\nこれは ほんの おれいだ！"},
         {"いまも まぶたの うらに\nきらきらが のこっている…"},
         [](const GameState& g) { return g.kira.any(); }, ItemId::Dango, 0, ItemId::KiwamiDango, 5, 10000},
        // ずかんはかせ (おなじ ひとが じゅんばんに おねがいする)
        {"ずかん はかせ 1", "ちびがみを 30しゅるい なかまに", MapId::Town, 14, 13, Dir::Left, Look::Tsukuyomi,
         {"わしは ちびがみ ずかんの はかせじゃ。", "ちびがみを 30しゅるい なかまに\nしたら、ほうびを やろう。"},
         {"まずは 30しゅるいじゃ。\nくさむらを くまなく さがすのじゃ。"},
         {"ほほう！ 30しゅるい とは みごと！", "これで もっと あつめて おくれ。"},
         {"つぎの もくひょうも あるぞ。\nまた はなしかけて おくれ。"},
         [](const GameState& g) { return g.caught.count() >= 30; }, ItemId::Dango, 0, ItemId::TokuDango, 10, 2000},
        {"ずかん はかせ 2", "ちびがみを 80しゅるい なかまに", MapId::Town, 14, 13, Dir::Left, Look::Tsukuyomi,
         {"つぎは 80しゅるいじゃ！", "じかんたいを かえると\nちがう ちびがみに あえるぞ。"},
         {"80しゅるい まで もう ひといき！\nあさと よるも さがして みたかな？"},
         {"なんと 80しゅるい！\nわしの ずかんが ぶあつく なった！", "とっておきの だんごじゃ。"},
         {"つぎの もくひょうも あるぞ。\nまた はなしかけて おくれ。"},
         [](const GameState& g) { return g.caught.count() >= 80; }, ItemId::Dango, 0, ItemId::KiwamiDango, 5, 5000},
        {"ずかん はかせ 3", "ちびがみを 140しゅるい なかまに", MapId::Town, 14, 13, Dir::Left, Look::Tsukuyomi,
         {"さいごの おねがいじゃ。\n140しゅるい… できるかの？"},
         {"140しゅるい… しんかも わすれずにな。"},
         {"おお… おおお…！\nわしの ゆめが かなった！", "きみこそ ちびがみ はかせじゃ！\nわしの すべてを うけとって おくれ。"},
         {"きみは わしの じまんの でしじゃ。\n…いや、もう ししょうかの？"},
         [](const GameState& g) { return g.caught.count() >= 140; }, ItemId::Dango, 0, ItemId::KiwamiDango, 20, 20000},
        {"なかよしの ひけつ", "なかよし ハート4の こを つれる", MapId::Hinomoto, 12, 13, Dir::Down, Look::Mom,
         {"うちの こ、ちっとも なついて\nくれないの。 ひけつは なに？", "とっても なかよしの ちびがみを\nつれてきて みせて ほしいわ。"},
         {"ハートが 4つ いじょうの こを\nみせて ほしいわ。"},
         {"まあ！ めと めで つうじあってる！", "いっしょに あるいて あそぶ…\nそれが ひけつ なのね！"},
         {"あれから まいにち さんぽ してるの。\nちょっと なついて くれたわ！"},
         [](const GameState& g) { return std::any_of(g.party.begin(), g.party.end(), [](const Chibi& c) { return hearts(c) >= 4; }); },
         ItemId::Dango, 0, ItemId::Mannouyaku, 3, 3000},
    };
    return q;
}

bool questDone(const GameState& g, int i) { return g.beaten.test(static_cast<size_t>(kQuestDoneBit + i)); }
int questDoneCount(const GameState& g) {
    int n = 0;
    for (int i = 0; i < static_cast<int>(quests().size()); ++i) n += questDone(g, i);
    return n;
}

Talk questTalk(GameState& g, int i) {
    // おなじ ひとの つぎの おねがいへ
    while (questDone(g, i) && i + 1 < static_cast<int>(quests().size()) && quests()[static_cast<size_t>(i + 1)].map == quests()[static_cast<size_t>(i)].map &&
           quests()[static_cast<size_t>(i + 1)].x == quests()[static_cast<size_t>(i)].x && quests()[static_cast<size_t>(i + 1)].y == quests()[static_cast<size_t>(i)].y)
        ++i;
    const QuestDef& q = quests()[static_cast<size_t>(i)];
    if (questDone(g, i)) return Talk(q.after, Action::None);
    const auto asked = static_cast<size_t>(kQuestAskedBit + i);
    Lines l;
    const bool first = !g.beaten.test(asked);
    if (first) l = q.ask;
    g.beaten.set(asked);
    const bool has = q.costN == 0 || g.item(q.cost) >= q.costN;
    if (!q.ok(g) || !has) return Talk(first ? l : q.again, Action::None);
    if (q.costN > 0) {
        if (first) return Talk(l, Action::None);  // いきなり とらない。つぎに はなしかけたとき わたす
        g.item(q.cost) -= q.costN;
        l.push_back("{N}は " + std::string(itemDef(q.cost).name) + "を\n" + std::to_string(q.costN) + "こ わたした。");
    }
    l.insert(l.end(), q.thanks.begin(), q.thanks.end());
    give(g, q.prize, q.prizeN, q.money);
    l.push_back(gotLine(q.prize, q.prizeN, q.money));
    g.beaten.set(static_cast<size_t>(kQuestDoneBit + i));
    return Talk(l, Action::Got);
}

// ---------------------------------------------------------------- つづら
const std::vector<TreasureDef>& treasures() {
    using I = ItemId;
    static const std::vector<TreasureDef> t = {
        {MapId::Town, 2, 18, I::Dango, 3, 0},          {MapId::Route1, 2, 18, I::Yakusou, 3, 0},
        {MapId::Route1, 17, 18, I::Dango, 0, 300},     {MapId::Forest, 19, 16, I::Dango, 5, 0},
        {MapId::Forest, 2, 19, I::Yakusou, 5, 0},      {MapId::Forest, 18, 7, I::Dango, 0, 500},
        {MapId::Kawase, 2, 15, I::Dokudamicha, 3, 0},  {MapId::Kawase, 23, 15, I::Kitsuke, 1, 0},
        {MapId::Inaho, 2, 16, I::Dango, 0, 600},       {MapId::Inaho, 19, 16, I::TokuDango, 2, 0},
        {MapId::Hinomoto, 25, 13, I::OoYakusou, 2, 0}, {MapId::Hinomoto, 2, 20, I::TokuDango, 3, 0},
        {MapId::FireMt, 19, 13, I::Kitsuke, 2, 0},     {MapId::FireMt, 2, 17, I::Dango, 0, 1000},
        {MapId::FireMt, 19, 22, I::OoYakusou, 3, 0},   {MapId::Pass, 19, 16, I::TokuDango, 3, 0},
        {MapId::Pass, 2, 18, I::ChikaraMochi, 2, 0},   {MapId::Narukami, 2, 20, I::Dango, 0, 1200},
        {MapId::Narukami, 15, 20, I::OoYakusou, 3, 0}, {MapId::Mine, 27, 21, I::ChikaraMochi, 3, 0},
        {MapId::Mine, 16, 20, I::Dango, 0, 1500},      {MapId::Mine, 27, 11, I::Kitsuke, 3, 0},
        {MapId::Tatara, 23, 9, I::TokuDango, 5, 0},    {MapId::Tatara, 2, 20, I::Dango, 0, 1800},
        {MapId::Kazahaya, 2, 13, I::OoYakusou, 4, 0},  {MapId::Kazahaya, 2, 2, I::KiwamiDango, 1, 0},
        {MapId::Kazahaya, 2, 22, I::Dango, 0, 2000},   {MapId::Tsumuji, 14, 22, I::TokuDango, 5, 0},
        {MapId::Tsumuji, 2, 22, I::Kitsuke, 3, 0},     {MapId::Shirayuki, 2, 17, I::OoYakusou, 5, 0},
        {MapId::Shirayuki, 2, 1, I::KiwamiDango, 2, 0},{MapId::Shirayuki, 21, 25, I::Dango, 0, 2500},
        {MapId::Yukimi, 23, 20, I::Mannouyaku, 1, 0},  {MapId::Yukimi, 20, 1, I::TokuDango, 6, 0},
        {MapId::Tsukimi, 13, 20, I::Dango, 0, 3000},   {MapId::Tsukimi, 2, 1, I::KiwamiDango, 2, 0},
        {MapId::Lake, 18, 4, I::Mannouyaku, 1, 0},     {MapId::Lake, 19, 12, I::ChikaraMochi, 5, 0},
        {MapId::Lake, 2, 2, I::KiwamiDango, 2, 0},     {MapId::Yomi, 17, 24, I::Mannouyaku, 2, 0},
        {MapId::Yomi, 4, 25, I::KiwamiDango, 3, 0},    {MapId::Yomi, 17, 14, I::Dango, 0, 4000},
        {MapId::Asahi, 23, 24, I::Mannouyaku, 2, 0},   {MapId::Asahi, 23, 15, I::KiwamiDango, 3, 0},
        {MapId::Iwayado, 19, 6, I::Mannouyaku, 3, 0},  {MapId::Takama, 23, 1, I::KiwamiDango, 5, 0},
        {MapId::Takama, 2, 1, I::Dango, 0, 10000},     {MapId::Trial, 3, 8, I::Dokudamicha, 5, 0},
    };
    return t;
}
int treasureCount(const GameState& g) {
    int n = 0;
    for (size_t i = 0; i < treasures().size(); ++i) n += g.beaten.test(static_cast<size_t>(kTreasureBit) + i);
    return n;
}
Talk openTreasure(GameState& g, int i) {
    const TreasureDef& t = treasures()[static_cast<size_t>(i)];
    const auto bit = static_cast<size_t>(kTreasureBit + i);
    if (g.beaten.test(bit)) return {"つづらは からっぽだ。"};
    if (t.count > 0 && g.item(t.item) + t.count > kItemMax)
        return {"つづらに " + std::string(itemDef(t.item).name) + "が はいっている。\nでも これいじょう もちきれない！"};
    g.beaten.set(bit);
    give(g, t.item, t.count, t.money);
    const std::string what = t.count > 0 ? std::string(itemDef(t.item).name) + "を " + std::to_string(t.count) + "こ" : std::to_string(t.money) + "もん";
    return Talk({"つづらを あけた！\n{N}は " + what + " みつけた！"}, Action::Got);
}

// ---------------------------------------------------------------- さいせん
namespace {
constexpr int kRematchers[] = {kTrainerMizuki, kTrainerHomura, kTrainerRaizou, kTrainerKanae, kTrainerSoramaru,
                               kTrainerShizuri, kTrainerYoi, kTrainerAsahi, kTrainerMinamo5, kTrainerMinamo5 + 1, kTrainerMinamo5 + 2};
S finalForm(S s) {
    while (speciesDef(s).evolvesTo != S::None) s = speciesDef(s).evolvesTo;
    return s;
}
bool isLegend(S s) { return s >= S::Kagutsuchi; }
// その タイプの さいごまで しんかした ちびがみ
std::vector<S> finals(Type t) {
    std::vector<S> v;
    for (int i = 0; i < static_cast<int>(S::Count); ++i) {
        const S s = static_cast<S>(i);
        if (!isLegend(s) && speciesDef(s).type == t && speciesDef(s).evolvesTo == S::None) v.push_back(s);
    }
    return v;
}
}  // namespace

bool canRematch(const GameState& g, int trainer) {
    return g.beat(kClearBit) && g.beat(trainer) && std::find(std::begin(kRematchers), std::end(kRematchers), trainer) != std::end(kRematchers);
}

std::vector<TrainerMon> rematchTeam(int trainer) {
    std::vector<TrainerMon> team;
    auto add = [&](S s) {
        for (const auto& m : team)
            if (m.species == s) return;
        if (team.size() < 6) team.push_back({s, 0});
    };
    const auto& old = trainerDef(trainer).team;
    const S ace = finalForm(old.back().species);
    for (const auto& m : old)
        if (finalForm(m.species) != ace) add(finalForm(m.species));
    for (S s : finals(speciesDef(ace).type)) {
        if (team.size() >= 5) break;
        if (s != ace) add(s);
    }
    add(ace);
    const int base = trainer >= kTrainerMinamo5 ? 74 : 69;
    for (size_t i = 0; i < team.size(); ++i) team[i].level = base + static_cast<int>(i) + (i + 1 == team.size() ? 2 : 0);
    return team;
}

// ---------------------------------------------------------------- ためしの とう
BattleSetup towerBattle(int floor, uint32_t seed) {
    auto rnd = [&seed](uint32_t n) {
        seed ^= seed << 13;
        seed ^= seed >> 17;
        seed ^= seed << 5;
        return seed % n;
    };
    if (seed == 0) seed = 1;
    static const struct { const char* name; Look look; } who[] = {
        {"とうの しゅぎょうしゃ", Look::Hiker}, {"とうの みこ", Look::Miko}, {"とうの ばんにん", Look::Guard},
        {"うでじまんの かじや", Look::Smith},   {"はなの たつじん", Look::Lass}, {"だんご めいじん", Look::Merchant},
        {"いわくだきの こうふ", Look::Miner},   {"ちびっこ チャンピオン", Look::Kid}};
    static const struct { const char* name; Look look; Type type; } lords[] = {
        {"とうの ぬし フブキ", Look::Yukionna, Type::Snow}, {"とうの ぬし アラシ", Look::Tengu, Type::Wind},
        {"とうの ぬし ツキカゲ", Look::Tsukuyomi, Type::Night}, {"とうの ぬし ヤミヨ", Look::Kanbu, Type::Spirit},
        {"とうの ぬし ヒノデ", Look::Miko, Type::Light}};
    BattleSetup b;
    b.trainer = true;
    b.tower = floor;
    b.boss = floor % 10 == 0;
    const int lv = std::min(kMaxLevel, 56 + floor * 3 / 2);
    int n = std::min(6, 2 + floor / 4);
    Type theme = static_cast<Type>(rnd(static_cast<uint32_t>(Type::Count)));
    if (b.boss) {
        const auto& L = lords[static_cast<size_t>(floor / 10 - 1) % std::size(lords)];
        b.trainerName = L.name;
        b.trainerLook = L.look;
        theme = L.type;
        n = std::max(n, 4);
        b.loseLine = "「…みごと！ さらに うえを めざすが よい」";
    } else {
        const auto& W = who[rnd(static_cast<uint32_t>(std::size(who)))];
        b.trainerName = W.name;
        b.trainerLook = W.look;
        b.loseLine = "「まいった！ つよいなあ！」";
    }
    std::vector<S> used;
    auto addMon = [&](S s, int level) {
        if (std::find(used.begin(), used.end(), s) != used.end()) return;
        used.push_back(s);
        b.enemies.push_back(makeChibi(s, std::min(kMaxLevel, level)));
    };
    for (int guard = 0; static_cast<int>(b.enemies.size()) < n - (b.boss ? 1 : 0) && guard < 200; ++guard) {
        // はんぶんは とくいな タイプ、のこりは いろいろ
        const Type t = b.enemies.size() % 2 == 0 && guard < 60 ? theme : static_cast<Type>(rnd(static_cast<uint32_t>(Type::Count)));
        const auto f = finals(t);
        if (!f.empty()) addMon(f[rnd(static_cast<uint32_t>(f.size()))], lv + static_cast<int>(rnd(2)));
    }
    if (b.boss) {  // ぬしの きりふだは でんせつ
        for (int i = static_cast<int>(S::Kagutsuchi); i < static_cast<int>(S::Count); ++i)
            if (speciesDef(static_cast<S>(i)).type == theme) {
                addMon(static_cast<S>(i), lv + 2);
                break;
            }
    }
    b.reward = std::min(9999, 400 + floor * 120);
    return b;
}

TowerPrize towerPrize(int floor) {
    switch ((floor / kTowerRest - 1) % 6) {
        case 0: return {ItemId::OoYakusou, 5};
        case 1: return {ItemId::KiwamiDango, 3};
        case 2: return {ItemId::ChikaraMochi, 5};
        case 3: return {ItemId::Mannouyaku, 3};
        case 4: return {ItemId::Kitsuke, 10};
        default: return {ItemId::KiwamiDango, 10};
    }
}

// ---------------------------------------------------------------- マップに たす
namespace {
template <int I>
Talk questNpc(GameState& g) { return questTalk(g, I); }
template <int I>
Talk treasureProp(GameState& g) { return openTreasure(g, I); }

template <size_t... I>
constexpr std::array<TalkFn, sizeof...(I)> questFns(std::index_sequence<I...>) { return {questNpc<static_cast<int>(I)>...}; }
template <size_t... I>
constexpr std::array<TalkFn, sizeof...(I)> treasureFns(std::index_sequence<I...>) { return {treasureProp<static_cast<int>(I)>...}; }

Talk talkTowerGuide(GameState& g) {
    const std::string best = g.towerBest > 0 ? "いままでの きろくは " + std::to_string(g.towerBest) + "かい です。" : "まだ だれも のぼって いません。";
    if (!g.beat(kClearBit))
        return {"ようこそ『ためしの とう』へ。", "…この とうが ひらくのは、くにに\nあさひが もどった あと です。", "せかいを すくったら また おいで ください。"};
    if (!g.partyAlive()) return {"ちびがみたちが つかれて います。\nやすませて から おいで ください。"};
    return Talk({"ようこそ『ためしの とう』へ。\n" + best,
                 std::to_string(kTowerRest) + "かい かつごとに ひとやすみ。\nまけるか やめると 1かいから です。",
                 "とうに いどみますか？"},
                Action::Tower, true);
}
Talk talkTowerFan(GameState& g) {
    if (!g.beat(kClearBit)) return {"うえから すごい おとが するの。\nだれか しゅぎょう してるのかな？"};
    return {"10かいごとに『とうの ぬし』が\nまって いるんだって。", "ぬしは でんせつの ちびがみを\nつかうって うわさよ！"};
}
Talk readTowerSign(GameState&) { return {"ためしの とう", "ー ちからの かぎり のぼるべし ー"}; }
}  // namespace

void addExtras(std::vector<MapDef>& maps) {
    static constexpr auto qf = questFns(std::make_index_sequence<20>{});
    static constexpr auto tf = treasureFns(std::make_index_sequence<58>{});
    const auto& q = quests();
    for (size_t i = 0; i < q.size(); ++i) {
        // おなじ ひとの つづきは さいしょの 1にんだけ おく
        if (i > 0 && q[i].map == q[i - 1].map && q[i].x == q[i - 1].x && q[i].y == q[i - 1].y) continue;
        maps[static_cast<size_t>(q[i].map)].npcs.push_back({q[i].x, q[i].y, q[i].dir, q[i].look, false, qf[i]});
    }
    const auto& t = treasures();
    for (size_t i = 0; i < t.size(); ++i)
        maps[static_cast<size_t>(t[i].map)].props.push_back({t[i].x, t[i].y, PropKind::Treasure, tf[i], static_cast<int>(i)});

    // ひがわりの おまもりや
    maps[static_cast<size_t>(MapId::Kawase)].npcs.push_back({11, 11, Dir::Down, Look::Merchant, false, talkCharmShop});
    maps[static_cast<size_t>(MapId::Asahi)].npcs.push_back({14, 10, Dir::Down, Look::Merchant, false, talkCharmShop});

    // あさひの みやの とう (まえは かぎの かかった いえ)
    for (auto& b : maps[static_cast<size_t>(MapId::Asahi)].buildings)
        if (b.to == MapId::Count) b = {16, 1, 5, 6, BuildingStyle::Tower, 2, MapId::Tower, 4, 6};
    maps[static_cast<size_t>(MapId::Asahi)].props.push_back({20, 7, PropKind::Sign, readTowerSign});

    MapDef m;
    m.name = "ためしの とう";
    m.indoor = true;
    m.border = 'x';
    m.rows = {
        "wwwWwWwww",
        "pfffffffp",
        "fffffffff",
        "ftttttttf",
        "ftttttttf",
        "ftttttttf",
        "fffffffff",
        "ffffmffff",
    };
    m.npcs = {{4, 2, Dir::Down, Look::Miko, false, talkTowerGuide}, {7, 5, Dir::Left, Look::Lass, false, talkTowerFan}};
    m.props = {{1, 1, PropKind::Hokora, [](GameState&) { return Talk({"ちびがみの おやしろ", "ちびがみを あずけたり\nつれだしたり できる。"}, Action::Box); }}};
    m.exits = {{4, 7, MapId::Asahi, 18, 7}};
    maps.push_back(m);
}

}  // namespace uri::rpg
