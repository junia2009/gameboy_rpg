// やおよろず: ドット絵 (人物・地形タイル・建物)
#pragma once

#include "../../core/screen.h"

namespace uri::rpg {

constexpr int kTile = 16;

enum class Dir : int { Down = 0, Up = 1, Left = 2, Right = 3 };

// 人物の見た目
enum class Look : int {
    Hero = 0,   // 主人公 (むぎわらぼうし)
    Mom,        // おかあさん
    Obaba,      // やしろの おばば
    Girl,       // となりの こ
    Farmer,     // のうかの おじさん
    Kid,        // ちいさな こ
    Guard,      // むらの みはりばん
    Merchant,   // だんごやの おじさん (てぬぐい)
    Lass,       // はなつみの おんなのこ
    Hiker,      // やまがえりの おじさん (かさ)
    Magatsu,    // まがつしゅう (くろい はおりと かさ)
    Smith,      // かじや (はちまき)
    Miner,      // こうざんの ひと (きいろい かぶと)
    Kanbu,      // まがつしゅうの かんぶ (むらさきの はおり)
    Tengu,      // てんぐ (あかい かお・ときん)
    Yasomaga, // ヤソマガ (まがつしゅうの かしら)
    Miko, // みこ (あかい はかま)
    Tsukuyomi, // つきよみ (こんの ころも)
    Yukionna, // ゆきおんな (しろい きもの)
    Yura,     // ユラ (ヤソマガの いもうと)
    Zenos,    // ゼノス (オリュンの みやこの おう)
    Perio, Dais, Meria, Risa, Hippo, Agro, Astra, Lyra,  // オリュンの みやこの ひと
    Koyomi, Shige, Nae, Mame, Kurobe,  // もりの おくの さとの ひと
    Count,
};

// だんごやの やたい (2マス はば。x,y は ひだりの マス)
void drawStall(Screen& s, int x, int y);
// ちびがみの おやしろ (あずかりどころ)
void drawHokora(Screen& s, int x, int y);
// つづら (たからものの はいった かご)
void drawTreasure(Screen& s, int x, int y, bool open);

// 人物 (16x20) を描く。x,y は足元のマスの左上。step: 0=立ち 1,2=歩き
void drawPerson(Screen& s, Look look, Dir dir, int step, int x, int y);
// バトル用の 大きな人物 (back = うしろすがた)
void drawPersonBig(Screen& s, Look look, int x, int y, int scale, bool back);
// メニューや会話で使う大きな顔 (人物の上半分を拡大)
void drawPortrait(Screen& s, Look look, int x, int y, int scale);

// 地形タイル (マップの文字 1 つ = 1 マス)
//   '.' くさ  ',' くさ(模様)  '"' くさむら  ':' みち  '*' はな  'T' き  '~' みず
//   '=' たんぼ  '#' さく  '_' だんさ(下にだけ飛び降りられる)  'o' いし  'O' がけくずれの いわ (fieldTile で きえる)  'H' はし
//   'w' かべ  'W' まど付きのかべ  'f' ゆか  't' たたみ  'm' でぐちマット
//   'k' ちゃぶだい  'b' たんす  'p' はちうえ  'u' ふとん  'h' いろり  'x' やみ
//   'Z' かざぐるま (かざり)
//   'C' くもの うみ (とおれない)  'N' くもの じめん  'A' あまの はし
//   'E' すすき (やせいが でる)  'X' いしどうろう
//   'S' ゆき  'J' ふかい ゆき (やせいが でる)  'P' ゆきの まつ  'I' こおり  'K' おんせん  'G' いしだたみ
//   'n' こうざんの ゆか  'g' こうせきの じゃり (やせいが でる)  'Y' レール (よこ)  'V' レール (たて)  'U' すいしょう
//   'r' はいの じめん  'Q' くすぶる はいち (やせいが でる)  'R' いわかべ  'L' ようがん
//   ' ' (マップ外)
void drawTile(Screen& s, char tile, int x, int y, uint32_t frame);
bool tileSolid(char tile);
// くさむらの 下半分 (人物の 足もとに かさねる)
void drawTallGrassFront(Screen& s, int x, int y);

// 建物
enum class BuildingStyle : int { House = 0, Farm, Shrine, Tower, Dome, Palace, Taro };
void drawBuilding(Screen& s, BuildingStyle style, int x, int y, int wTiles, int hTiles, int doorCol);

// 鳥居 (2x3 マス相当)
void drawTorii(Screen& s, int x, int y);
// かんばん / ゆうびんうけ
void drawSign(Screen& s, int x, int y);
void drawPoleLantern(Screen& s, int x, int y, uint32_t frame);  // おまつりの ちょうちん
void drawMailbox(Screen& s, int x, int y);

// タイトルロゴなどに使う小物
const Sprite& chibigamiSprite(int frame);  // ちびがみ (ひかる たま の せいれい)

}  // namespace uri::rpg
