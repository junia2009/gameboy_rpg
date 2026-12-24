// やおよろず こうりゃくぼん の そざいを かきだす (ネイティブ専用ツール)
//   ./uriboy_guide out_dir
//   out_dir/data.json      マップ・みちの ひと・ちびがみ・わざ・しるし・タイプあいしょう
//   out_dir/maps/<n>.ppm   マップ ぜんたいの え (16px = 1マス)
//   out_dir/chibi/<n>.ppm  ちびがみ (32x32, はいけいは 0xFF00FF)
//   out_dir/back/<n>.ppm   ちびがみの うしろすがた
//   out_dir/kira/<n>.ppm   きらめく ちびがみ
//   out_dir/look/<n>.ppm   ひとの すがた (16x20)
//   マップの えには ひとと でんせつを かかない (こうりゃくぼんの HTML が うえに かさねる)
// できた ファイルは tools/guide/build_guide.py が PNG と HTML に する。
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "../../carts/rpg/battle.h"
#include "../../carts/rpg/creatures.h"
#include "../../carts/rpg/bond.h"
#include "../../carts/rpg/extras.h"
#include "../../carts/rpg/game.h"
#include "../../carts/rpg/gfx.h"
#include "../../carts/rpg/musubi.h"
#include "../../carts/rpg/shade.h"
#include "../../carts/rpg/world.h"
#include "../../core/screen.h"

using namespace uri;
using namespace uri::rpg;

namespace {

constexpr Color kKey = rgb(255, 0, 255);

struct Image {
    int w, h;
    std::vector<Color> px;
};

void writePpm(const std::string& path, const Image& im) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", im.w, im.h);
    std::vector<unsigned char> row(static_cast<size_t>(im.w) * 3);
    for (int y = 0; y < im.h; ++y) {
        for (int x = 0; x < im.w; ++x) {
            const Color c = im.px[static_cast<size_t>(y * im.w + x)];
            const int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
            row[static_cast<size_t>(x * 3)] = static_cast<unsigned char>(r * 255 / 31);
            row[static_cast<size_t>(x * 3 + 1)] = static_cast<unsigned char>(g * 255 / 31);
            row[static_cast<size_t>(x * 3 + 2)] = static_cast<unsigned char>(b * 255 / 31);
        }
        std::fwrite(row.data(), 1, row.size(), f);
    }
    std::fclose(f);
}

// がめんに かいて、その いちぶを きりとる
template <class F>
Image capture(int w, int h, F&& draw) {
    Screen s;
    s.clear(kKey);
    draw(s);
    Image im{w, h, std::vector<Color>(static_cast<size_t>(w * h))};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) im.px[static_cast<size_t>(y * w + x)] = s.get(x, y);
    return im;
}

// マップ ぜんたい: 240x288 ずつ かいて つなぐ
Image renderMap(const MapDef& m) {
    const int W = m.w() * kTile, H = m.h() * kTile;
    Image im{W, H, std::vector<Color>(static_cast<size_t>(W * H))};
    GameState g;
    for (int oy = 0; oy < H; oy += kScreenH)
        for (int ox = 0; ox < W; ox += kScreenW) {
            Screen s;
            s.clear(0);
            for (int ty = oy / kTile; ty <= (oy + kScreenH) / kTile; ++ty)
                for (int tx = ox / kTile; tx <= (ox + kScreenW) / kTile; ++tx)
                    if (tx < m.w() && ty < m.h()) drawTile(s, m.at(tx, ty), tx * kTile - ox, ty * kTile - oy, 0);
            for (const auto& b : m.buildings) drawBuilding(s, b.style, b.x * kTile - ox, b.y * kTile - oy, b.w, b.h, b.doorCol);
            // あしもとの たかさ じゅんに
            struct Item { int y, kind, i; };
            std::vector<Item> items;
            for (size_t i = 0; i < m.toriis.size(); ++i) items.push_back({m.toriis[i].y + 2, 0, static_cast<int>(i)});
            for (size_t i = 0; i < m.props.size(); ++i)
                if (m.props[i].kind != PropKind::Hidden && !m.props[i].show) items.push_back({m.props[i].y, 1, static_cast<int>(i)});
            // ひとと でんせつは HTML の うえに かさねるので ここでは かかない
            std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) { return a.y < b.y; });
            for (const auto& it : items) {
                if (it.kind == 0) {
                    const auto& t = m.toriis[static_cast<size_t>(it.i)];
                    drawTorii(s, t.x * kTile - ox, t.y * kTile - oy);
                } else if (it.kind == 1) {
                    const auto& p = m.props[static_cast<size_t>(it.i)];
                    const int x = p.x * kTile - ox, y = p.y * kTile - oy;
                    if (p.kind == PropKind::Sign) drawSign(s, x, y);
                    else if (p.kind == PropKind::Stall) drawStall(s, x, y);
                    else if (p.kind == PropKind::Hokora) drawHokora(s, x, y);
                    else if (p.kind == PropKind::Treasure) drawTreasure(s, x, y, false);
                    else if (p.kind == PropKind::Gate) drawShadeGate(s, x, y, 0);
                    else drawMailbox(s, x, y);
                }
            }
            for (int y = 0; y < kScreenH && oy + y < H; ++y)
                for (int x = 0; x < kScreenW && ox + x < W; ++x)
                    im.px[static_cast<size_t>((oy + y) * W + ox + x)] = s.get(x, y);
        }
    (void)g;
    return im;
}

// ---------------------------------------------------------------- JSON
std::string esc(std::string_view s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if (c == '\n') o += "\\n";
        else o += c;
    }
    return o + "\"";
}
std::string lines(const Lines& l) {
    std::string o = "[";
    for (size_t i = 0; i < l.size(); ++i) o += (i ? "," : "") + esc(l[i]);
    return o + "]";
}
int I(auto e) { return static_cast<int>(e); }

std::string talkOf(TalkFn fn) {
    if (!fn) return "[]";
    GameState g;
    return lines(fn(g).lines);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : "guide_out";
    namespace fs = std::filesystem;
    for (const char* d : {"maps", "chibi", "back", "look", "kira", "shade"}) fs::create_directories(fs::path(out) / d);

    std::string j = "{\n";
    // タイプ
    j += "\"types\":[";
    const int T = static_cast<int>(Type::Count);
    for (int t = 0; t < T; ++t) {
        const Color c = typeColor(static_cast<Type>(t));
        char col[8];
        std::snprintf(col, sizeof col, "%02x%02x%02x", (c & 31) * 255 / 31, ((c >> 5) & 31) * 255 / 31, ((c >> 10) & 31) * 255 / 31);
        j += std::string(t ? "," : "") + "{\"name\":" + esc(typeName(static_cast<Type>(t))) + ",\"color\":\"" + col + "\",\"eff\":[";
        for (int d = 0; d < T; ++d) j += std::string(d ? "," : "") + std::to_string(effectiveness(static_cast<Type>(t), static_cast<Type>(d)));
        j += "]}";
    }
    j += "],\n";
    // わざ
    j += "\"moves\":[";
    for (int m = 0; m < I(MoveId::Count); ++m) {
        const auto& d = moveDef(static_cast<MoveId>(m));
        j += std::string(m ? "," : "") + "{\"name\":" + esc(d.name) + ",\"type\":" + std::to_string(I(d.type)) +
             ",\"power\":" + std::to_string(d.power) + ",\"acc\":" + std::to_string(d.accuracy) +
             ",\"effect\":" + std::to_string(I(d.effect)) + ",\"note\":" + esc(moveNote(d)) + "}";
    }
    j += "],\n";
    // どうぐ
    j += "\"items\":[";
    for (int i = 0; i < kItemCount; ++i) {
        const auto& d = itemDef(static_cast<ItemId>(i));
        j += std::string(i ? "," : "") + "{\"name\":" + esc(d.name) + ",\"desc\":" + esc(d.desc) +
             ",\"price\":" + std::to_string(d.price) + ",\"badges\":" + std::to_string(d.badges) + "}";
    }
    j += "],\n";
    // ちびがみ
    j += "\"species\":[";
    for (int s = 0; s < I(SpeciesId::Count); ++s) {
        const auto sp = static_cast<SpeciesId>(s);
        const auto& d = speciesDef(sp);
        j += std::string(s ? "," : "") + "\n{\"name\":" + esc(d.name) + ",\"no\":" + std::to_string(zukanNo(sp)) +
             ",\"type\":" + std::to_string(I(d.type)) + ",\"hp\":" + std::to_string(d.hp) + ",\"atk\":" + std::to_string(d.atk) +
             ",\"def\":" + std::to_string(d.def) + ",\"spd\":" + std::to_string(d.spd) + ",\"exp\":" + std::to_string(d.baseExp) +
             ",\"about\":" + esc(d.about) + ",\"evolves\":" + std::to_string(I(d.evolvesTo)) +
             ",\"evolveLv\":" + std::to_string(d.evolveLevel) + ",\"learn\":[";
        for (size_t k = 0; k < d.learn.size(); ++k)
            j += std::string(k ? "," : "") + "[" + std::to_string(d.learn[k].level) + "," + std::to_string(I(d.learn[k].move)) + "]";
        j += "]}";
        writePpm(out + "/chibi/" + std::to_string(s) + ".ppm", capture(32, 32, [&](Screen& sc) { drawChibi(sc, sp, 0, 0, 1); }));
        writePpm(out + "/back/" + std::to_string(s) + ".ppm", capture(32, 32, [&](Screen& sc) { drawChibiBack(sc, sp, 0, 0, 1); }));
        writePpm(out + "/kira/" + std::to_string(s) + ".ppm",
                 capture(32, 32, [&](Screen& sc) { drawChibi(sc, sp, 0, 0, 1, false, kClear, 1 << 20, true); }));
    }
    j += "],\n";
    // ひとの すがた
    for (int l = 0; l < I(Look::Count); ++l)
        writePpm(out + "/look/" + std::to_string(l) + ".ppm",
                 capture(16, 20, [&](Screen& sc) { drawPersonBig(sc, static_cast<Look>(l), 0, 0, 1, false); }));
    // みちの ひと
    j += "\"trainers\":[";
    for (int t = 0; t <= kTrainerMinamo5 + 2; ++t) {
        const auto& d = trainerDef(t);
        j += std::string(t ? "," : "") + "\n{\"name\":" + esc(d.name) + ",\"sight\":" + std::to_string(d.sight) +
             ",\"reward\":" + std::to_string(d.reward) + ",\"prize\":" + esc(d.prize) + ",\"lose\":" + esc(d.lose) +
             ",\"before\":" + lines(d.before) + ",\"after\":" + lines(d.after) + ",\"team\":[";
        for (size_t k = 0; k < d.team.size(); ++k)
            j += std::string(k ? "," : "") + "[" + std::to_string(I(d.team[k].species)) + "," + std::to_string(d.team[k].level) + "]";
        j += "]}";
    }
    j += "],\n";
    // しるし
    j += "\"badges\":[";
    for (size_t b = 0; b < badges().size(); ++b)
        j += std::string(b ? "," : "") + "{\"trainer\":" + std::to_string(badges()[b].trainer) + ",\"name\":" +
             esc(badges()[b].name) + ",\"type\":" + std::to_string(I(badges()[b].type)) + "}";
    j += "],\n";
    // せいかく と おまもり
    j += "\"natures\":[";
    for (int k = 0; k < kNatureCount; ++k) {
        const auto& n = natureDef(k);
        j += std::string(k ? "," : "") + "[" + esc(n.name) + "," + std::to_string(n.atk) + "," + std::to_string(n.def) + "," + std::to_string(n.spd) + "]";
    }
    j += "],\n\"charms\":[";
    for (int k = 1; k < kCharmCount; ++k) {
        const auto& n = charmDef(static_cast<CharmId>(k));
        j += std::string(k > 1 ? "," : "") + "[" + esc(n.name) + "," + esc(n.desc) + "," + std::to_string(n.price) + "]";
    }
    j += "],\n\"leaderCharms\":[";
    for (size_t k = 0; k < leaderCharms().size(); ++k)
        j += std::string(k ? "," : "") + "[" + std::to_string(leaderCharms()[k].trainer) + "," + std::to_string(I(leaderCharms()[k].charm)) + "]";
    j += "],\n\"dayCharms\":[";
    for (int k = 0; k < 7; ++k) j += std::string(k ? "," : "") + std::to_string(I(charmOfDay(k)));
    j += "],\n";
    // おねがいごと
    j += "\"quests\":[";
    for (size_t k = 0; k < quests().size(); ++k) {
        const auto& q = quests()[k];
        j += std::string(k ? "," : "") + "\n{\"title\":" + esc(q.title) + ",\"goal\":" + esc(q.goal) + ",\"map\":" + std::to_string(I(q.map)) +
             ",\"x\":" + std::to_string(q.x) + ",\"y\":" + std::to_string(q.y) + ",\"look\":" + std::to_string(I(q.look)) +
             ",\"ask\":" + lines(q.ask) + ",\"prize\":" + esc(itemDef(q.prize).name) + ",\"prizeN\":" + std::to_string(q.prizeN) +
             ",\"money\":" + std::to_string(q.money) + "}";
    }
    j += "],\n";
    // つづら
    j += "\"treasures\":[";
    for (size_t k = 0; k < treasures().size(); ++k) {
        const auto& q = treasures()[k];
        j += std::string(k ? "," : "") + "{\"map\":" + std::to_string(I(q.map)) + ",\"x\":" + std::to_string(q.x) + ",\"y\":" + std::to_string(q.y) +
             ",\"what\":" + esc(q.count > 0 ? std::string(itemDef(q.item).name) + " x" + std::to_string(q.count) : std::to_string(q.money) + "もん") + "}";
    }
    j += "],\n";
    // さいせん
    j += "\"rematches\":[";
    {
        bool f = true;
        for (int id : {kTrainerMizuki, kTrainerHomura, kTrainerRaizou, kTrainerKanae, kTrainerSoramaru, kTrainerShizuri, kTrainerYoi, kTrainerAsahi, kTrainerMinamo5}) {
            j += std::string(f ? "" : ",") + "{\"trainer\":" + std::to_string(id) + ",\"team\":[";
            const auto team = rematchTeam(id);
            for (size_t k = 0; k < team.size(); ++k)
                j += std::string(k ? "," : "") + "[" + std::to_string(I(team[k].species)) + "," + std::to_string(team[k].level) + "]";
            j += "]}";
            f = false;
        }
    }
    j += "],\n";
    // とうの ごほうび
    j += "\"tower\":[";
    for (int f = kTowerRest; f <= kTowerRest * 6; f += kTowerRest)
        j += std::string(f > kTowerRest ? "," : "") + "[" + std::to_string(f) + "," + esc(itemDef(towerPrize(f).item).name) + "," + std::to_string(towerPrize(f).count) + "]";
    j += "],\n";
    // じかんで あらわれる おきゃくさん [マップ, じかんたい, ちびがみ, Lv, Lv]
    j += "\"guests\":[";
    for (size_t k = 0; k < todGuests().size(); ++k) {
        const auto& q = todGuests()[k];
        j += std::string(k ? "," : "") + "[" + std::to_string(I(q.map)) + "," + std::to_string(I(q.tod)) + "," + std::to_string(I(q.species)) +
             "," + std::to_string(q.minLevel) + "," + std::to_string(q.maxLevel) + "]";
    }
    j += "],\n";
    // マップ
    j += "\"maps\":[";
    for (int mi = 0; mi < I(MapId::Count); ++mi) {
        const MapDef& m = mapDef(static_cast<MapId>(mi));
        writePpm(out + "/maps/" + std::to_string(mi) + ".ppm", renderMap(m));
        j += std::string(mi ? "," : "") + "\n{\"name\":" + esc(m.name) + ",\"w\":" + std::to_string(m.w()) +
             ",\"h\":" + std::to_string(m.h()) + ",\"indoor\":" + (m.indoor ? "true" : "false") + ",\"npcs\":[";
        for (size_t k = 0; k < m.npcs.size(); ++k) {
            const auto& n = m.npcs[k];
            j += std::string(k ? "," : "") + "{\"x\":" + std::to_string(n.x) + ",\"y\":" + std::to_string(n.y) +
                 ",\"look\":" + std::to_string(I(n.look)) + ",\"trainer\":" + std::to_string(n.trainer) +
                 ",\"cond\":" + (n.show ? "true" : "false") + ",\"talk\":" + (n.trainer >= 0 ? "[]" : talkOf(n.talk)) + "}";
        }
        j += "],\"props\":[";
        for (size_t k = 0; k < m.props.size(); ++k) {
            const auto& p = m.props[k];
            j += std::string(k ? "," : "") + "{\"x\":" + std::to_string(p.x) + ",\"y\":" + std::to_string(p.y) +
                 ",\"kind\":" + std::to_string(I(p.kind)) + ",\"text\":" + talkOf(p.read) + ",\"treasure\":" + std::to_string(p.treasure) + "}";
        }
        j += "],\"warps\":[";
        bool first = true;
        auto link = [&](int x, int y, MapId to) {
            j += std::string(first ? "" : ",") + "{\"x\":" + std::to_string(x) + ",\"y\":" + std::to_string(y) +
                 ",\"to\":" + std::to_string(I(to)) + "}";
            first = false;
        };
        for (const auto& w : m.warps) link(w.x, w.y, w.to);
        for (const auto& e : m.exits) link(e.x, e.y, e.to);
        for (const auto& b : m.buildings)
            if (b.to != MapId::Count) link(b.x + b.doorCol, b.y + b.h - 1, b.to);
        j += "],\"enc\":[";
        for (size_t k = 0; k < m.encounters.size(); ++k) {
            const auto& e = m.encounters[k];
            j += std::string(k ? "," : "") + "[" + std::to_string(I(e.species)) + "," + std::to_string(e.minLevel) + "," +
                 std::to_string(e.maxLevel) + "," + std::to_string(e.weight) + "]";
        }
        // じっさいに でる わりあい: じかんたいごとに [ちびがみ, Lv, Lv, おもさ] (そらの ない ばしょは いつも おなじ)
        j += "],\"sky\":" + std::string(hasSky(static_cast<MapId>(mi)) ? "true" : "false") + ",\"encTod\":[";
        for (int t = 0; t < 4; ++t) {
            j += t ? ",[" : "[";
            const auto table = encountersAt(static_cast<MapId>(mi), static_cast<Tod>(t));
            for (size_t k = 0; k < table.size(); ++k)
                j += std::string(k ? "," : "") + "[" + std::to_string(I(table[k].species)) + "," + std::to_string(table[k].minLevel) + "," +
                     std::to_string(table[k].maxLevel) + "," + std::to_string(table[k].weight) + "]";
            j += "]";
        }
        j += "],\"legends\":[";
        for (size_t k = 0; k < m.legends.size(); ++k) {
            const auto& L = m.legends[k];
            j += std::string(k ? "," : "") + "{\"x\":" + std::to_string(L.x) + ",\"y\":" + std::to_string(L.y) +
                 ",\"species\":" + std::to_string(I(L.species)) + ",\"level\":" + std::to_string(L.level) +
                 ",\"text\":" + talkOf(L.talk) + "}";
        }
        j += "]}";
    }
    j += "]\n}\n";
    // かげの まき: みどころの がめん (かけら 3つと もんばん)
    {
        for (int stage = 0; stage < 2; ++stage) {
        const ShadeSim m(stage);
        std::vector<float> cams;
        for (int x = 0; x < m.width(); ++x)
            for (int y = 0; y < ShadeSim::kRows; ++y)
                if (m.at(x, y) == 'S') cams.push_back(x * 16.f - (cams.size() == 1 ? 190 : 120));
        cams.push_back(m.arena * 16.f - 10);
        for (size_t k = 0; k < cams.size(); ++k) {
            auto s = std::make_unique<Screen>();
            drawShadeWorld(*s, m, cams[k], 40, false);
            Image im{kScreenW, 170, {}};
            for (int y = 0; y < im.h; ++y)
                for (int x = 0; x < im.w; ++x) im.px.push_back(s->get(x, y + 100));
            writePpm(out + "/shade/" + std::to_string(stage * 4 + static_cast<int>(k)) + ".ppm", im);
        }
        }
        // とう (たて) と かえりみち
        const ShadeSim tw(2), home(3);
        std::vector<float> tops;
        for (int y = tw.height() - 1; y >= 0; --y)
            for (int x = 0; x < tw.width(); ++x)
                if (tw.at(x, y) == 'S') tops.push_back(y * 16.f - 100);
        ShadeSim sun = tw;
        sun.boss = ShadeSim::Boss::Idle;
        sun.torches[0].lit = true;
        for (int k = 0; k < 5; ++k) {
            auto s = std::make_unique<Screen>();
            if (k < 3) drawShadeWorld(*s, tw, 0, 40, false, std::max(0.f, tops[static_cast<size_t>(k)]));
            else if (k == 3) drawShadeWorld(*s, sun, 0, 40, false, 0);
            else drawShadeWorld(*s, home, 1840, 40, false);
            const int from = k < 3 ? 34 : k == 3 ? 60 : 100;
            Image im{kScreenW, 170, {}};
            for (int y = 0; y < im.h; ++y)
                for (int x = 0; x < im.w; ++x) im.px.push_back(s->get(x, y + from));
            writePpm(out + "/shade/" + std::to_string(8 + k) + ".ppm", im);
        }
    }

    // むすびの まき: いとむすびの れい (もんだい・とちゅう・こたえ)
    for (int k = 0; k < 3; ++k) {
        ThreadBoard b(1);
        for (int i = 0; i < (k == 0 ? 0 : k == 1 ? 2 : b.colors()); ++i) b.help();
        auto s = std::make_unique<Screen>();
        s->clear(hex(0xF8E0C8));
        drawThreads(*s, b, 10, 10, 26, 0);
        Image im{150, 150, {}};
        for (int y = 0; y < im.h; ++y)
            for (int x = 0; x < im.w; ++x) im.px.push_back(s->get(x, y));
        writePpm(out + "/shade/" + std::to_string(13 + k) + ".ppm", im);
    }

    FILE* f = std::fopen((out + "/data.json").c_str(), "wb");
    std::fwrite(j.data(), 1, j.size(), f);
    std::fclose(f);
    std::printf("guide data -> %s\n", out.c_str());
    return 0;
}
