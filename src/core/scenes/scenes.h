// うりぼーい本体のシステム画面
#pragma once

#include <memory>

#include "../scene.h"

namespace uri::scenes {

std::unique_ptr<Scene> makeBoot();                                  // 起動ロゴ
std::unique_ptr<Scene> makeMenu(int selected = 0);                  // カセット選択メニュー
std::unique_ptr<Scene> makeSettings();                              // せってい
std::unique_ptr<Scene> makeLoading(Cartridge& cart, int menuIndex); // カセット読み込み

}  // namespace uri::scenes
