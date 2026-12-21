// うりぼーい本体で使うドット絵素材
#pragma once

#include "screen.h"

namespace uri::art {

const Sprite& logo();            // 「うりぼーい」ロゴ (1色マスク, 階調3)
const Sprite& uribo(int frame);  // 走るウリボー (frame 0/1)
const Sprite& gear();            // せってい アイコン
const Sprite& sparkle(int frame);  // キラッ (frame 0..2)
const Sprite& puff(int frame);     // 足元の土けむり (frame 0..1)

// ゲームカセットを描く (26x30)。label が null なら空きスロット (点線)
constexpr int kCartW = 26;
constexpr int kCartH = 30;
void drawCartridge(Screen& scr, int x, int y, const Sprite* label);
void drawEmptySlot(Screen& scr, int x, int y);

// 小さな三角 ▶◀▼ (dir: 0=右, 1=左, 2=下)。右/左は 4x7, 下は 7x4
void drawArrow(Screen& scr, int x, int y, int dir, Shade s);

// 電池アイコン (10x6)
void drawBattery(Screen& scr, int x, int y, Shade fg, Shade bg);

}  // namespace uri::art
