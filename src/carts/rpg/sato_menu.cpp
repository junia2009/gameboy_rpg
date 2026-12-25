// やおよろず: さとの ちょうめん (いまの こと・すむ こ・たてもの・にっき)
#include <algorithm>

#include "../../core/console.h"
#include "../../core/theme.h"
#include "bond.h"
#include "sato.h"
#include "ui.h"

namespace uri::rpg {
namespace {
const char* const kTabs[] = {"いま", "すむ こ", "たてもの", "にっき"};
constexpr int kPickRows = 9;
constexpr int kTopY = 34;

// 18もじで くぎった ぎょう
std::vector<std::string> wrap(const GameState& g, const std::string& t) {
    std::vector<std::string> v;
    for (const auto& p : satoSay(g, {t})) {
        const size_t n = p.find('\n');
        v.push_back(p.substr(0, n));
        if (n != std::string::npos) v.push_back(p.substr(n + 1));
    }
    return v;
}
struct Row { std::string t; bool head; };
std::vector<Row> diary(const GameState& g) {
    std::vector<Row> v;
    int day = -1;
    const auto& n = g.sato.notes;
    for (size_t i = n.size(); i-- > 0;) {
        if (n[i].day != day) {
            day = n[i].day;
            v.push_back({"さとの " + std::to_string(day) + "にちめ", true});
        }
        for (const auto& l : wrap(g, satoNoteText(g, n[i]))) v.push_back({l, false});
    }
    return v;
}
constexpr int kDiaryRows = 15;
}  // namespace

void SatoMenu::open(int page, int plot) {
    page_ = page;
    plot_ = plot;
    sel_ = top_ = noteT_ = 0;
    pick_ = back_ = false;
    changed = false;
}

void SatoMenu::say(Console& c, const std::string& t, bool good) {
    note_ = t;
    noteT_ = 110;
    c.audio().play(good ? uri::sfx::confirm() : uri::sfx::buzz());
}

std::vector<std::pair<bool, int>> SatoMenu::pickList(const GameState& g) const {
    std::vector<std::pair<bool, int>> v;
    for (int i = 0; i < static_cast<int>(g.box.size()); ++i) v.push_back({false, i});
    for (int i = 0; i < static_cast<int>(g.party.size()); ++i) v.push_back({true, i});
    return v;
}

bool SatoMenu::update(Console& c, GameState& g) {
    Input& in = c.input();
    SatoState& s = g.sato;
    if (noteT_ > 0) --noteT_;
    auto cur = [&] { c.audio().play(uri::sfx::cursor()); };
    const int n = static_cast<int>(s.mates.size());

    if (pick_) {  // よぶ こを えらぶ
        const auto v = pickList(g);
        const int m = static_cast<int>(v.size());
        if (in.pressed(kB) || m == 0) { pick_ = false; sel_ = n; c.audio().play(uri::sfx::cancel()); return false; }
        if (in.repeat(kUp)) { sel_ = (sel_ + m - 1) % m; cur(); }
        if (in.repeat(kDown)) { sel_ = (sel_ + 1) % m; cur(); }
        if (in.repeat(kLeft)) { sel_ = std::max(0, sel_ - kPickRows); cur(); }
        if (in.repeat(kRight)) { sel_ = std::min(m - 1, sel_ + kPickRows); cur(); }
        sel_ = std::min(sel_, m - 1);
        top_ = std::clamp(top_, std::max(0, sel_ - kPickRows + 1), sel_);
        if (!in.pressed(kA)) return false;
        const auto [party, i] = v[static_cast<size_t>(sel_)];
        if (n >= s.room()) { say(c, "いまは いっぱい。たてものを ふやそう", false); return false; }
        if (party) {
            int alive = 0;
            for (size_t k = 0; k < g.party.size(); ++k) alive += static_cast<int>(k) != i && !g.party[k].fainted();
            if (alive == 0) { say(c, "てもちの さいごの こは つれていこう", false); return false; }
        }
        auto& from = party ? g.party : g.box;
        Chibi m2 = from[static_cast<size_t>(i)];
        from.erase(from.begin() + i);
        m2.heal();
        const std::string name(m2.name());
        s.mates.push_back({m2, 0, -1, 0});
        satoNote(g, 3, name);
        pick_ = false;
        sel_ = n;
        top_ = 0;
        changed = true;
        say(c, name + "が すみはじめた！", true);
        return false;
    }
    if (back_) {  // おやしろへ もどす?
        if (in.pressed(kB)) { back_ = false; c.audio().play(uri::sfx::cancel()); return false; }
        if (!in.pressed(kA)) return false;
        back_ = false;
        if (sel_ >= n) return false;
        if (s.main < kSatoWaitShige || s.main == kSatoWarm || s.main == kSatoLost || s.main == kSatoStorm || (s.ev != kEvNone && s.ev != kEvGuest && s.ev != kEvDish && s.ev != kEvFever && s.ev != kEvBoar)) {
            say(c, "いまは だいじな ようじが あるみたい", false);
            return false;
        }
        const bool toBox = static_cast<int>(g.box.size()) < kBoxMax;
        if (!toBox && static_cast<int>(g.party.size()) >= kPartyMax) { say(c, "おやしろも てもちも いっぱいだ", false); return false; }
        const Chibi m = s.mates[static_cast<size_t>(sel_)].c;
        (toBox ? g.box : g.party).push_back(m);
        s.mates.erase(s.mates.begin() + sel_);
        for (auto& q : s.mates) {
            if (q.pal == sel_) q.pal = -1, q.kind = 0;
            else if (q.pal > sel_) --q.pal;
        }
        satoNote(g, 50, std::string(m.name()));
        changed = true;
        say(c, std::string(m.name()) + (toBox ? "は おやしろへ" : "は てもちへ"), true);
        return false;
    }
    if (in.pressed(kB) || in.pressed(kStart)) { c.audio().play(uri::sfx::cancel()); return true; }
    if (plot_ < 0 && (in.pressed(kLeft) || in.pressed(kRight))) {
        page_ = (page_ + (in.pressed(kRight) ? 1 : 3)) % 4;
        sel_ = top_ = 0;
        cur();
        return false;
    }
    switch (page_) {
        case Mates: {
            const int rows = n + (n < kSatoMates && s.main >= kSatoInvite ? 1 : 0);
            if (rows == 0) break;
            if (in.repeat(kUp)) { sel_ = (sel_ + rows - 1) % rows; cur(); }
            if (in.repeat(kDown)) { sel_ = (sel_ + 1) % rows; cur(); }
            sel_ = std::min(sel_, rows - 1);
            if (!in.pressed(kA)) break;
            if (sel_ < n) { back_ = true; c.audio().play(uri::sfx::confirm()); break; }
            if (n >= s.room()) { say(c, "いまは いっぱい。たてものを ふやそう", false); break; }
            pick_ = true;
            sel_ = top_ = 0;
            c.audio().play(uri::sfx::confirm());
            break;
        }
        case Build: {
            const int rows = kHouseCount - 1;
            if (in.repeat(kUp)) { sel_ = (sel_ + rows - 1) % rows; cur(); }
            if (in.repeat(kDown)) { sel_ = (sel_ + 1) % rows; cur(); }
            if (!in.pressed(kA)) break;
            const int k = sel_ + 1;
            if (s.main < kSatoBuild) { say(c, "だいくさんが きたら たてられる", false); break; }
            bool have = false, busy = false;
            for (int p : s.plot) { have = have || p == k; busy = busy || p >= kSatoWork; }
            if (have) { say(c, "もう たっている", false); break; }
            if (busy) { say(c, "いまの こうじが おわってから", false); break; }
            if (!satoCanBuild(g, k)) { say(c, "ざいりょうが たりない", false); break; }
            if (plot_ < 0) { say(c, "あきちの くいの まえで えらぼう", false); break; }
            s.wood -= satoHouseDef(k).wood;
            s.stone -= satoHouseDef(k).stone;
            s.plot[plot_] = k + kSatoWork;
            if (s.main == kSatoBuild) s.main = kSatoWaitBuild;
            satoNote(g, 7, satoHouseDef(k).name);
            changed = true;
            c.audio().play(uri::rpg::sfx::save());
            return true;
        }
        case Diary: {
            const int m = std::max(0, static_cast<int>(diary(g).size()) - kDiaryRows);
            if (in.repeat(kUp) && top_ > 0) { --top_; cur(); }
            if (in.repeat(kDown) && top_ < m) { ++top_; cur(); }
            break;
        }
        default: break;
    }
    return false;
}

void SatoMenu::draw(Screen& s, const GameState& g, uint32_t frame) const {
    const SatoState& st = g.sato;
    s.gradientV(0, 0, kScreenW, kScreenH, hex(0xE8F0D0), hex(0xC0D0A0));
    if (plot_ >= 0) s.text(12, 10, "この あきちに なにを たてる？", hex(0x3A4A28), hex(0xF8FFE8));
    else
        for (int i = 0; i < 4; ++i) {
            const bool on = i == page_;
            s.roundRect(5 + i * 58, 6, 56, 20, on ? hex(0xF8F0D8) : hex(0xA8B888), hex(0x5A6A40));
            s.text(5 + i * 58 + (56 - Screen::textWidth(kTabs[i])) / 2, 12, kTabs[i], on ? hex(0x4A3A20) : hex(0x405030), kClear);
        }
    const Color sub = hex(0x807868);
    const int n = static_cast<int>(st.mates.size());
    ui::window(s, 4, kTopY - 4, kScreenW - 8, kScreenH - kTopY - 24);
    const int x = 16;
    if (pick_) {
        s.text(x, kTopY + 6, "だれを よぶ？", hex(0x8A6A48), kClear);
        const auto v = pickList(g);
        for (int r = 0; r < kPickRows; ++r) {
            const int i = top_ + r;
            if (i >= static_cast<int>(v.size())) break;
            const Chibi& m = v[static_cast<size_t>(i)].first ? g.party[static_cast<size_t>(v[static_cast<size_t>(i)].second)] : g.box[static_cast<size_t>(v[static_cast<size_t>(i)].second)];
            const int y = kTopY + 24 + r * 14;
            if (i == sel_) { s.fillRect(10, y - 3, kScreenW - 20, 14, hex(0xF8E0B0)); ui::cursor(s, 13, y, frame); }
            s.text(26, y, m.name(), ui::kText, kClear);
            if (m.kira) ui::star(s, 28 + Screen::textWidth(m.name()), y);
            s.text(118, y, satoJob(m.def().type), hex(0x607040), kClear);
            const char* const w = v[static_cast<size_t>(i)].first ? "てもち" : "やしろ";
            s.text(kScreenW - 16 - Screen::textWidth(w), y, w, sub, kClear);
        }
        if (sel_ < static_cast<int>(v.size())) {
            const auto [party, i] = v[static_cast<size_t>(sel_)];
            const Chibi& m = party ? g.party[static_cast<size_t>(i)] : g.box[static_cast<size_t>(i)];
            const int y = kTopY + 154;
            s.hline(12, y, kScreenW - 24, hex(0xD8C8B0));
            drawChibi(s, m.species, 18, y + 6, 1, false, kClear, 1 << 20, m.kira);
            s.text(58, y + 8, std::string(m.name()) + "  Lv" + std::to_string(m.level), ui::kText, kClear);
            s.text(58, y + 22, std::string("せいかく: ") + natureDef(m.nature).name, sub, kClear);
        }
    } else if (page_ == Now) {
        s.text(x, kTopY + 6, st.name.empty() ? "なまえの ない さと" : st.name + "の さと", hex(0x4A3A20), hex(0xE8DCC0));
        s.text(x, kTopY + 22, "さとの " + std::to_string(st.day) + "にちめ" + (satoRain(g) ? "  あめ" : ""), sub, kClear);
        s.text(x, kTopY + 42, "いま する こと", hex(0xC05030), kClear);
        int y = kTopY + 57;
        for (const auto& l : wrap(g, satoGoal(g))) { s.text(x, y, l, ui::kText, kClear); y += 14; }
        y = kTopY + 136;
        s.hline(12, y - 8, kScreenW - 24, hex(0xD8C8B0));
        const std::pair<const char*, int> r[] = {{"き", st.wood}, {"いし", st.stone}, {"みのり", st.food}};
        for (int i = 0; i < 3; ++i) {
            s.text(x + i * 68, y, r[i].first, sub, kClear);
            s.text(x + i * 68, y + 13, std::to_string(r[i].second), ui::kText, kClear);
        }
        s.text(x, y + 34, "すむ こ " + std::to_string(n) + "/" + std::to_string(st.room()), ui::kText, kClear);
        s.text(x + 104, y + 34, "たてもの " + std::to_string(st.houses()) + "/6", ui::kText, kClear);
        s.text(x, y + 50, "むかしの もの " + std::to_string(satoDigCount(st.relics)) + "/6", ui::kText, kClear);
    } else if (page_ == Mates) {
        s.text(x, kTopY + 6, "さとに すむ こ  " + std::to_string(n) + "/" + std::to_string(st.room()), hex(0x8A6A48), kClear);
        const int rows = n + (n < kSatoMates && st.main >= kSatoInvite ? 1 : 0);
        for (int i = 0; i < rows; ++i) {
            const int y = kTopY + 22 + i * 21;
            if (i == sel_) { s.fillRect(10, y - 2, kScreenW - 20, 20, hex(0xF8E0B0)); ui::cursor(s, 13, y + 4, frame); }
            if (i == n) { s.text(26, y + 4, "・ちびがみを よぶ・", hex(0x508040), kClear); continue; }
            const SatoMate& m = st.mates[static_cast<size_t>(i)];
            s.text(26, y, m.c.name(), ui::kText, kClear);
            s.text(26, y + 9, satoJob(m.c.def().type), hex(0x607040), kClear);
            drawHearts(s, 112, y, hearts(m.c));
            const std::string d = std::to_string(m.days) + "にち";
            s.text(kScreenW - 16 - Screen::textWidth(d), y, d, sub, kClear);
            if (m.pal >= 0 && m.pal < n) s.text(112, y + 9, std::string(m.kind == 2 ? "ライバル " : "なかよし ") + std::string(st.mates[static_cast<size_t>(m.pal)].c.name()), m.kind == 2 ? hex(0xC05030) : hex(0xC05080), kClear);
        }
        if (rows == 0) s.text(x, kTopY + 30, "まだ だれも すんで いない", sub, kClear);
    } else if (page_ == Build) {
        s.text(x, kTopY + 6, "き " + std::to_string(st.wood) + "  いし " + std::to_string(st.stone), hex(0x8A6A48), kClear);
        for (int k = 1; k < kHouseCount; ++k) {
            const int y = kTopY + 24 + (k - 1) * 18;
            const auto& d = satoHouseDef(k);
            if (sel_ == k - 1) { s.fillRect(10, y - 4, kScreenW - 20, 17, hex(0xF8E0B0)); ui::cursor(s, 13, y, frame); }
            bool have = false, work = false;
            for (int p : st.plot) { have = have || p == k; work = work || p == k + kSatoWork; }
            s.text(26, y, d.name, ui::kText, kClear);
            const std::string w = have ? "できた" : work ? "こうじちゅう" : "き" + std::to_string(d.wood) + " いし" + std::to_string(d.stone);
            s.text(kScreenW - 16 - Screen::textWidth(w), y, w, have ? hex(0x508040) : work ? hex(0xC07020) : st.wood >= d.wood && st.stone >= d.stone ? ui::kText : hex(0xB0A098), kClear);
        }
        s.hline(12, kTopY + 138, kScreenW - 24, hex(0xD8C8B0));
        s.text(x, kTopY + 150, satoHouseDef(sel_ + 1).desc, ui::kText, kClear, 16);
    } else {
        const auto v = diary(g);
        for (int r = 0; r < kDiaryRows && top_ + r < static_cast<int>(v.size()); ++r) {
            const auto& q = v[static_cast<size_t>(top_ + r)];
            s.text(q.head ? x - 4 : x, kTopY + 8 + r * 14, q.head ? "◆ " + q.t : q.t, q.head ? hex(0xC05030) : ui::kText, kClear);
        }
        if (v.empty()) s.text(x, kTopY + 30, "まだ なにも かいて いない", sub, kClear);
        if (static_cast<int>(v.size()) > kDiaryRows) s.text(kScreenW - 26, kTopY + 8 + (kDiaryRows - 1) * 14, top_ + kDiaryRows < static_cast<int>(v.size()) ? "▼" : "▲", ui::kAccent, kClear);
    }
    const char* const help = pick_ ? "A:よぶ  B:もどる" : plot_ >= 0 ? "A:たてる  B:やめる" : page_ == Diary ? "↑↓:よむ  ←→:ページ  B:とじる" : "←→:ページ  A:えらぶ  B:とじる";
    s.text(12, kScreenH - 16, help, hex(0x506038), kClear);
    if (back_ && sel_ < n) {
        ui::window(s, 24, 112, kScreenW - 48, 56);
        s.text(38, 126, std::string(st.mates[static_cast<size_t>(sel_)].c.name()) + "を", ui::kText, kClear);
        s.text(38, 138, "おやしろへ もどしますか？", ui::kText, kClear);
        s.text(38, 152, "A:はい  B:いいえ", sub, kClear);
    }
    if (noteT_ > 0) {
        const int w = Screen::textWidth(note_) + 20;
        ui::window(s, (kScreenW - w) / 2, 230, w, 28);
        s.text((kScreenW - w) / 2 + 10, 240, note_, ui::kText, kClear);
    }
}

}  // namespace uri::rpg
