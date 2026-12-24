// むすびの まき: ひとと ねがい、みやこの まち、いとむすびの しくみ
#include "musubi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>

#include "../../core/console.h"
#include "shade.h"
#include "ui.h"

namespace uri::rpg {

int tiedCount(const GameState& g) { return std::popcount((g.musubi >> 16) & 0xFFu); }

const PairDef& pairDef(int i) {
    static const std::vector<PairDef> v = {
        {kTrainerMizuki, "ミズキ", "みずの やしろ", "おこめが とれすぎた。めずらしい\nりょうりに してほしい。",
         "ペリオ", Look::Perio, "おなかに たまる しろい つぶの\nたべものは ない ものか。",
         {"ミズキ「ことしの いねは だいほうさく！\nくらが あふれそうだ。」"}, {"ペリオ「オリーブに ぶどうに チーズ。\nぜんぶ かるい ものばかり。」"},
         {"ペリオ「これが おこめ！？\nオリーブと いためて みよう！」", "ミズキ「…うまい！ いねも\nこんな あじに なれるのか。」"},
         "ペリオ「オリーブおにぎり、\nやみつきに なるよ！」", "ミズキ「しんまいを とどけに きた。\nここの みずも すんで いるな。」"},
        {kTrainerHomura, "ホムラ", "ひの やしろ", "とほうも なく おおきな\nしごとが してみたい。",
         "ダイス", Look::Dais, "こわれた ともだちを なおせる\nひとを さがして いる。",
         {"ホムラ「くわも なべも つくりあきた。\nうでが うずうず するぜ！」"}, {"ダイス「きょじんの タロは やさしい\nやつ だった。でも うでが…」"},
         {"ホムラ「でけえ！ さいこうの\nしごとじゃ ねえか！」", "かーん！ かーん！\nタロの めに ひが ともった。"},
         "ダイス「タロが また てを\nふって くれたんだ！」", "ホムラ「つぎは タロに\nはねを つけて やろうかな！」"},
        {kTrainerRaizou, "ライゾウ", "いかずちの やしろ", "おれの たいこで だれかに\nおどって ほしい！",
         "メリア", Look::Meria, "しずかな きょくばかり。もっと\nはねる おとが ほしいの。",
         {"ライゾウ「どんどこ たたいても\nみんな みみを ふさぐんだ。」"}, {"メリア「わたしは おどりこ。\nでも あしが ねむって しまいそう。」"},
         {"ライゾウ「いくぜ！ どんどこどん！」", "メリア「これよ、これ！\nあしが かってに おどりだす！」"},
         "メリア「どんどこ どん！\nもう とまらないわ！」", "ライゾウ「みみを ふさがない\nおきゃくさんは はじめてだ！」"},
        {kTrainerKanae, "カナエ", "かねの やしろ", "みがいた ものを のぞきこんで\nくれる ひとが いない。",
         "リサ", Look::Risa, "みずに うつすと ゆれて しまう。\nじぶんの かおが みたい。",
         {"カナエ「ぴかぴかの かがみを\n100まいも つくって しまった。」"}, {"リサ「わたしは かみかざりやさん。\nにあって いるか しりたいの。」"},
         {"リサ「わあ！ わたし こんな\nかおで わらうのね！」", "カナエ「…かがみは ひとを うつして\nはじめて かがみに なるのだな。」"},
         "リサ「かがみの おかげで\nかみかざりが だいにんき！」", "カナエ「100まい ぜんぶ\nもらわれて いった。」"},
        {kTrainerSoramaru, "ソラマル", "かぜの やしろ", "おれと ならんで はしれる\nあいてが いない。",
         "ヒポ", Look::Hippo, "はやすぎて だれも となりを\nとんで くれない こが いる。",
         {"ソラマル「てんぐの かけくらべ、\nきょうも ひとりで いっとうしょう。」"}, {"ヒポ「うちの てんまは さびしがり。\nひとりで くもを けって いるよ。」"},
         {"ソラマル「おい、うま！\nあの くもまで きょうそうだ！」", "ふたつの かぜは どうじに\nゴールへ とびこんだ！"},
         "ヒポ「てんまが まいあさ\nあの てんぐを まって いるよ。」", "ソラマル「50しょう 50ぱい！\nこんなに たのしい まけは ない！」"},
        {kTrainerShizuri, "シズリ", "ゆきの やしろ", "わたしが いくと みんな さむがる。\nよろこばれる ばしょは ない？",
         "アグロ", Look::Agro, "おひさまが もどって あつい！\nくだものが しなびて しまう。",
         {"シズリ「あたたかい くにを\nいちど みて みたいの。」"}, {"アグロ「まっさおな そら！\nうれしい。うれしい けれど…」"},
         {"シズリが いきを ふきかけると\nぶどうが きらきら こおった。", "アグロ「つめたくて あまい！\nずっと いて おくれ！」"},
         "アグロ「こおりぶどう、\nいちばんの うりものだよ！」", "シズリ「すずしいねって いわれたの。\nさむいね、じゃ なくて。」"},
        {kTrainerYoi, "ヨイ", "よるの やしろ", "ながい よるに そらを みながら\nはなす ひとが ほしい。",
         "アストラ", Look::Astra, "あの ひかりの つぶ ぜんぶに\nなまえを つけて いる。",
         {"ヨイ「みんな はやく ねて しまう。\nつきと わたしだけが おきている。」"}, {"アストラ「ひるは ねむいんだ…\nよふかしの なかまも いないし。」"},
         {"ヨイ「あの ほしは うさぎの めと\nよばれて いるのです。」", "アストラ「ぼくの くにでは たてごと！\nもっと きかせて！」"},
         "アストラ「うさぎの め、\nちずに かきたしたよ。」", "ヨイ「こんやも あさまで\nはなして しまいそうです。」"},
        {kTrainerAsahi, "アサヒ", "ひかりの やしろ", "あさひへの うたに おとを\nそえて くれる ひとは いない？",
         "リラ", Look::Lyra, "ことばの ない きょくが ひとつ。\nうたう ひとを まって いるの。",
         {"アサヒ「まいあさ ひとりで\nうたって います。」"}, {"リラ「たてごとは うたえないの。\nゆびしか もって いないから。」"},
         {"リラが そっと つまびくと\nアサヒが うたいだした。", "はじめて あわせた はずなのに\nずっと むかしから しって いた。"},
         "リラ「あの きょくに やっと\nことばが ついたの。」", "アサヒ「うたは ひとりより\nふたりが あたたかいですね。」"},
    };
    return v[static_cast<size_t>(i)];
}

Look leaderLook(int trainer) {
    for (int m = 0; m < static_cast<int>(MapId::Count); ++m)
        for (const auto& n : mapDef(static_cast<MapId>(m)).npcs)
            if (n.trainer == trainer) return n.look;
    return Look::Miko;
}

namespace {
Talk wishTalk(Lines l, const char* name, const char* wish) {
    l.push_back(wish);
    l.push_back(std::string(name) + "の ねがいを\nえんむすびちょうに かいた！");
    return Talk(l, Action::Got);
}
template <int I>
Talk talkCity(GameState& g) {
    const PairDef& p = pairDef(I);
    if (tied(g, I)) return {p.afterB};
    if (!musubiOn(g)) return {std::string(p.nameB) + "「おひさまって\nあったかいねえ。」"};
    if (heardB(g, I)) return {p.wishB};
    g.musubi |= 1u << (8 + I);
    return wishTalk(p.talkB, p.nameB, p.wishB);
}
template <int I>
Talk talkVisit(GameState&) { return {pairDef(I).visitA}; }
template <int I>
bool showTied(const GameState& g) { return tied(g, I); }
template <int N>
bool showCount(const GameState& g) { return tiedCount(g) >= N; }

Talk talkCitizen(GameState& g) {
    if (musubiDone(g)) return {"「もんの むこうの むらへ\nいって きたよ。たのしかった！」"};
    return {"「かげが あるって いいね。\nひるねの めじるしに なる。」", "「ゆうがたには ともだちの かげと\nせいくらべ するんだ。」"};
}
Talk talkCitizen2(GameState&) { return {"「ここは『オリュンの みやこ』。\nくもの うえの まちだよ。」", "「ゼノスさまは さいきん\nよく おでかけに なる。」"}; }
Talk readTaro(GameState& g) {
    if (tied(g, 1)) return {"せいどうの きょじん タロ。\nゆっくりと てを ふって いる。"};
    return {"せいどうの きょじん タロ。\nひざを ついた まま うごかない。"};
}
Talk readFountain(GameState&) { return {"ふんすいの みずに\nあおい そらが うつって いる。"}; }
Talk readCityGate(GameState&) { return Talk({"むらへ もどる いしの もん。", "ねっこむらへ もどりますか？"}, Action::OlyunBack, true); }
Talk readLantern(GameState&) { return {"おまつりの ちょうちんが\nゆらゆら ゆれて いる。"}; }
Talk readRiceStall(GameState&) { return {"『オリーブおにぎり』の やたい。\nいい においが する！"}; }
Talk readIceStall(GameState&) { return {"『こおりぶどう』の やたい。\nひんやり つめたい！"}; }
}  // namespace

Talk musubiLeaderTalk(GameState& g, int trainer) {
    if (!musubiOn(g)) return {};
    for (int i = 0; i < kPairs; ++i) {
        const PairDef& p = pairDef(i);
        if (p.trainer != trainer || heardA(g, i)) continue;
        g.musubi |= 1u << i;
        return wishTalk(p.talkA, p.nameA, p.wishA);
    }
    return {};
}

Talk talkYura(GameState& g) {
    if (musubiDone(g)) return Talk({"ユラ「もんは もう ずっと ひらいてる。\nまいにち おまつりみたい！」", "ユラ「いとむすびで あそぶ？」"}, Action::ThreadPlay, true);
    if (!musubiOn(g)) {
        g.musubi |= 1u << kMusubiIntro;
        return Talk({"ユラ「{N}、たいへん！\nもんが すこしずつ とじてるの。」", "ユラ「かげが みんな かえったから\nもう ひらく りゆうが ないんだって。」",
                     "ユラ「でもね、ふたつの くにの ひとが\nえんの いとで むすばれたら…」", "ユラ「いとを あんで つなに して\nもんを ささえられるの！」",
                     "ユラ「むらの ほうは やしろの ひと\n8にんに ねがいを きいて みて。」", "ユラ「みやこの 8にんは もんから\n『みやこを あるく』で あえるよ。」",
                     "ユラ「にあう ふたりが わかったら\nわたしに おしえてね！」", "『えんむすびちょう』を もらった！"}, Action::Got);
    }
    const int n = tiedCount(g);
    if (n == kPairs)
        return Talk({"ユラ「8ほんの いとが そろった！\nつなを あんで おまつりに しよう！」", "おまつりを はじめますか？"}, Action::Matsuri, true);
    int a = 0, b = 0;
    for (int i = 0; i < kPairs; ++i) { a += heardA(g, i); b += heardB(g, i); }
    return Talk({"ユラ「ねがいは むらが " + std::to_string(a) + "にん、\nみやこが " + std::to_string(b) + "にん きけたね。」", "えんむすびちょうを ひらきますか？"}, Action::Musubi, true);
}

void addMusubi(std::vector<MapDef>& maps) {
    MapDef m;
    m.name = "オリュンの みやこ";
    m.indoor = false;
    m.border = 'C';
    m.rows = {
        "CCCCCCCCCCCCCCCCCCCCCCCCCC", "CCCCCCCCCCCCCCCCCCCCCCCCCC", "CC1111111111111111111111CC", "CC1000000000000000000001CC", "CC1000000000000000000001CC",
        "CC1000000000000000000001CC", "CC1030000000000000030001CC", "CC1000000000000000000001CC", "CC1000000004444000000001CC", "CC1000000004444000000001CC",
        "CC1030000444444440000301CC", "CC1004444442222444444001CC", "CC1004444442222444444001CC", "CC1000000444444440000001CC", "CC1000000004444000000001CC",
        "CC1000000004444000000001CC", "CC1000000004444000000001CC", "CC1000000304444030000001CC", "CC1000000004444000000001CC", "CC1000000004444000000001CC",
        "CC1000000000000000000001CC", "CC1111111111111111111111CC", "CCCCCCCCCCCCCCCCCCCCCCCCCC", "CCCCCCCCCCCCCCCCCCCCCCCCCC"};
    m.buildings = {
        {9, 3, 8, 5, BuildingStyle::Palace, 4, MapId::Count, 0, 0},
        {3, 3, 5, 4, BuildingStyle::Dome, 2, MapId::Count, 0, 0},
        {3, 13, 5, 4, BuildingStyle::Dome, 2, MapId::Count, 0, 0},
        {18, 13, 5, 4, BuildingStyle::Dome, 2, MapId::Count, 0, 0},
        {19, 3, 4, 4, BuildingStyle::Taro, 1, MapId::Count, 0, 0},
    };
    static constexpr struct { int x, y; Dir d; } at[] = {{6, 9, Dir::Down}, {20, 8, Dir::Down}, {9, 13, Dir::Down}, {5, 18, Dir::Down}, {20, 20, Dir::Up}, {19, 18, Dir::Down}, {4, 12, Dir::Down}, {16, 13, Dir::Down}};
    static constexpr TalkFn city[] = {talkCity<0>, talkCity<1>, talkCity<2>, talkCity<3>, talkCity<4>, talkCity<5>, talkCity<6>, talkCity<7>};
    static constexpr TalkFn visit[] = {talkVisit<0>, talkVisit<1>, talkVisit<2>, talkVisit<3>, talkVisit<4>, talkVisit<5>, talkVisit<6>, talkVisit<7>};
    static constexpr ShowFn shown[] = {showTied<0>, showTied<1>, showTied<2>, showTied<3>, showTied<4>, showTied<5>, showTied<6>, showTied<7>};
    auto look = [&](int trainer) {
        for (const auto& mm : maps)
            for (const auto& n : mm.npcs)
                if (n.trainer == trainer) return n.look;
        return Look::Miko;
    };
    for (int i = 0; i < kPairs; ++i) {
        m.npcs.push_back({at[i].x, at[i].y, at[i].d, pairDef(i).lookB, false, city[i]});
        m.npcs.push_back({at[i].x + 1, at[i].y, at[i].d, look(pairDef(i).trainer), false, visit[i], shown[i]});
    }
    m.npcs.push_back({9, 16, Dir::Down, Look::Agro, true, talkCitizen});
    m.npcs.push_back({17, 9, Dir::Left, Look::Meria, true, talkCitizen2});
    m.props = {{12, 18, PropKind::Gate, readCityGate}, {19, 6, PropKind::Hidden, readTaro}, {20, 6, PropKind::Hidden, readTaro}, {21, 6, PropKind::Hidden, readTaro}, {22, 6, PropKind::Hidden, readTaro},
               {11, 12, PropKind::Hidden, readFountain}, {12, 12, PropKind::Hidden, readFountain}, {13, 12, PropKind::Hidden, readFountain}, {14, 12, PropKind::Hidden, readFountain}};
    maps.push_back(m);

    // ねっこむらの おまつりの かざり (むすぶ たびに ふえる)
    MapDef& t = maps[static_cast<size_t>(MapId::Town)];
    static constexpr struct { int x, y; ShowFn f; } lamps[] = {{11, 16, showCount<1>}, {14, 16, showCount<1>}, {11, 12, showCount<2>}, {14, 12, showCount<2>}, {14, 6, showCount<3>}, {11, 7, showCount<3>},
                                                              {14, 9, showCount<4>}, {11, 9, showCount<4>}, {11, 21, showCount<6>}, {18, 20, showCount<6>}, {21, 20, showCount<7>}, {14, 23, showCount<8>}, {19, 23, showCount<8>}};
    for (const auto& l : lamps) t.props.push_back({l.x, l.y, PropKind::Lantern, readLantern, -1, l.f});
    t.props.push_back({15, 8, PropKind::Stall, readRiceStall, -1, showTied<0>});
    t.props.push_back({16, 8, PropKind::Hidden, readRiceStall, -1, showTied<0>});
    t.props.push_back({20, 8, PropKind::Stall, readIceStall, -1, showTied<5>});
    t.props.push_back({21, 8, PropKind::Hidden, readIceStall, -1, showTied<5>});
}

// ---------------------------------------------------------------- いとむすび
const std::vector<ThreadDef>& threadDefs() {
    static const std::vector<ThreadDef> v = {
    {5, "ddddAdAaDadBaaaDbbBCCcccc"},
    {5, "DbbbbdbCcbdbBcbddDCbAaaAB"},
    {5, "CDBbbcdCcbcdDcBccccAAaaaa"},
    {6, "BbbbbbCcDdAbEcCdabedddabeDEBAbeeebbb"},
    {6, "bbBAaabcccCabcddDabcdAaabCdEeebBddDE"},
    {6, "cccCEecaADdecaBCdecAbcdecBbcDeccccEe"},
    {7, "ffffFddfDdddddfEaaaaDfeaABaCfeaabacFeCBbAcEeccccc"},
    {7, "FccccccfcddddcfCDEedcfffFedcaaaaeDCaABAeEBaabbbbb"},
    {8, "gggggggggDEeeEgggddddFgGgaaadffFgABaDCccGbbaaaacHBCcccAchhhhHccc"},
    {6, "dDbbbbdEBCcbdeeecbdCcEcBdDcccAAaaaaa"},
    {6, "ddDCEedcccAedcAaaedcBbbEdccCBDdddddd"},
    {6, "aaaaaaaeEDdAaebBddaebCcdaEbbcdaaABCD"},
    {6, "ABbbeEaCcbeDaDcbedadCBedaddEedaAdddd"},
    {6, "ABbbbBaEDccCaedCEAaedDeaaeeeeaaaaaaa"},
    {6, "BbbbbbCccCDbdddddbdbbbbbDBAaaAEeeeeE"},
    {7, "ddddDEedDCbBeecccbAeeCBbbaaeffffFaefAaaaaeffFEeee"},
    {7, "ddddDccdEeeEccdFccccCDfcAaaBCfcccabcffFcAbcccccBb"},
    {7, "bbbbbbbbccccABbcEDcaaBCedcCaEeeddDaFffffFaAaaaaaa"},
    {7, "EeaaaaADeABbbbdEfffBbdFfGfCcdffgFGcdDCgggcddccccc"},
    {7, "fffeeeefFfEcCegGfFcDegaAccdEgaBccdDgAbbcccggGbbBC"},
    {7, "ffGggcCFffFGcBEcccccbecdDAabecdEBabeCDebAbeeeebbb"},
    {7, "aaaaaDdabbBaCdabGCAcdaBgcccdaAgfffDgggfEFEgGFfeee"},
    {7, "BbbbbbGAcccCbgacDdBbgacCdFfgaaAdEfGddddefFdDEeeff"},
    {7, "eeeeeffedddeFFEDCDeEGaAcceegabbcCBgaBbbbbgaAGgggg"},
    {7, "EeffFABDefGEabdeFgeabdeGgeabdeeeeaBdAaaaaCdDCcccc"},
    {7, "eeeeeeeeDdAGgeeEdaFgeCDdafgEccaafgFBCABfGfbbbbfff"},
    {8, "ggggggiigfffFGIigfeeEHiigfedDhiAGFedChiaCcEDchIaBcccchHAbbbbbbbB"},
    };
    return v;
}

ThreadBoard::ThreadBoard(int no) {
    const ThreadDef& d = threadDefs()[static_cast<size_t>(no)];
    n_ = d.n;
    int colors = 0;
    for (int c = 0; c < n_ * n_; ++c) {
        const char ch = d.map[c];
        const bool up = ch < 'a';
        const int k = ch - (up ? 'A' : 'a');
        answer_.push_back(k);
        bead_.push_back(up ? k : -1);
        colors = std::max(colors, k + 1);
    }
    path_.resize(static_cast<size_t>(colors));
}
int ThreadBoard::colorAt(int c) const {
    for (size_t k = 0; k < path_.size(); ++k)
        if (std::find(path_[k].begin(), path_[k].end(), c) != path_[k].end()) return static_cast<int>(k);
    return -1;
}
bool ThreadBoard::joined(int k) const {
    const auto& p = path_[static_cast<size_t>(k)];
    return p.size() > 1 && bead(p.front()) == k && bead(p.back()) == k;
}
int ThreadBoard::filled() const {
    int n = 0;
    for (const auto& p : path_) n += static_cast<int>(p.size());
    return n;
}
bool ThreadBoard::solved() const {
    for (int k = 0; k < colors(); ++k)
        if (!joined(k)) return false;
    return filled() == n_ * n_;
}
void ThreadBoard::cut(int k, int c, bool keep) {
    auto& p = path_[static_cast<size_t>(k)];
    const auto it = std::find(p.begin(), p.end(), c);
    if (it != p.end()) p.erase(it + (keep ? 1 : 0), p.end());
    if (p.size() == 1 && !keep) p.clear();
}
bool ThreadBoard::move(int dx, int dy) {
    const int nx = x + dx, ny = y + dy;
    if (nx < 0 || ny < 0 || nx >= n_ || ny >= n_) return false;
    const int c = ny * n_ + nx;
    if (hold_ >= 0) {
        auto& p = path_[static_cast<size_t>(hold_)];
        if (std::find(p.begin(), p.end(), c) != p.end()) {
            cut(hold_, c, true);  // もどる・わに なったら ほどく
        } else {
            if (bead(c) >= 0 && bead(c) != hold_) return false;  // ほかの たま
            const int other = colorAt(c);
            if (other >= 0) cut(other, c, false);
            p.push_back(c);
        }
    }
    x = nx;
    y = ny;
    if (hold_ >= 0 && joined(hold_)) hold_ = -1;
    return true;
}
void ThreadBoard::grab() {
    if (hold_ >= 0) {
        if (path_[static_cast<size_t>(hold_)].size() < 2) path_[static_cast<size_t>(hold_)].clear();
        hold_ = -1;
        return;
    }
    const int b = bead(cell()), k = b >= 0 ? b : colorAt(cell());
    if (k < 0) return;
    if (b >= 0) path_[static_cast<size_t>(k)] = {cell()};
    else cut(k, cell(), true);
    hold_ = k;
}
void ThreadBoard::erase() {
    const int k = hold_ >= 0 ? hold_ : colorAt(cell());
    hold_ = -1;
    if (k >= 0) path_[static_cast<size_t>(k)].clear();
}
void ThreadBoard::clear() {
    hold_ = -1;
    for (auto& p : path_) p.clear();
}
bool ThreadBoard::help() {
    hold_ = -1;
    for (int k = 0; k < colors(); ++k) {
        const auto& p = path_[static_cast<size_t>(k)];
        const int need = static_cast<int>(std::count(answer_.begin(), answer_.end(), k));
        if (joined(k) && static_cast<int>(p.size()) == need && std::all_of(p.begin(), p.end(), [&](int c) { return answer_[static_cast<size_t>(c)] == k; })) continue;
        // こたえの マスを はしから はしまで たどる (となりどうしが ふれて いても まよわないように さがす)
        std::vector<int> best;
        int from = 0;
        while (bead(from) != k) ++from;
        std::vector<int> cur = {from};
        auto dfs = [&](auto&& self) -> bool {
            const int c = cur.back();
            if (static_cast<int>(cur.size()) == need) return bead(c) == k && c != from;
            if (bead(c) == k && c != from) return false;
            for (int d : {1, -1, n_, -n_}) {
                const int e = c + d;
                if (e < 0 || e >= n_ * n_ || (std::abs(d) == 1 && e / n_ != c / n_) || answer_[static_cast<size_t>(e)] != k) continue;
                if (std::find(cur.begin(), cur.end(), e) != cur.end()) continue;
                cur.push_back(e);
                if (self(self)) return true;
                cur.pop_back();
            }
            return false;
        };
        if (!dfs(dfs)) return false;
        for (int c : cur)
            if (const int o = colorAt(c); o >= 0 && o != k) path_[static_cast<size_t>(o)].clear();
        path_[static_cast<size_t>(k)] = cur;
        return true;
    }
    return false;
}

namespace {
const Color kThread[] = {hex(0xE84850), hex(0x3878E0), hex(0xF0B020), hex(0x38A860), hex(0xA050D0), hex(0xF07828), hex(0x28B0C0), hex(0xE868B0), hex(0x806040)};
const Color kThreadL[] = {hex(0xF8A0A0), hex(0x98C0F8), hex(0xF8E088), hex(0x98E0A8), hex(0xD8A8F0), hex(0xF8C090), hex(0xA0E8F0), hex(0xF8B8D8), hex(0xC8A880)};
}

void drawThreads(Screen& s, const ThreadBoard& b, int x, int y, int size, uint32_t t) {
    const int n = b.n(), w = n * size;
    s.roundRect(x - 5, y - 5, w + 10, w + 10, hex(0xF8F0DC), hex(0x8A5A38));
    for (int c = 0; c < n * n; ++c) {
        const int px = x + c % n * size, py = y + c / n * size, k = b.colorAt(c);
        s.fillRect(px + 1, py + 1, size - 2, size - 2, k >= 0 ? kThreadL[k] : hex(0xE8DCC0));
    }
    const int half = size / 2, th = std::max(5, size / 4);
    for (int k = 0; k < b.colors(); ++k) {
        const auto& p = b.path(k);
        for (size_t i = 1; i < p.size(); ++i) {
            const int ax = x + p[i - 1] % n * size + half, ay = y + p[i - 1] / n * size + half, bx = x + p[i] % n * size + half, by = y + p[i] / n * size + half;
            s.fillRect(std::min(ax, bx) - th / 2, std::min(ay, by) - th / 2, std::abs(ax - bx) + th, std::abs(ay - by) + th, kThread[k]);
            for (int j = 0; j < size; j += 5) s.fillRect(ax + (bx - ax) * j / size - 1, ay + (by - ay) * j / size - 1, 2, 2, kThreadL[k]);  // よった いと
        }
    }
    for (int c = 0; c < n * n; ++c) {
        const int k = b.bead(c);
        if (k < 0) continue;
        const int px = x + c % n * size + half, py = y + c / n * size + half, r = size * 3 / 8;
        for (int d = -r; d <= r; ++d) {
            const int hw = static_cast<int>(std::sqrt(static_cast<double>(r * r - d * d)));
            s.hline(px - hw, py + d, hw * 2 + 1, d < -r / 2 ? kThreadL[k] : kThread[k]);
        }
        // いろが みわけにくい ひとの ために もようも つける
        const char* const mark[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
        s.text(px - Screen::textWidth(mark[k]) / 2, py - 4, mark[k], kWhite, hex(0x302838));
    }
    const int cx = x + b.x * size, cy = y + b.y * size, g = static_cast<int>(t / 12) % 2;
    const Color cc = b.holding() >= 0 ? kThread[b.holding()] : hex(0x302838);
    for (int e = 0; e < 2; ++e) s.rect(cx - g + e, cy - g + e, size + g * 2 - e * 2, size + g * 2 - e * 2, e ? kWhite : cc);
    if (b.holding() >= 0) s.rect(cx - g + 2, cy - g + 2, size + g * 2 - 4, size + g * 2 - 4, cc);
}

bool threadInput(Console& c, ThreadBoard& b) {
    Input& in = c.input();
    static const Sfx pull = {{0, {0, 880.f, 0, 0.04f, 0.2f, Wave::Triangle}}};
    static const Sfx tie = {{0, {0, 784.f, 0, 0.07f, 0.3f, Wave::Triangle}}, {4, {0, 1175.f, 0, 0.14f, 0.3f, Wave::Triangle}}};
    const int held = b.holding();
    int dx = 0, dy = 0;
    if (in.repeat(kLeft)) dx = -1;
    else if (in.repeat(kRight)) dx = 1;
    else if (in.repeat(kUp)) dy = -1;
    else if (in.repeat(kDown)) dy = 1;
    if (dx || dy) {
        if (!b.move(dx, dy)) c.audio().play(sfx::bump());
        else if (held < 0) c.audio().play(uri::sfx::cursor());
        else if (b.holding() < 0) { c.audio().play(tie); return true; }
        else c.audio().play(pull);
    } else if (in.pressed(kA)) {
        b.grab();
        c.audio().play(b.holding() >= 0 ? uri::sfx::confirm() : uri::sfx::cursor());
    } else if (in.pressed(kB)) {
        b.erase();
        c.audio().play(uri::sfx::cancel());
    }
    return false;
}

}  // namespace uri::rpg
