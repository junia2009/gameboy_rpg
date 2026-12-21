// やおよろず: シーン
#pragma once

#include <memory>

#include "../../core/scene.h"
#include "battle.h"
#include "game.h"

namespace uri::rpg {

std::unique_ptr<Scene> makeTitle();
std::unique_ptr<Scene> makeIntro();
std::unique_ptr<Scene> makeField(const GameState& g, bool showBanner = true, FieldEvent ev = FieldEvent::None);

}  // namespace uri::rpg
