#include "trial.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string_view>

#include "../../core/console.h"
#include "ui.h"

namespace uri::rpg {

namespace {
const Chibi* helperOf(const GameState& g, Type t) {
    for (const auto& c : g.party)
        if (!c.fainted() && c.def().type == t) return &c;
    return nullptr;
}
int leaderOf(MapId m) {
    switch (trialKind(m)) {
        case TrialKind::Water: return kTrainerMizuki;
        case TrialKind::Fire: return kTrainerHomura;
        case TrialKind::Thunder: return kTrainerRaizou;
        case TrialKind::Metal: return kTrainerKanae;
        case TrialKind::Wind: return kTrainerSoramaru;
        case TrialKind::Snow: return kTrainerShizuri;
        case TrialKind::Night: return kTrainerYoi;
        case TrialKind::Light: return kTrainerAsahi;
        default: return -1;
    }
}
constexpr int kFlame = 18, kFlameLong = 28;
}  // namespace

TrialKind trialKind(MapId m) {
    switch (m) {
        case MapId::Trial: return TrialKind::Water;
        case MapId::FireTrial: return TrialKind::Fire;
        case MapId::ThunderTrial: return TrialKind::Thunder;
        case MapId::MetalTrial: return TrialKind::Metal;
        case MapId::WindTrial: return TrialKind::Wind;
        case MapId::SnowTrial: return TrialKind::Snow;
        case MapId::NightTrial: return TrialKind::Night;
        case MapId::LightTrial: return TrialKind::Light;
        default: return TrialKind::None;
    }
}
int trialHallY(MapId m) { return mapDef(m).h() - 3; }
bool trialDone(const GameState& g, MapId m) {
    const TrialKind k = trialKind(m);
    return k != TrialKind::None && g.beat(kTrialBit + static_cast<int>(k));
}
bool trialOpen(const GameState& g, MapId m) { return trialDone(g, m) || (leaderOf(m) >= 0 && g.beat(leaderOf(m))); }

Lines trialIntro(const GameState& g, MapId m) {
    Lines l;
    switch (trialKind(m)) {
        case TrialKind::Water:
            l = {"おくから こえが きこえる…\n「みずの しれんへ ようこそ。」", "「すいもんを まわせば いけの\nみずが みちたり ひいたり します。」",
                 "「うきばしと みずぞこの みちを つかい\nわたしの ところまで おいでなさい。」"};
            break;
        case TrialKind::Fire:
            l = {"おくから こえが ひびく…\n「おう！ ひの しれんだ！」", "「いりぐちの ひだねを もって\nいちばん おくの かまどに ひを いれろ！」",
                 "「ひは あるくたびに よわくなる。\nとうろうに うつしながら すすめよ！」"};
            break;
        case TrialKind::Thunder:
            l = {"どん！ どどん！\n「いかずちの しれんじゃ！」", "「3つの たいこを うちならせば\nとびらが ひらく。」", "「まずは わしの おとを よく きけ。\nつぎの いっしゅうで まねるんじゃ！」"};
            break;
        case TrialKind::Metal:
            l = {"かあん！ かあん！\n「かねの しれんだよ！」", "「みぞを まわして ろから かたまで\nとけた てつの みちを つなぎな！」", "「はしと かぎ、ふたつ つくれたら\nたいした もんだ！」"};
            break;
        case TrialKind::Wind:
            l = {"ひゅうう…\n「かぜの しれんじゃ。」", "「しまの はしから かぜの むきへ\nふみだせば からだが とぶ。」", "「かざみどりを まわせば\nかぜは みぎまわりに かわるぞ。」"};
            break;
        case TrialKind::Snow:
            l = {"しん… と つめたい こえが する。\n「ゆきの しれんです。」", "「こおりの うえは とまれません。\nゆきだるまを おして とまる ばしょに。」", "「こまったら いりぐちの すずを\nならしなさい。もとに もどります。」"};
            break;
        case TrialKind::Night:
            l = {"くらやみから こえが する…\n「よるの しれんへ ようこそ。」", "「つきの あかりは ゆっくり うごく。\nはなれずに いっしょに あるいて。」", "「やみに ながく いると のまれて\nさいごに やすんだ ゆかへ もどるよ。」"};
            break;
        case TrialKind::Light:
            l = {"まぶしい こえが ふってくる。\n「ひかりの しれんです！」", "「かがみを はこんで だいに のせ\nひかりを まげて ください。」", "「さけめに かかる ひかりは はしに。\nおおかがみまで とどけましょう！」", "「こまったら いりぐちの すずを\nならせば もとに もどります。」"};
            break;
        default: return l;
    }
    if (const Chibi* h = helperOf(g, trialType(trialKind(m)))) l.push_back(std::string(h->name()) + "が はりきって いる！\nちからを かして くれそうだ。");
    if (trialOpen(g, m)) l.push_back("(ひだりの とびらから ぬしの ところへ\nまっすぐ いける。)");
    return l;
}

bool isTrialTile(char t) { return std::string_view("aceijvsBlydFzqD()[/|<>-+?687!{@&%95;$").find(t) != std::string_view::npos; }

// ---------------------------------------------------------------- しかけの じょうたい
void TrialState::enter(const GameState& g, MapId m) {
    *this = TrialState{};
    map = m;
    kind = trialKind(m);
    open = trialOpen(g, m);
    done = trialDone(g, m);
    if (kind == TrialKind::Fire && done) furnace = true;
    if (kind == TrialKind::Thunder && done) drums = 3;
    if (kind == TrialKind::Night) helped = helperOf(g, Type::Night) != nullptr;
    if (kind >= TrialKind::Metal) enterMore();
}
bool TrialState::solid(char c, int x, int y) const {
    switch (c) {
        case 'a': return !water[0];
        case 'c': return water[0];
        case 'e': return !water[1];
        case 'i': return water[1];
        case 's': return !helped;
        case 'd': return false;
        case 'y': return !furnace && burnt.count(key(x, y)) == 0;
        case 'D': return !open;
        case 'q': {
            if (done) return false;
            if (kind == TrialKind::Fire) return !furnace;
            if (kind == TrialKind::Metal || kind == TrialKind::Light) return !goal;
            if (kind != TrialKind::Thunder) return false;  // たどりつけば よい
            return drums <= (15 - y) / 4;  // したから 1つずつ
        }
        case 'j': case 'v': case 'B': case 'l': case 'F': case 'z': return true;
        default: return kind >= TrialKind::Metal && solidMore(c, x, y);
    }
}
bool TrialState::wet(int x, int y) const { return kind == TrialKind::Fire && !furnace && (t + static_cast<uint32_t>(x * 37 + y * 53)) % 130 < 36; }

namespace { TrialProbe g_probe; }
TrialProbe& trialProbe() { return g_probe; }

TrialUse trialUse(const GameState& g, TrialState& st, int x, int y, int px, int py) {
    TrialUse u;
    const char c = mapDef(st.map).at(x, y);
    const int k = TrialState::key(x, y);
    switch (c) {
        case 'j': case 'v': {
            bool& w = st.water[c == 'v'];
            w = !w;
            const std::string name = c == 'j' ? "あおの" : "あかの";
            u.lines = {name + " すいもんを まわした。\n" + name + " いけの みずが " + (w ? "みちていく！" : "ひいていく！")};
            u.sound = TrialUse::Lever;
            break;
        }
        case 's':
            if (st.helped) break;
            if (const Chibi* h = helperOf(g, Type::Water)) {
                u.lines = {"ながれが はやくて わたれない。", std::string(h->name()) + "が のせてくれる みたいだ。\nたのみますか？"};
                u.ask = true;
            } else {
                u.lines = {"ながれが はやくて わたれない。\nみずの ちびがみが いれば…"};
            }
            break;
        case 'B':
            if (st.furnace) {
                u.lines = {"ひだねは しずかに もえている。"};
                break;
            }
            st.flameMax = kFlame;
            u.lines = {"{N}は たいまつに\nひだねを うつした！"};
            if (const Chibi* h = helperOf(g, Type::Fire)) {
                st.flameMax = kFlameLong;
                u.lines.push_back(std::string(h->name()) + "が ふうっと いきを ふきこんだ！\nひだねが ながもち しそうだ。");
            }
            st.flame = st.flameMax;
            u.sound = TrialUse::Fire;
            break;
        case 'l':
            if (st.furnace) break;
            if (st.lit.count(k)) {
                if (st.flameMax == 0) st.flameMax = kFlame;
                st.flame = st.flameMax;
                u.lines = {"とうろうから ひを もらった！"};
                u.sound = TrialUse::Fire;
            } else if (st.flame > 0) {
                st.lit.insert(k);
                st.flame = st.flameMax;
                u.lines = {"とうろうに ひを うつした！\nひだねも げんきに なった。"};
                u.sound = TrialUse::Fire;
            } else {
                u.lines = {"ひの きえた とうろうだ。"};
            }
            break;
        case 'y':
            if (!st.solid(c, x, y)) break;
            if (st.flame > 0) {
                st.burnt.insert(k);
                u.lines = {"わらたばに ひを つけた。\nぱちぱち… みちが ひらいた！"};
                u.sound = TrialUse::Fire;
            } else {
                u.lines = {"わらたばが みちを ふさいでいる。\nひが あれば もやせそうだ。"};
            }
            break;
        case 'F':
            if (st.furnace) {
                u.lines = {"かまどの ひが ごうごうと\nもえている！"};
            } else if (st.flame > 0) {
                st.furnace = true;
                st.flame = 0;
                u.lines = {"かまどに ひを いれた！", "ごおおおっ！\nへやが あかるくなり、とびらが ひらいた！"};
                u.sound = TrialUse::Open;
            } else {
                u.lines = {"おおきな かまどだ。\nひは はいっていない。"};
            }
            break;
        case 'z': {
            const int i = (17 - y) / 4;
            if (i > st.drums) break;
            if (helperOf(g, Type::Thunder)) u.lines = {std::string(helperOf(g, Type::Thunder)->name()) + "の しっぽが ぴりぴり…\nいなずまが よく みえる！"};
            u.drum = i;
            break;
        }
        case 'q':
            if (st.solid(c, x, y)) u.lines = {st.kind == TrialKind::Metal ? "とびらは しまっている。\nかぎの かたに てつを ながそう。" : st.kind == TrialKind::Light ? "とびらは しまっている。\nおおかがみに ひかりを とどけよう。" : st.kind == TrialKind::Fire ? "とびらは しまっている。\nかまどに ひを いれよう。" : "とびらは しまっている。\nこの へやの たいこを うとう。"};
            break;
        case 'D':
            if (st.solid(c, x, y)) u.lines = {"うちがわから かぎが かかっている。\nしれんを こえると ひらくらしい。"};
            break;
        default:
            if (st.kind >= TrialKind::Metal) trialUseMore(helperOf(g, trialType(st.kind)), st, c, x, y, px, py, u);
            break;
    }
    return u;
}
void trialAnswer(const GameState& g, TrialState& st) {
    if (const Chibi* h = helperOf(g, trialType(st.kind))) {
        st.helped = true;
        st.helper = h->species;
        trialAnswerMore(st);
    }
}
bool trialStep(TrialState& st, int, int y) {
    if (st.kind != TrialKind::Fire || st.flame <= 0) return false;
    if (y <= kTrialGateY || y >= trialHallY(st.map) - 1) return false;
    return --st.flame <= 0;
}
bool trialTick(TrialState& st, int x, int y, bool standing) {
    ++st.t;
    if (standing && st.flame > 0 && mapDef(st.map).at(x, y) == 'd' && st.wet(x, y)) {
        st.flame = 0;
        return true;
    }
    return false;
}
Lines trialReward(GameState& g, MapId m) {
    const int k = static_cast<int>(trialKind(m));
    if (k < 0 || trialDone(g, m)) return {};
    g.beaten.set(static_cast<size_t>(kTrialBit + k));
    static const struct { const char* name; ItemId item; int n; } r[] = {
        {"みずの", ItemId::TokuDango, 3}, {"ひの", ItemId::ChikaraMochi, 3}, {"いかずちの", ItemId::Kitsuke, 3}, {"かねの", ItemId::OoYakusou, 3},
        {"かぜの", ItemId::TokuDango, 5}, {"ゆきの", ItemId::Mannouyaku, 2}, {"よるの", ItemId::KiwamiDango, 2}, {"ひかりの", ItemId::KiwamiDango, 3}};
    int& have = g.item(r[k].item);
    have = std::min(kItemMax, have + r[k].n);
    return {std::string(r[k].name) + " しれんを のりこえた！", "ごほうびに " + std::string(itemDef(r[k].item).name) + "を\n" + std::to_string(r[k].n) + "こ もらった！",
            "いりぐちの よこの とびらが ひらいて\nいつでも ここへ こられる ように なった。"};
}

// ---------------------------------------------------------------- え
namespace {
struct Basin { Color deep, water, light, mark; };
const Basin& basin(int b) {
    static const Basin k[2] = {{hex(0x2050A0), hex(0x3878D0), hex(0x78B8F0), hex(0x90D8FF)}, {hex(0x982848), hex(0xC84868), hex(0xF090A0), hex(0xFFC0C0)}};
    return k[b];
}
// あお = まる、あか = さんかく (いろが みわけにくくても わかる)
void mark(Screen& s, int b, int cx, int cy, Color c) {
    if (b == 0) {
        s.fillRect(cx - 1, cy - 2, 3, 5, c);
        s.fillRect(cx - 2, cy - 1, 5, 3, c);
    } else {
        for (int k = 0; k < 4; ++k) s.hline(cx - k, cy - 2 + k, k * 2 + 1, c);
    }
}
void flameAt(Screen& s, int cx, int base, int size, uint32_t f) {
    const int sw = (f / 5) % 3 - 1;
    const Color a = hex(0xE84020), b = hex(0xF8A030), c = hex(0xFFF0A0);
    for (int k = 0; k < size; ++k) {
        const int w = std::max(1, (size - k) * 2 / 3);
        s.hline(cx - w / 2 + (k > size / 2 ? sw : 0), base - k, w, k < size / 3 ? b : a);
    }
    s.fillRect(cx - size / 6, base - size / 2, std::max(1, size / 3), std::max(1, size / 2), b);
    s.fillRect(cx, base - size / 4, 1 + size / 8, std::max(1, size / 4), c);
}
void drawGate(Screen& s, int x, int y, bool side) {
    s.fillRect(x, y, 16, 16, hex(0x4A2C18));
    for (int k = 0; k < 2; ++k) {
        s.fillRect(x + 1 + k * 7, y + 1, 6, 15, side ? hex(0x8A6A48) : hex(0xC04830));
        s.vline(x + 1 + k * 7, y + 1, 15, side ? hex(0xB08C60) : hex(0xE88060));
        s.hline(x + 1 + k * 7, y + 5, 6, hex(0x4A2C18));
        s.hline(x + 1 + k * 7, y + 11, 6, hex(0x4A2C18));
    }
    s.fillRect(x + 5, y + 7, 5, 3, hex(0xF0C850));
}
}  // namespace

void drawTrialTile(Screen& s, const TrialState& st, char c, int mx, int my, int x, int y, uint32_t f) {
    if (drawTrialMore(s, st, c, mx, my, x, y, f)) return;
    const bool solid = st.solid(c, mx, my);
    const int k = TrialState::key(mx, my);
    switch (c) {
        case 'a': case 'c': case 'e': case 'i': {
            const int b = c == 'e' || c == 'i';
            const Basin& p = basin(b);
            const bool raft = c == 'a' || c == 'e';
            if (st.water[b]) {
                s.fillRect(x, y, 16, 16, p.water);
                for (int j = 0; j < 3; ++j) s.hline(x + (static_cast<int>(f / 12) + j * 6 + mx * 5) % 11, y + 2 + j * 5, 5, p.light);
                if (raft) {
                    const int bob = (f / 24) % 2;
                    s.fillRect(x, y + 2 + bob, 16, 12, hex(0x6A4020));
                    for (int j = 0; j < 3; ++j) s.fillRect(x, y + 3 + bob + j * 4, 16, 3, hex(0xD0A060));
                    mark(s, b, x + 8, y + 8 + bob, p.deep);
                } else {
                    mark(s, b, x + 8, y + 8, p.deep);  // みずの そこに すけて みえる
                }
            } else if (raft) {  // ふかい そこに しずんだ いかだ
                s.fillRect(x, y, 16, 16, hex(0x181828));
                s.fillRect(x, y, 16, 3, hex(0x585868));
                s.fillRect(x + 2, y + 9, 12, 5, hex(0x483828));
                mark(s, b, x + 8, y + 11, p.deep);
            } else {  // みずが ひいた いしの みち
                s.fillRect(x, y, 16, 16, hex(0x7C8490));
                s.fillRect(x + 1, y + 1, 7, 6, hex(0xA0A8B0));
                s.fillRect(x + 9, y + 1, 6, 6, hex(0x98A0A8));
                s.fillRect(x + 1, y + 8, 4, 7, hex(0x98A0A8));
                s.fillRect(x + 6, y + 8, 9, 7, hex(0xA0A8B0));
                mark(s, b, x + 8, y + 8, p.water);
            }
            return;
        }
        case 's':
            s.fillRect(x, y, 16, 16, hex(0x3070C8));
            for (int j = 0; j < 4; ++j) s.vline(x + 2 + j * 4, y + (static_cast<int>(f / 3) + j * 7) % 12, 5, hex(0xC8F0FF));
            return;
        default: break;
    }
    drawTile(s, 'f', x, y, f);
    switch (c) {
        case 'j': case 'v': {
            const int b = c == 'v';
            const Basin& p = basin(b);
            s.fillRect(x + 6, y + 6, 4, 9, hex(0x585868));
            const double a = st.water[b] ? 0.4 : 0.0;
            s.roundRect(x + 1, y - 3, 14, 14, p.water, hex(0x303040));
            for (int j = 0; j < 4; ++j)
                for (int r = 2; r < 6; ++r) s.pset(x + 8 + static_cast<int>(std::lround(r * std::cos(a + j * 1.571))), y + 4 + static_cast<int>(std::lround(r * std::sin(a + j * 1.571))), p.light);
            mark(s, b, x + 8, y + 4, kWhite);
            return;
        }
        case 'B':
            s.fillRect(x + 2, y + 9, 12, 6, hex(0x484858));
            s.fillRect(x + 1, y + 7, 14, 3, hex(0x787888));
            flameAt(s, x + 8, y + 7, 13, f);
            return;
        case 'l': {
            const bool on = st.furnace || st.lit.count(k) > 0;
            s.fillRect(x + 5, y + 11, 6, 4, hex(0x686878));
            s.fillRect(x + 3, y + 3, 10, 8, hex(0x9898A8));
            s.fillRect(x + 5, y + 4, 6, 6, on ? hex(0xF8D060) : hex(0x303040));
            s.fillRect(x + 1, y, 14, 3, hex(0x787888));
            s.fillRect(x + 6, y - 2, 4, 2, hex(0x787888));
            if (on) flameAt(s, x + 8, y + 9, 6, f + static_cast<uint32_t>(mx * 3));
            return;
        }
        case 'y':
            if (!solid) {
                s.fillRect(x + 3, y + 10, 10, 3, hex(0x706058));
                return;
            }
            s.roundRect(x + 1, y + 2, 14, 13, hex(0xD8B050), hex(0x705020));
            for (int j = 0; j < 5; ++j) s.vline(x + 3 + j * 2, y + 3, 11, hex(0xF0D480));
            s.fillRect(x + 1, y + 7, 14, 3, hex(0xA04830));
            return;
        case 'd': {
            if (st.furnace) return;
            const int p = static_cast<int>((st.t + static_cast<uint32_t>(mx * 37 + my * 53)) % 130);
            s.blendRect(x + 2, y + 5, 12, 8, hex(0x4080D0), 8);
            if (p < 36) {
                for (int j = 0; j < 3; ++j) s.vline(x + 4 + j * 4, y - 12 + (p * 3 + j * 9) % 22, 6, hex(0xA0E0FF));
                s.hline(x + 3 + p % 4, y + 11, 8, hex(0xD0F4FF));
            } else if (p > 96) {  // まえぶれ
                s.fillRect(x + 7, y - 14 + (p - 96) / 6, 2, 3, hex(0xA0E0FF));
            }
            return;
        }
        case 'F':
            s.roundRect(x, y - 8, 16, 23, hex(0xB07050), hex(0x503020));
            s.hline(x + 1, y - 2, 14, hex(0x805038));
            s.fillRect(x + 3, y + 3, 10, 11, hex(0x201418));
            if (st.furnace) flameAt(s, x + 8, y + 13, 10, f);
            return;
        case 'z': {
            const bool on = (17 - my) / 4 < st.drums;
            s.fillRect(x - 1, y + 11, 18, 4, hex(0x5A3420));
            for (int r = 11; r > 0; --r) {
                const Color col = r > 9 ? hex(0x4A2010) : r > 7 ? hex(0xC04830) : hex(0xF8ECD0);
                for (int j = -r; j <= r; ++j) {
                    const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - j * j)));
                    s.hline(x + 8 - w, y + 1 + j, w * 2 + 1, col);
                }
            }
            // いなずまの もん
            for (int j = 0; j < 4; ++j) s.fillRect(x + 9 - j, y - 3 + j, 3, 1, on ? hex(0xF0A800) : hex(0x988878));
            for (int j = 0; j < 4; ++j) s.fillRect(x + 8 - j, y + 1 + j, 3, 1, on ? hex(0xF0A800) : hex(0x988878));
            return;
        }
        case 'q':
            if (solid) drawGate(s, x, y, false);
            return;
        case 'D':
            if (solid) drawGate(s, x, y, true);
            else {
                s.fillRect(x, y, 16, 16, hex(0x4A2C18));
                s.fillRect(x + 2, y + 2, 12, 14, hex(0x181010));
                s.fillRect(x + 4, y + 12, 8, 4, hex(0xD8A060));
            }
            return;
        default: return;
    }
}

void drawTrialOver(Screen& s, const TrialState& st, int camX, int camY, int px, int py, uint32_t f) {
    if (st.kind == TrialKind::None) return;
    if (st.kind >= TrialKind::Metal) return drawTrialOverMore(s, st, camX, camY, px, py, f);
    const MapDef& m = mapDef(st.map);
    if (st.kind == TrialKind::Water && st.helped) {  // はしに なっている ちびがみ
        int n = 0, sx = 0, sy = 0;
        for (int y = 0; y < m.h(); ++y)
            for (int x = 0; x < m.w(); ++x)
                if (m.at(x, y) == 's') { sx += x; sy += y; ++n; }
        if (n > 0 && std::abs(px - sx * 16 / n) + std::abs(py - sy * 16 / n) > 14)
            drawChibi(s, st.helper, sx * 16 / n - camX - 8, sy * 16 / n - camY - 12 + static_cast<int>((f / 24) % 2), 1);
    }
    if (st.kind == TrialKind::Fire && !st.furnace) {
        struct L { int x, y, r; };
        std::vector<L> ls;
        const int r = st.flame > 0 ? 34 + st.flame * 30 / std::max(1, st.flameMax) + static_cast<int>(f / 6) % 2 : 26;
        ls.push_back({px + 8 - camX, py + 4 - camY, r});
        for (int y = 0; y < m.h(); ++y)
            for (int x = 0; x < m.w(); ++x) {
                const char c = m.at(x, y);
                if (c == 'B' || (c == 'l' && st.lit.count(TrialState::key(x, y)))) ls.push_back({x * 16 + 8 - camX, y * 16 + 4 - camY, 40});
            }
        const int y0 = std::max(0, (kTrialGateY + 1) * 16 - camY), y1 = std::min(kScreenH, (trialHallY(st.map) - 1) * 16 - camY);
        const Color dark = hex(0x080818);
        for (int y = y0; y < y1; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                int a = 11;
                for (const auto& l : ls) {
                    const int d2 = (x - l.x) * (x - l.x) + (y - l.y) * (y - l.y), R = l.r * l.r;
                    if (d2 < R) a = std::min(a, 11 * d2 / R);
                }
                if (a > 0) s.pset(x, y, mix(s.get(x, y), dark, a));
            }
        if (st.flame > 0) {
            flameAt(s, px + 8 - camX, py - 5 - camY, 5 + st.flame * 6 / std::max(1, st.flameMax), f);
        }
    }
    // のこり・みずの ようす (みぎうえ)
    if (py < (kTrialGateY + 1) * 16) return;
    if (st.kind == TrialKind::Water) {
        s.roundRect(kScreenW - 74, 4, 70, 24, hex(0xFFF8E8), ui::kFrame);
        for (int b = 0; b < 2; ++b) {
            const int x = kScreenW - 68 + b * 33;
            mark(s, b, x + 5, 16, basin(b).water);
            s.rect(x + 12, 9, 14, 14, hex(0x505060));
            s.fillRect(x + 13, st.water[b] ? 11 : 21, 12, st.water[b] ? 11 : 1, basin(b).water);
        }
    } else if (st.kind == TrialKind::Fire && !st.furnace) {
        s.roundRect(kScreenW - 90, 4, 86, 24, hex(0xFFF8E8), ui::kFrame);
        flameAt(s, kScreenW - 80, 23, 13, f);
        s.fillRect(kScreenW - 70, 13, 60, 6, hex(0x605850));
        const int w = st.flameMax > 0 ? 60 * st.flame / st.flameMax : 0;
        s.fillRect(kScreenW - 70, 13, w, 6, st.flame <= 5 ? hex(0xE84020) : hex(0xF8A030));
    }
}

// ---------------------------------------------------------------- たいこ
const std::array<std::array<DrumPattern, 3>, 3>& drumPatterns() {
    static const std::array<std::array<DrumPattern, 3>, 3> p = {{
        {{{"x...x...", 17}, {"x.x.x.x.", 17}, {"x.x.xxx.", 17}}},
        {{{"x.xxx...", 16}, {"xxx.x.x.", 16}, {"x..x..x.", 16}}},
        {{{"x.o.x.o.", 16}, {"xxo.xxo.", 16}, {"x..ox.oo", 15}}},
    }};
    return p;
}
namespace {
const Sfx& don() {
    static const Sfx s = {{0, {0, 170.f, 62.f, 0.16f, 0.5f, Wave::Triangle}}, {0, {2, 900.f, 200.f, 0.04f, 0.22f, Wave::Noise}}};
    return s;
}
const Sfx& ka() {
    static const Sfx s = {{0, {0, 1150.f, 800.f, 0.04f, 0.28f, Wave::Pulse25}}, {0, {2, 5200.f, 0, 0.03f, 0.16f, Wave::Noise}}};
    return s;
}
const Sfx& tick() {
    static const Sfx s = {{0, {1, 1600.f, 0, 0.02f, 0.08f, Wave::Pulse12}}};
    return s;
}
const Sfx& bolt() {
    static const Sfx s = {{0, {2, 6000.f, 400.f, 0.5f, 0.35f, Wave::Noise}}, {0, {0, 523.f, 0, 0.1f, 0.3f, Wave::Pulse50}}, {8, {0, 784.f, 0, 0.1f, 0.3f, Wave::Pulse50}},
                          {8, {0, 1047.f, 0, 0.3f, 0.3f, Wave::Pulse50}}};
    return s;
}
}  // namespace

void DrumGame::start(int stage, bool wide) {
    *this = DrumGame{};
    stage_ = std::clamp(stage, 0, 2);
    wide_ = wide;
}
// なんども しっぱいすると すこし ゆっくりに なる
int DrumGame::slot() const { return cur().slot + std::min(fails_ / 2, 4) * 2; }
char DrumGame::due() const {
    if (t_ < lap() || t_ >= lap() * 2 || (t_ - lap()) % slot() != 0) return 0;
    const char n = cur().notes[(t_ - lap()) / slot()];
    return n == '.' ? 0 : n;
}
void DrumGame::judge(Console& c) {
    int notes = 0, ok = 0;
    for (int i = 0; i < 8; ++i) {
        if (cur().notes[i] == '.') continue;
        ++notes;
        if (hit_[static_cast<size_t>(i)] == 1) ++ok;
        else hit_[static_cast<size_t>(i)] = 2;
    }
    good_ = ok >= notes - (notes > 3 ? 1 : 0) && extra_ <= 1 ? 1 : 2;
    c.audio().play(good_ == 1 ? bolt() : sfx::bump());
}
DrumGame::Result DrumGame::update(Console& c) {
    Input& in = c.input();
    if (in.pressed(kStart)) return Result::Quit;
    ++t_;
    if (pulse_ > 0) --pulse_;
    const int L = lap(), S = slot();
    if (t_ >= 0 && t_ < L * 2 && t_ % (S * 2) == 0) c.audio().play(tick());
    if (t_ >= 0 && t_ < L && t_ % S == 0 && cur().notes[t_ / S] != '.') {  // おてほん
        last_ = cur().notes[t_ / S];
        c.audio().play(last_ == 'x' ? don() : ka());
        pulse_ = 8;
    }
    const char hit = in.pressed(kA) ? 'x' : in.pressed(kB) ? 'o' : 0;
    if (hit && t_ < L * 2) {
        last_ = hit;
        c.audio().play(hit == 'x' ? don() : ka());
        pulse_ = 8;
        const int win = std::min(wide_ ? 9 : 7, S / 2), at = t_ - L;
        if (at >= -win) {
            int best = -1, bd = 99;
            for (int i = 0; i < 8; ++i) {
                const int d = at - i * S;
                if (cur().notes[i] != hit || hit_[static_cast<size_t>(i)] || d < -win || d > win + 3) continue;  // おとの おくれの ぶん すこし おそくても よい
                if (std::abs(d) < bd) { bd = std::abs(d); best = i; }
            }
            if (best >= 0) hit_[static_cast<size_t>(best)] = 1;
            else ++extra_;
        }
    }
    if (t_ == L * 2) judge(c);
    if (t_ >= L * 2 + 64) {
        const bool good = good_ == 1;
        hit_.fill(0);
        extra_ = good_ = 0;
        t_ = -24;
        if (!good) {
            ++fails_;
        } else {
            fails_ = 0;
            if (++pattern_ >= 3) {
                pattern_ = 2;
                return Result::Clear;
            }
        }
    }
    return Result::None;
}
void DrumGame::draw(Screen& s, uint32_t f) const {
    s.blendRect(0, 0, kScreenW, kScreenH, hex(0x101028), 13);
    const int cx = kScreenW / 2, cy = 142, R = 76, L = lap(), S = slot();
    const bool mine = t_ >= L && t_ < L * 2;
    const char* say = t_ < 0 ? "よーく きくんじゃ！" : t_ < L ? "ライゾウの おてほん…" : t_ < L * 2 ? "いまじゃ！ まねて うて！" : good_ == 1 ? "よし！ いい おとじゃ！" : "おしい！ もういちど！";
    ui::window(s, 20, 8, kScreenW - 40, 30);
    s.text(cx - Screen::textWidth(say) / 2, 19, say, mine ? ui::kAccent : ui::kText, ui::kTextShadow);
    auto disc = [&](int x, int y, int r, Color c) {
        for (int j = -r; j <= r; ++j) {
            const int w = static_cast<int>(std::sqrt(static_cast<double>(r * r - j * j)));
            s.hline(x - w, y + j, w * 2 + 1, c);
        }
    };
    // みちすじ
    for (int k = 0; k < 96; ++k) s.fillRect(cx + static_cast<int>(R * std::sin(k * 0.06545)), cy - static_cast<int>(R * std::cos(k * 0.06545)), 2, 2, mine ? hex(0xF8D060) : hex(0x687090));
    // たいこ
    const int d = pulse_ > 4 ? 3 : 0;
    disc(cx, cy, 58, hex(0x3A1810));
    disc(cx, cy, 55, last_ == 'o' && pulse_ > 0 ? hex(0xF8B050) : hex(0xC04830));
    disc(cx, cy, 45 - d, last_ == 'x' && pulse_ > 0 ? hex(0xFFFFE8) : hex(0xF4E4C4));
    for (int k = 0; k < 16; ++k) disc(cx + static_cast<int>(50 * std::cos(k * 0.3927)), cy + static_cast<int>(50 * std::sin(k * 0.3927)), 2, hex(0xF0C850));
    const Color bc = good_ == 1 ? hex(0xF0A000) : hex(0xC8B088);
    for (int k = 0; k < 14; ++k) s.fillRect(cx + 7 - k, cy - 22 + k + (k > 13), 9, 1, bc);
    for (int k = 0; k < 16; ++k) s.fillRect(cx + 4 - k, cy - 8 + k * 2, 9 - k / 3, 2, bc);
    // しるし: どん = おおきな まる、かっ = ちいさな ひしがた
    for (int i = 0; i < 8; ++i) {
        const char n = cur().notes[i];
        if (n == '.') continue;
        if (t_ < i * S) continue;  // おてほんで うった ところから あらわれる
        const double a = i * 0.7854;
        const int x = cx + static_cast<int>(R * std::sin(a)), y = cy - static_cast<int>(R * std::cos(a));
        const int h = hit_[static_cast<size_t>(i)];
        const Color c = h == 1 ? hex(0x60E090) : h == 2 ? hex(0x707080) : n == 'x' ? hex(0xF8E060) : hex(0x60C8F8);
        if (n == 'x') {
            disc(x, y, 9, hex(0x181828));
            disc(x, y, 7, c);
            s.text(x - 3, y - 3, "A", hex(0x302820), kClear);
        } else {
            for (int j = -9; j <= 9; ++j) s.hline(x - (9 - std::abs(j)), y + j, (9 - std::abs(j)) * 2 + 1, std::abs(j) > 7 ? hex(0x181828) : c);
            s.text(x - 3, y - 3, "B", hex(0x182838), kClear);
        }
    }
    // まわる いなずま
    if (t_ >= 0 && t_ < L * 2) {
        const double a = (t_ % L) * 6.28318 / L;
        for (int k = 5; k >= 0; --k) {
            const double b = a - k * 0.07;
            disc(cx + static_cast<int>(R * std::sin(b)), cy - static_cast<int>(R * std::cos(b)), k == 0 ? 4 : 2, k == 0 ? kWhite : mix(hex(0xF8E060), hex(0x101028), k * 2));
        }
    }
    if (t_ >= L * 2 && good_ == 1 && (f / 3) % 2) s.blendRect(0, 0, kScreenW, kScreenH, hex(0xFFF8C0), 4);
    for (int i = 0; i < 3; ++i) disc(cx - 18 + i * 18, 244, 5, i < pattern_ || (i == pattern_ && good_ == 1) ? hex(0xF8D060) : hex(0x505870));
    const char* help = stage_ < 2 ? "A:どん    START:やめる" : "A:どん  B:かっ  START:やめる";
    s.text(cx - Screen::textWidth(help) / 2, 264, help, hex(0xD0D8F0), kClear);
}

}  // namespace uri::rpg
