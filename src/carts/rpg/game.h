// やおよろず: ゲームの進行状況 (セーブデータ)
#pragma once

#include <cstdint>
#include <string>

#include "gfx.h"

namespace uri {
class Console;
}

namespace uri::rpg {

// 進行フラグ
enum Flag : uint32_t {
    kFlagTalkedMom = 1u << 0,    // おかあさんと はなした
    kFlagMetObaba = 1u << 1,     // おばばに あった
    kFlagMetMinamo = 1u << 2,    // ミナモと はなした
    kFlagReadMailbox = 1u << 3,  // ゆうびんうけを みた
};

enum class MapId : int { Town = 0, Home, Neighbor, Shrine, Count };

struct GameState {
    std::string name = "ウリ";
    MapId map = MapId::Home;
    int x = 3;
    int y = 3;
    Dir dir = Dir::Down;
    uint32_t flags = 0;
    uint32_t playFrames = 0;  // プレイじかん (フレーム)

    bool has(Flag f) const { return (flags & f) != 0; }
    void set(Flag f) { flags |= f; }

    std::string serialize() const;
    bool deserialize(const std::string& s);
};

constexpr const char* kSaveKey = "yaoyorozu.save";

bool hasSave(Console& c);
bool loadGame(Console& c, GameState& out);
void saveGame(Console& c, const GameState& g);

// プレイじかん "12:34" のような文字列
std::string playTimeText(uint32_t frames);

}  // namespace uri::rpg
