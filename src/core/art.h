// うりぼーい本体で使うドット絵素材
#pragma once

#include "screen.h"

namespace uri::art {

const Sprite& logo();              // 「うりぼーい」ロゴ (カラー・縁取り付き)
const Sprite& uribo(int frame);    // 走るウリボー (frame 0/1)
const Sprite& gear();              // せってい アイコン
const Sprite& book();              // こうりゃくぼん アイコン
const Sprite& sparkle(int frame);  // キラッ (frame 0..2)
const Sprite& puff(int frame);     // 足元の土けむり (frame 0..1)

// ゲームカセット (GBA 風の横長)
constexpr int kCartW = 34;
constexpr int kCartH = 28;
void drawCartridge(Screen& scr, int x, int y, const Sprite* label);  // ラベル絵は 26x14 程度
void drawEmptySlot(Screen& scr, int x, int y);

// 小さな三角 ▶◀▼ (dir: 0=右, 1=左, 2=下)。右/左は 4x7, 下は 7x4
void drawArrow(Screen& scr, int x, int y, int dir, Color c);

// 電池アイコン (10x6)
void drawBattery(Screen& scr, int x, int y, Color fg, Color level);

}  // namespace uri::art
