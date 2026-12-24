// やおよろず: むすびの まき ー ふたつの くにの ひとの えんを いとで むすぶ
//   はなしを きく → だれと だれが あうか かんがえる → いとむすび (パズル) → おまつりが にぎやかに なる
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../../core/scene.h"
#include "world.h"

namespace uri::rpg {

constexpr int kPairs = 8;
// GameState::musubi の ビット: 0〜7 むらの ひとの はなしを きいた、8〜15 みやこの ひと、16〜23 むすんだ
constexpr int kMusubiIntro = 24, kMusubiDone = 25;
inline bool heardA(const GameState& g, int i) { return (g.musubi >> i) & 1u; }
inline bool heardB(const GameState& g, int i) { return (g.musubi >> (8 + i)) & 1u; }
inline bool tied(const GameState& g, int i) { return (g.musubi >> (16 + i)) & 1u; }
inline bool musubiOn(const GameState& g) { return (g.musubi >> kMusubiIntro) & 1u; }
inline bool musubiDone(const GameState& g) { return (g.musubi >> kMusubiDone) & 1u; }
int tiedCount(const GameState& g);

struct PairDef {
    int trainer;               // むらの ひと (やしろの ぬし)
    const char *nameA, *place; // なまえと ばしょ
    const char* wishA;         // ねがい (2ぎょう)
    const char* nameB;         // みやこの ひと
    Look lookB;
    const char* wishB;
    Lines talkA, talkB;        // はじめて はなした とき (さいごに ねがい)
    Lines tale;                // むすんだ とき
    const char* afterB;        // むすんだ あとの みやこの ひと
    const char* visitA;        // みやこに きている むらの ひと
};
const PairDef& pairDef(int i);
Look leaderLook(int trainer);
Talk musubiLeaderTalk(GameState& g, int trainer);  // まだ きいて いなければ ねがいを はなす。なければ lines が から
Talk talkYura(GameState& g);
void addMusubi(std::vector<MapDef>& maps);         // オリュンの みやこの まちと、おまつりの かざり
Lines musubiTexts();                               // もじの はばの チェック用

// ---- いとむすび: おなじ いろの たまを いとで つなぐ。ぜんぶの マスを とおり、いとは まじわらない
struct ThreadDef { int n; const char* map; };  // おおもじ = たま、こもじ = こたえの いと
constexpr int kStoryThreads = 9;               // 0〜7 えんむすび、8 おまつり
const std::vector<ThreadDef>& threadDefs();
class ThreadBoard {
public:
    explicit ThreadBoard(int no = 0);
    int n() const { return n_; }
    int colors() const { return static_cast<int>(path_.size()); }
    int bead(int c) const { return bead_[static_cast<size_t>(c)]; }   // -1 = たまでは ない
    const std::vector<int>& path(int k) const { return path_[static_cast<size_t>(k)]; }
    int colorAt(int c) const;       // その マスを とおる いと (-1 = なし)
    bool joined(int k) const;
    bool solved() const;
    int filled() const;
    int holding() const { return hold_; }
    int x = 0, y = 0;
    bool move(int dx, int dy);      // もって いれば いとが のびる
    void grab();                    // つかむ・はなす
    void erase();                   // その マスの いとを けす
    bool help();                    // 1ほん ただしく むすぶ
    void clear();

private:
    int cell() const { return y * n_ + x; }
    void cut(int k, int c, bool keep);
    int n_ = 5, hold_ = -1;
    std::vector<int> bead_, answer_;
    std::vector<std::vector<int>> path_;
};
void drawThreads(Screen& s, const ThreadBoard& b, int x, int y, int size, uint32_t t);
bool threadInput(Console& c, ThreadBoard& b);  // うごかす。いとが つながったら true

std::unique_ptr<Scene> makeMusubi(const GameState& g, bool play);  // play = いとむすび あそび
std::unique_ptr<Scene> makeMatsuri(const GameState& g);
// テスト用
struct MusubiProbe { int phase = -1, left = 0, right = 0; const ThreadBoard* board = nullptr; int tug = 0, ring = 0; };
const MusubiProbe& musubiProbe();
const int* musubiOrderB();  // みぎの ならび → くみの ばんごう

}  // namespace uri::rpg
