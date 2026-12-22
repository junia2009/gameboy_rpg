// やおよろず の BGM (すべて オリジナル。わふうの ごおんおんかい で かいている)
#pragma once

#include "../../core/audio.h"
#include "game.h"

namespace uri::rpg::music {

const Song& title();        // タイトル
const Song& village();      // ねっこむら
const Song& home();         // いえの なか
const Song& shrine();       // やしろ
const Song& route();        // ささやきの こみち
const Song& forest();       // ちびがみの もり
const Song& wildBattle();   // のやまの ちびがみ との バトル
const Song& trainerBattle();// うでくらべ
const Song& victory();      // かった! (1かいだけ)

// マップごとの きょく
const Song& forMap(MapId id);

// ぜんぶの きょく (ながさの チェック用)
std::vector<const Song*> all();

}  // namespace uri::rpg::music
