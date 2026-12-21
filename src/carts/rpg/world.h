// やおよろず: マップ (町・家の中) のデータ
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "game.h"
#include "gfx.h"

namespace uri::rpg {

// 会話。'\n' で 2 行目、ページは配列で分ける。{N} は主人公の名前になる。
using Lines = std::vector<std::string>;
using TalkFn = Lines (*)(GameState&);

struct NpcDef {
    int x, y;
    Dir dir;
    Look look;
    bool wander;  // うろうろ あるく
    TalkFn talk;
};

enum class PropKind { Sign, Mailbox, Hidden };  // Hidden = 絵はなく しらべられるだけ
struct PropDef {
    int x, y;
    PropKind kind;
    TalkFn read;
};

struct BuildingDef {
    int x, y, w, h;
    BuildingStyle style;
    int doorCol;    // とびらの列 (いちばん下の段)
    MapId to;       // はいった先
    int toX, toY;   // はいった先で立つ場所
};

struct ToriiDef {
    int x, y;  // 3x3 マス。下の段の左右が はしら
};

// でぐち (マットの上で 下をおすと そとへ)
struct ExitDef {
    int x, y;
    MapId to;
    int toX, toY;
};

// ふむと イベントが おこるマス
struct TriggerDef {
    int x, y, w, h;
    int id;
};

struct MapDef {
    std::string_view name;  // かんばんに出る なまえ
    bool indoor;
    char border;            // マップの外に しきつめる タイル
    std::vector<std::string_view> rows;
    std::vector<BuildingDef> buildings;
    std::vector<ToriiDef> toriis;
    std::vector<NpcDef> npcs;
    std::vector<PropDef> props;
    std::vector<ExitDef> exits;
    std::vector<TriggerDef> triggers;

    int w() const { return static_cast<int>(rows.empty() ? 0 : rows[0].size()); }
    int h() const { return static_cast<int>(rows.size()); }
    char at(int x, int y) const {
        if (x < 0 || y < 0 || x >= w() || y >= h()) return border;
        return rows[static_cast<size_t>(y)][static_cast<size_t>(x)];
    }
};

const MapDef& mapDef(MapId id);

// トリガーの ばんごう
enum TriggerId : int { kTriggerNorthGate = 1 };
Lines northGateLines(GameState& g);

// はじめから の スタート位置
constexpr MapId kStartMap = MapId::Home;
constexpr int kStartX = 8;
constexpr int kStartY = 2;

}  // namespace uri::rpg
