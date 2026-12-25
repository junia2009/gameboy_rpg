// やおよろず: やしろの しれん (しかけの へや)
//   みず: 2いろの すいもんで うきばしと みずぞこの みちを きりかえる
//   ひ: あるくたびに みじかくなる ひだねを とうろうに うつしながら かまどへ
//   いかずち: たいこの ふちを まわる いなずまに あわせて うつ
//   かね: みぞの むきを かえて とけた てつを ながす (はしと かぎを つくる)
//   かぜ: かざみどりで かぜの むきを かえて、しまから しまへ とぶ
//   ゆき: ゆきだるまを すべらせて、こおりの うえの とまる ばしょを つくる
//   よる: うごく つきあかりと いっしょに あるく
//   ひかり: かがみを はこんで ひかりを まげる。ひかりは さけめの はしに なる
// えの ほかは がめんに よらないので、テストで とけるかを しらべられる
#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "world.h"

namespace uri::rpg {

constexpr int kTrialBit = 244;  // beaten[244+i]: しれんを こえた (TrialKind の じゅん)
constexpr int kTrialGateY = 7;  // ぬしの まへの とびらの ぎょう (どの やしろも おなじ)

enum class TrialKind { None = -1, Water = 0, Fire, Thunder, Metal, Wind, Snow, Night, Light };
Type trialType(TrialKind k);  // てつだえる ちびがみの タイプ
TrialKind trialKind(MapId m);
int trialHallY(MapId m);                       // いりぐちの ひろまの いちばん うえの ぎょう
bool trialDone(const GameState& g, MapId m);   // しれんを こえた
bool trialOpen(const GameState& g, MapId m);   // ぬしの まへ いける (しるしを もう もっている ひとも)
Lines trialIntro(const GameState& g, MapId m);

// しかけの タイル (world.h の マップの もじ)
//   'a' あおの うきばし(みずが あると わたれる) 'c' あおの みずぞこ(みずが ないと とおれる)  'e' 'i' あかの おなじもの
//   'j' あおの すいもん  'v' あかの すいもん  's' はやい ながれ(みずの ちびがみが いると わたれる)
//   'B' ひだねの だい  'l' とうろう  'y' わらたば  'd' しずく  'F' かまど
//   'z' たいこ  'q' とびら  'D' わきの とびら
//   '(' まがった みぞ  ')' まっすぐの みぞ  '[' さびた みぞ  '/' '|' ふたの ある みぞ(あるける)  '<' ろ  '>' かぎの かた  '-' はしに なる さけめ
//   '+' そら  '?' かざみどり  '6' こおりと ゆきだるま  '8' やみの ゆか  '7' すず(もとに もどす)
//   '!' さけめ  '{' ひかりの まど  '@' '&' '%' かがみの だい(からっぽ・／・＼)  '9' おおかがみ
//   てつだって もらう ところ: '5' つむじ  ';' かたい こおり  '$' くろい もや
bool isTrialTile(char t);

struct TrialState {
    TrialKind kind = TrialKind::None;
    MapId map = MapId::Count;
    bool open = false;         // わきの とびらが ひらいている
    bool done = false;         // もう こえた
    bool fair = false;         // いりぐちから すすんで きた (わきの とびらからでは こえた ことに ならない)
    bool water[2] = {false, false};  // あお・あかの いけに みずが ある
    bool helped = false;       // ちびがみが てつだって くれた
    SpeciesId helper = SpeciesId::None;
    int flame = 0, flameMax = 0;
    bool furnace = false;
    std::set<int> lit, burnt;  // y * 64 + x
    int drums = 0;             // うてた たいこの かず
    uint32_t t = 0;            // しずく・つきの とけい
    int busy = 0;              // うごきを みせている あいだ (フレーム)
    bool goal = false;         // かぎが ある / おおかがみが ひかった
    std::map<int, int> part;   // みぞの むき 0〜3 / だいの かがみ (0 なし 1 ／ 2 ＼)
    bool bridge = false;       // てつの はし
    std::vector<int> flow;     // ながれている てつの みち
    int cast = 0;              // 1 はし / 2 かぎ に とどく
    int wind = 0;              // 0 うえ 1 みぎ 2 した 3 ひだり
    std::vector<int> men;      // ゆきだるま
    int roll = -1, rollFrom = -1, rollT = 0;
    int held = 0;              // もっている かがみ
    std::set<int> beam;        // ひかりの とおる マス
    std::vector<int> ray;      // じゅんばん (え)
    int dark = 0, safeX = -1, safeY = -1;  // やみに いる フレーム・さいごに やすんだ ところ

    void enter(const GameState& g, MapId m);
    static int key(int x, int y) { return y * 64 + x; }
    bool solid(char c, int x, int y) const;
    bool wet(int x, int y) const;    // いま しずくが おちている
    void enterMore();
    bool solidMore(char c, int x, int y) const;
    void relight();
};

// しらべた (A)
struct TrialUse {
    Lines lines;           // からなら なにも おこらない
    bool ask = false;      // はい/いいえ
    bool acted = false;    // ことばは ないが うごいた
    int drum = -1;         // たいこを うつ
    enum Sound { None, Lever, Fire, Open } sound = None;
};
TrialUse trialUse(const GameState& g, TrialState& st, int x, int y, int px, int py);  // p: しらべた ひとの ばしょ
void trialAnswer(const GameState& g, TrialState& st);  // はい のとき
// マスに ついた。ひだねが きえたら true
bool trialStep(TrialState& st, int x, int y);
// まいフレーム。しずくで きえたら true
bool trialTick(TrialState& st, int x, int y, bool standing);
// かぜに のる・こおりを すべる: x y を ついた ところに、n を マスの かずに
bool trialGlide(const TrialState& st, int& x, int& y, int dx, int dy, int& n);
constexpr int kFlowStep = 7, kRollStep = 5;  // 1マスの フレーム
Lines trialBusyEnd(TrialState& st);          // うごきを みせおわった
// よる
int trialMoons();
void trialMoon(uint32_t t, int i, int& px, int& py);
bool trialMoonlit(uint32_t t, int x, int y);
int trialGrace(bool helped);
bool trialNight(TrialState& st, int x, int y);  // やみに のまれたら true
// ごほうび (はじめて こえた とき 1かい)
Lines trialReward(GameState& g, MapId m);

void drawTrialTile(Screen& s, const TrialState& st, char c, int mx, int my, int x, int y, uint32_t frame);
void drawTrialUnder(Screen& s, const TrialState& st, int camX, int camY, uint32_t frame);  // ゆきだるま・てつ・ひかり
void drawTrialOver(Screen& s, const TrialState& st, int camX, int camY, int px, int py, uint32_t frame);  // くらやみ・ひだね・のこり

// trial2.cpp
void trialUseMore(const Chibi* helper, TrialState& st, char c, int x, int y, int px, int py, TrialUse& u);
void trialAnswerMore(TrialState& st);
bool drawTrialMore(Screen& s, const TrialState& st, char c, int mx, int my, int x, int y, uint32_t frame);
void drawTrialOverMore(Screen& s, const TrialState& st, int camX, int camY, int px, int py, uint32_t frame);

// ---- たいこ
struct DrumPattern { const char* notes; int slot; };  // 8つの ます: 'x' どん(A) 'o' かっ(B) '.' やすみ / 1ますの フレーム
const std::array<std::array<DrumPattern, 3>, 3>& drumPatterns();

class DrumGame {
public:
    enum class Result { None, Clear, Quit };
    void start(int stage, bool wide);
    Result update(Console& c);
    void draw(Screen& s, uint32_t frame) const;
    // テストよう
    int pattern() const { return pattern_; }
    int fails() const { return fails_; }
    char due() const;  // いま ちょうど うつ ところなら 'x' 'o'

private:
    const DrumPattern& cur() const { return drumPatterns()[static_cast<size_t>(stage_)][static_cast<size_t>(pattern_)]; }
    int slot() const;
    int lap() const { return slot() * 8; }
    void judge(Console& c);

    int stage_ = 0, pattern_ = 0, fails_ = 0, t_ = -60;
    bool wide_ = false;
    std::array<int, 8> hit_{};  // 0 まだ / 1 うてた / 2 だめ
    int extra_ = 0, pulse_ = 0, good_ = 0;
    char last_ = 'x';
};

// テストよう: いまの しかけと ばしょ
struct TrialProbe {
    TrialState st;
    int x = 0, y = 0;
    bool walk = false, drumming = false;
    char due = 0;
};
TrialProbe& trialProbe();

}  // namespace uri::rpg
