// 新作 RPG「やおよろず」のカセット
#pragma once

#include <memory>

#include "../../core/scene.h"

namespace uri::rpg {

std::unique_ptr<Cartridge> makeCartridge();

}  // namespace uri::rpg
