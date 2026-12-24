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

// ボス・イベント・ちいき (music_songs.cpp)
const Song& boss();          // やしろの ぬし との しょうぶ
const Song& magatsu();       // まがつしゅう
const Song& rival();         // ミナモの テーマ
const Song& legend();        // でんせつの ちびがみ
const Song& lastBoss();      // ヤソマガ
const Song& ending();        // あさひの うた
const Song& matsuri();       // おまつりの まち
const Song& mountain();      // ほのおの やま と とうげ
const Song& mine();          // たたらの かなづち
const Song& wind();          // かざはやの はら
const Song& snow();          // しらゆき
const Song& moon();          // つきみの よる
const Song& yomi();          // よみの さか
const Song& dawn();          // あさひの みや
const Song& heaven();        // たかまがはら
const Song& tower();         // ためしの とう
const Song& shade();         // かげの くに (たてごと)
const Song& shadeCity();     // オリュンの みやこ
const Song& shadeTower();    // あけがたの とう
const Song& shadeHome();     // かえりみち (ユラの うたを はしる はやさで)
const Song& capital();       // オリュンの まちを あるく
const Song& musubi();        // えんむすび
const Song& greatMatsuri();  // ふたつの くにの おまつり (ユラの うたの おまつりばやし)
const Song& yuraSong();      // ユラの うた
const Song& shadeBoss();     // もんばん ケルベ

// マップごとの きょく
const Song& forMap(MapId id);

// ぜんぶの きょく (ながさの チェック用)
std::vector<const Song*> all();

}  // namespace uri::rpg::music
