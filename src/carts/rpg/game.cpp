#include "game.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "../../core/console.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

const ItemDef& itemDef(ItemId id) {
    static const ItemDef defs[] = {
        {"おだんご", "のやまの ちびがみに さしだすと\nなかまに なってくれる かも。", 20, 0},
        {"やくそう", "ちびがみの HPを\n20 かいふくする。", 30, 0},
        {"どくだみちゃ", "どく・やけど・しびれ・ねむり・\nこごえを なおす。", 40, 0},
        {"きつけぐすり", "めを まわした ちびがみが\nHPはんぶんで おきあがる。", 200, 1},
        {"とくせいだんご", "おだんごより ずっと おいしい。\nなかまに なりやすい。", 100, 2},
        {"おおやくそう", "ちびがみの HPを\n80 かいふくする。", 120, 2},
        {"ちからもち", "たたかいの さいちゅうに たべると\nこうげきが ぐーんと あがる。", 150, 3},
        {"きわみだんご", "だんごづくりの めいじんの さく。\nとても なかまに なりやすい。", 400, 5},
        {"まんのうやく", "HPも じょうたいも\nすっかり げんきに なる。", 500, 6},
    };
    static_assert(std::size(defs) == static_cast<size_t>(kItemCount));
    return defs[static_cast<int>(id)];
}

bool isDango(ItemId id) { return id == ItemId::Dango || id == ItemId::TokuDango || id == ItemId::KiwamiDango; }
bool isMedicine(ItemId id) { return !isDango(id) && id != ItemId::ChikaraMochi; }

bool applyMedicine(ItemId id, Chibi& c, std::string& note) {
    const std::string n(c.name());
    if (id == ItemId::Kitsuke) {
        if (!c.fainted()) { note = n + "は めを まわしていない"; return false; }
        c.cure();
        c.hp = std::max(1, c.maxHp() / 2);
        note = n + "は おきあがった！";
        return true;
    }
    if (c.fainted()) { note = n + "は めを まわしている"; return false; }
    if (id == ItemId::Dokudamicha) {
        if (c.status == Status::None) { note = n + "は どこも わるくない"; return false; }
        note = n + "の " + std::string(statusName(c.status)) + "が なおった！";
        c.cure();
        return true;
    }
    const bool full = id == ItemId::Mannouyaku;
    if (c.hp >= c.maxHp() && !(full && c.status != Status::None)) { note = n + "は げんき いっぱい"; return false; }
    if (full) c.heal();
    else c.hp = std::min(c.maxHp(), c.hp + (id == ItemId::OoYakusou ? kOoYakusouHeal : kYakusouHeal));
    note = full ? n + "は すっかり げんきに なった！" : n + "の HPが かいふくした！";
    return true;
}

namespace {
// bitset<256> ⇔ 16しんすう 64もじ
std::string bitsToHex(const std::bitset<256>& b) {
    static const char* const kHex = "0123456789abcdef";
    std::string out;
    for (size_t i = 0; i < 256; i += 4)
        out += kHex[(b[i] ? 1 : 0) | (b[i + 1] ? 2 : 0) | (b[i + 2] ? 4 : 0) | (b[i + 3] ? 8 : 0)];
    while (!out.empty() && out.back() == '0') out.pop_back();
    return out;
}
std::bitset<256> hexToBits(const std::string& s) {
    std::bitset<256> b;
    for (size_t k = 0; k < s.size() && k < 64; ++k) {
        const char c = s[k];
        const int v = (c >= '0' && c <= '9') ? c - '0' : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : 0;
        for (int j = 0; j < 4; ++j) b[k * 4 + static_cast<size_t>(j)] = (v >> j) & 1;
    }
    return b;
}
}  // namespace

std::string GameState::serialize() const {
    char buf[160];
    std::snprintf(buf, sizeof buf, "v=1;m=%d;x=%d;y=%d;d=%d;f=%u;t=%u", static_cast<int>(map), x, y,
                  static_cast<int>(dir), flags, playFrames);
    std::string it;
    for (int i = 0; i < kItemCount; ++i) it += (i ? "." : "") + std::to_string(items[i]);
    std::string ch;
    for (int i = 0; i < kCharmCount; ++i) ch += (i ? "." : "") + std::to_string(charms[i]);
    const std::string op = std::to_string(opt.text) + "." + std::to_string(opt.battle) + "." + std::to_string(opt.run) + ".0" +  // 4つめは つかっていない (むかしの せってい)
                          
                           "." + std::to_string(opt.autosave) + "." + std::to_string(opt.bgm) + "." + std::to_string(opt.se);
    return std::string(buf) + ";p=" + serializeParty(party) + ";i=" + it + ";c=" + std::to_string(money) +
           ";w=" + bitsToHex(beaten) + ";k=" + serializeParty(box) + ";z=" + bitsToHex(seen) + "." + bitsToHex(caught) + ";r=" + bitsToHex(kira) + ";u=" + std::to_string(towerBest) + ";o=" + ch + ";g=" + op + ";q=" + std::to_string(musubi) + "." + std::to_string(threads) + ";l=" + std::to_string(legendBack) + ";j=" + std::to_string(visited.to_ullong()) + ";s=" + sato.pack() + ";h=" + sato.packMates() + ";n=" + name;  // 名前は最後 (UTF-8 をそのまま入れる)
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
    if (const MapDef& md = mapDef(map); x < 0 || y < 0 || x >= md.w() || y >= md.h()) x = y = -1;  // ちずの そと: フィールドが まんなかの ちかくへ もどす
    dir = static_cast<Dir>(std::atoi(kv["d"].c_str()) & 3);
    flags = static_cast<uint32_t>(std::strtoul(kv["f"].c_str(), nullptr, 10));
    playFrames = static_cast<uint32_t>(std::strtoul(kv["t"].c_str(), nullptr, 10));
    name = kv["n"].empty() ? "ウリ" : kv["n"];
    party = deserializeParty(kv["p"]);
    box = deserializeParty(kv["k"], kBoxMax);
    if (kv.count("c")) money = std::clamp(std::atoi(kv["c"].c_str()), 0, kMoneyMax);
    towerBest = std::clamp(std::atoi(kv["u"].c_str()), 0, 9999);
    legendBack = static_cast<uint32_t>(std::strtoul(kv["l"].c_str(), nullptr, 10));
    if (kv.count("q")) {
        const std::string& q = kv["q"];
        musubi = static_cast<uint32_t>(std::strtoul(q.c_str(), nullptr, 10));
        const size_t dot = q.find('.');
        if (dot != std::string::npos) threads = static_cast<uint32_t>(std::strtoul(q.c_str() + dot + 1, nullptr, 10));
    }
    if (kv.count("w")) beaten = hexToBits(kv["w"]);
    else beaten = std::bitset<256>(std::strtoull(kv["b"].c_str(), nullptr, 10));  // ふるい セーブ
    {
        const std::string& z = kv["z"];  // "みつけた.なかまにした" (ふるい セーブには ない)
        const size_t dot = z.find('.');
        seen = hexToBits(z.substr(0, dot));
        caught = dot == std::string::npos ? std::bitset<256>() : hexToBits(z.substr(dot + 1));
        kira = hexToBits(kv["r"]);  // きらめき (ふるい セーブには ない)
        for (const auto& c : party) own(c);
    }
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
    {
        const std::string& o = kv["o"];  // おまもり (ふるい セーブには ない)
        size_t j = 0;
        for (int k = 0; k < kCharmCount && j < o.size(); ++k) {
            size_t dot = o.find('.', j);
            if (dot == std::string::npos) dot = o.size();
            charms[k] = std::clamp(std::atoi(o.substr(j, dot - j).c_str()), 0, 9);
            j = dot + 1;
        }
    }
    int o[7];
    if (std::sscanf(kv["g"].c_str(), "%d.%d.%d.%d.%d.%d.%d", o, o + 1, o + 2, o + 3, o + 4, o + 5, o + 6) == 7)
        opt = {std::clamp(o[0], 0, 2), o[1] == 1, o[2] == 1, o[4] == 1, std::clamp(o[5], 0, 3), std::clamp(o[6], 0, 3)};
    sato.unpack(kv["s"], kv["h"]);  // さとづくり (ふるい セーブには ない)
    if (kv.count("j")) {
        visited = std::bitset<64>(std::strtoull(kv["j"].c_str(), nullptr, 10));
    }
    // ふるい セーブ: しるしを もらった ところまでは いっている
    for (const auto& f : flySpots())
        if (f.trainer == -1 || (f.trainer >= 0 && beat(f.trainer))) visited.set(static_cast<size_t>(f.map));
    visited.set(static_cast<size_t>(map));
    return true;
}

bool hasSave(Console& c) {
    GameState g;
    return loadGame(c, g);
}

bool loadGame(Console& c, GameState& out, const char* key) {
    const std::string s = c.loadData(key);
    if (s.empty()) return false;
    GameState g;
    if (!g.deserialize(s)) return false;
    out = g;
    return true;
}

void saveGame(Console& c, const GameState& g, const char* key) { c.saveData(key, g.serialize()); }

void applyOptions(Console& c, const Options& o) {
    static const float lv[] = {0.f, 0.35f, 0.65f, 1.f};
    c.audio().setLevels(lv[o.bgm], lv[o.se]);
    MessageBox::setSpeed(o.text);
}

std::string playTimeText(uint32_t frames) {
    const uint32_t minutes = static_cast<uint32_t>(frames / 59.7275 / 60);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%u:%02u", minutes / 60, minutes % 60);
    return buf;
}

}  // namespace uri::rpg
