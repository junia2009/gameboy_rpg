#include "bond.h"

#include <algorithm>

#include "gfx.h"

namespace uri::rpg {

int hearts(const Chibi& c) {
    int n = 0;
    for (int need : kHeartNeed) n += c.bond >= need;
    return n;
}
bool gainBond(Chibi& c, int n) {
    const int before = hearts(c);
    if (c.charm == CharmId::Himo) n *= 2;
    c.bond = std::min(kBondMax, c.bond + n);
    return hearts(c) > before;
}

void drawHeart(Screen& s, int x, int y, bool full) {
    static const char* const art[] = {".##.##.", "#oo#oo#", "#owooo#", "#ooooo#", ".#ooo#.", "..#o#..", "...#..."};
    for (int j = 0; j < 7; ++j)
        for (int i = 0; i < 7; ++i) {
            const char c = art[j][i];
            if (c == '.') continue;
            s.pset(x + i, y + j, c == '#' ? (full ? hex(0xA02840) : hex(0xB0A098)) : !full ? hex(0xF0E8DC) : c == 'w' ? hex(0xFFE0E0) : hex(0xF05878));
        }
}
void drawHearts(Screen& s, int x, int y, int n) {
    for (int i = 0; i < kHeartMax; ++i) drawHeart(s, x + i * 9, y, i < n);
}

namespace {
// せいかくごとの しぐさ (「○○は 」の つづき)
const char* const kNatureLines[kNatureCount][3] = {
    {"じぶんの しっぽを\nのんびり ながめている。", "そらの くもを\nじっと みている。", "おおきな あくびを した。"},          // まいぺーす
    {"つよそうな あいてを\nさがしている！", "まけた ときの ことを\nおもいだして もえている！", "うでたてふせを はじめた！"},  // まけずぎらい
    {"どんと かまえている。\nたのもしい！", "おもそうな いしを\nもちあげて みせた！", "わっはっはと わらった！"},        // ごうかい
    {"どっしり すわって\nうごかない。", "かぜが ふいても\nびくとも しない。", "ゆっくり うなずいた。"},  // どっしり
    {"むしに みちを\nゆずって あげている。", "ひろった どんぐりを\nこちらに くれた！", "にこにこ している。"},            // おひとよし
    {"あわてて ころんだ！\n…へいきみたい。", "いそいで いて じぶんの\nあしを ふんでしまった。", "きょろきょろ している！"}, // あわてんぼう
    {"ぐるぐる はしって\nめが まわった！", "きに のぼろうと している！", "とびはねて あそんでいる！"},         // おてんば
    {"おいしい においを\nかぎつけた ようだ。", "じぶんの おなかを\nぽんぽん たたいている。", "よだれが たれている…"},      // くいしんぼう
    {"うしろに かくれて\nこちらを みている。", "めが あったら\nまっかに なった！", "もじもじ している。"},                // はずかしがり
    {"せなかに はっぱを\nこっそり つけてきた！", "わざと みちを まちがえて\nわらっている！", "いないと おもったら\nうしろに いた！"},  // いたずらずき
};
const char* const kBondTalk[kHeartMax + 1][2] = {
    {"すこし はなれて\nこちらを みている。", "まだ きんちょう\nしている みたいだ。"},
    {"こちらに すこし\nきょうみが あるようだ。", "てを ふったら\nくびを かしげた。"},
    {"なまえを よぶと\nふりむいてくれた！", "となりを うれしそうに\nあるいている。"},
    {"うれしそうに\nすりよってきた！", "きみの まねを して\nあるいている！"},
    {"きみを まもる つもりで\nあたりを みはっている！", "めを みただけで\nきもちが つうじた！"},
    {"きみの ことが\nだいすきみたいだ！", "ずっと いっしょに いたい！\nという かおを している。"},
};
int codepoints(const std::string& s) {
    int n = 0;
    for (unsigned char ch : s) n += (ch & 0xC0) != 0x80;
    return n;
}
std::string say(const Chibi& c, const char* what) {
    const std::string w(what);
    const std::string all = std::string(c.name()) + "は " + w;
    if (codepoints(all.substr(0, all.find('\n'))) <= 18) return all;
    // なまえが ながくて はみでる ときは、くぎりなおす
    std::string line, out;
    size_t i = 0;
    while (i < all.size()) {
        size_t e = all.find_first_of(" \n", i);
        if (e == std::string::npos) e = all.size();
        const std::string word = all.substr(i, e - i);
        if (!line.empty() && codepoints(line) + 1 + codepoints(word) > 18) {
            out += line + "\n";
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        i = e + 1;
    }
    return out + line;
}
}  // namespace

Lines bondLines(const GameState& g, const Chibi& c, uint32_t seed) {
    if (c.hp * 4 <= c.maxHp()) return {say(c, "ふらふら している…\nやすませて あげよう。")};
    if (c.status == Status::Poison) return {say(c, "どくで くるしそうだ…\nはやく なおして あげよう。")};
    if (c.status != Status::None) return {say(c, "ちょうしが わるそうだ…")};
    std::vector<const char*> v;
    const int h = hearts(c);
    for (const char* l : kNatureLines[c.nature]) v.push_back(l);
    for (const char* l : kBondTalk[h]) {
        v.push_back(l);
        v.push_back(l);
    }
    switch (g.map) {
        case MapId::Shirayuki: case MapId::Yukimi:
            v.push_back(c.def().type == Type::Snow ? "ゆきの うえで\nおおはしゃぎ している！" : "ゆきを さわって\nびっくり している！");
            v.push_back("しろい いきを\nはいて あそんでいる。");
            break;
        case MapId::FireMt: v.push_back(c.def().type == Type::Fire ? "きもちよさそうに\nあたたまっている。" : "あつくて へとへとの\nようだ。"); break;
        case MapId::Kawase: case MapId::Lake: v.push_back("みずに うつった\nじぶんを みている。"); break;
        case MapId::Forest: v.push_back("きの におい を\nむねいっぱいに すいこんだ。"); break;
        case MapId::Kakehashi: case MapId::Takama: v.push_back("くもに のれないか\nためしている！"); break;
        case MapId::Tower: v.push_back("うでが なる！ と\nいっている みたいだ！"); break;
        case MapId::Home: v.push_back("じぶんの いえの ように\nくつろいでいる。"); break;
        case MapId::Yomi: v.push_back("すこし ふるえて\nきみに くっついている。"); break;
        default: break;
    }
    if (hasSky(g.map)) {
        if (g.tod == Tod::Morning) v.push_back("あさの くうきを すって\nのびを した！");
        if (g.tod == Tod::Evening) v.push_back("ゆうひを みて\nすこし しんみり している。");
        if (g.tod == Tod::Night) {
            v.push_back(c.def().type == Type::Night ? "よるに なって\nげんきが でてきた！" : "ねむそうに\nめを こすっている。");
            v.push_back("ほしの かずを\nかぞえている。");
        }
    }
    if (c.charm != CharmId::None) v.push_back("おまもりを じまんげに\nみせてくれた！");
    if (c.kira) v.push_back("ひかりを あびて\nきらきら かがやいている！");
    return {say(c, v[seed % v.size()])};
}

Lines petLines(const Chibi& c, uint32_t seed) {
    static const char* const a[kNatureCount][2] = {
        {"されるが ままに\nなっている。", "とろんと した かおに\nなった。"},
        {"もっと つよく！ と\nいっている みたいだ！", "まけじと こちらを\nなでてきた！"},
        {"おなかを みせて\nごろんと ころがった！", "おおごえで わらった！"},
        {"じっと したまま\nしっぽだけ ゆれている。", "まんぞくそうに\nうなずいた。"},
        {"おかえしに あたまを\nなでてくれた！", "ありがとう と\nいっている みたいだ。"},
        {"うれしくて じたばた\nしている！", "あわてて ひっくり\nかえった！"},
        {"くすぐったくて\nとびまわった！", "せなかに とびのって\nきた！"},
        {"おやつが もらえると\nおもったみたいだ。", "てを ぺろぺろ なめた。\n…しょっぱい かお。"},
        {"りょうてで かおを\nかくして しまった！", "ちいさな こえで\nなにか いった。"},
        {"すきを みて ぼうしを\nとろうと した！", "ほっぺを つんつん\nつついてきた！"},
    };
    return {say(c, a[c.nature][seed % 2])};
}

// ---------------------------------------------------------------- おまもり
const std::vector<CharmGift>& leaderCharms() {
    static const std::vector<CharmGift> v = {
        {kTrainerMizuki, CharmId::Tsuyu},  {kTrainerHomura, CharmId::Suzu},    {kTrainerRaizou, CharmId::Hane},
        {kTrainerKanae, CharmId::Kawara},  {kTrainerSoramaru, CharmId::Kanzashi}, {kTrainerShizuri, CharmId::Fuda},
        {kTrainerYoi, CharmId::Sumi},      {kTrainerAsahi, CharmId::Magatama}};
    return v;
}
namespace {
CharmId takeOnce(GameState& g, int k, CharmId id) {
    const auto bit = static_cast<size_t>(kCharmGiftBit + k);
    if (g.beaten.test(bit)) return CharmId::None;
    g.beaten.set(bit);
    g.addCharm(id);
    return id;
}
}  // namespace
CharmId takeLeaderCharm(GameState& g, int trainer) {
    const auto& v = leaderCharms();
    for (size_t i = 0; i < v.size(); ++i)
        if (v[i].trainer == trainer && g.beat(trainer)) return takeOnce(g, static_cast<int>(i), v[i].charm);
    return CharmId::None;
}
CharmId takeTowerCharm(GameState& g, int floor) {
    if (floor >= 10 && floor < 20) return takeOnce(g, 9, CharmId::Koban);
    if (floor >= 20 && floor < 30) return takeOnce(g, 10, CharmId::Kagami);
    if (floor >= 30) return takeOnce(g, 11, CharmId::Magatama);
    return CharmId::None;
}
std::string charmGotLine(CharmId id) { return "{N}は おまもり\n『" + std::string(charmDef(id).name) + "』を もらった！"; }

CharmId charmOfDay(int wday) {
    static const CharmId v[] = {CharmId::Himo, CharmId::Suzu, CharmId::Tsuyu, CharmId::Kawara, CharmId::Hane, CharmId::Obi, CharmId::Fuda};
    return v[((wday % 7) + 7) % 7];
}
Talk talkCharmShop(GameState& g) {
    if (!g.has(kFlagGotStarter)) return {"おまもりや「ちびがみと であったら\nまた おいで。」"};
    if (takeOnce(g, 8, CharmId::Himo) != CharmId::None)
        return Talk({"おまもりや「はじめての おきゃくさん！\nこれは おちかづきの しるし。」", charmGotLine(CharmId::Himo),
                     "おまもりや「なかまの『ようす』から\nちびがみに もたせて あげてね。」", "おまもりや「しなものは ひがわり。\nあしたも のぞいてって！」"},
                    Action::Got);
    const CharmDef& d = charmDef(charmOfDay(g.wday));
    return Talk({"おまもりや「きょうの おまもりは\n『" + std::string(d.name) + "』！」", d.desc,
                 std::to_string(d.price) + "もん です。 かいますか？\n(もっている おかね " + std::to_string(g.money) + ")"},
                Action::BuyCharm, true);
}

}  // namespace uri::rpg
