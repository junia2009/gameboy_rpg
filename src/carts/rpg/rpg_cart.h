// 新作 RPG のカセット (いまはタイトルの仮画面だけ)
#pragma once

#include <memory>

#include "../../core/scene.h"

namespace uri::rpg {

std::unique_ptr<Cartridge> makeCartridge();

}  // namespace uri::rpg
