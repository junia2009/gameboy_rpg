#include "game.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "../../core/console.h"

namespace uri::rpg {

const ItemDef& itemDef(ItemId id) {
    static const ItemDef defs[] = {
        {"おだんご", "のやまの ちびがみに さしだすと\nなかまに なってくれる かも。", 20},
        {"やくそう", "ちびがみの HPを\n20 かいふくする。", 30},
    };
    return defs[static_cast<int>(id)];
}

std::string GameState::serialize() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "v=1;m=%d;x=%d;y=%d;d=%d;f=%u;t=%u", static_cast<int>(map), x, y,
                  static_cast<int>(dir), flags, playFrames);
    std::string it;
    for (int i = 0; i < kItemCount; ++i) it += (i ? "." : "") + std::to_string(items[i]);
    return std::string(buf) + ";p=" + serializeParty(party) + ";i=" + it + ";c=" + std::to_string(money) +
           ";b=" + std::to_string(beaten) + ";n=" + name;  // 名前は最後 (UTF-8 をそのまま入れる)
}

bool GameState::deserialize(const std::string& s) {
    std::map<std::string, std::string> kv;
    size_t i = 0;
    while (i < s.size()) {
        const size_t eq = s.find('=', i);
        if (eq == std::string::npos) break;
        const std::string key = s.substr(i, eq - i);
        if (key == "n") {
            kv[key] = s.substr(eq + 1);
            break;
        }
        size_t end = s.find(';', eq + 1);
        if (end == std::string::npos) end = s.size();
        kv[key] = s.substr(eq + 1, end - eq - 1);
        i = end + 1;
    }
    if (kv["v"] != "1") return false;
    const int m = std::atoi(kv["m"].c_str());
    if (m < 0 || m >= static_cast<int>(MapId::Count)) return false;
    map = static_cast<MapId>(m);
    x = std::atoi(kv["x"].c_str());
    y = std::atoi(kv["y"].c_str());
    dir = static_cast<Dir>(std::atoi(kv["d"].c_str()) & 3);
    flags = static_cast<uint32_t>(std::strtoul(kv["f"].c_str(), nullptr, 10));
    playFrames = static_cast<uint32_t>(std::strtoul(kv["t"].c_str(), nullptr, 10));
    name = kv["n"].empty() ? "ウリ" : kv["n"];
    party = deserializeParty(kv["p"]);
    if (kv.count("c")) money = std::clamp(std::atoi(kv["c"].c_str()), 0, kMoneyMax);
    beaten = static_cast<uint32_t>(std::strtoul(kv["b"].c_str(), nullptr, 10));
    {
        const std::string& it = kv["i"];  // "おだんご.やくそう" (ふるい セーブには ない)
        size_t j = 0;
        for (int k = 0; k < kItemCount && j <= it.size() && !it.empty(); ++k) {
            size_t dot = it.find('.', j);
            if (dot == std::string::npos) dot = it.size();
            items[k] = std::clamp(std::atoi(it.substr(j, dot - j).c_str()), 0, kItemMax);
            j = dot + 1;
        }
    }
    return true;
}

bool hasSave(Console& c) {
    GameState g;
    return loadGame(c, g);
}

bool loadGame(Console& c, GameState& out) {
    const std::string s = c.loadData(kSaveKey);
    if (s.empty()) return false;
    GameState g;
    if (!g.deserialize(s)) return false;
    out = g;
    return true;
}

void saveGame(Console& c, const GameState& g) { c.saveData(kSaveKey, g.serialize()); }

std::string playTimeText(uint32_t frames) {
    const uint32_t minutes = static_cast<uint32_t>(frames / 59.7275 / 60);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%u:%02u", minutes / 60, minutes % 60);
    return buf;
}

}  // namespace uri::rpg
