// やおよろず: シーン
#pragma once

#include <memory>
#include <vector>

#include "../../core/scene.h"
#include "battle.h"
#include "game.h"

namespace uri::rpg {

std::unique_ptr<Scene> makeTitle();
std::unique_ptr<Scene> makeIntro();
std::unique_ptr<Scene> makeField(const GameState& g, bool showBanner = true, FieldEvent ev = FieldEvent::None);
// しんか (party の ばんごう じゅんに)。おわったら makeField(g, false, ev)
std::unique_ptr<Scene> makeEvolve(const GameState& g, std::vector<int> who, FieldEvent ev);
// エンディング (おわると ねっこむらの いえへ)
std::unique_ptr<Scene> makeEnding(const GameState& g);
std::unique_ptr<Scene> makeShadeDawn(const GameState& g);  // かげの まきの おしまい
// かげの まき: よこスクロールの アクション (おわると ねっこむらの もんの まえへ)
std::unique_ptr<Scene> makeShade(const GameState& g, int stage = -1, int tale = 0);  // stage -1 = えらぶ、tale 1/2 = かげに かった/まけた あと

}  // namespace uri::rpg
