// やおよろず: より道と クリアの あと (おねがいごと・つづら・さいせん・ためしの とう)
#pragma once

#include "battle.h"
#include "world.h"

namespace uri::rpg {

// ---------------------------------------------------------------- おねがいごと
constexpr int kQuestAskedBit = 80;   // beaten[80+i]  = きいた
constexpr int kQuestDoneBit = 110;   // beaten[110+i] = かなえた
struct QuestDef {
    const char* title;               // てちょうに のる なまえ
    const char* goal;                // なにを すれば いいか
    MapId map;
    int x, y;
    Dir dir;
    Look look;
    Lines ask, again, thanks, after;
    bool (*ok)(const GameState&);
    ItemId cost;                     // わたす もの (costN 0 = なし)
    int costN;
    ItemId prize;
    int prizeN;
    int money;
};
const std::vector<QuestDef>& quests();
bool questDone(const GameState& g, int i);
int questDoneCount(const GameState& g);
Talk questTalk(GameState& g, int i);

// ---------------------------------------------------------------- つづら (たからもの)
constexpr int kTreasureBit = 140;    // beaten[140+i] = あけた (140〜198)
struct TreasureDef {
    MapId map;
    int x, y;
    ItemId item;
    int count;    // 0 = おかね
    int money;
};
const std::vector<TreasureDef>& treasures();
int treasureCount(const GameState& g);
Talk openTreasure(GameState& g, int i);

// ---------------------------------------------------------------- さいせん (クリアの あと なんどでも)
bool canRematch(const GameState& g, int trainer);
std::vector<TrainerMon> rematchTeam(int trainer);

// ---------------------------------------------------------------- ためしの とう
constexpr int kTowerRest = 5;        // この かいごとに ひとやすみと ごほうび
BattleSetup towerBattle(int floor, uint32_t seed);
struct TowerPrize { ItemId item; int count; };
TowerPrize towerPrize(int floor);

// マップに おねがいの ひと・つづら・とうを たす
void addExtras(std::vector<MapDef>& maps);

}  // namespace uri::rpg
