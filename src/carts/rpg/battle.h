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
enum class FieldEvent : int { None = 0, RivalWon, RivalLost, Blackout, TowerWon, TowerLost, ShadeWon, CityWon, ShadowWon, ShadowLost, ZenosWon, ZenosLost, DawnDone, MusubiDone, TowerWonLegends, LegendsBack };

// しょうぶの しゅるい: きょくと はじまりの えんしゅつが かわる
enum class BattleKind : int { Wild = 0, Trainer, Rival, Magatsu, Boss, Legend, Last };

struct BattleSetup {
    BattleKind kind = BattleKind::Wild;
    MapId map = MapId::Route1;        // たたかう ばしょ (はいけい)
    Tod tod = Tod::Day;               // じかんたい (そらの みえない ばしょは ひる)
    Color color = hex(0x5A8CD8);      // カットインの いろ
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
    int tower = 0;                    // ためしの とうの なんかいめ (0 = とうでは ない)
    bool shade = false;               // じぶんの かげとの しょうぶ (かげえで うつる。まけても へいき)
    bool zenos = false;               // とうの てっぺんの おう (まけても へいき)
    int legendBit = -1;               // でんせつの ちびがみ (かつか なかまに すると beaten に きろく)
};

std::unique_ptr<Scene> makeBattle(const GameState& g, BattleSetup setup);

const Song& battleSong(BattleKind k);
// カットイン (「やしろの ぬし」 などが せまってくる) の ある しょうぶ
inline bool hasCutIn(BattleKind k) { return k >= BattleKind::Rival && k != BattleKind::Magatsu; }
void drawBattleBg(Screen& s, MapId map, uint32_t t);  // battle_bg.cpp
bool battleActive();  // バトルの がめんが ある (テスト用)

// ちびがみの なきごえ (しゅぞくごとに すこし ちがう)
Sfx cry(SpeciesId s);

}  // namespace uri::rpg
