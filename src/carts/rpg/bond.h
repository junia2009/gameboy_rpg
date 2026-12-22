// やおよろず: ちびがみを そだてる (せいかく・なかよし・おまもり・はんのう)
#pragma once

#include <string>
#include <vector>

#include "game.h"
#include "world.h"

namespace uri::rpg {

// なかよし: 0〜255 → ハート 0〜5
constexpr int kBondMax = 255;
constexpr int kHeartMax = 5;
constexpr int kHeartNeed[kHeartMax] = {20, 60, 110, 170, 230};
int hearts(const Chibi& c);
// なかよく なる。ハートが ふえたら true
bool gainBond(Chibi& c, int n);
void drawHearts(Screen& s, int x, int y, int n);  // 5つ ならべる (はば 45)
void drawHeart(Screen& s, int x, int y, bool full);

// いまの ようす・かまった ときの ようす (2ぎょう まで)
Lines bondLines(const GameState& g, const Chibi& c, uint32_t seed);
Lines petLines(const Chibi& c, uint32_t seed);

// おまもりの もらえる ところ
constexpr int kCharmGiftBit = 212;  // beaten[212+i]: 0〜7 やしろの ぬし、8 おまもりや、9〜11 とう
struct CharmGift {
    int trainer;  // やしろの ぬし (かった あとに はなすと くれる)
    CharmId charm;
};
const std::vector<CharmGift>& leaderCharms();
// その ひとが まだ わたしていない おまもり (なければ None)。わたしたことに する
CharmId takeLeaderCharm(GameState& g, int trainer);
// とうの 10・20・30かいで いちどだけ
CharmId takeTowerCharm(GameState& g, int floor);
std::string charmGotLine(CharmId id);
// ひがわりの おまもりや
CharmId charmOfDay(int wday);
Talk talkCharmShop(GameState& g);

}  // namespace uri::rpg
