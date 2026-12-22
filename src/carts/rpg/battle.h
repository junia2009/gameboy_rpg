// やおよろず: ちびがみ バトル
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "../../core/audio.h"
#include "../../core/scene.h"
#include "game.h"

namespace uri::rpg {

// バトルのあと フィールドで おこること
enum class FieldEvent : int { None = 0, RivalWon, RivalLost, Blackout };

struct BattleSetup {
    bool trainer = false;
    std::string trainerName;          // "ミナモ"
    Look trainerLook = Look::Girl;
    std::vector<Chibi> enemies;
    bool rival = false;               // まけても ゲームオーバーに ならない しょうぶ
    int trainerId = -1;               // みちの ひと (かったら beaten に きろく)
    std::string loseLine;             // あいてが まけたときの ひとこと
    int reward = 0;                   // かったら もらえる もん
    std::string prizeLine;            // かったら でる「○○を もらった！」 (しるし)
    bool boss = false;                // やしろの ぬしなど: ピンチに くすりを つかう
    int legendBit = -1;               // でんせつの ちびがみ (かつか なかまに すると beaten に きろく)
};

std::unique_ptr<Scene> makeBattle(const GameState& g, BattleSetup setup);

// ちびがみの なきごえ (しゅぞくごとに すこし ちがう)
Sfx cry(SpeciesId s);

}  // namespace uri::rpg
