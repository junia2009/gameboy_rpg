// HOVER DODGE 2 STAR LEAF ーほしめぐりの レイー   がめんの ながれ と 表示
#include <array>
#include <cstdio>
#include <functional>

#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "art.h"
#include "flight.h"
#include "icons.h"
#include "scenery.h"
#include "sound.h"
#include "stage.h"
#include "story2.h"
#include "voyage.h"
#include "wrap.h"

namespace uri::ray {
namespace {

constexpr auto kTitle = "HOVER DODGE 2";
constexpr const char* kWorldName[kWorlds] = {"アイギス", "ネレイス", "ユメユキ", "ヘファイス", "ノクス", "？？？", "エリュシオン", "ブロンテス", "ラビュリントス", "エレボス"};
constexpr const char* kWorldNote[kWorlds] = {"みどりの ほし", "うみの ほし", "ゆきの ほし", "ほのおの ほし", "よるの ほし", "こだまの ほし", "はなぞのの ほし", "かみなりの ほし", "めいろの ほし", "よるの たての なか"};
const Color kGunColor[kGuns] = {hex(0x8888A8), hex(0xFFD65A), hex(0x96F0F0), hex(0xFFCE6E), hex(0xE8BE6E), hex(0x78E08C), hex(0xBEFAFF)};
constexpr const char* kLeafName[5] = {"ひだまりのは", "しおさいのは", "こなゆきのは", "ほむらのは", "よあけのは"};
const Color kGold = hex(0xFFD860), kSky = hex(0x90D8FF), kPanel = hex(0x20204C), kPink = hex(0xFF90A8), kGray = hex(0x8888A8);

const Color kSeedColor[4] = {hex(0x90F0B8), hex(0xFFE870), hex(0xB0C8FF), hex(0xC890FF)};

std::string num(int v) { return std::to_string(v); }

class Game final : public Scene {
public:
    void enter(Console& c) override {
        saved_ = p_.decode(c.loadData(kSaveKey));
        cursor_ = saved_ ? 0 : 1;
        c.audio().playMusic(&sound::title);
    }

    void update(Console& c) override {
        ++t_;
        if (fade_ != 0) {  // くらくして きりかえ
            fade_ += fadeDir_;
            if (fade_ >= 16) { fadeDir_ = -1; auto f = std::move(pending_); pending_ = nullptr; if (f) f(); }
            if (fade_ > 0 && fadeDir_ > 0) return;
            if (fade_ > 0) return;
            fadeDir_ = 0; fade_ = 0;
        }
        switch (mode_) {
            case Mode::Title: updateTitle(c); break;
            case Mode::Talk: updateTalk(c); break;
            case Mode::Map: updateMap(c); break;
            case Mode::Menu: updateMenu(c); break;
            case Mode::Fly: updateFly(c); break;
            case Mode::Trip: updateTrip(c); break;
            case Mode::Act: updateAct(c); break;
            case Mode::Credits: updateCredits(c); break;
        }
    }

    void draw(Console&, Screen& s) override {
        gBloom = p_.second() && mode_ != Mode::Title && (mode_ != Mode::Talk || script_ != kAfter[5]) && (mode_ != Mode::Credits || p_.ended > 1);
        switch (mode_) {
            case Mode::Title: drawTitle(s); break;
            case Mode::Talk: drawTalk(s); break;
            case Mode::Map: drawMap(s); break;
            case Mode::Menu: drawMenu(s); break;
            case Mode::Fly: drawFly(s); break;
            case Mode::Trip: drawVoyage(s, trip_, t_); drawTripNote(s); break;
            case Mode::Act: drawAct(s); break;
            case Mode::Credits: drawCredits(s); break;
        }
        if (fade_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x080818), std::min(16, fade_));
    }

private:
    enum class Mode { Title, Talk, Map, Menu, Fly, Trip, Act, Credits };
    Mode mode_ = Mode::Title;
    Profile p_;
    bool saved_ = false;
    int t_ = 0, cursor_ = 0;
    int fade_ = 0, fadeDir_ = 0;
    std::function<void()> pending_;

    void go(std::function<void()> f) { if (fadeDir_ > 0) return; pending_ = std::move(f); fade_ = 1; fadeDir_ = 1; }
    void save(Console& c) { c.saveData(kSaveKey, p_.encode()); saved_ = true; }
    static void play(Console& c, int id) { c.audio().play(sound::of(id)); }

    void home(Console& c) {
        const auto& carts = c.cartridges();
        int at = 0;
        for (size_t i = 0; i < carts.size(); ++i) if (carts[i]->title() == kTitle) at = static_cast<int>(i);
        c.goToMenu(at);
    }

    static void panel(Screen& s, int x, int y, int w, int h, Color edge = hex(0x90D8FF)) {
        s.roundRect(x, y, w, h, kPanel, kInk);
        s.roundRect(x + 1, y + 1, w - 2, h - 2, kPanel, edge);
        s.gradientV(x + 3, y + 3, w - 6, h - 6, hex(0x2C2C64), hex(0x181840));
    }
    static void bar(Screen& s, int x, int y, int w, float r, Color hi, Color lo) {
        s.fillRect(x - 1, y - 1, w + 2, 7, kInk);
        s.fillRect(x, y, w, 5, hex(0x404060));
        const int n = static_cast<int>(std::ceil(std::clamp(r, 0.f, 1.f) * static_cast<float>(w)));
        s.fillRect(x, y, n, 5, lo); s.fillRect(x, y, n, 2, hi);
    }

    // ------------------------------------------------------------ タイトル
    bool sure_ = false;
    void updateTitle(Console& c) {
        auto& in = c.input();
        if (in.pressed(kB)) { if (sure_) { sure_ = false; return; } home(c); return; }
        if (saved_ && in.pressed(kUp | kDown) && !sure_) { cursor_ ^= 1; c.audio().play(sfx::cursor()); }
        if (!in.pressed(kA | kStart)) return;
        if (cursor_ == 1 && saved_ && !sure_) { sure_ = true; play(c, SNo); return; }
        play(c, SCheck);
        const bool fresh = cursor_ == 1;
        go([this, &c, fresh] {
            sure_ = false;
            if (fresh) { p_ = Profile{}; world_ = pick_ = 0; talk(c, kOpening, [this, &c] { p_.mark(kOpeningBit); save(c); startTrip(c, -1, 0, false, [this, &c] { openMap(c, 0); }); }); }
            else openMap(c, -1);
        });
    }
    void drawTitle(Screen& s) {
        const float cam = static_cast<float>(t_) * .5f;
        background(s, 0, 0, cam, 0, t_, 0, 288);
        for (int x = -1; x < 16; ++x) for (int y = 0; y < 3; ++y) s.blit(tile(0, '#', y ? 0 : 1, static_cast<int>(hash2(x + static_cast<int>(cam) / 16, y) & 3)), x * 16 - static_cast<int>(cam) % 16 + 16, 244 + y * 16);
        for (int i = 0; i < 12; ++i) {  // まいちる ほしのは
            const int x = wrap(i * 53 - t_ / 2, 280) - 20, y = wrap(i * 37 + t_ / 3, 230);
            leafIcon(s, x + static_cast<int>(std::sin(static_cast<float>(t_ + i * 30) * .04f) * 8), y, kLeafColor[i % 5]);
        }
        const int ly = 12 + static_cast<int>(std::sin(static_cast<float>(t_) * .04f) * 2);
        const auto logo = [&](int x, int y, const char* text, Color col) {
            for (auto [ox, oy] : {std::pair{-2, 0}, {2, 0}, {0, -2}, {0, 2}, {2, 3}, {-1, 3}}) s.bigText(x + ox, y + oy, text, kInk, kClear, 3);
            s.bigText(x, y, text, col, kClear, 3);
        };
        logo(22, ly, "HOVER", kWhite); logo(50, ly + 28, "DODGE", kWhite); logo(190, ly + 14, "2", hex(0xFFE070));
        s.fillRect(20, 72, 200, 14, kInk); centered(s, 75, "STAR LEAF ほしめぐりの レイ", kSky);
        stand(s, spr("rayBig"), 112, 250, false, 2);
        stand(s, spr("paulo", t_ / 16 % 2), 186, 160 + static_cast<int>(std::sin(static_cast<float>(t_) * .06f) * 5), true);
        panel(s, 46, 246, 148, 38);
        if (sure_) { centered(s, 253, "きえちゃうけど いい?", kPink); centered(s, 268, "A はい   B いいえ", kWhite); return; }
        const char* items[] = {"つづきから", "はじめから"};
        for (int i = 0; i < 2; ++i) {
            const bool off = i == 0 && !saved_;
            s.text(84, 253 + i * 14, items[i], off ? hex(0x606080) : cursor_ == i ? kGold : kWhite, kInk);
            if (cursor_ == i) leafIcon(s, 68, 251 + i * 14, kLeafColor[0]);
        }
    }

    // ------------------------------------------------------------ かいわ
    Script script_;
    size_t line_ = 0;
    int chars_ = 0, talkWorld_ = 0, flash_ = 0;
    char guest_ = 0;
    bool echoIn_ = false;  // 第2部: エコーも よこに いる
    std::vector<std::string> words_;
    std::function<void()> talkEnd_;

    void talk(Console& c, const Script& script, std::function<void()> end) {
        script_ = script; line_ = 0; chars_ = 0; flash_ = 0; talkEnd_ = std::move(end); mode_ = Mode::Talk; talkWorld_ = world_;
        guest_ = 0;
        for (const char* l : script_) if (l[1] == ':' && std::string_view("-RUEPN").find(l[0]) == std::string_view::npos) { guest_ = l[0]; break; }
        echoIn_ = world_ >= kFirstPart || script_ == kSecond;
        c.audio().playMusic(script_ == kAfter[5] || (!script_.empty() && std::string_view(script_[0]) == "@5") ? &sound::memory : &sound::talk);
        prepare(c);
    }
    void prepare(Console& c) {
        while (line_ < script_.size() && script_[line_][1] != ':') {
            const char* l = script_[line_++];
            if (l[0] == '@') talkWorld_ = l[1] - '0';
            if (l[0] == '!') { flash_ = 24; play(c, SDawn); }
            if (l[0] == '^') {  // たびを はさんで つづきへ
                const int from = talkWorld_, to = l[1] - '0';
                words_.clear(); chars_ = 0;
                go([this, &c, from, to] { talkWorld_ = to; guest_ = 'P'; startTrip(c, from, to, true, [this, &c] { mode_ = Mode::Talk; prepare(c); }); });
                return;
            }
        }
        if (line_ >= script_.size()) { finishTalk(); return; }
        const char* l = script_[line_];
        const char who = l[0];
        if (who != '-' && who != 'R' && who != 'U' && !(who == 'E' && echoIn_)) guest_ = who;
        words_ = wrapText(l + 2, (who == '-' ? kNarrFrame : kTalkFrame).cols);
        chars_ = 0;
    }
    void finishTalk() { auto f = std::move(talkEnd_); talkEnd_ = nullptr; if (f) go(std::move(f)); }
    int talkLength() const { int n = 0; for (const auto& w : words_) n += Screen::textWidth(w) / 8; return n; }
    void updateTalk(Console& c) {
        if (flash_ > 0) --flash_;
        if (!talkEnd_ || words_.empty()) return;
        auto& in = c.input();
        const int total = talkLength();
        if (chars_ < total) { chars_ += 1; if (chars_ % 4 == 0) c.audio().play({{0, {1, script_[line_][0] == 'R' ? 520.f : script_[line_][0] == 'U' ? 980.f : 720.f, 0, .02f, .10f, Wave::Pulse25}}}); }
        if (in.pressed(kStart)) { finishTalk(); return; }
        if (in.pressed(kA | kB)) {
            if (chars_ < total) chars_ = total;
            else { ++line_; c.audio().play(sfx::cursor()); prepare(c); }
        }
    }
    void drawTalk(Screen& s) {
        const bool space = script_ == kOpening;
        if (space && talkWorld_) { starfield(s, static_cast<float>(t_) * 1.2f, t_); planet(s, 0, 186, 62, 26, t_); }
        else background(s, talkWorld_, 0, static_cast<float>(t_) * (space ? 1.6f : 0.f) + 40, space && !talkWorld_ ? -1500.f : 0.f, t_, 0, 288);
        if (space && !talkWorld_) for (int i = 0; i < 5; ++i) cloud(s, wrap(i * 83 - t_ * (1 + i % 2), 320) - 40, 150 + i * 23 % 60, kWhite, hex(0xC8E8F8));
        const int gy = 190;
        if (!space) {
            for (int x = 0; x < 15; ++x) for (int y = 0; y < 7; ++y) s.blit(tile(talkWorld_, '#', y ? 0 : 1, static_cast<int>(hash2(x, y) & 3)), x * 16, gy + y * 16);
            const char who = line_ < script_.size() ? script_[line_][0] : '-';
            const bool speak = chars_ < talkLength();
            const int hop = who == 'R' && speak && chars_ % 8 < 4 ? 1 : 0;
            stand(s, spr("ray", (t_ / 24) % 2), 66, gy + 1 - hop);
            stand(s, spr("paulo", (t_ / 16) % 2), 32, gy - 22 + static_cast<int>(std::sin(static_cast<float>(t_) * .07f) * 4) - (who == 'U' && speak ? chars_ % 6 / 2 : 0));
            if (echoIn_) stand(s, spr("ray", (t_ / 24 + 1) % 2, 1), 106, gy + 1 - (who == 'E' && speak && chars_ % 8 < 4 ? 1 : 0));
            if (guest_) {
                const Cast* g = castOf(guest_);
                const int gh = who == guest_ && speak && chars_ % 8 < 4 ? 1 : 0;
                const int fl = static_cast<int>(std::sin(static_cast<float>(t_) * .05f) * 4);
                if (guest_ == 'E') stand(s, spr("ray", (t_ / 24 + 1) % 2, 1), 176, gy + 1 - gh, true);
                else if (std::string_view("YTAB").find(guest_) != std::string_view::npos) s.blit(spr("faces", g->face), 154, gy - 64 + fl);
                else if (guest_ == 'P') { ring(s, 176, static_cast<float>(gy - 30 + fl), 20 + static_cast<float>(t_ % 40) * .2f, hex(0x80F0FF)); stand(s, spr("pallas"), 176, gy - 16 + fl); }
                else stand(s, spr(g->body, (t_ / 28) % 2), 176, gy + 1 - gh);
            }
        } else {
            craft(s, 116 + std::sin(static_cast<float>(t_) * .02f) * 14, 114 + std::sin(static_cast<float>(t_) * .05f) * 6, 0, .75f, .6f, t_);
            if (guest_ == 'P') { const int y = 78 + static_cast<int>(std::sin(static_cast<float>(t_) * .05f) * 4); ring(s, 176, static_cast<float>(y - 14), 20 + static_cast<float>(t_ % 40) * .2f, hex(0x80F0FF)); stand(s, spr("pallas"), 176, y); }
        }
        if (line_ < script_.size()) {
            const char who = script_[line_][0];
            const Cast* cast = castOf(who);
            panel(s, 3, 212, 234, 73, who == 'E' ? kWhite : who == 'R' ? hex(0x5898FF) : who == 'U' ? hex(0xFFA848) : kSky);
            int x = 16, y = cast ? 236 : 226;
            if (cast) {
                s.roundRect(9, 224, 48, 48, hex(0x5068B0), kInk);
                s.blit(spr("faces", cast->face, who == 'E' ? 1 : 0), 11, 226);
                x = 62;
                s.text(62, 220, cast->name, kGold, kInk);
            }
            int left = chars_;
            for (const auto& w : words_) {
                size_t i = 0;
                while (i < w.size() && left > 0) { nextCodepoint(w, i); --left; }
                s.text(x, y, std::string_view(w).substr(0, i), kWhite, kInk);
                y += 15;
            }
            if (chars_ >= talkLength() && t_ / 16 % 2) s.text(222, 272, "▼", kGold);
        }
        if (flash_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, std::min(15, flash_));
    }

    // ------------------------------------------------------------ ほしの ちず
    int world_ = 0, pick_ = 0, chat_ = 0;
    float slide_ = 0;
    void openMap(Console& c, int world) {
        mode_ = Mode::Map;
        if (world >= 0) { world_ = world; pick_ = 0; }
        else {  // いちばん さきの ほし・ステージへ
            world_ = 0;
            world_ = p_.at;  // レイが いる ほし
            if (p_.saw(kSecondBit)) for (int w = kFirstPart; w < kWorlds; ++w) if (p_.worldOpen(w) && !p_.saw(arriveBit(w))) world_ = w;  // とぶ とちゅうだった
            pick_ = 0;
        }
        for (int k = 0; k < nodesIn(world_); ++k) if (p_.nodeOpen(world_, k)) pick_ = k;
        slide_ = static_cast<float>(world_);
        c.audio().playMusic(&sound::map);
    }
    bool greet(Console& c) {
        if (p_.moved) {  // まえの セーブ: スキルと そうびが かわった おしらせ
            p_.moved = false; save(c);
            go([this, &c] { talk(c, kMoved, [this, &c] { openMap(c, -1); }); });
            return true;
        }
        if (p_.second() && !p_.saw(kSecondBit)) {  // 第2部の はじまり
            p_.mark(kSecondBit); save(c);
            go([this, &c] { world_ = 0; talk(c, kSecond, [this, &c] { startTrip(c, p_.at, -1, true, [this, &c] { startFlight(c, kFirstPart - 1); }); }); });
            return true;
        }
        if (world_ != p_.at || p_.saw(arriveBit(world_))) return false;
        p_.mark(arriveBit(world_));
        save(c);
        const int w = world_;
        go([this, &c, w] { talk(c, arriveOf(w), [this, &c, w] { openMap(c, w); }); });
        return true;
    }
    void updateMap(Console& c) {
        auto& in = c.input();
        slide_ += (static_cast<float>(world_) - slide_) * .14f;
        if (greet(c)) return;
        if (in.pressed(kLeft | kRight)) {
            const int n = world_ + (in.pressed(kRight) ? 1 : -1);
            if (n >= 0 && n < kWorlds && p_.worldOpen(n)) { world_ = n; pick_ = 0; c.audio().play(sfx::cursor()); } else play(c, SNo);
        }
        if (in.pressed(kUp | kDown)) {
            const int n = pick_ + (in.pressed(kDown) ? 1 : -1);
            if (n >= 0 && n < nodesIn(world_) && p_.nodeOpen(world_, n)) { pick_ = n; c.audio().play(sfx::cursor()); } else play(c, SNo);
        }
        if (in.pressed(kB | kStart)) { play(c, SSwitch); mode_ = Mode::Menu; tab_ = row_ = 0; return; }
        if (in.pressed(kSelect)) {
            if (world_ != p_.at) { play(c, SNo); return; }
            const auto& list = chatOf(world_);
            // クリアまえに さきの はなしを しない (第2部)
            const size_t known = world_ >= kFirstPart && !p_.isCleared(bossOf(world_)) ? 1 : list.size();
            const Script& say = list[static_cast<size_t>(chat_++) % known];
            const int w = world_, k = pick_;
            play(c, SRadio);
            go([this, &c, &say, w, k] { talk(c, say, [this, &c, w, k] { openMap(c, w); pick_ = k; }); });
            return;
        }
        if (in.pressed(kA)) { play(c, SCheck); const int n = nodeOf(world_, pick_); if (p_.at != world_ && !p_.saw(arriveBit(world_))) { const int w = world_; travel(c, w, [this, &c, w] { openMap(c, w); }); } else travel(c, world_, [this, &c, n] { launch(c, n); }); }
    }
    static void medalDots(Screen& s, int x, int y, int bits) {
        for (int i = 0; i < 3; ++i) {
            const bool on = bits >> i & 1;
            disc(s, x + i * 12, y, 4, on ? hex(0xC08020) : hex(0x101030)); disc(s, x + i * 12, y, 3, on ? kGold : hex(0x383864));
            if (on) s.fillRect(x + i * 12 - 1, y - 1, 2, 2, hex(0xF04050));
        }
    }
    void drawMap(Screen& s) {
        starfield(s, slide_ * 120 + static_cast<float>(t_) * .1f, t_);
        for (int w = 0; w < kWorlds; ++w) {
            const float d = static_cast<float>(w) - slide_;
            if (std::fabs(d) > 1.6f) continue;
            const int x = 120 + static_cast<int>(d * 150), y = 92 + static_cast<int>(std::fabs(d) * 14);
            if (!p_.worldOpen(w)) { disc(s, x, y, 22, hex(0x181840)); ring(s, static_cast<float>(x), static_cast<float>(y), 23, hex(0x505088)); s.bigText(x - 8, y - 8, "?", hex(0x7070A0), kClear, 2); continue; }
            planet(s, w, x, y, w == world_ ? 46 : 26, t_);
        }
        const float a = static_cast<float>(t_) * .022f;  // まわる きたい
        const int sx = 120 + static_cast<int>(std::cos(a) * 74), sy = 92 + static_cast<int>(std::sin(a) * 20);
        if (world_ == p_.at && std::sin(a) > -.2f) craft(s, static_cast<float>(sx), static_cast<float>(sy), 0, .46f, .5f, t_, std::sin(a) > 0);
        centered(s, 10, kWorldNote[world_], kSky);
        bigCentered(s, 22, world_ == 5 && !p_.isCleared(bossOf(5)) ? "？？？" : world_ == 5 ? "エコー" : kWorldName[world_], kWhite, kInk, 2);
        if (t_ / 20 % 2) {
            if (world_ > 0) s.text(8, 88, "←", kGold, kInk);
            if (world_ < kWorlds - 1 && p_.worldOpen(world_ + 1)) s.text(224, 88, "→", kGold, kInk);
        }
        const int step = nodesIn(world_) > 3 ? 18 : 22, top = nodesIn(world_) > 3 ? 144 : 148;
        panel(s, 8, top, 224, 16 + nodesIn(world_) * step);
        for (int k = 0; k < nodesIn(world_); ++k) {
            const int n = nodeOf(world_, k), y = top + 11 + k * step;
            const bool open = p_.nodeOpen(world_, k), boss = isBossNode(n);
            if (k == pick_) { s.blendRect(12, y - 5, 216, 19, hex(0x5870D0), 8); leafIcon(s, 15, y - 1, leafTint(world_)); }
            s.text(30, y, !open ? "- - - - -" : levelAt(n).name, !open ? hex(0x606090) : boss ? kPink : kWhite, kInk);
            if (p_.isCleared(n)) s.text(172, y, "★", kGold, kInk);
            if (open && !boss) medalDots(s, 192, y + 4, p_.medals[static_cast<size_t>(n)]);
        }
        const int hx = 12;
        s.text(hx, 240, "Lv" + num(p_.level), kGold, kInk);
        s.text(hx + 44, 240, "HP" + num(p_.maxHp()), kWhite, kInk);
        s.blit(spr("items", 0), 104, 233); s.text(120, 240, num(p_.seeds), kWhite, kInk);
        s.blit(spr("items", 3), 172, 234); s.text(192, 240, num(p_.medalCount()), kWhite, kInk);
        s.text(12, 258, world_ == p_.at ? "A しゅっぱつ     SELECT はなす" : "A この ほしへ とぶ", world_ == p_.at ? kSky : kGold, kInk);
        // メニューの おさそい: おぼえられる スキル → この ほしに あう そうび
        bool learn = false;
        for (int n = 0; n < kTree; ++n) learn = learn || (p_.unlocked(n) && p_.tr(n) < kTreeInfo[n].max && p_.sp >= kTreeInfo[n].cost);
        const int tip = kGearTip[p_.at];
        const bool gear = !p_.wears(tip) && (p_.owns(tip) || p_.seeds >= kGearInfo[tip].cost);
        const bool first = learn && (!gear || t_ / 150 % 2);
        s.text(12, 272, first ? "B メニュー (スキルが おぼえられる!)" : gear ? "B おすすめ: " + std::string(kGearInfo[tip].name) : "B メニュー (スキル・そうび・じゅう)", first || gear ? kGold : kSky, kInk);
    }

    // スキルの せつめいの うらがわ: くみあわせボーナスと セットボーナス
    static Color leafTint(int w) { return w < 5 ? kLeafColor[w] : w < kFirstPart ? kWhite : kSeedColor[w - kFirstPart]; }

    // ------------------------------------------------------------ メニュー
    int tab_ = 0, row_ = 0;
    std::string note_;
    int noteT_ = 0;
    void say(const char* text) { note_ = text; noteT_ = 150; }
    int seedShown() const { int n = 0; while (n < 3 && p_.seed(n + 1)) ++n; return t_ / 400 % (n + 1); }
    // ページ: 0=スキル 1=そうび 2=じゅう 3=おみせ 4=きろく
    int node_ = 0, gear_ = 0;       // スキルツリーと そうびの カーソル
    bool forget_ = false;           // おぼえなおしの かくにん
    int rows() const { return tab_ == 2 ? kGuns : tab_ == 3 ? 3 : 1; }
    void turnPage(Console& c, int d) { tab_ = (tab_ + d + 5) % 5; row_ = 0; noteT_ = 0; forget_ = false; c.audio().play(sfx::cursor()); }
    // ツリーの なかを うごく。はしから でると となりの ページ
    static constexpr int kColOf[6] = {0, 1, 1, 2, 2, 3};
    void moveTree(Console& c, int dx, int dy) {
        const int b = node_ / 6, k = node_ % 6, last = p_.second() ? kBranches : kBranches - 1;
        int col = kColOf[k], lane = k == 2 || k == 4 ? 1 : 0;
        if (dx) {
            col += dx;
            if (col < 0 || col > 3) { turnPage(c, dx); return; }
        } else if ((col == 1 || col == 2) && lane + dy >= 0 && lane + dy < 2) lane += dy;
        else { const int to = (b + dy + last) % last; lane = dy > 0 ? 0 : 1; node_ = to * 6 + (col == 0 ? 0 : col == 3 ? 5 : col * 2 - 1 + lane); forget_ = false; c.audio().play(sfx::cursor()); return; }
        node_ = b * 6 + (col == 0 ? 0 : col == 3 ? 5 : col * 2 - 1 + lane);
        forget_ = false;
        c.audio().play(sfx::cursor());
    }
    void updateMenu(Console& c) {
        auto& in = c.input();
        if (noteT_ > 0) --noteT_;
        if (in.pressed(kB | kStart)) { play(c, SSwitch); save(c); mode_ = Mode::Map; return; }
        if (in.pressed(kL | kR)) { turnPage(c, in.pressed(kR) ? 1 : -1); return; }
        const int dx = in.pressed(kRight) ? 1 : in.pressed(kLeft) ? -1 : 0, dy = in.repeat(kDown) ? 1 : in.repeat(kUp) ? -1 : 0;
        if (dx || dy) noteT_ = 0;
        if (tab_ == 0) { if (dx || dy) { moveTree(c, dx, dx ? 0 : dy); return; } }
        else if (tab_ == 1) {
            if (dx) { const int col = gear_ % kSlots + dx; if (col < 0 || col >= kSlots) { turnPage(c, dx); return; } gear_ += dx; c.audio().play(sfx::cursor()); }
            else if (dy) { gear_ = (gear_ + dy * kSlots + kGear) % kGear; c.audio().play(sfx::cursor()); }
        } else {
            if (dx) { turnPage(c, dx); return; }
            if (dy) { row_ = (row_ + dy + rows()) % rows(); c.audio().play(sfx::cursor()); }
        }
        auto buy = [&](int cost) { if (p_.seeds < cost) { say("たねが たりないっす……"); play(c, SNo); return false; } p_.seeds -= cost; play(c, SMedal); say("まいどありっす!"); return true; };
        if (in.pressed(kSelect)) {
            if (tab_ == 0) {
                if (!p_.spent()) { say("まだ なにも おぼえてないっす!"); play(c, SNo); }
                else if (!forget_) { forget_ = true; play(c, SSwitch); say("ぜんぶ わすれて SPを もどすっすか? もういちど SELECT で もどすっす"); }
                else { forget_ = false; p_.respec(); play(c, SDawn); say("SPが ぜんぶ もどったっす! おぼえなおすっす!"); save(c); }
            } else if (tab_ == 1) {
                int& up = p_.plus[static_cast<size_t>(gear_)];
                if (!p_.owns(gear_)) { say("かってから きょうか するっす!"); play(c, SNo); }
                else if (up >= kMaxPlus) { say("もう さいだいっす!"); play(c, SNo); }
                else if (buy(p_.upCost(gear_))) { ++up; play(c, SLevel); say("トンテンカン……! つよく なったっす!"); save(c); }
            }
            return;
        }
        if (!in.pressed(kA)) return;
        forget_ = false;
        if (tab_ == 0) {
            const NodeInfo& k = kTreeInfo[node_];
            if (p_.tree[static_cast<size_t>(node_)] >= k.max) { say("もう さいだいっす!"); play(c, SNo); }
            else if (!p_.unlocked(node_)) { say("ひだりの スキルを さきに おぼえるっす!"); play(c, SNo); }
            else if (p_.sp < k.cost) { say("SPが たりないっす。 レベルを あげるっす!"); play(c, SNo); }
            else {
                p_.learn(node_); play(c, SLevel); say(k.max > 1 ? "つよく なったっす!" : "あたらしい わざっす!");
                for (const auto& q : kPairInfo) if ((q.a == node_ || q.b == node_) && p_.tr(q.a) && p_.tr(q.b) && p_.tr(node_) == 1) { say("くみあわせボーナスが ついたっす!!"); play(c, SDawn); }
                save(c);
            }
        } else if (tab_ == 1) {
            int& on = p_.wear[static_cast<size_t>(gear_ % kSlots)];
            if (on == gear_) { on = -1; play(c, SSwitch); say("はずしたっす"); }
            else if (p_.owns(gear_)) { on = gear_; play(c, SCheck); say(p_.setOn() >= 0 ? "セットボーナスが ついたっす!!" : "にあってるっす!"); }
            else if (!p_.worldOpen(kGearInfo[gear_].world)) { say("まだ しいれちゅうっす!"); play(c, SNo); }
            else if (buy(kGearInfo[gear_].cost)) { p_.have |= 1 << gear_; on = gear_; say(p_.setOn() >= 0 ? "そろったっす! セットボーナスっす!!" : "さっそく そうびしたっす!"); }
            save(c);
        } else if (tab_ == 2) {  // 銃火器: かう・もちかえる
            if (p_.guns >> row_ & 1) { p_.gun = row_; play(c, SCheck); say(row_ ? "もちかえたっす! B で まえに うてるっす!" : "パルスだけで いくっすね!"); }
            else if (!p_.worldOpen(kGunInfo[row_].world)) { say("まだ しいれちゅうっす!"); play(c, SNo); }
            else if (buy(kGunInfo[row_].cost)) { p_.guns |= 1 << row_; p_.gun = row_; say("さっそく もったっす! B で まえに うてるっす!"); }
            save(c);
        } else if (tab_ == 3) {
            if (row_ == 0) { if (p_.bento >= 5) { say("おべんとうは 5こまでっす!"); play(c, SNo); } else if (buy(20)) ++p_.bento; }
            else if (row_ == 1) { if (p_.charm >= 3) { say("おまもりは 3まいまでっす!"); play(c, SNo); } else if (buy(60)) ++p_.charm; }
            else { if (p_.fruit >= Profile::kMaxFruit) { say("もう うりきれっす!"); play(c, SNo); } else if (buy(p_.fruitCost())) { ++p_.fruit; ++p_.sp; say("SPが 1 ふえたっす!"); } }
            save(c);
        } else { play(c, SCheck); save(c); go([this, &c] { mode_ = Mode::Title; cursor_ = 0; c.audio().playMusic(&sound::title); }); }
    }

    static Color branchColor(int b) { static const Color col[kBranches] = {hex(0x60B8FF), hex(0xFFA848), hex(0xFF6E50), hex(0x78E090), hex(0xD8D0FF)}; return col[b]; }
    static int nodeX(int n) { static constexpr int x[6] = {60, 103, 103, 146, 146, 192}; return x[n % 6]; }
    static int nodeY(int n) { static constexpr int y[6] = {17, 8, 26, 8, 26, 17}; return 40 + n / 6 * 34 + y[n % 6] - 8; }
    void drawTree(Screen& s) {
        s.text(12, 27, "SP " + num(p_.sp), p_.sp ? kGold : kGray, kInk);
        for (int b = 0; b < kBranches; ++b) {
            const bool shut = b == kEchoBranch && !p_.second();
            const Color col = branchColor(b), off = hex(0x505080);
            const int top = nodeY(b * 6 + 1) - 8;
            if (b % 2 == 0) s.blendRect(8, top - 1, 224, 34, hex(0x5870D0), 2);
            if (shut) { s.text(12, nodeY(b * 6) - 3, "？？？", kGray, kInk); s.text(70, nodeY(b * 6) - 3, "- - - - - - -", off, kInk); continue; }
            s.text(10, nodeY(b * 6) - 3, kBranchName[b], col, kInk);
            const auto link = [&](int from, int to) {
                const int a = b * 6 + from, z = b * 6 + to, x0 = nodeX(a) + 8, x1 = nodeX(z) - 8, y0 = nodeY(a), y1 = nodeY(z), xm = (x0 + x1) / 2;
                const Color c = p_.tr(a) ? col : off;
                s.fillRect(x0, y0, xm - x0, 2, c); s.fillRect(xm, std::min(y0, y1), 2, std::abs(y1 - y0) + 2, c); s.fillRect(xm, y1, x1 - xm, 2, c);
            };
            // まだの せんを さきに かいて、つながった せんを うえに かさねる
            static constexpr int links[6][2] = {{0, 1}, {0, 2}, {1, 3}, {2, 4}, {3, 5}, {4, 5}};
            for (int lit = 0; lit < 2; ++lit) for (const auto& l : links) if ((p_.tr(b * 6 + l[0]) > 0) == (lit == 1)) link(l[0], l[1]);
            for (int k = 0; k < 6; ++k) {
                const int n = b * 6 + k, x = nodeX(n), y = nodeY(n), have = p_.tr(n), max = kTreeInfo[n].max;
                const bool open = p_.unlocked(n), can = open && have < max && p_.sp >= kTreeInfo[n].cost;
                const Color edge = have ? kWhite : can && t_ / 16 % 2 ? kGold : open ? col : off;
                s.roundRect(x - 8, y - 7, 17, 15, have ? mix(col, kInk, 5) : hex(0x1C1C44), edge);
                skillIcon(s, n, x - 4, y - 4, have ? kWhite : open ? mix(col, kInk, 3) : hex(0x7474A4));
                if (max > 1) for (int i = 0; i < max; ++i) s.fillRect(x + 11, y + 4 - i * 5, 3, 3, i < have ? kGold : hex(0x606090));
                if (n == node_) for (int i = 0; i < 2; ++i) { const int g = 1 + i - (t_ / 12 % 2), xx = x - 9 - g, yy = y - 8 - g, w = 19 + g * 2, h = 17 + g * 2; s.rect(xx, yy, w, h, i ? kInk : kGold); }
            }
        }
        const NodeInfo& k = kTreeInfo[node_];
        const int have = p_.tr(node_);
        panel(s, 4, 212, 232, 58, branchColor(node_ / 6));
        s.text(12, 219, k.name, kGold, kInk);
        const std::string state = have >= k.max ? "おぼえた" : (k.max > 1 ? num(have) + "/" + num(k.max) + "  " : "") + "SP" + num(k.cost);
        s.text(228 - Screen::textWidth(state), 219, state, have >= k.max ? hex(0x80F090) : p_.sp >= k.cost && p_.unlocked(node_) ? kGold : kPink, kInk);
        std::string text = k.desc;
        Color col = kWhite;
        for (const auto& q : kPairInfo) if ((q.a == node_ || q.b == node_) && t_ / 170 % 2 && (p_.second() || q.b != Voice)) { text = pairText(q, node_); col = hex(0x90F0B8); }
        if (noteT_ > 0) { text = note_; col = kGold; }
        int y = 236;
        for (const auto& l : wrapText(text, kWideFrame.cols)) { s.text(12, y, l, col, kInk); y += 14; }
        s.text(8, 276, "A おぼえる  SELECT おぼえなおす  B もどる", kSky, kInk);
    }
    static int gearX(int g) { return 92 + g % kSlots * 52; }
    static int gearY(int g) { return 66 + g / kSlots * 29; }
    void drawGear(Screen& s) {
        s.blit(spr("items", 0), 10, 23); s.text(28, 29, num(p_.seeds), kGold, kInk);
        const std::string sum = "こうげき" + num(p_.atk()) + " まもり" + num(p_.guard()) + " HP" + num(p_.maxHp());
        s.text(228 - Screen::textWidth(sum), 29, sum, hex(0xC8CCE8), kInk);
        for (int k = 0; k < kSlots; ++k) s.text(gearX(k) + 7 - Screen::textWidth(kSlotName[k]) / 2, 45, kSlotName[k], hex(0xA0A8D8), kInk);
        const int full = p_.setOn(), tip = kGearTip[p_.at];
        for (int r = 0; r < kSets; ++r) {
            const int y = gearY(r * kSlots);
            const bool open = p_.worldOpen(kGearInfo[r * kSlots].world) || p_.worldOpen(kGearInfo[r * kSlots + 1].world);
            if (r == full) s.blendRect(8, y - 9, 224, 28, kGold, 5); else if (r % 2 == 0) s.blendRect(8, y - 9, 224, 28, hex(0x5870D0), 2);
            s.text(12, y, open ? kSetInfo[r].name : "？？？", r == full ? kGold : open ? kWhite : kGray, kInk);
        }
        for (int g = 0; g < kGear; ++g) {
            const int x = gearX(g), y = gearY(g);
            const bool have = p_.owns(g), open = have || p_.worldOpen(kGearInfo[g].world);
            s.roundRect(x - 4, y - 7, 22, 17, p_.wears(g) ? hex(0x5868D0) : hex(0x1C1C44), p_.wears(g) ? kGold : have ? kWhite : hex(0x505080));
            gearIcon(s, g, x, y - 4, open);
            if (!have && open) { const std::string q = num(kGearInfo[g].cost); s.text(x + 7 - Screen::textWidth(q) / 2, y + 11, q, p_.seeds >= kGearInfo[g].cost ? kGold : kPink, kInk); }
            if (p_.wears(g)) s.text(x + 20, y - 7, "E", kGold, kInk);
            if (have) for (int i = 0; i < kMaxPlus; ++i) s.fillRect(x + i * 6, y + 12, 4, 3, i < p_.plus[static_cast<size_t>(g)] ? kGold : hex(0x606090));
            if (g == tip && !p_.wears(g) && open && t_ / 20 % 3) s.text(x + 20, y - 7, "!", kPink, kInk);
            if (g == gear_) for (int i = 0; i < 2; ++i) { const int k = 1 + i - (t_ / 12 % 2); s.rect(x - 5 - k, y - 8 - k, 24 + k * 2, 19 + k * 2, i ? kInk : kGold); }
        }
        const GearInfo& u = kGearInfo[gear_];
        const bool have = p_.owns(gear_), open = have || p_.worldOpen(u.world);
        panel(s, 4, 212, 232, 58, hex(0xFFA848));
        const int up = p_.plus[static_cast<size_t>(gear_)];
        s.text(12, 219, open ? std::string(u.name) + (up ? "+" + num(up) : "") : "？？？", kGold, kInk);
        std::string text = open ? u.desc : "ほしを すすむと みせに ならぶ";
        Color col = kWhite;
        if (open) {
            const std::string q = kStatName[gear_ % kSlots] + std::string("+") + num(p_.gearStat(gear_));
            s.text(228 - Screen::textWidth(q), 219, q, hex(0x80F090), kInk);
            if (t_ / 170 % 3 == 2) { text = setText(gear_ / kSlots); col = p_.setOn() == gear_ / kSlots ? kGold : hex(0x90F0B8); }
            else if (gear_ == tip && t_ / 170 % 3 == 1) { text = "いまの ほしに おすすめっす!"; col = hex(0xFFB868); }
        }
        if (noteT_ > 0) { text = note_; col = kGold; }
        int y = 236;
        for (const auto& l : wrapText(text, kWideFrame.cols)) { s.text(12, y, l, col, kInk); y += 14; }
        const std::string help = !have ? "A かう  B もどる" : std::string(p_.wears(gear_) ? "A はずす" : "A つける") + (up < kMaxPlus ? "  SELECT きょうか(" + num(p_.upCost(gear_)) + ")" : "  きょうか さいだい");
        s.text(8, 276, help, kSky, kInk);
    }
    void drawMenu(Screen& s) {
        starfield(s, static_cast<float>(t_) * .4f, t_);
        static constexpr const char* tabs[] = {"スキル", "そうび", "じゅう", "おみせ", "きろく"};
        for (int i = 0; i < 5; ++i) {
            const bool on = i == tab_;
            s.roundRect(4 + i * 47, on ? 4 : 7, 45, 20, on ? hex(0x5898FF) : hex(0x30306C), kInk);
            s.text(4 + i * 47 + (45 - Screen::textWidth(tabs[i])) / 2, on ? 10 : 12, tabs[i], on ? kWhite : kGray, kInk);
        }
        panel(s, 4, 22, 232, 186);
        if (tab_ == 0) { drawTree(s); return; }
        if (tab_ == 1) { drawGear(s); return; }
        const char* desc = "";
        int gun = 0;  // したに くわしく だす 銃
        auto line = [&](int i, std::string_view name, Color col) {
            const int step = tab_ == 3 ? 30 : 19, y = (tab_ == 3 ? 60 : 46) + i * step;
            if (i == row_) { s.blendRect(9, y - 4, 222, 17, hex(0x5870D0), 8); leafIcon(s, 11, y - 1, kLeafColor[0]); }
            s.text(26, y, name, col, kInk);
            return y;
        };
        if (tab_ == 2) {
            s.blit(spr("items", 0), 10, 24); s.text(28, 30, num(p_.seeds), kGold, kInk); s.text(84, 30, "B で まえに うつ じゅう", hex(0xA0A8D8), kInk);
            for (int g = 0; g < kGuns; ++g) {
                const auto& u = kGunInfo[g];
                const bool open = p_.worldOpen(u.world), have = p_.guns >> g & 1;
                const int y = line(g, open || have ? u.name : "？？？", have ? kWhite : open ? hex(0xC8CCE8) : hex(0x606090));
                if (g && (open || have)) s.blit(spr("guns", g - 1), 92, y - 4); else if (g) s.blit(spr("guns", g - 1), 92, y - 4, {.solid = hex(0x101030)});
                const std::string q = p_.gun == g ? "E" : have ? "もってる" : open ? num(u.cost) : "みてい";
                s.text(230 - Screen::textWidth(q), y, q, p_.gun == g ? kGold : have || !open ? kGray : p_.seeds >= u.cost ? kGold : kPink, kInk);
            }
            desc = p_.worldOpen(kGunInfo[row_].world) || p_.guns >> row_ & 1 ? kGunInfo[row_].desc : "ほしを すすむと みせに ならぶ";
            gun = row_ && (p_.worldOpen(kGunInfo[row_].world) || p_.guns >> row_ & 1) ? row_ : 0;
        } else if (tab_ == 3) {
            s.blit(spr("items", 0), 10, 24); s.text(28, 30, num(p_.seeds), kGold, kInk);
            auto price = [&](int y, int cost) { const std::string q = num(cost); s.text(230 - Screen::textWidth(q), y, q, p_.seeds >= cost ? kGold : kPink, kInk); };
            price(line(0, "おべんとう ×" + num(p_.bento), kWhite), 20);
            price(line(1, "おまもりのは ×" + num(p_.charm), kWhite), 60);
            const int y = line(2, "スキルの み", p_.fruit < Profile::kMaxFruit ? kWhite : kGray);
            if (p_.fruit < Profile::kMaxFruit) price(y, p_.fruitCost()); else s.text(182, y, "うりきれ", kGray, kInk);
            stand(s, spr("ray", t_ / 28 % 2), 92, 200); stand(s, spr("paulo", t_ / 14 % 2), 146, 190 + static_cast<int>(std::sin(static_cast<float>(t_) * .07f) * 4), true);
            desc = row_ == 0 ? "HPを はんぶん かいふく。 ステージちゅうに START で たべる" : row_ == 1 ? "たおれても いちどだけ そのばで たちあがる" : "たべると SPが 1 ふえる。 かうたびに たかくなる";
        } else {
            stand(s, spr("ray", 15 + t_ / 20 % 2), 200, 92);
            char time[24];
            const int sec = static_cast<int>(p_.frames / 60);
            std::snprintf(time, sizeof time, "%d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60);
            const std::pair<const char*, std::string> facts[] = {
                {"レベル", num(p_.level)}, {"つぎまで", p_.level >= kMaxLevel ? "MAX" : num(p_.xpNext() - p_.xp)}, {"こうげき", num(p_.atk())}, {"まもり", num(p_.guard())},
                {"たおした てき", num(p_.beaten)}, {"たちあがった", num(p_.kos) + "かい"}, {"メダル", num(p_.medalCount()) + "/" + num(p_.medalMax())}, {"とんだ じかん", time}};
            for (int i = 0; i < 8; ++i) { s.text(16, 34 + i * 15, facts[i].first, hex(0xA0A8D8), kInk); s.text(112, 34 + i * 15, facts[i].second, kWhite, kInk); }
            for (int i = 0; i < 5; ++i) { const bool on = p_.leaves >> i & 1; leafIcon(s, 16 + i * 20, 160, kLeafColor[i], on); }
            s.text(120, 161, "ほしのは", kWhite, kInk);
            s.blendRect(9, 184, 222, 18, hex(0x5870D0), 8); centered(s, 189, "A セーブして タイトルへ", kGold);
            if (p_.second()) for (int i = 0; i < 4; ++i) if (p_.seed(i)) { disc(s, 124 + i * 27, 176, 5, kInk); disc(s, 124 + i * 27, 176, 4, kSeedColor[i]); s.fillRect(123 + i * 27, 173, 2, 3, kWhite); }
            if (p_.seed(0)) s.text(16, 172, "ほしの たね", kWhite, kInk);
            desc = p_.seed(0) && t_ / 200 % 2 ? kSeedInfo[seedShown()].desc : p_.medalCount() == p_.medalMax() ? "パラス: ……ぜんぶ、 きろく しました。" : p_.kos == 0 ? "まだ いちども たおれてないっす! すごいっす!" : "なんどだって たちあがる! きろくしてるっす!";
        }
        if (gun) {  // 銃の え と せいのう
            const auto& u = kGunInfo[gun];
            panel(s, 4, 184, 232, 88, kGunColor[gun]);
            s.roundRect(10, 191, 74, 38, hex(0x101030), hex(0x5868B8));
            s.blit(spr("gunsBig", gun - 1), 15, 195 + static_cast<int>(std::sin(static_cast<float>(t_) * .06f) * 1.6f));
            s.text(92, 192, u.type, kGunColor[gun], kInk);
            const std::pair<const char*, int> stats[] = {{"いりょく", u.power}, {"れんしゃ", u.rate}, {"とどく", u.range}};
            for (int i = 0; i < 3; ++i) {
                s.text(92, 205 + i * 11, stats[i].first, hex(0xA0A8D8), kInk);
                for (int k = 0; k < 5; ++k) s.fillRect(142 + k * 16, 206 + i * 11, 14, 5, k < stats[i].second ? kGunColor[gun] : hex(0x303064));
            }
            int y = 242;
            for (const auto& l : wrapText(noteT_ > 0 ? note_ : std::string(desc), kGunFrame.cols)) { s.text(14, y, l, noteT_ > 0 ? kGold : kWhite, kInk); y += 14; }
            s.text(8, 276, p_.guns >> gun & 1 ? "←→ ページ  A もつ  B もどる" : "←→ ページ  A かう  B もどる", kSky, kInk);
            return;
        }
        panel(s, 4, 212, 232, 58, hex(0xFFA848));
        s.blit(spr("paulo", t_ / 16 % 2), 10, 230 + static_cast<int>(std::sin(static_cast<float>(t_) * .08f) * 2));
        int y = 222;
        for (const auto& l : wrapText(noteT_ > 0 ? note_ : std::string(desc), kDescFrame.cols)) { s.text(36, y, l, noteT_ > 0 ? kGold : kWhite, kInk); y += 14; }
        s.text(8, 276, "←→ ページ  A けってい  B もどる", kSky, kInk);
    }

    // ------------------------------------------------------------ そらの たび
    Flight fly_;
    int flyWorld_ = 0;
    Voyage trip_;
    std::function<void()> tripEnd_;
    // from から りりくして to へ とうちゃくする (-1 なら その ぶんは なし)
    void startTrip(Console& c, int from, int to, bool echo, std::function<void()> end) {
        trip_ = Voyage{from, to, echo || p_.saw(kSecondBit)}; tripEnd_ = std::move(end); mode_ = Mode::Trip;
        if (!echo || p_.saw(kSecondBit)) c.audio().playMusic(&sound::flight);
    }
    // ちずから ほかの ほしへ。はじめての ほしなら いんせきの なかを とぶ
    void travel(Console& c, int to, std::function<void()> end) {
        const int from = p_.at;
        if (from == to) { go(std::move(end)); return; }
        if (!p_.saw(arriveBit(to))) { go([this, &c, from, to] { startTrip(c, from, -1, false, [this, &c, to] { startFlight(c, to - 1); }); }); return; }
        go([this, &c, from, to, end] { startTrip(c, from, to, false, [this, &c, to, end] { p_.at = to; save(c); end(); }); });
    }
    void updateTrip(Console& c) {
        if (!tripEnd_) return;
        trip_.step();
        if (trip_.sound >= 0) play(c, trip_.sound);
        if (trip_.done() || c.input().pressed(kStart) || (trip_.t > 20 && c.input().pressed(kA))) { auto f = std::move(tripEnd_); tripEnd_ = nullptr; go(std::move(f)); }
    }
    void drawTripNote(Screen& s) {
        if (trip_.t > 20 && trip_.t < 110) s.text(176, 276, "A スキップ", kWhite, kInk);
        const int l = trip_.landing();
        if (l > Voyage::kOut) {
            const int w = trip_.to;
            s.blendRect(0, 44, kScreenW, 46, hex(0x101030), 9);
            centered(s, 50, kWorldNote[w], kSky);
            bigCentered(s, 64, w == 5 && p_.isCleared(bossOf(5)) ? "エコー" : kWorldName[w], kWhite, kInk, 2);
        }
    }
    void startFlight(Console& c, int from) {
        fly_ = {}; fly_.rng = static_cast<uint32_t>(from * 77 + 13); flyWorld_ = from; mode_ = Mode::Fly;
        c.audio().playMusic(&sound::flight);
    }
    void updateFly(Console& c) {
        auto& in = c.input();
        if (in.pressed(kStart)) fly_.t = Flight::kLength;
        uint16_t press = 0;
        if (in.pressed(kA)) press |= kA;
        if (in.pressed(kB)) press |= kB;
        if (!fly_.done()) fly_.step(press);
        static constexpr int snd[] = {SFlap, SPulse, SSeed, SHurt, SBreak};
        if (fly_.sound >= 0) play(c, snd[fly_.sound]);
        if (fly_.done()) {
            const int to = flyWorld_ + 1;
            p_.seeds += std::max(0, fly_.seeds - fly_.hits * 2);
            fly_.seeds = fly_.hits = 0;
            save(c);
            go([this, &c, to] { startTrip(c, -1, to, false, [this, &c, to] { p_.at = to; save(c); openMap(c, to); }); });
        }
    }
    void drawFly(Screen& s) {
        const int sh = fly_.shake > 0 ? (fly_.shake % 4 < 2 ? 2 : -2) : 0;
        starfield(s, static_cast<float>(fly_.t) * 3, t_);
        const float near = std::clamp((static_cast<float>(fly_.t) - Flight::kLength + 420) / 420.f, 0.f, 1.f);
        planet(s, flyWorld_ + 1, 214 - static_cast<int>(near * 40), 74 + static_cast<int>(near * 30), 14 + static_cast<int>(near * 58), t_);
        for (const auto& o : fly_.things) {
            const int x = static_cast<int>(o.x) + sh, y = static_cast<int>(o.y);
            if (o.kind == 1) { s.blit(spr("items", 0), x - 9, y - 10); continue; }
            disc(s, x, y, o.r + 1, kInk); disc(s, x, y, o.r, hex(0x70688C)); disc(s, x - 2, y - 2, o.r - 3, hex(0x9890B4)); disc(s, x + 3, y + 2, 2, hex(0x50486C)); disc(s, x - 3, y + 1, 1, hex(0x50486C));
        }
        const int sy = static_cast<int>(fly_.y);
        if (fly_.pulse > 0) { ring(s, 56, static_cast<float>(sy), static_cast<float>(58 - fly_.pulse * 3), kSky, 3); ring(s, 56, static_cast<float>(sy), static_cast<float>(50 - fly_.pulse * 3), kWhite); }
        if (fly_.inv % 8 < 4) craft(s, static_cast<float>(56 + sh), static_cast<float>(sy), std::clamp(-fly_.vy * .12f, -.3f, .3f), .46f, fly_.vy < 0 ? 1.2f : .5f, fly_.t);
        // むせん
        const auto& lines = flightTalk(flyWorld_);
        const size_t i = static_cast<size_t>(fly_.t / (Flight::kLength / 4));
        s.fillRect(0, 256, kScreenW, 32, kPanel); s.hline(0, 256, kScreenW, hex(0x5868B8));
        if (i < lines.size()) {
            const char who = lines[i][0];
            if (who == 'U') s.blit(spr("paulo", t_ / 10 % 2), 4, 262); else if (who == 'E') s.text(3, 268, "エコー", kWhite); else s.text(5, 268, "レイ", kSky);
            int y = 262;
            for (const auto& l : wrapText(lines[i] + 2, kFlightFrame.cols)) { s.text(40, y, l, kWhite, kInk); y += 12; }
        }
        s.blit(spr("items", 0), 4, 2); s.text(22, 8, num(std::max(0, fly_.seeds - fly_.hits * 2)), kWhite, kInk);
        s.fillRect(80, 10, 120, 3, hex(0x303064)); s.fillRect(80, 10, std::min(120, fly_.t * 120 / Flight::kLength), 3, kGold);
        if (fly_.cool == 0) s.text(208, 8, "B", kSky, kInk);
    }

    // ------------------------------------------------------------ アクション
    std::unique_ptr<Stage> stage_;
    bool paused_ = false, result_ = false;
    int pauseRow_ = 0, startT_ = 0;
    float light_ = 60;
    void launch(Console& c, int node) {
        const int w = worldOf(node);
        if (isBossNode(node) && !p_.saw(beforeBit(w))) {
            p_.mark(beforeBit(w));
            talk(c, beforeOf(w), [this, &c, node] { launch(c, node); });
            return;
        }
        stage_ = std::make_unique<Stage>(node, p_, c.frame() * 2654435761u + 11u);
        mode_ = Mode::Act; paused_ = result_ = false; startT_ = 110; light_ = 60;
        c.audio().playMusic(sound::stageSong(node));
    }
    void leave(Console& c, bool cleared) {
        Stage& g = *stage_;
        const int node = g.node, w = worldOf(node);
        const int before = p_.medalCount();
        const auto keep = p_.medals;
        const bool first = !p_.isCleared(node);
        p_ = g.p;
        p_.medals = keep;
        if (cleared) {
            p_.cleared |= int64_t{1} << node;
            p_.medals[static_cast<size_t>(node)] |= g.medalsGot;
            p_.sp += p_.medalCount() / 3 - before / 3;
            if (g.isBoss() && w < 5) { p_.leaves |= 1 << w; if (first) p_.leaf = w; }
        }
        const int k = pick_;
        if (cleared && first && g.isBoss()) {
            save(c);
            go([this, &c, w] {
                stage_.reset(); world_ = w;
                talk(c, afterOf(w), [this, &c, w] { if (w != 5 && w != kWorlds - 1) startTrip(c, w, -1, false, [this, &c, w] { startFlight(c, w); }); else { p_.at = 0; p_.ended = w == 5 ? 1 : 2; save(c); startCredits(c); } });
            });
            return;
        }
        save(c);
        go([this, &c, w, k, cleared, first] { stage_.reset(); openMap(c, w); if (!(cleared && first)) pick_ = k; });
    }
    void updateAct(Console& c) {
        auto& in = c.input();
        Stage& g = *stage_;
        if (result_) {
            if (in.pressed(kA | kStart)) { play(c, SCheck); leave(c, true); }
            return;
        }
        if (paused_) {
            if (in.pressed(kStart | kB)) { paused_ = false; return; }
            if (in.pressed(kUp)) { pauseRow_ = (pauseRow_ + 2) % 3; c.audio().play(sfx::cursor()); }
            if (in.pressed(kDown)) { pauseRow_ = (pauseRow_ + 1) % 3; c.audio().play(sfx::cursor()); }
            if (in.pressed(kA)) {
                if (pauseRow_ == 0) paused_ = false;
                else if (pauseRow_ == 1) { if (g.useBento()) { play(c, SHeart); paused_ = false; } else play(c, SNo); }
                else leave(c, false);
            }
            return;
        }
        if (in.pressed(kStart) && g.phase == Stage::Play) { paused_ = true; pauseRow_ = 0; play(c, SSwitch); return; }
        if (startT_ > 0) --startT_;
        uint16_t held = 0, press = 0;
        for (int b = 0; b < 10; ++b) { const auto m = static_cast<uint16_t>(1 << b); if (in.held(m)) held |= m; if (in.pressed(m)) press |= m; }
        const int was = g.phase;
        g.step(held, press);
        if (g.phase != was && (g.phase == Stage::Goal || g.phase == Stage::BossDown)) c.audio().playMusic(&sound::clear);
        uint64_t done = 0;
        for (int id : g.sounds) if (!(done >> id & 1)) { done |= uint64_t{1} << id; play(c, id); }
        const float base = g.blackout > 0 ? 34.f : g.isBoss() ? 92.f : 58.f;
        if (g.pl.pulse == 13) light_ = std::max(light_, base + 90);
        if (g.pl.dawn > 0) light_ = 260;
        light_ += (base - light_) * .012f + (light_ > base ? -.12f : 0);
        if (g.finished()) {
            result_ = true;
        }
    }

    // アイギスの たて: ろっかくの もようの たて。r = はばの はんぶん、t = こさ
    static void aegis(Screen& s, int cx, int cy, int r, int t) {
        const int top = -r, low = r * 5 / 4;
        for (int j = top; j <= low; ++j) {
            const float k = j < 0 ? 1.f : std::sqrt(std::max(0.f, 1.f - static_cast<float>(j * j) / static_cast<float>(low * low)));
            const int w = static_cast<int>(static_cast<float>(r) * k), x0 = cx - w, n = w * 2 + 1;
            const bool rim = j < top + 2 || w < 3;
            s.blendRect(x0, cy + j, n, 1, rim ? kGold : hex(0x58D098), rim ? 15 : t);
            if (!rim) { s.fillRect(x0, cy + j, 2, 1, kGold); s.fillRect(x0 + n - 2, cy + j, 2, 1, kGold); s.blendRect(x0 + 3, cy + j, 2, 1, kWhite, 10); }
        }
        leafIcon(s, cx - 5, cy - r + 4, hex(0x90F0B0));
    }
    void drawRay(Screen& s, const Stage& g, int cx, int cy) const {
        const Player& q = g.pl;
        const int x = static_cast<int>(std::lround(q.x)) - cx, y = static_cast<int>(std::lround(q.y)) - cy;
        int f = 0;
        bool mid = false;  // からだの まんなかを じくにした ポーズ
        if (g.phase == Stage::Goal || g.phase == Stage::BossDown) f = g.phaseT / 12 % 2 ? 15 : 16;
        else if (g.phase == Stage::Ko || q.hurt > 10) { f = 11; mid = true; }
        else if (q.asleep > 0) f = 12;
        else if (q.dash > 0) { f = 17; mid = true; }
        else if (q.pulse > 4) { f = 10; mid = true; }
        else if (q.swim) { f = q.flapT > 6 ? 14 : 13; mid = true; }
        else if (!q.ground) { mid = true; f = q.flapT > 8 ? 7 : q.flapT > 0 ? 8 : q.vy < -.5f ? 6 : 9; }
        else if (std::fabs(q.vx) > .3f) { static constexpr int walk[] = {2, 3, 4, 5}; f = walk[q.anim / (std::fabs(q.vx) > 1.9f ? 4 : 6) % 4]; }
        else f = q.anim / 28 % 2;
        const bool blink = q.inv > 0 && q.hurt <= 10 && q.dash == 0 && q.sun == 0 && g.time % 6 < 3 && g.phase == Stage::Play;  // からだだけ てんめつ
        const float fx = static_cast<float>(x), fy = static_cast<float>(y - 10);
        if (q.sun > 0 && (q.sun > 40 || g.time % 8 < 5)) {  // サンブレイカー
            disc(s, x, y - 10, 19 + g.time / 4 % 3, hex(0xF07028)); disc(s, x, y - 10, 16, hex(0xFFC040)); disc(s, x, y - 10, 12, hex(0xFFF0A0));
            for (int i = 0; i < 8; ++i) { const float a = static_cast<float>(i) * .785f + static_cast<float>(g.time) * .08f; s.fillRect(x + static_cast<int>(std::cos(a) * 26) - 1, y - 11 + static_cast<int>(std::sin(a) * 26), 3, 3, hex(0xFFC040)); }
        }
        if (g.p.tr(Aegis) && g.guarded()) aegis(s, x, y - 11, 15, 7);  // せなかの アイギスの たて
        else if (g.guarded()) for (int i = 0; i < 6; ++i) { const float a = static_cast<float>(i) * 1.047f + static_cast<float>(g.time) * .04f; s.fillRect(x + static_cast<int>(std::cos(a) * 20) - 1, y - 11 + static_cast<int>(std::sin(a) * 20), 2, 2, hex(0xA0F0B0)); }
        if (q.kick) for (int i = 1; i < 5; ++i) s.fillRect(x - 6 + i, y - 18 - i * 7, 12 - i * 2, 7, i < 3 ? hex(0xFFB040) : hex(0xF07030));
        const Sprite& sp = spr("ray", f);
        const int yy = mid ? y - 9 : y;
        if (blink) {} else if (mid) s.blit(sp, x - 18, yy - 19, {.flipX = q.dir < 0});
        else stand(s, sp, x, y, q.dir < 0, 2);
        if (!blink && g.p.gun && g.phase == Stage::Play && q.asleep == 0 && q.dash == 0 && q.hurt <= 10) {  // 手にした 銃 (うつと さがる)
            const Sprite& gun = spr("guns", g.p.gun - 1);
            const int kick = q.gunT > 8 ? 3 : q.gunT > 4 ? 1 : 0, gx = x + q.dir * (12 - kick), gy = y - 8 + (f == 3 || f == 5 || f == 1 ? 1 : 0);
            s.blit(gun, gx - gun.w / 2, gy - gun.h / 2, {.flipX = q.dir < 0});
            if (q.gunT > 9) { disc(s, gx + q.dir * 14, gy - 1, 4, kGunColor[g.p.gun]); disc(s, gx + q.dir * 14, gy - 1, 2, kWhite); }
        }
        if (g.guardT > 0) aegis(s, x, y - 11, 14 + (26 - g.guardT) / 2, std::min(14, g.guardT / 2 + 2));  // ふせいだ しゅんかん
        if (q.charge > 12) {
            const float r = 22.f - static_cast<float>(g.time % 16);
            ring(s, fx, fy, std::max(4.f, r), q.charge >= g.chargeTime() ? kGold : kSky);
        }
        if (q.bubble > 0 && (q.bubble > 80 || g.time % 8 < 5)) { ring(s, static_cast<float>(x), static_cast<float>(y - 11), 19 + std::sin(static_cast<float>(g.time) * .1f), hex(0x90E8FF), 2); s.fillRect(x - 11, y - 23, 4, 3, kWhite); }
        if (q.pulse > 0) {
            const float r = static_cast<float>(q.pulseR) * (1.f - static_cast<float>(q.pulse * q.pulse) / 230.f);
            ring(s, static_cast<float>(x), static_cast<float>(y - 10), r, kSky, 3); ring(s, static_cast<float>(x), static_cast<float>(y - 10), std::max(2.f, r - 6), kWhite);
        }
        if (q.sleep > 6 && q.asleep == 0) { bar(s, x - 14, y - 38, 28, q.sleep / 240.f, hex(0xE0B0FF), hex(0x9060D0)); s.text(x - 12, y - 48, "ZZZ", hex(0xE0C8FF), kInk); }
        if (q.asleep > 0) for (int i = 0; i < 3; ++i) s.text(x + 8 + i * 7, y - 26 - i * 8 - g.time / 8 % 4, "z", kWhite, kInk);
    }

    // エコー: レイの すこし まえの すがた
    void drawEcho(Screen& s, const Stage& g, int cx, int cy) const {
        const Player* e = g.echo();
        if (!e || g.phase == Stage::Ko) return;
        const int x = static_cast<int>(e->x) - cx, y = static_cast<int>(e->y) - cy;
        if (std::fabs(e->x - g.pl.x) + std::fabs(e->y - g.pl.y) < 7 && g.echoPulse == 0) { stand(s, spr("mini", g.time / 28 % 2, 1), x - g.pl.dir * 17, y, g.pl.dir < 0, 1); return; }
        const bool air = !e->ground;
        const int f = air ? (e->flapT > 0 ? 1 : 0) : g.time / 7 % 2;
        stand(s, spr("mini", f, 1), x, y - (std::fabs(e->vx) > .3f && !air ? g.time / 5 % 2 : 0), e->dir < 0, 1);
        if (g.echoPulse > 0) { const float r = static_cast<float>(std::min(g.pulseRadius(g.echoBig), 100) + g.p.tr(Voice) * 6) * (1.f - static_cast<float>(g.echoPulse * g.echoPulse) / 230.f); ring(s, static_cast<float>(x), static_cast<float>(y - 10), r, hex(0xE8F0FF), 2); }
    }

    void drawBoss(Screen& s, const Stage& g, int cx, int cy) const {
        const Boss& b = g.boss;
        static constexpr const char* names[] = {"styx", "charon", "orthros", "cerberus", "nyx", "ray", "acheron", "talos", "thanatos", "erebus"};
        if (b.hidden) return;
        const int jx = b.warn || b.dying ? (g.time % 4 < 2 ? 1 : -1) : 0;
        const int x = static_cast<int>(b.x) - cx + jx, y = static_cast<int>(b.y) - cy;
        int tint = b.kind > 5 ? 0 : 5;
        if (b.flash > 0 && g.time % 4 < 2) tint = 3; else if (b.warn && g.time % 8 < 4) tint = 4;
        if (b.kind == 5) {
            int f = 0;
            if (tint == 5) tint = 1;
            switch (b.state) {
                case 0: { static constexpr int walk[] = {2, 3, 4, 5}; f = b.vy < 0 ? 6 : b.vy > 0 ? 9 : walk[g.time / 5 % 4]; break; }
                case 1: f = b.t < 26 ? 12 : 10; break;
                case 2: f = 9; break;
                case 3: f = b.t < 26 ? 12 : 17; break;
                case 4: f = g.time / 6 % 2 ? 7 : 8; break;
                default: f = g.time / 10 % 2 ? 15 : 16;
            }
            if (b.dying) f = 11;
            if (b.state == 3 && b.t >= 26) for (int i = 1; i < 4; ++i) s.blit(spr("ray", 17, 3), x - 18 - b.dir * i * 14, y - 28, {.flipX = b.dir < 0});
            if (b.state == 9) for (int i = 0; i < 3; ++i) ring(s, static_cast<float>(x), static_cast<float>(y - 12), static_cast<float>(wrap(-b.t * 2 + i * 30, 90)) + 8, kWhite);
            s.blit(spr("ray", f, tint), x - 18, y - 30, {.flipX = b.dir < 0});
            if (b.state == 1) ring(s, static_cast<float>(x), static_cast<float>(y - 10), b.t < 26 ? 52.f : 52.f * std::min(1.f, static_cast<float>(b.t - 24) / 8), b.t < 26 ? kPink : kWhite, b.t < 26 ? 1 : 4);
        } else {
            int f = 0;
            if (b.kind == 7) f = b.stun > 0 || b.dying ? 3 : b.state == 1 ? (b.t < 34 ? 3 : 2) : b.state == 2 && b.t % 40 < 24 ? 2 : b.state == 3 ? 2 : (b.state == 0 || b.state == 4) && b.t / 14 % 2 ? 1 : 0;
            const Sprite& sp = spr(names[b.kind], f, tint);
            if (b.kind == 7) stand(s, sp, x, y, b.dir > 0, 1);
            else s.blit(sp, x - sp.w / 2, y - static_cast<int>(b.hh) - sp.h / 2, {.flipX = b.dir > 0});
            if (b.kind == 9) {  // め: とじた たて → ひらく
                const int ey = y - static_cast<int>(b.hh) - 2, open = b.stun > 0 ? 9 : b.rewound ? 7 : 3;
                for (int i = -open; i <= open; ++i) { const int w = static_cast<int>(12 * std::sqrt(1.f - static_cast<float>(i * i) / static_cast<float>((open + 1) * (open + 1)))); s.hline(x - w, ey + i, w * 2, b.stun > 0 ? hex(0xE8C8FF) : hex(0x9858F0)); }
                const int look = std::clamp((static_cast<int>(g.pl.x) - static_cast<int>(b.x)) / 24, -5, 5);
                disc(s, x + look, ey, std::min(4, open), kInk); s.fillRect(x + look - 2, ey - 2, 2, 2, kWhite);
                if (g.blackout > 0 && b.state > 5) for (int i = 0; i < 3; ++i) ring(s, static_cast<float>(x), static_cast<float>(ey), static_cast<float>(wrap(-b.t * 2 + i * 30, 90)) + 8, hex(0xC090FF));
            }
            if (b.stun > 0) for (int i = 0; i < 3; ++i) { const float a = static_cast<float>(g.time) * .1f + static_cast<float>(i) * 2.1f; const int sx = x + static_cast<int>(std::cos(a) * 20), sy = y - static_cast<int>(b.hh) * 2 - 12 + static_cast<int>(std::sin(a) * 5); disc(s, sx, sy, 3, kGold); disc(s, sx, sy, 1, kWhite); }
        }
        if (b.warn) s.bigText(x - 8, y - static_cast<int>(b.hh) * 2 - 30, "!", hex(0xFF5050), kWhite, 2);
    }

    void drawAct(Screen& s) {
        const Stage& g = *stage_;
        int cx = static_cast<int>(g.camX), cy = static_cast<int>(g.camY);
        if (g.shake > 0) { cx += g.time % 4 < 2 ? 1 : -1; cy += g.time % 6 < 3 ? 1 : -1; }
        cx = std::max(0, cx); cy = std::max(0, cy);
        const int color = std::clamp(static_cast<int>(g.maxX / g.width() * 20), 0, 16);
        const int world = g.node == bossOf(5) && g.phase == Stage::BossDown ? 0 : g.world;
        const int dawn = g.world == 9 && g.phase == Stage::BossDown ? std::min(12, g.phaseT / 8) : 0;
        background(s, world, g.flags, g.camX, g.camY - (g.height() - kViewH), g.time, g.flags & kFade ? color : g.node == bossOf(5) ? (g.boss.on ? 0 : 16) : dawn);
        for (const auto& c : g.checks) {  // ちゅうけいの めばえ
            const int x = static_cast<int>(c.x) - cx, y = static_cast<int>(c.y) - cy;
            const bool on = c.id <= g.checkpoint;
            s.fillRect(x - 1, y - 26, 2, 26, hex(0x2C8C48));
            for (int i = 0; i < 5; ++i) { const int w = on ? 9 - i : 3; s.hline(x - w - 1, y - 20 - i, w, hex(0x58D070)); s.hline(x + 1, y - 16 - i, w, hex(0x40B060)); }
            disc(s, x, y - 29, on ? 6 : 4, on ? kGold : hex(0x88C878)); if (on) disc(s, x, y - 29, 3, hex(0x885030));
        }
        if (!g.isBoss()) {  // ゴールの ふたば
            const int x = static_cast<int>(g.goal.x) - cx, y = static_cast<int>(g.goal.y) - cy;
            const int up = g.phase == Stage::Goal ? std::min(26, g.phaseT / 2) : 0;
            const float glow = 24 + std::sin(static_cast<float>(g.time) * .06f) * 4 + static_cast<float>(up);
            for (int i = 0; i < 3; ++i) ring(s, static_cast<float>(x), static_cast<float>(y - 30 - up), glow + static_cast<float>(i * 5), mix(kGold, kWhite, i * 5));
            s.fillRect(x - 2, y - 30 - up, 4, 30 + up, hex(0x2C8C48)); s.fillRect(x - 2, y - 30 - up, 1, 30 + up, hex(0x70E080));
            for (int d = -1; d <= 1; d += 2) for (int i = 0; i < 16; ++i) { const int hh = static_cast<int>(std::sin(static_cast<float>(i) / 15.f * 3.14f) * 6) + 1; s.vline(x + d * (i + 1), y - 32 - up - i / 2 - hh, hh * 2, i % 5 == 0 ? hex(0x3CA850) : hex(0x68E078)); }
        }
        drawTiles(s, g, cx, cy, g.time);
        for (const auto& m : g.medals) {
            const int x = static_cast<int>(m.x) - cx, y = static_cast<int>(m.y) - cy;
            if (g.medalsGot >> m.id & 1) { if (g.p.medals[static_cast<size_t>(g.node)] >> m.id & 1) ring(s, static_cast<float>(x), static_cast<float>(y), 7, hex(0xC0A060)); continue; }
            static constexpr int spin[] = {3, 4, 5, 4};
            s.blit(spr("items", spin[g.time / 9 % 4]), x - 9, y - 10);
        }
        for (const auto& d : g.doors) {  // ワープの とびら
            static const Color hue[] = {hex(0x60E0FF), hex(0xFF90D0), hex(0xFFD860)};
            const Color col = hue[g.doorKind[static_cast<size_t>(d.id / 2)] % 3];
            const int x = static_cast<int>(d.x) - cx, y = static_cast<int>(d.y) - cy;
            if (x < -30 || x > 270 || y < -50 || y > 310) continue;
            for (int j = -19; j <= 19; ++j) { const int w = static_cast<int>(12 * std::sqrt(1.f - static_cast<float>(j * j) / 400.f)); s.hline(x - w, y - 18 + j, w * 2 + 1, col); s.hline(x - w + 2, y - 18 + j, std::max(0, w * 2 - 3), mix(hex(0x101038), col, (j + 40 - g.time / 3 % 8) % 8 < 2 ? 7 : 2)); }
            for (int i = 0; i < 4; ++i) { const float a = static_cast<float>(g.time) * .07f + static_cast<float>(i) * 1.57f; s.fillRect(x + static_cast<int>(std::cos(a) * 7) - 1, y - 18 + static_cast<int>(std::sin(a) * 12) - 1, 2, 2, kWhite); }
            // くみの めじるし
            const int m = g.doorKind[static_cast<size_t>(d.id / 2)]; disc(s, x, y - 42, 5, kInk); if (m == 0) disc(s, x, y - 42, 3, col); else if (m == 1) s.fillRect(x - 3, y - 45, 6, 6, col); else for (int j = 0; j < 6; ++j) s.hline(x - j / 2, y - 45 + j, j / 2 * 2 + 1, col);
        }
        if (g.foot.t > 0) {  // こだまの あしば
            const int x = static_cast<int>(g.foot.x) - cx, y = static_cast<int>(g.foot.y) - cy;
            if (g.foot.t > 50 || g.foot.t % 8 < 5) { s.blendRect(x - 22, y, 44, 6, hex(0xD0E8FF), 11); s.hline(x - 22, y, 44, kWhite); for (int i = 0; i < 5; ++i) s.fillRect(x - 18 + i * 9, y + 7 + (g.time / 5 + i) % 5, 2, 2, hex(0xB0D8FF)); }
        }
        for (const auto& e : g.ents) drawEnt(s, g, e, cx, cy);
        if (g.boss.on) drawBoss(s, g, cx, cy);
        for (const auto& d : g.drops) if (d.t < 560 || d.t % 6 < 3) s.blit(spr("items", d.kind), static_cast<int>(d.x) - cx - 9, static_cast<int>(d.y) - cy - 11);
        drawEcho(s, g, cx, cy);
        drawRay(s, g, cx, cy);
        if (g.phase == Stage::Play || g.phase == Stage::Goal) {  // パウロが ついてくる
            s.blit(spr("paulo", g.time / 14 % 2), static_cast<int>(g.pauloX) - cx - 10, static_cast<int>(g.pauloY + std::sin(static_cast<float>(g.time) * .07f) * 3) - cy - 10, {.flipX = g.pl.dir < 0});
            if (g.pauloShot > 6) ring(s, g.pauloX - static_cast<float>(cx), g.pauloY - static_cast<float>(cy), static_cast<float>(20 - g.pauloShot), hex(0xFFC860), 2);
        }
        for (const auto& b : g.bullets) drawShot(s, g, b, cx, cy);
        static const Color sparkle[] = {hex(0xFFE070), hex(0x90E8FF), hex(0xFF8838), hex(0xF0F0FF), hex(0xC09870), hex(0x80F090)};
        for (const auto& q : g.sparks) { const int z = q.life > 8 ? q.size : 1; s.fillRect(static_cast<int>(q.x) - cx, static_cast<int>(q.y) - cy, z, z, sparkle[q.color % 6]); }
        if (g.lavaY < 1e8f) {
            const int y = static_cast<int>(g.lavaY) - cy;
            if (y < kViewH) {
                for (int x = 0; x < kScreenW; ++x) { const int w = y + static_cast<int>(std::sin(static_cast<float>(x) * .09f + static_cast<float>(g.time) * .07f) * 3); s.vline(x, w, 3, hex(0xFFE070)); s.vline(x, w + 3, 4, hex(0xFF9838)); s.vline(x, w + 7, std::max(0, kViewH - w), hex(0xE84820)); }
            } else if (g.time % 40 < 20) s.text(96, kViewH - 12, "▼ " + num((y - kViewH) / 16 + 1) + "m", kPink, kInk);
        }
        if ((g.flags & kChase) && g.darkX > g.camX - 30) {  // せまる よる
            const int edge = static_cast<int>(g.darkX) - cx;
            for (int y = 0; y < kViewH; y += 2) { const int w = edge + static_cast<int>(std::sin(static_cast<float>(y) * .07f + static_cast<float>(g.time) * .11f) * 7 + std::sin(static_cast<float>(y) * .19f - static_cast<float>(g.time) * .07f) * 5); if (w > 0) s.fillRect(0, y, w, 2, hex(0x0A0418)); if (w > -14) { s.fillRect(w, y, 3, 2, hex(0x8048E0)); s.blendRect(w + 3, y, 12, 2, hex(0x5028A0), 7); } }
            for (int i = 0; i < 5; ++i) { const int ex = edge - 26 - i * 23 % 60, ey = 40 + i * 47 % 190; if (ex > 4 && (g.time / 6 + i * 7) % 24) { s.fillRect(ex, ey, 4, 5, hex(0xC090FF)); s.fillRect(ex + 8, ey, 4, 5, hex(0xC090FF)); } }
        }
        if (g.stop > 0) { s.blendRect(0, 0, kScreenW, kViewH, hex(0x6890E0), g.stop > 20 || g.time % 6 < 3 ? 4 : 1); }
        if (g.warpT > 0) s.blendRect(0, 0, kScreenW, kViewH, hex(0xE0F4FF), std::min(15, g.warpT));
        if (g.pl.dawn > 0) for (int i = 0; i < 18; ++i) { const int x = wrap(i * 47 + g.pl.dawn * 3, 250), y = wrap(i * 61 - g.pl.dawn * 9, 256); for (int k = 0; k < 9; ++k) s.fillRect(x + k, y - k * 2, 2, 2, mix(kWhite, kLeafColor[4], k * 2)); }
        if (g.flags & kDark || g.blackout > 0) darkness(s, g, cx, cy);
        if (g.pl.asleep > 0) s.blendRect(0, 0, kScreenW, kViewH, hex(0x301850), 7);
        for (const auto& q : g.pops) {
            const std::string v = (q.kind == 2 ? "+" : q.kind == 3 ? "XP" : "") + num(q.value);
            const int x = std::clamp(static_cast<int>(q.x) - cx - Screen::textWidth(v) / 2, 1, 238 - Screen::textWidth(v)), y = static_cast<int>(q.y) - cy;
            const Color col = q.kind == 0 ? kWhite : q.kind == 1 ? hex(0xFF6060) : q.kind == 2 ? hex(0x80F090) : kSky;
            for (auto [ox, oy] : {std::pair{-1, 0}, {1, 0}, {0, -1}, {0, 1}}) if (y > 0) s.text(x + ox, y + oy, v, kInk);
            if (y > 0) s.text(x, y, v, col);
        }
        drawHud(s, g);
        if (paused_) drawPause(s, g);
        if (result_) drawResult(s, g);
    }

    static void drawEnt(Screen& s, const Stage& g, const Ent& e, int cx, int cy) {
        const int x = static_cast<int>(std::lround(e.x)) - cx, y = static_cast<int>(std::lround(e.y)) - cy;
        if (x < -70 || x > 310 || y < -70 || y > 340 || e.dead) return;
        static constexpr const char* names[kEnemies] = {"porun", "pyonta", "hanemushi", "togeuni", "houdai", "tobiuo", "kodama", "tatemushi", "hidane", "koumori", "hanahoki", "kaminari", "tsumuji", "kagebozu"};
        if (e.kind < kEnemies) {
            int f = e.t / 9 % 2;
            if (e.kind == Pyonta) f = e.vy < 0 ? 1 : 0;
            if (e.kind == Hanemushi || e.kind == Koumori) f = e.t / 5 % 2;
            if (e.kind == Koumori && e.state == 0) f = 1;
            if (e.kind == Houdai) f = e.state > 88 && e.state < 100;
            if (e.kind == Hanahoki) f = e.state > 84 && e.state < 112;
            if (e.kind == Kaminari) f = e.state && e.t % 6 < 3;
            if (e.kind == Tsumuji) f = e.state == 0 ? 0 : e.t / 3 % 2;
            if (e.kind == Kagebozu && e.state == 1) { if (e.t % 210 < 58) return; if (e.t % 4 < 2) return; }
            const int tint = e.frozen > 0 ? 2 : e.flash > 0 && e.flash % 4 < 2 ? 3 : ((e.kind == Houdai && e.state > 66 && e.state < 90) || (e.kind == Kaminari && e.state) || (e.kind == Tsumuji && e.state > 0 && e.state < 34)) && e.t % 6 < 3 ? 4 : e.kind != Kodama && g.world == 5 ? 1 : 0;
            const Sprite& sp = spr(names[e.kind], f, tint);
            stand(s, sp, x, y, e.dir < 0, 1);
            if (e.frozen > 0) { s.rect(x - 9, y - 17, 18, 17, hex(0xC0F0FF)); s.blendRect(x - 9, y - 17, 18, 17, hex(0x90D8FF), 5); s.fillRect(x - 7, y - 15, 2, 5, kWhite); }
            return;
        }
        if (e.kind == LiftH || e.kind == LiftV) {
            s.roundRect(x - 24, y - 10, 48, 9, hex(0xF0B048), kInk); s.hline(x - 22, y - 9, 44, hex(0xFFE8A0)); s.fillRect(x - 22, y - 4, 44, 2, hex(0xB87020));
            for (int i = -1; i <= 1; i += 2) { disc(s, x + i * 14, y + 1, 3, hex(0x606888)); s.fillRect(x + i * 14 - 1, y + 4, 2, 3 + e.t / 4 % 3, hex(0x80E8FF)); }
        } else if (e.kind == Press) {
            const int top = static_cast<int>(e.oy) - 30 - cy;
            s.fillRect(x - 3, std::min(top, y - 32), 6, std::max(0, y - 32 - std::min(top, y - 32)), hex(0x686888));
            const int j = e.state == 1 ? (e.t % 4 < 2 ? 1 : -1) : 0;
            s.roundRect(x - 16 + j, y - 32, 32, 32, hex(0x8088A8), kInk); s.fillRect(x - 14 + j, y - 30, 28, 3, hex(0xC8D0E8)); s.fillRect(x - 14 + j, y - 6, 28, 4, hex(0x505878));
            const Color eye = e.state == 1 || e.state == 2 ? hex(0xFF5040) : hex(0xFFD060);
            for (int i = -1; i <= 1; i += 2) { s.fillRect(x + i * 7 - 3 + j, y - 21, 6, 6, kInk); s.fillRect(x + i * 7 - 1 + j, y - 19, 3, 3, eye); for (int k = 0; k < 5; ++k) s.pset(x + i * (4 + k) + j, y - 22 - k / 2, kInk); }
            s.fillRect(x - 6 + j, y - 11, 12, 2, kInk);
        } else if (e.kind == Fog) {
            const int fade = e.state > 60 ? 0 : e.state > 0 ? 3 : 6;
            if (fade) for (int i = 0; i < 7; ++i) {
                const float a = static_cast<float>(i) * .9f + static_cast<float>(e.t) * .008f;
                const int fx = x + static_cast<int>(std::cos(a) * 27), fy = y - 6 + static_cast<int>(std::sin(a * 1.3f) * 20), r = 19 - i % 3 * 2;
                for (int yy = -r; yy <= r; yy += 1) { const int w = static_cast<int>(std::sqrt(static_cast<float>(r * r - yy * yy))); s.blendRect(fx - w, fy + yy, w * 2, 1, hex(0xC898F0), fade - 2); }
            }
        }
    }

    static void drawShot(Screen& s, const Stage& g, const Bullet& b, int cx, int cy) {
        const int x = static_cast<int>(b.x) - cx, y = static_cast<int>(b.y) - cy, t = g.time;
        auto orb = [&](int r, Color out, Color mid, Color in) { disc(s, x, y, r + 1, kInk); disc(s, x, y, r, out); disc(s, x, y, std::max(1, r - 2), mid); disc(s, x - 1, y - 1, std::max(0, r - 4), in); };
        switch (b.kind) {
            case Pellet: orb(4, hex(0xFF6080), hex(0xFFC0D0), kWhite); break;
            case BigShot: orb(8, hex(0xFF9030), hex(0xFFD060), kWhite); break;
            case DarkShot: orb(6, hex(0x6030B0), hex(0x201040), hex(0x8050E0)); break;
            case GroundWave: for (int i = 0; i < 9; ++i) { const int hh = 14 - std::abs(i - 4) * 3 + t % 3; s.vline(x - 4 + i, y + 7 - hh, hh, i % 2 ? hex(0xFFE080) : kWhite); } break;
            case Crate: s.blit(tile(3, 'B', 0, 0), x - 8, y - 8); s.rect(x - 8, y - 8, 16, 16, b.t % 16 < 8 ? hex(0x60F0B0) : kInk); break;
            case FallStar: for (int i = 1; i < 6; ++i) s.fillRect(x - static_cast<int>(b.vx) * i, y - i * 5, 2, 4, mix(hex(0xFFE890), hex(0x302860), i * 2)); disc(s, x, y, 4, kGold); disc(s, x, y, 2, kWhite); break;
            case Beam:
                if (b.t < 44) { if (b.t % 6 < 4) s.vline(x, 0, y, hex(0xA0FFE0)); s.rect(x - 11, y - 2, 22, 3, hex(0xA0FFE0)); }
                else { s.blendRect(x - 12, 0, 24, y, hex(0x60FFC0), 8); s.fillRect(x - 6, 0, 12, y, kWhite); }
                break;
            case Pillar:
                if (b.t < 40) { s.fillRect(x - 10, y - 3 - b.t % 4, 20, 3, hex(0xFF8030)); if (b.t % 8 < 4) s.text(x - 4, y - 18, "!", hex(0xFFE060), kInk); }
                else for (int i = -11; i <= 11; ++i) { const int hh = 92 - i * i / 2 + static_cast<int>(hash2(i, t / 2) % 12); s.vline(x + i, y - hh, hh, std::abs(i) < 4 ? hex(0xFFF0A0) : std::abs(i) < 8 ? hex(0xFFA030) : hex(0xF05020)); }
                break;
            case Bolt: for (int i = 0; i < 9; ++i) { const int z = static_cast<int>(hash2(i, t / 3) % 7) - 3; s.fillRect(x + z - 2, y - i * 5, 5, 6, i < 3 ? kWhite : hex(0xFFE860)); } break;
            case Petal: { const int w = std::abs((b.t / 5) % 4 - 2) + 1; s.fillRect(x - w - 1, y - 3, w * 2 + 2, 6, hex(0xD04080)); s.fillRect(x - w, y - 2, w * 2, 4, hex(0xFFA8CC)); s.fillRect(x - 1, y - 1, 2, 2, kWhite); break; }
            case Blade: { const float a = std::atan2(b.vy, b.vx); for (int i = -10; i <= 10; ++i) { const float q = a + static_cast<float>(i) * .13f; const int px = x + static_cast<int>(std::cos(q) * 11 - std::cos(a) * 5), py = y + static_cast<int>(std::sin(q) * 11 - std::sin(a) * 5), w = 3 - std::abs(i) / 4; s.fillRect(px - w, py - w, w * 2 + 1, w * 2 + 1, hex(0x5030A0)); s.fillRect(px, py, std::max(1, w), std::max(1, w), hex(0xF0E0FF)); } break; }
            case Rock: disc(s, x, y, 9, kInk); disc(s, x, y, 8, hex(0x8898A8)); disc(s, x - 2, y - 2, 5, hex(0xB8C8D0)); disc(s, x + 3, y + 3, 2, hex(0x586878)); if (b.t % 16 < 8) ring(s, static_cast<float>(x), static_cast<float>(y), 11, kSky); break;
            case SunShot: s.blendRect(x - 7, y - 7, 14, 14, kGold, 5); orb(5, hex(0xFFB020), hex(0xFFE880), kWhite); break;
            case Frost: s.hline(x - 5, y, 11, hex(0xC0F0FF)); s.vline(x, y - 5, 11, hex(0xC0F0FF)); for (int i = -3; i <= 3; ++i) { s.pset(x + i, y + i, kWhite); s.pset(x + i, y - i, kWhite); } break;
            case Harpe: { const int d = b.vx > 0 ? 1 : -1; for (int i = -5; i <= 5; ++i) { const int bend = i * i / 6; s.fillRect(x + d * (3 - bend) - 1, y + i, 3, 1, std::abs(i) < 3 ? kWhite : hex(0xFFD65A)); } s.hline(d > 0 ? x - 9 : x + 2, y, 8, hex(0xFFE9A0)); break; }
            case Triaina: { const int d = b.vx > 0 ? 1 : -1; for (int i = 0; i < 9; ++i) s.vline(x + d * (3 - i), y - static_cast<int>(b.vy * static_cast<float>(i) / 5.4f) - (i < 5 ? i / 2 : 1), i < 5 ? i / 2 * 2 + 1 : 2, i < 3 ? kWhite : i < 6 ? hex(0x96F0F0) : hex(0x2898C8)); break; }
            case Pelion: { const int d = b.vx > 0 ? 1 : -1; for (int i = 0; i < 26; ++i) { const int w = i < 6 ? i / 2 : i < 14 ? 1 : 0; s.vline(x + d * (6 - i), y - w, w * 2 + 1, i < 6 ? kWhite : i < 14 ? hex(0xFFCE6E) : hex(0xC07840)); } break; }
            case Ropalon: disc(s, x, y, 6, kInk); disc(s, x, y, 5, hex(0x96602C)); disc(s, x - 1, y - 1, 3, hex(0xE8BE6E)); s.fillRect(x + (t / 4 % 2 ? 3 : -4), y - 6, 2, 3, hex(0xFFE060)); s.fillRect(x - static_cast<int>(b.vx * 3), y - static_cast<int>(b.vy * 3), 3, 3, hex(0xB0A8A0)); break;
            case Hydra: {
                for (int i = 5; i > 0; --i) disc(s, x - static_cast<int>(b.vx * static_cast<float>(i) * 1.1f), y - static_cast<int>(b.vy * static_cast<float>(i) * 1.1f + std::sin(static_cast<float>(b.t + i * 3) * .5f) * 2), i < 3 ? 2 : 1, i % 2 ? hex(0x50B868) : hex(0x2C8048));
                disc(s, x, y, 5, kInk); disc(s, x, y, 4, hex(0x70D888)); s.fillRect(x + (b.vx > 0 ? 1 : -2), y - 2, 2, 2, hex(0xFFE046)); s.fillRect(x + (b.vx > 0 ? 5 : -7), y, 3, 1, hex(0xF04870)); break; }
            case Keraunos: {
                const int end = b.vx > 0 ? kScreenW : 0, lo = std::min(x, end), n = std::abs(end - x), w = std::max(0, 5 - b.t / 3);
                if (b.t < 9) s.blendRect(lo, y - w - 3, n, w * 2 + 7, hex(0x60C8FF), 7);
                s.fillRect(lo, y - w / 2, n, std::max(1, w), b.t < 5 ? kWhite : hex(0xBEFAFF));
                for (int i = 0; i + 8 <= n; i += 8) { const auto z = [&](int k) { return static_cast<int>(hash2(k, b.t / 3) % 17) - 8; }; const int y0 = y + z(i / 8), y1 = y + z(i / 8 + 1); for (int k = 0; k < 8; ++k) s.fillRect(lo + i + k, y0 + (y1 - y0) * k / 8, 2, 2, b.t % 4 < 2 ? hex(0xFFF0A0) : hex(0xBEFAFF)); }
                break; }
            case Seedling: disc(s, x, y, 3, kInk); disc(s, x, y, 2, hex(0xFFB848)); s.pset(x, y - 1, kWhite); break;
            case Returned: ring(s, static_cast<float>(x), static_cast<float>(y), 8, kSky); orb(6, hex(0x40B0FF), hex(0xC0F0FF), kWhite); break;
        }
    }

    void darkness(Screen& s, const Stage& g, int cx, int cy) const {
        struct Light { float x, y, r; };
        std::vector<Light> lights{{g.pl.x - static_cast<float>(cx), g.pl.y - 10 - static_cast<float>(cy), light_ * (g.p.wears(NightCape) ? 1.6f : 1.f)}};
        auto add = [&](float x, float y, float r) { x -= static_cast<float>(cx); y -= static_cast<float>(cy); if (x > -r && x < 240 + r && y > -r && y < 256 + r && lights.size() < 14) lights.push_back({x, y, r}); };
        if (g.boss.on) add(g.boss.x, g.boss.y - g.boss.hh, g.blackout > 0 ? 26.f : 56.f);
        if (!g.isBoss()) add(g.goal.x, g.goal.y - 28, 54);
        for (const auto& c : g.checks) add(c.x, c.y - 22, c.id <= g.checkpoint ? 50.f : 22.f);
        for (const auto& m : g.medals) if (!(g.medalsGot >> m.id & 1)) add(m.x, m.y, 17);
        if (const Player* e = g.echo()) add(e->x, e->y - 10, g.echoPulse > 0 ? 70.f : 26.f);
        for (const auto& d : g.doors) add(d.x, d.y - 18, 30);
        for (const auto& b : g.bullets) add(b.x, b.y, b.kind == Beam || b.kind == Pillar ? 30.f : 15.f);
        for (int y = 0; y < kViewH; y += 2) for (int x = 0; x < kScreenW; x += 2) {
            float best = 9;
            for (const auto& l : lights) { const float dx = static_cast<float>(x) - l.x, dy = static_cast<float>(y) - l.y; best = std::min(best, (dx * dx + dy * dy) / (l.r * l.r)); }
            const int k = best < .62f ? 0 : best < .82f ? 5 : best < 1.f ? 9 : 13;
            if (k) s.blendRect(x, y, 2, 2, hex(0x060618), k);
        }
    }

    void drawHud(Screen& s, const Stage& g) const {
        const Profile& p = g.p;
        s.fillRect(0, kViewH, kScreenW, 32, kPanel); s.hline(0, kViewH, kScreenW, hex(0x7888E0)); s.hline(0, kViewH + 1, kScreenW, hex(0x383878));
        s.text(4, 261, "HP", kPink, kInk);
        const float hp = static_cast<float>(g.pl.hp) / static_cast<float>(p.maxHp());
        bar(s, 22, 262, 72, hp, hp < .3f && g.time % 20 < 10 ? kWhite : hex(0xFFA0B0), hp < .3f ? hex(0xE02020) : hex(0xF04870));
        s.text(98, 261, num(g.pl.hp) + "/" + num(p.maxHp()), kWhite, kInk);
        s.text(4, 275, "EN", kSky, kInk);
        bar(s, 22, 276, 72, g.pl.en / p.maxEn(), hex(0xA0F0FF), hex(0x2898E8));
        s.text(98, 275, "Lv" + num(p.level), kGold, kInk);
        s.fillRect(134, 277, 26, 4, kInk); s.fillRect(135, 278, p.level >= kMaxLevel ? 24 : 24 * p.xp / p.xpNext(), 2, hex(0x80F090));
        s.blit(spr("items", 0), 158, 252, {}); s.text(174, 261, num(p.seeds), kWhite, kInk);
        if (!g.isBoss()) for (int i = 0; i < 3; ++i) { const bool on = g.medalsGot >> i & 1; disc(s, 170 + i * 11, 279, 4, on ? hex(0xC08020) : kInk); disc(s, 170 + i * 11, 279, 3, on ? kGold : hex(0x383864)); }
        s.roundRect(212, 260, 25, 24, hex(0x303070), p.leaves ? kLeafColor[p.leaf] : hex(0x505080));
        if (p.leaves) { leafIcon(s, 215, 263, kLeafColor[p.leaf]); s.text(227, 274, "R", kWhite, kInk); }
        if (g.boss.on) {
            const char* name = levelAt(g.node).name;
            s.text(12, 4, name, kWhite, kInk);
            bar(s, 12, 16, 216, static_cast<float>(g.boss.hp) / static_cast<float>(g.boss.maxHp), hex(0xFFD080), hex(0xF07028));
        }
        if (g.radioT > 0 && !g.boss.on && !result_) {
            const auto& list = levelAt(g.node).radio;
            if (g.radio >= 0 && g.radio < static_cast<int>(list.size())) {
                std::string_view say = list[static_cast<size_t>(g.radio)];
                const bool echo = say.starts_with("E:");  // エコーの むせん
                if (echo) say.remove_prefix(2);
                const auto lines = wrapText(say, kRadioFrame.cols);
                const int hh = 10 + static_cast<int>(lines.size()) * 11, off = std::max(0, g.radioT - 262) * 6;
                s.blendRect(3, 3 - off, 234, hh, hex(0x181840), 12); s.rect(3, 3 - off, 234, hh, echo ? kWhite : hex(0xFFA848));
                if (echo) s.blit(spr("mini", g.time / 12 % 2, 1), 6, 5 - off); else s.blit(spr("paulo", g.time / 8 % 2), 6, 4 - off);
                for (size_t i = 0; i < lines.size(); ++i) if (8 - off + static_cast<int>(i) * 11 > -8) s.text(31, 8 - off + static_cast<int>(i) * 11, lines[i], kWhite, kInk);
            }
        }
        if (startT_ > 20) {
            s.fillRect(0, 92, kScreenW, 40, kInk); s.hline(0, 94, kScreenW, kGold); s.hline(0, 129, kScreenW, kGold);
            centered(s, 99, g.world == 5 && !p.isCleared(bossOf(5)) ? "？？？" : kWorldName[g.world], kSky);
            const char* name = levelAt(g.node).name;
            const int scale = Screen::textWidth(name) * 2 <= 232 ? 2 : 1;
            bigCentered(s, scale == 2 ? 110 : 114, name, kWhite, kInk, scale);
        }
        if (g.levelUpT > 0) { const int y = 70 - std::min(10, 150 - g.levelUpT); bigCentered(s, y, "LEVEL UP!", g.time % 8 < 4 ? kGold : kWhite, kInk, 2); centered(s, y + 20, "HPぜんかい  SP+1", kWhite); }
        if (g.phase == Stage::Ko) { s.blendRect(0, 0, kScreenW, kViewH, kInk, std::min(12, g.phaseT / 4)); if (g.phaseT > 24) { centered(s, 112, "なんどだって たちあがる!", kGold); centered(s, 130, "たちあがり きろく No." + num(p.kos), kSky); } }
        if (g.phase == Stage::Goal && !result_) bigCentered(s, 70, "ゴール!", kGold, kInk, 3);
        if (g.phase == Stage::BossDown && !result_) { bigCentered(s, 70, "WIN!", kGold, kInk, 3); if (g.world != 5) { if (g.world < 5) leafIcon(s, 115, 110 - g.phaseT / 8, kLeafColor[g.world]); else { disc(s, 120, 112 - g.phaseT / 8, 8, kInk); disc(s, 120, 112 - g.phaseT / 8, 7, leafTint(g.world)); disc(s, 118, 110 - g.phaseT / 8, 2, kWhite); } } }
    }

    void drawPause(Screen& s, const Stage& g) const {
        s.blendRect(0, 0, kScreenW, kViewH, kInk, 8);
        panel(s, 36, 62, 168, 132);
        centered(s, 74, "- ひとやすみ -", kSky);
        const std::string items[] = {"つづける", "おべんとうを たべる ×" + num(g.p.bento), "ほしの ちずへ もどる"};
        for (int i = 0; i < 3; ++i) { if (i == pauseRow_) leafIcon(s, 44, 94 + i * 18, kLeafColor[0]); s.text(58, 95 + i * 18, items[i], i == pauseRow_ ? kGold : kWhite, kInk); }
        s.hline(46, 150, 148, hex(0x5868B8));
        if (g.p.leaves) { leafIcon(s, 46, 157, kLeafColor[g.p.leaf]); s.text(60, 158, kLeafName[g.p.leaf], kWhite, kInk); s.text(46, 174, "R つかう   L きりかえ", kSky, kInk); }
        else { s.text(46, 158, "A ジャンプ・はばたき", kWhite, kInk); s.text(46, 174, "B パルス ながおし ため", kWhite, kInk); }
    }

    void drawResult(Screen& s, const Stage& g) const {
        s.blendRect(0, 0, kScreenW, kViewH, kInk, 7);
        panel(s, 28, 44, 184, 164, kGold);
        bigCentered(s, 56, "クリア!", kGold, kInk, 2);
        stand(s, spr("ray", t_ / 14 % 2 ? 15 : 16), 184, 112);
        s.text(44, 86, "たね", kSky, kInk); s.text(104, 86, "+" + num(g.seedsGot), kWhite, kInk);
        s.text(44, 102, "XP", kSky, kInk); s.text(104, 102, "+" + num(g.xpGot), kWhite, kInk);
        char time[16];
        std::snprintf(time, sizeof time, "%d:%02d", g.time / 3600, g.time / 60 % 60);
        s.text(44, 118, "タイム", kSky, kInk); s.text(104, 118, time, kWhite, kInk);
        s.text(44, 134, "たおれた", kSky, kInk); s.text(112, 134, num(g.kos) + "かい", kWhite, kInk);
        if (!g.isBoss()) { s.text(44, 152, "メダル", kSky, kInk); medalDots(s, 112, 156, g.medalsGot); }
        else if (g.world < 5) { leafIcon(s, 44, 151, kLeafColor[g.world]); s.text(60, 152, kLeafName[g.world], kGold, kInk); }
        else if (g.world >= kFirstPart) { disc(s, 49, 156, 5, leafTint(g.world)); s.text(60, 152, kSeedInfo[g.world - kFirstPart].name, kGold, kInk); }
        const char* praise = g.kos ? "たおれても たつ! かっこいいっす!" : !g.isBoss() && g.medalsGot == 7 ? "メダル コンプリートっす!!" : "さすが せんぱいっす!";
        centered(s, 172, praise, hex(0xFFB868));
        if (t_ / 20 % 2) centered(s, 190, "A つぎへ", kWhite);
    }

    // ------------------------------------------------------------ エンディング
    int creditT_ = 0;
    const std::vector<const char*>& credits() const { return p_.ended > 1 ? kCredits2 : kCredits; }
    void startCredits(Console& c) { mode_ = Mode::Credits; creditT_ = 0; c.audio().playMusic(&sound::ending); }
    int creditEnd() const { return static_cast<int>(credits().size()) * 40 + 500; }
    void updateCredits(Console& c) {
        ++creditT_;
        if (c.input().held(kA)) creditT_ += 2;
        if (creditT_ > creditEnd() && c.input().pressed(kA | kStart)) go([this, &c] { mode_ = Mode::Title; cursor_ = 0; c.audio().playMusic(&sound::title); });
    }
    void drawCredits(Screen& s) {
        const float cam = static_cast<float>(creditT_) * .7f;
        background(s, 0, 0, cam, 0, t_, 0, 288);
        for (int x = -1; x < 16; ++x) for (int y = 0; y < 3; ++y) s.blit(tile(0, '#', y ? 0 : 1, static_cast<int>(hash2(x + static_cast<int>(cam) / 16, y) & 3)), x * 16 - static_cast<int>(cam) % 16 + 16, 244 + y * 16);
        s.blendRect(0, 0, kScreenW, 206, hex(0x101838), 8);
        static constexpr int walk[] = {2, 3, 4, 5};
        stand(s, spr("ray", walk[t_ / 7 % 4]), 120, 246, false, 2);
        stand(s, spr("paulo", t_ / 14 % 2), 90, 224 + static_cast<int>(std::sin(static_cast<float>(t_) * .07f) * 4));
        s.blit(spr("ray", walk[(t_ / 7 + 2) % 4], creditT_ < 700 ? 1 : 5), 48, 212);
        const bool over = creditT_ > creditEnd() - 160;
        if (!over) for (size_t i = 0; i < credits().size(); ++i) { const int y = 210 + static_cast<int>(i) * 20 - creditT_ / 2; if (y > -10 && y < 200) centered(s, y, credits()[i], i == 0 || credits()[i][0] == '-' ? kGold : kWhite); }
        else {
            bigCentered(s, 60, "THE END", kGold, kInk, 3);
            centered(s, 104, "きろくメダル " + num(p_.medalCount()) + " / " + num(p_.ended > 1 ? 66 : 33), kWhite);
            centered(s, 122, p_.medalCount() == (p_.ended > 1 ? 66 : 33) ? "パラス「……きろく しました。」" : p_.ended == 1 ? "…… おはなしは まだ つづく。 「つづきから」" : "のこりの メダルも さがしてみよう", kSky);
            if (creditT_ > creditEnd() && t_ / 20 % 2) centered(s, 160, "A タイトルへ", kWhite);
        }
    }
};

class Cart final : public Cartridge {
    std::string_view title() const override { return kTitle; }
    std::string_view description() const override { return "STAR LEAF ほしめぐりの レイ\nアクションRPG  A:きどう"; }
    const Sprite& label() const override {
        static const Sprite art = [] {
            Sprite img{26, 13, std::vector<Color>(26 * 13)};
            const Sprite& face = spr("ray", 0);
            for (int y = 0; y < 13; ++y) for (int x = 0; x < 26; ++x) {
                Color c = mix(hex(0x4AA0F0), hex(0xD8F4FF), y);
                if ((x * 7 + y * 5) % 23 == 0) c = kWhite;
                const Color f = face.at(5 + x - 1 < 36 ? x + 4 : 35, y + 7);
                if (x < 24 && f != kClear) c = f;
                img.px[static_cast<size_t>(y * 26 + x)] = c;
            }
            return img;
        }();
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Game>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(100, "ray", make);

}  // namespace
}  // namespace uri::ray
