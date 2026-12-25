// やおよろず: しれんの つづき (かね・かぜ・ゆき・よる・ひかり)。よびだすのは trial.cpp
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "trial.h"
#include "ui.h"

namespace uri::rpg {

namespace {
constexpr int kDX[] = {0, 1, 0, -1}, kDY[] = {-1, 0, 1, 0};  // うえ みぎ した ひだり
const char* const kDirName[] = {"うえ", "みぎ", "した", "ひだり"};

bool node(char c) { return c == '(' || c == ')' || c == '['; }
bool cover(char c) { return c == '/' || c == '|'; }

// みぞ: d の むきに はいって きた てつが でて いく むき。つながって いなければ -1
int through(char c, int rot, int d) {
    const int from = (d + 2) % 4;
    if (c == ')') return rot % 2 == d % 2 ? d : -1;
    const int a = rot % 4, b = (rot + 1) % 4;  // まがりかど: a と b を つなぐ
    return from == a ? b : from == b ? a : -1;
}
}  // namespace

void TrialState::enterMore() {
    const MapDef& m = mapDef(map);
    for (int y = 0; y < m.h(); ++y)
        for (int x = 0; x < m.w(); ++x) {
            const char c = m.at(x, y);
            const int k = key(x, y);
            if (node(c)) part[k] = (x / 2 * 3 + y / 2) % 4;
            if (c == '@' || c == '&' || c == '%') part[k] = c == '&' ? 1 : c == '%' ? 2 : 0;
            if (c == '6') men.push_back(k);
        }
    if (kind == TrialKind::Metal && open && done) bridge = goal = true;
    if (kind == TrialKind::Light) relight();
}

void TrialState::relight() {
    const MapDef& m = mapDef(map);
    ray.clear();
    beam.clear();
    int x = -1, y = -1, d = 1;
    for (int j = 0; j < m.h(); ++j)
        for (int i = 0; i < m.w(); ++i)
            if (m.at(i, j) == '{') x = i, y = j;
    if (x < 0) return;
    ray.push_back(key(x, y));
    for (int n = 0; n < 300; ++n) {
        x += kDX[d];
        y += kDY[d];
        const char c = m.at(x, y);
        const int k = key(x, y);
        if (tileSolid(c) || (c == '$' && !helped) || c == '7' || c == 'q' || c == 'x') {
            ray.push_back(k);
            return;
        }
        ray.push_back(k);
        beam.insert(k);
        if (c == '9') {
            goal = true;
            return;
        }
        if (const auto it = part.find(k); it != part.end() && it->second > 0) {
            static const int slash[] = {1, 0, 3, 2}, back[] = {3, 2, 1, 0};
            d = it->second == 1 ? slash[d] : back[d];
        }
    }
}

bool TrialState::solidMore(char c, int x, int y) const {
    const int k = key(x, y);
    if (std::find(men.begin(), men.end(), k) != men.end()) return true;
    switch (c) {
        case '!': return beam.count(k) == 0;
        case '-': return !bridge;
        case '+': return true;  // かぜに のる ときは trialGlide
        case '5': case ';': case '$': return !helped;
        case '6': case '8': case '/': case '|': return false;
        case '(': case ')': case '[': case '<': case '>': case '?': case '7': case '9': case '{': case '@': case '&': case '%': return true;
        default: return false;
    }
}

// かぜに のる・こおりを すべる。とぶ ときは n に マスの かず
bool trialGlide(const TrialState& st, int& x, int& y, int dx, int dy, int& n) {
    const MapDef& m = mapDef(st.map);
    if (st.kind == TrialKind::Wind) {
        if (m.at(x + dx, y + dy) != '+' && m.at(x + dx, y + dy) != '5') return false;
        if (dx != kDX[st.wind] || dy != kDY[st.wind]) return false;
        int a = x + dx, b = y + dy;
        n = 1;
        while (m.at(a, b) == '+' || (st.helped && m.at(a, b) == '5')) a += dx, b += dy, ++n;
        if (m.at(a, b) != 'f') return false;  // むこうに おりる ところが ない
        x = a;
        y = b;
        return true;
    }
    if (st.kind == TrialKind::Snow) {
        auto ice = [&](int a, int b) { const char c = m.at(a, b); return c == 'I' || c == ';' || c == '6'; };
        auto wall = [&](int a, int b) { const char c = m.at(a, b); return tileSolid(c) || c == 'x' || st.solid(c, a, b); };
        int a = x + dx, b = y + dy;
        if (!ice(a, b) || wall(a, b)) return false;
        n = 1;
        while (ice(a, b) && !wall(a + dx, b + dy)) a += dx, b += dy, ++n;
        x = a;
        y = b;
        return true;
    }
    return false;
}

// ---------------------------------------------------------------- つきの あかり
namespace {
struct Moon { std::array<std::array<int, 2>, 4> p; int n; int phase; };
// マスで かいた みちを いったり きたり
const std::vector<Moon>& moons() {
    static const std::vector<Moon> v = {
        {{{{7, 18}, {7, 16}, {3, 16}}}, 3, 0},
        {{{{4, 14}, {4, 12}, {9, 12}}}, 3, 60},
        {{{{11, 13}, {11, 10}, {8, 10}, {7, 9}}}, 4, 150},
        {{{{11, 18}, {13, 18}, {13, 15}}}, 3, 100},
    };
    return v;
}
constexpr int kMoonR = 27, kMoonStep = 36, kMoonWait = 50;  // はんけい・1マスの フレーム・はしで やすむ
}  // namespace
int trialMoons() { return static_cast<int>(moons().size()); }
void trialMoon(uint32_t t, int i, int& px, int& py) {
    const Moon& m = moons()[static_cast<size_t>(i)];
    int len = 0;
    for (int k = 1; k < m.n; ++k) len += std::abs(m.p[static_cast<size_t>(k)][0] - m.p[static_cast<size_t>(k - 1)][0]) + std::abs(m.p[static_cast<size_t>(k)][1] - m.p[static_cast<size_t>(k - 1)][1]);
    const int go = len * kMoonStep, all = (go + kMoonWait) * 2;
    int u = static_cast<int>((t + static_cast<uint32_t>(m.phase)) % static_cast<uint32_t>(all));
    if (u >= go + kMoonWait) u = go - std::min(go, u - go - kMoonWait);
    u = std::min(u, go);
    for (int k = 1; k < m.n; ++k) {
        const auto &a = m.p[static_cast<size_t>(k - 1)], &b = m.p[static_cast<size_t>(k)];
        const int d = (std::abs(b[0] - a[0]) + std::abs(b[1] - a[1])) * kMoonStep;
        if (u <= d || k == m.n - 1) {
            px = a[0] * 16 + 8 + (b[0] - a[0]) * 16 * u / std::max(1, d);
            py = a[1] * 16 + 8 + (b[1] - a[1]) * 16 * u / std::max(1, d);
            return;
        }
        u -= d;
    }
}
bool trialMoonlit(uint32_t t, int x, int y) {
    for (int i = 0; i < trialMoons(); ++i) {
        int a = 0, b = 0;
        trialMoon(t, i, a, b);
        a -= x * 16 + 8;
        b -= y * 16 + 8;
        if (a * a + b * b <= kMoonR * kMoonR) return true;
    }
    return false;
}
// くらやみに いられる フレーム
int trialGrace(bool helped) { return helped ? 78 : 30; }

bool trialNight(TrialState& st, int x, int y) {
    const char c = mapDef(st.map).at(x, y);
    if (c != '8') {
        if (y > kTrialGateY && y < trialHallY(st.map)) st.safeX = x, st.safeY = y;
        st.dark = 0;
        return false;
    }
    if (st.done || trialMoonlit(st.t, x, y)) {
        st.dark = std::max(0, st.dark - 3);
        return false;
    }
    return ++st.dark > trialGrace(st.helped);
}

// ---------------------------------------------------------------- しらべる
namespace {
void pour(TrialState& st, int x, int y) {
    const MapDef& m = mapDef(st.map);
    st.flow.assign(1, TrialState::key(x, y));
    st.cast = 0;
    int d = m.at(x - 1, y) == 'x' ? 1 : 3;
    for (int n = 0; n < 200; ++n) {
        x += kDX[d];
        y += kDY[d];
        const char c = m.at(x, y);
        const int k = TrialState::key(x, y);
        st.flow.push_back(k);
        if (c == '-') { st.cast = 1; break; }
        if (c == '>') { st.cast = 2; break; }
        if (cover(c) && (c == '/') == (d % 2 == 1)) continue;
        if (!node(c)) break;
        d = through(c, st.part.at(k), d);
        if (d < 0) break;
    }
    st.busy = static_cast<int>(st.flow.size()) * kFlowStep + 24;
}
}  // namespace

Lines trialBusyEnd(TrialState& st) {
    if (st.flow.empty()) return {};
    const int cast = st.cast;
    st.cast = 0;
    if (cast == 1) {
        st.bridge = true;
        st.flow.clear();
        return {"とけた てつが さけめを うめて…\nりっぱな てつの はしに なった！"};
    }
    if (cast == 2) {
        st.goal = true;
        st.flow.clear();
        return {"かぎの かたに てつが たまった！\nじゅううう…", "{N}は 『てつの かぎ』を\nてに いれた！ とびらが あけられる！"};
    }
    st.flow.clear();
    return {"じゅううう…\nみぞが とちゅうで とぎれて いる。", "こぼれた てつは ひえて きえた。\nみぞの むきを なおそう。"};
}

Type trialType(TrialKind k) {
    static const Type t[] = {Type::Water, Type::Fire, Type::Thunder, Type::Metal, Type::Wind, Type::Snow, Type::Night, Type::Light};
    return t[static_cast<size_t>(std::max(0, static_cast<int>(k)))];
}

void trialUseMore(const Chibi* h, TrialState& st, char c, int x, int y, int px, int py, TrialUse& u) {
    const MapDef& m = mapDef(st.map);
    const int k = TrialState::key(x, y);
    int d = 0;
    while (d < 3 && (px + kDX[d] != x || py + kDY[d] != y)) ++d;
    auto push = [&] { u.acted = true; u.sound = TrialUse::Lever; };
    auto ask = [&](const char* what, const char* can, const char* none) {
        if (h) {
            u.lines = {what, std::string(h->name()) + can};
            u.ask = true;
        } else {
            u.lines = {std::string(what) + "\n" + none};
        }
    };
    // ゆきだるまを おす
    if (const auto it = std::find(st.men.begin(), st.men.end(), k); it != st.men.end()) {
        int a = x, b = y, n = 0;
        auto free = [&](int i, int j) { const char t = m.at(i, j); return (t == 'I' || t == '6' || (t == ';' && st.helped)) && std::find(st.men.begin(), st.men.end(), TrialState::key(i, j)) == st.men.end(); };
        while (free(a + kDX[d], b + kDY[d])) a += kDX[d], b += kDY[d], ++n;
        if (n == 0) {
            u.lines = {"ゆきだるまは びくとも しない。\nむこうに なにか つかえて いる。"};
            return;
        }
        *it = TrialState::key(a, b);
        st.roll = *it;
        st.rollFrom = k;
        st.busy = st.rollT = n * kRollStep;
        push();
        return;
    }
    switch (c) {
        case '(': case ')': case '[':
            if (c == '[' && !h) {
                u.lines = {"みぞが さびついて まわらない。\nかねの ちびがみが いれば…"};
                break;
            }
            if (c == '[' && !st.helped) {
                st.helped = true;
                u.lines = {std::string(h->name()) + "が さびを ぺろりと たべた！\nこの みぞも まわせる ように なった。"};
            }
            st.part[k] = (st.part[k] + 1) % 4;
            push();
            break;
        case '<':
            pour(st, x, y);
            u.acted = true;
            u.sound = TrialUse::Fire;
            break;
        case '>': u.lines = {st.goal ? "かぎの かたは からっぽだ。" : "かぎの かたちの かただ。\nここに とけた てつを ながしこもう。"}; break;
        case '-': u.lines = {"ふかい さけめが ある。\nここに てつを ながせば はしに なりそう。"}; break;
        case '?':
            st.wind = (st.wind + 1) % 4;
            push();
            break;
        case '+': case '5': case ';': case '$':
            if (st.kind == TrialKind::Wind) {
                bool whirl = false;
                if (d == st.wind)
                    for (int a = x, b = y; m.at(a, b) == '+' || m.at(a, b) == '5'; a += kDX[d], b += kDY[d]) whirl = whirl || m.at(a, b) == '5';
                if (whirl && !st.helped) ask("むこうで つむじが まいて いる。", "なら しずめられそうだ。\nたのみますか？", "かぜの ちびがみが いれば…");
                else u.lines = {std::string("いま かぜは ") + kDirName[st.wind] + "へ ふいて いる。"};
            } else if (!st.helped) {
                if (st.kind == TrialKind::Snow) ask("かたい こおりが ふさいで いる。", "なら けずれそうだ。\nたのみますか？", "ゆきの ちびがみが いれば…");
                else ask("くろい もやが ひかりを さえぎって いる。", "なら はらえそうだ。\nたのみますか？", "ひかりの ちびがみが いれば…");
            }
            break;
        case '7': {
            TrialState f;
            f.kind = st.kind;
            f.map = st.map;
            f.helped = st.helped;
            f.enterMore();
            st.men = f.men;
            st.part = f.part;
            st.held = 0;
            st.relight();
            u.lines = {st.kind == TrialKind::Snow ? "ちりん… すずが なった。\nゆきだるまが もとの ばしょに もどった。" : "ちりん… すずが なった。\nかがみが もとの ばしょに もどった。"};
            u.sound = TrialUse::Lever;
            break;
        }
        case '@': case '&': case '%': {
            if (m.at(px, py) == '!') {
                u.lines = {"ひかりの はしの うえでは\nかがみを さわらない ほうが いい。"};
                break;
            }
            int& p = st.part[k];
            if (p == 0 && st.held == 0) {
                u.lines = {"かがみを おく だいだ。"};
                break;
            }
            const bool was = st.goal;
            std::swap(p, st.held);
            st.relight();
            push();
            if (st.goal && !was) {
                u.lines = {"ひかりが おおかがみに とどいた！", "ぱあああっ！\nぬしの まへの とびらが ひらいた！"};
                u.sound = TrialUse::Open;
            }
            break;
        }
        case '9': u.lines = {st.goal ? "おおかがみは まぶしく かがやいて いる。" : "くもった おおかがみだ。\nひかりを とどければ めざめるだろう。"}; break;
        case '{': u.lines = {"まどから おひさまの ひかりが\nさしこんで いる。"}; break;
        default: break;
    }
}
void trialAnswerMore(TrialState& st) {
    if (st.kind == TrialKind::Light) st.relight();
}

// ---------------------------------------------------------------- え
namespace {
const Color& iron() { static const Color c = hex(0x707888); return c; }
void groove(Screen& s, int x, int y, int d, Color c, int w) {  // まんなかから d の むきへ
    const int o = 8 - w / 2;
    if (d == 0) s.fillRect(x + o, y, w, 8 + w / 2, c);
    if (d == 1) s.fillRect(x + o, y + o, 16 - o, w, c);
    if (d == 2) s.fillRect(x + o, y + o, w, 16 - o, c);
    if (d == 3) s.fillRect(x, y + o, 8 + w / 2, w, c);
}
void arrow(Screen& s, int cx, int cy, int d, int r, Color c) {
    for (int k = 0; k <= r; ++k) {
        if (d == 0) s.hline(cx - k, cy - r + k, k * 2 + 1, c);
        if (d == 2) s.hline(cx - k, cy + r - k, k * 2 + 1, c);
        if (d == 1) s.vline(cx + r - k, cy - k, k * 2 + 1, c);
        if (d == 3) s.vline(cx - r + k, cy - k, k * 2 + 1, c);
    }
    s.fillRect(cx - 1 - (d % 2 ? r * (d == 1 ? 1 : 0) : 0), cy - 1 - (d % 2 ? 0 : r * (d == 2 ? 1 : 0)), d % 2 ? r + 2 : 3, d % 2 ? 3 : r + 2, c);
}
void snowman(Screen& s, int x, int y) {
    auto ball = [&](int cx, int cy, int r) {
        for (int j = -r; j <= r; ++j) {
            const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - j * j)));
            s.hline(cx - w, cy + j, w * 2 + 1, hex(0x7890B0));
            if (w > 1 && std::abs(j) < r) s.hline(cx - w + 1, cy + j, w * 2 - 1, j > r / 2 ? hex(0xD0E0F0) : kWhite);
        }
    };
    s.blendRect(x + 1, y + 13, 14, 3, hex(0x304060), 6);
    ball(x + 8, y + 9, 6);
    ball(x + 8, y, 5);
    s.fillRect(x + 6, y - 1, 1, 2, hex(0x202028));
    s.fillRect(x + 10, y - 1, 1, 2, hex(0x202028));
    s.fillRect(x + 7, y + 2, 3, 1, hex(0xE08030));
    s.fillRect(x + 4, y + 4, 9, 2, hex(0xD04848));
    s.fillRect(x + 4, y - 6, 9, 2, hex(0x505878));
    s.fillRect(x + 6, y - 9, 5, 3, hex(0x505878));
}
void mirror(Screen& s, int x, int y, int kind) {
    for (int k = 0; k < 11; ++k) {
        const int a = x + 2 + k, b = kind == 1 ? y + 11 - k : y + 1 + k;
        s.fillRect(a - 1, b, 4, 2, hex(0x404860));
    }
    for (int k = 1; k < 10; ++k) {
        const int a = x + 2 + k, b = kind == 1 ? y + 11 - k : y + 1 + k;
        s.fillRect(a, b, 2, 1, hex(0xC8F0FF));
        s.pset(a + 1, b, kWhite);
    }
}
}  // namespace

bool drawTrialMore(Screen& s, const TrialState& st, char c, int mx, int my, int x, int y, uint32_t f) {
    const int k = TrialState::key(mx, my);
    const int ft = static_cast<int>(f);
    switch (c) {
        case '!': case '-': {
            if (c == '-' && st.bridge) {
                s.fillRect(x, y, 16, 16, iron());
                s.vline(x, y, 16, hex(0x404858));
                s.vline(x + 15, y, 16, hex(0x404858));
                for (int j = 0; j < 4; ++j) s.hline(x + 2, y + 2 + j * 4, 12, hex(0xA8B0C0));
                return true;
            }
            s.fillRect(x, y, 16, 16, hex(0x14141F));
            const char up = mapDef(st.map == MapId::Count ? MapId::Trial : st.map).at(mx, my - 1);
            if (st.map != MapId::Count && up != '!' && up != '-') {
                s.fillRect(x, y, 16, 5, hex(0x6A4A34));
                s.hline(x, y + 4, 16, hex(0x3A2820));
            } else {
                for (int j = 0; j < 3; ++j) s.pset(x + (mx * 5 + j * 7) % 16, y + (my * 3 + j * 5) % 16, hex(0x383848));
            }
            if (c == '-') {
                s.rect(x, y, 16, 16, hex(0xE08040));
                s.hline(x + 4, y + 8, 8, hex(0xE08040));
            }
            if (st.beam.count(k)) {
                s.blendRect(x, y, 16, 16, hex(0xFFE890), 8);
                for (int j = 0; j < 4; ++j) s.pset(x + (ft / 4 + j * 5 + mx * 3) % 16, y + (j * 7 + ft / 7) % 16, kWhite);
            }
            return true;
        }
        case '+': case '5':
            s.fillRect(x, y, 16, 16, hex(0x78B8E8));
            if ((mx * 7 + my * 5) % 6 == 0) s.fillRect(x + 1, y + 8, 13, 4, hex(0xB8DCF4)), s.fillRect(x + 4, y + 5, 7, 4, hex(0xB8DCF4));
            if ((mx * 5 + my * 3) % 3 == 0) {  // かぜの すじ
                const int p = (ft / 2 + mx * 11 + my * 7) % 24 - 4, w = st.wind;
                const int o = (mx * 3 + my * 5) % 10 + 3;
                for (int j = 0; j < 7; ++j) {
                    const int q = w == 1 || w == 2 ? p - j : 15 - p + j;
                    if (q >= 0 && q < 16) s.pset(w % 2 ? x + q : x + o, w % 2 ? y + o : y + q, kWhite);
                }
            }
            if (c == '5' && !st.helped)
                for (int j = 0; j < 7; ++j) {
                    const int w = 3 + j;
                    s.hline(x + 8 - w + static_cast<int>(std::lround(2 * std::sin(f * 0.2 + j))), y + 14 - j * 3, w * 2, j % 2 ? hex(0x5080B0) : kWhite);
                }
            return true;
        case '6':
            drawTile(s, 'I', x, y, f);
            if (st.kind == TrialKind::None) snowman(s, x, y);
            return true;
        case '8': {
            s.fillRect(x, y, 16, 16, hex(0x585888));
            s.hline(x, y, 16, hex(0x6C6CA0));
            s.vline(x + (my % 2 ? 4 : 11), y, 16, hex(0x484874));
            s.hline(x, y + 15, 16, hex(0x484874));
            return true;
        }
        default: break;
    }
    if (c == ';') {
        drawTile(s, 'I', x, y, f);
        if (st.helped) return true;
        s.roundRect(x, y - 4, 16, 19, hex(0x88C8F0), hex(0x4078A8));
        s.fillRect(x + 3, y - 1, 3, 9, hex(0xE0F8FF));
        s.fillRect(x + 9, y + 4, 2, 6, hex(0xC0E8FF));
        return true;
    }
    if (std::string_view("()[<>?7{9@&%/|$").find(c) == std::string_view::npos) return false;
    drawTile(s, st.kind == TrialKind::Snow ? 'S' : 'f', x, y, f);
    switch (c) {
        case '/': case '|':
            for (int j = 0; j < 4; ++j) {
                if (c == '/') s.fillRect(x + 1 + j * 4, y + 5, 2, 6, hex(0x907050));
                else s.fillRect(x + 5, y + 1 + j * 4, 6, 2, hex(0x907050));
            }
            break;
        case '(': case ')': case '[': {
            const auto it = st.part.find(k);
            const int r = it == st.part.end() ? (mx / 2 * 3 + my / 2) % 4 : it->second;
            const bool rust = c == '[' && !st.helped;
            s.roundRect(x, y, 16, 16, rust ? hex(0xA06848) : hex(0xA0A8B8), rust ? hex(0x603820) : hex(0x505868));
            const int a = r % 4, b = c == ')' ? (r + 2) % 4 : (r + 1) % 4;
            for (int d : {a, b}) groove(s, x, y, d, hex(0x282830), 6);
            if (rust)
                for (int j = 0; j < 5; ++j) s.fillRect(x + (j * 7 + 2) % 13, y + (j * 5 + 1) % 13, 2, 2, hex(0xD08850));
            break;
        }
        case '<':
            s.roundRect(x, y - 8, 16, 23, hex(0x807880), hex(0x383038));
            s.fillRect(x + 3, y - 5, 10, 8, hex(0xE86020));
            s.fillRect(x + 4 + ft / 12 % 3, y - 3, 6, 4, hex(0xF8C050));
            s.fillRect(x + 5, y + 6, 6, 4, hex(0x282830));
            s.fillRect(x + 6, y + 4, 4, 3, hex(0xC03028));
            break;
        case '>': {
            s.roundRect(x, y, 16, 15, hex(0x786858), hex(0x403028));
            const Color g = hex(0x302820);
            s.fillRect(x + 2, y + 4, 6, 7, g);
            s.fillRect(x + 4, y + 6, 2, 3, hex(0x786858));
            s.fillRect(x + 8, y + 6, 6, 2, g);
            s.fillRect(x + 11, y + 8, 1, 2, g);
            s.fillRect(x + 13, y + 8, 1, 2, g);
            break;
        }
        case '?':  // かざみどり
            s.fillRect(x + 4, y + 11, 8, 4, hex(0x707078));
            s.fillRect(x + 7, y + 2, 2, 10, hex(0x504038));
            arrow(s, x + 8, y - 1, st.wind, 6, hex(0x902818));
            arrow(s, x + 8, y - 1, st.wind, 5, hex(0xF0C040));
            break;
        case '7':
            s.fillRect(x + 1, y - 5, 2, 20, hex(0xC04030));
            s.fillRect(x + 13, y - 5, 2, 20, hex(0xC04030));
            s.fillRect(x - 1, y - 7, 18, 3, hex(0xC04030));
            s.roundRect(x + 4, y - 2, 8, 9, hex(0xF0C040), hex(0x806010));
            s.fillRect(x + 6, y + 4, 4, 1, hex(0x604008));
            s.fillRect(x + 7, y + 7, 2, 6, hex(0xF8F0E0));
            break;
        case '{':
            drawTile(s, 'w', x, y, f);
            s.fillRect(x + 5, y + 2, 11, 11, hex(0xFFF0A0));
            s.rect(x + 4, y + 1, 12, 13, hex(0x805030));
            break;
        case '@': case '&': case '%': {
            const auto it = st.part.find(k);
            const int p = it == st.part.end() ? (c == '&' ? 1 : c == '%' ? 2 : 0) : it->second;
            s.fillRect(x + 1, y + 11, 14, 4, hex(0x705040));
            s.fillRect(x + 4, y + 8, 8, 4, hex(0xA87850));
            s.fillRect(x + 2, y + 6, 12, 3, hex(0xD0A070));
            if (p) mirror(s, x, y - 1, p);
            break;
        }
        case '9':
            for (int r = 9; r > 0; r -= 1)
                for (int j = -r; j <= r; ++j) {
                    const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - j * j)));
                    s.hline(x + 8 - w, y + 5 + j, w * 2 + 1, r > 7 ? hex(0xD8A030) : st.goal ? (r > 4 ? hex(0xFFF090) : kWhite) : r > 4 ? hex(0x607080) : hex(0x8090A0));
                }
            s.fillRect(x + 3, y + 13, 10, 2, hex(0x604020));
            break;
        case '$':  // くろい もや
            if (st.helped) break;
            for (int j = 0; j < 5; ++j) {
                const int r = 5 + j % 2, ox = 4 + (j * 5) % 9, oy = 3 + (j * 7) % 10 + static_cast<int>(std::lround(std::sin(f * 0.06 + j)));
                s.blendRect(x + ox - r, y + oy - r / 2, r * 2, r, hex(0x181028), 11);
            }
            break;
        default: break;
    }
    return true;
}

// ひとの したに かく もの: ゆきだるま・とけた てつ・ひかりの すじ
void drawTrialUnder(Screen& s, const TrialState& st, int camX, int camY, uint32_t f) {
    if (st.kind == TrialKind::Snow) {
        for (int k : st.men) {
            int x = k % 64 * 16, y = k / 64 * 16;
            if (k == st.roll && st.busy > 0 && st.rollT > 0) {
                x += (st.rollFrom % 64 * 16 - x) * st.busy / st.rollT;
                y += (st.rollFrom / 64 * 16 - y) * st.busy / st.rollT;
            }
            snowman(s, x - camX, y - camY);
        }
    }
    if (st.kind == TrialKind::Metal && !st.flow.empty()) {
        const int t = static_cast<int>(st.flow.size()) * kFlowStep + 24 - st.busy;
        const Color hot = (f / 4) % 2 ? hex(0xFFB040) : hex(0xFF8828);
        for (size_t i = 0; i < st.flow.size() && static_cast<int>(i) * kFlowStep <= t; ++i) {
            const int x = st.flow[i] % 64 * 16 - camX, y = st.flow[i] / 64 * 16 - camY;
            auto link = [&](size_t j) {
                const int e = st.flow[j] - st.flow[i];
                const int d = e == -64 ? 0 : e == 1 ? 1 : e == 64 ? 2 : 3;
                groove(s, x, y, d, hot, 4);
            };
            if (i > 0) link(i - 1);
            if (i + 1 < st.flow.size() && static_cast<int>(i + 1) * kFlowStep <= t) link(i + 1);
            if (i + 1 == st.flow.size() && st.cast == 0) s.fillRect(x + 3, y + 4, 10, 8, hot);
        }
    }
    if (st.kind == TrialKind::Light) {
        for (size_t i = 0; i + 1 < st.ray.size(); ++i) {
            const int ax = st.ray[i] % 64 * 16 + 8 - camX, ay = st.ray[i] / 64 * 16 + 5 - camY, bx = st.ray[i + 1] % 64 * 16 + 8 - camX, by = st.ray[i + 1] / 64 * 16 + 5 - camY;
            const int w = 3 + static_cast<int>(f / 10) % 2;
            const int x0 = std::min(ax, bx), y0 = std::min(ay, by), dx = std::abs(ax - bx), dy = std::abs(ay - by);
            if (dx) {
                s.blendRect(x0, y0 - w, dx, w * 2, hex(0xFFE870), 7);
                s.blendRect(x0, y0 - 1, dx, 2, kWhite, 12);
            } else {
                s.blendRect(x0 - w, y0, w * 2, dy, hex(0xFFE870), 7);
                s.blendRect(x0 - 1, y0, 2, dy, kWhite, 12);
            }
        }
    }
}

void drawTrialOverMore(Screen& s, const TrialState& st, int camX, int camY, int px, int py, uint32_t f) {
    if (st.kind == TrialKind::Night && !st.done) {
        struct L { int x, y; };
        std::array<L, 8> ls{};
        const int n = trialMoons();
        for (int i = 0; i < n; ++i) {
            int a = 0, b = 0;
            trialMoon(st.t, i, a, b);
            ls[static_cast<size_t>(i)] = {a - camX, b - camY};
        }
        const int y0 = std::max(0, (kTrialGateY + 1) * 16 - camY), y1 = std::min(kScreenH, (trialHallY(st.map) - 1) * 16 - camY);
        const Color dark = hex(0x080820), moon = hex(0xFFE890);
        const int R = 34 * 34, R1 = 26 * 26;
        const int hx = px + 8 - camX, hy = py + 6 - camY;
        for (int y = y0; y < y1; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                int a = 10;
                bool lit = false;
                for (int i = 0; i < n; ++i) {
                    const auto& l = ls[static_cast<size_t>(i)];
                    const int d = (x - l.x) * (x - l.x) + (y - l.y) * (y - l.y);
                    if (d < R1) lit = true;
                    if (d < R) a = std::min(a, d < R1 ? 0 : 10 * (d - R1) / (R - R1));
                }
                if (const int d = (x - hx) * (x - hx) + (y - hy) * (y - hy); d < 400) a = std::min(a, 4 + 6 * d / 400);
                if (mapDef(st.map).at((x + camX) / 16, (y + camY) / 16) == 'f') a = std::min(a, 3);  // あんぜんな ゆか
                if (a > 0) s.pset(x, y, mix(s.get(x, y), dark, a));
                else if (lit && x + camX >= 16 && x + camX < 14 * 16) s.pset(x, y, mix(s.get(x, y), moon, 6));
            }
        if (st.dark > 0) {  // やみが せまる
            const int w = 14 * st.dark / trialGrace(st.helped);
            s.fillRect(hx - 9, hy - 22, 18, 5, hex(0x101020));
            s.fillRect(hx - 7, hy - 21, w, 3, hex(0xC060F0));
        }
    }
    if (py < (kTrialGateY + 1) * 16) return;
    if (st.kind == TrialKind::Wind) {
        s.roundRect(kScreenW - 62, 4, 58, 28, hex(0xFFF8E8), ui::kFrame);
        s.text(kScreenW - 56, 14, "かぜ", ui::kText, ui::kTextShadow);
        arrow(s, kScreenW - 18, 18, st.wind, 8 - static_cast<int>(f / 16) % 2, hex(0x2080D0));
    }
    if (st.kind == TrialKind::Light) {
        s.roundRect(kScreenW - 72, 4, 68, 28, hex(0xFFF8E8), ui::kFrame);
        s.text(kScreenW - 66, 14, "もちもの", ui::kText, ui::kTextShadow);
        if (st.held) mirror(s, kScreenW - 24, 11, st.held);
        else s.text(kScreenW - 20, 14, "-", ui::kText, ui::kTextShadow);
    }
}

}  // namespace uri::rpg
