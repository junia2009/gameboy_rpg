// フィールド: 町や家の中を歩く・はなす・メニュー・たびにっき
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <vector>

#include "../../core/console.h"
#include "battle.h"
#include "bond.h"
#include "extras.h"
#include "music.h"
#include "name_entry.h"
#include "musubi.h"
#include "scenes.h"
#include "shade.h"
#include "sato.h"
#include "trial.h"
#include "ui.h"
#include "world.h"

namespace uri::rpg {

namespace {

constexpr int kPlayerScreenX = 7 * kTile;   // 主人公は 画面の まんなか
constexpr int kPlayerScreenY = 136;

int dirDx(Dir d) { return d == Dir::Left ? -1 : d == Dir::Right ? 1 : 0; }
int dirDy(Dir d) { return d == Dir::Up ? -1 : d == Dir::Down ? 1 : 0; }
Dir opposite(Dir d) {
    switch (d) {
        case Dir::Down: return Dir::Up;
        case Dir::Up: return Dir::Down;
        case Dir::Left: return Dir::Right;
        case Dir::Right: return Dir::Left;
    }
    return Dir::Down;
}

struct Actor {
    int x = 0, y = 0;       // いる (むかっている) マス
    Dir dir = Dir::Down;
    Look look = Look::Hero;
    int remain = 0;         // 移動中: のこりのドット数
    int speed = 1;          // 1 フレームに すすむ ドット数
    int span = kTile;       // 1 回の移動の きょり (ジャンプは 32)
    bool parity = false;    // 足を交互に出す
    bool jumping = false;
    bool sliding = false;   // こおりを すべっている
    // NPC 用
    const NpcDef* def = nullptr;
    int homeX = 0, homeY = 0;
    int timer = 0;

    bool moving() const { return remain > 0; }
    int px() const { return x * kTile - dirDx(dir) * remain; }
    int py() const { return y * kTile - dirDy(dir) * remain; }
    int step() const {
        if (!moving() || jumping || sliding) return 0;
        return (remain * 2 > span) ? (parity ? 1 : 2) : 0;
    }
    int lift() const {  // ジャンプの高さ
        if (!jumping) return 0;
        const float t = 1.f - static_cast<float>(remain) / static_cast<float>(span);
        return static_cast<int>(std::sin(t * 3.14159f) * 10.f);
    }
};

enum class Mode { Walk, Talk, Menu, Card, Party, Zukan, Box, Bag, Shop, Warp, Exclaim, Spotted, Choose, Sleep, Encounter, Detail, Fly, Flying, Option, Drum, SatoMenuOpen, SatoName, SatoNight, SatoFest };
enum class After {
    None, PushBack, AskReport, AskQuit, Quit, DoAction, ConfirmStarter, StartRival, AfterRival, StartTrainer,
    StartLegend, StartRematch, TrialHelp, StartDrum, Sato
};

const char* const kMenuItems[] = {"なかま", "バッグ", "ずかん", "{N}", "ひとっとび", "たびにっき", "せってい", "おわる", "とじる"};
constexpr int kMenuCount = 9;
constexpr int kZukanRows = 10;
constexpr int kBoxRows = 10;     // おやしろの リストに みえる ぎょう  // ずかんの リストに みえる ぎょう

class FieldScene final : public Scene {
public:
    FieldScene(const GameState& g, bool banner, FieldEvent ev) : g_(g), showBanner_(banner), event_(ev) {}

    void enter(Console& c) override {
        rng_ ^= g_.playFrames * 2654435761u;
        applyOptions(c, g_.opt);
        loadMap(g_.map, g_.x, g_.y, g_.dir);
        now_ = c.localTime();
        g_.tod = todOf(now_.tm_hour);
        sato_.setHour(now_.tm_hour);
        sato_.enter(g_, g_.map, rand());
        unstick();
        trialEntrance();
        if (event_ == FieldEvent::None) satoArrive(false);
        if (showBanner_) bannerT_ = 150;
        fade_ = 16;
        fadeDir_ = -1;
        mode_ = Mode::Warp;
    }

    // むかしの セーブの ばしょに たてものや つづらが できていたら、いちばん ちかい あいた マスへ
    void unstick() {
        const bool outside = g_.x < 0 || g_.y < 0 || g_.x >= map_->w() || g_.y >= map_->h();
        if (!outside && (map_->indoor || !blocked(g_.x, g_.y, &player_))) return;
        const int fx = outside ? map_->w() / 2 : g_.x, fy = outside ? map_->h() / 2 : g_.y;
        int best = 1 << 20, bx = fx, by = fy;
        for (int y = 0; y < map_->h(); ++y)
            for (int x = 0; x < map_->w(); ++x) {
                const int d = std::abs(x - fx) + std::abs(y - fy);
                if (d < best && !blocked(x, y, &player_) && !buildingAt(x, y)) {
                    best = d;
                    bx = x;
                    by = y;
                }
            }
        loadMap(g_.map, bx, by, g_.dir);
    }

    // しれんの とちゅうの セーブ: しかけは もとに もどるので、いりぐちから
    void trialEntrance() {
        if (trial_.kind == TrialKind::None || player_.y >= trialHallY(g_.map) || (player_.y <= kTrialGateY && trialOpen(g_, g_.map))) return;
        loadMap(g_.map, 7, trialHallY(g_.map) + 1, Dir::Up);
    }
    // しれんの へやに はいった
    bool trialWelcome() {
        if (trial_.kind == TrialKind::None || trialDone(g_, g_.map) || player_.y < trialHallY(g_.map)) return false;
        openTalk(trialIntro(g_, g_.map));
        return true;
    }

    // バトルから もどってきたときの つづき
    void afterBattleEvent() {
        const FieldEvent ev = event_;
        event_ = FieldEvent::None;
        switch (ev) {
            case FieldEvent::None:
                // エンディングの あと: じぶんの かげが ない
                if (!g_.beat(kClearBit) || g_.beat(kShadeIntroBit) || g_.map == MapId::Tower) return;
                g_.beaten.set(kShadeIntroBit);
                loadMap(g_.map, player_.x, player_.y, player_.dir);
                openTalk({"…あれ？ なにかが おかしい。", "あしもとに あるはずの かげが…\n{N}の かげが ない！",
                          g_.map == MapId::Home ? "いえの そとから\nたてごとの ねが きこえる…" : "ねっこむらの ほうから\nたてごとの ねが きこえる…"});
                return;
            case FieldEvent::ShadeWon:
                openTalk({"ヤソマガ「…もどったか、{N}。」", "ヤソマガ「『オリュンの みやこ』…\nかげを あつめる おう、か。」",
                          "ヤソマガ「そして ユラの なまえに\nむねを いためた むすめ… まさか。」", "ー かげの まき だい1まく ー",
                          "もんを しらべると『オリュンの\nみやこ』へ いけるように なった！"});
                return;
            case FieldEvent::CityWon:
                openTalk({"ヤソマガ「ユラが…\nユラが いきて いたのか！」", "ヤソマガ「あの こは むかしから\nうたが すきな こ だった…」",
                          "ヤソマガ「こんどは ふりかえらぬ。\nかならず つれて かえる。」", "ー かげの まき だい2まく ー",
                          "もんを しらべると『あけがたの\nとう』へ いけるように なった！"});
                return;
            case FieldEvent::ShadowWon:
            case FieldEvent::ShadowLost:
            case FieldEvent::ZenosWon:
            case FieldEvent::ZenosLost: return;
            case FieldEvent::MusubiDone:
                openTalk({"『ひかり』『かげ』『むすび』\n3つの まきが ひとつに なった！", "ふたつの くにの もんは\nこれからも ずっと ひらいて いる。", "ユラに はなしかけると\n『いとむすび』で あそべるよ。"});
                return;
            case FieldEvent::DawnDone:
                openTalk({"かげの まきを さいごまで\nよみおわった！", "もんの まえに ユラと\nめずらしい おきゃくさんが いるよ。"});
                return;
            case FieldEvent::RivalWon:
            case FieldEvent::RivalLost:
                g_.set(kFlagGotStarter);
                if (ev == FieldEvent::RivalWon) g_.set(kFlagBeatRival);
                g_.healParty();
                g_.refillItems();
                openTalk(afterRivalLines(ev == FieldEvent::RivalWon));
                break;
            case FieldEvent::Blackout:
                if (g_.sato.ev == kEvBoar) g_.sato.evStep = 0;  // いのししには また いどめる
                openTalk({"おばば「おや、だいじょうぶかい？\nちびがみは やすませておいたよ。」",
                          "おばば「むりは しないように\nするんだよ。」"});
                break;
            case FieldEvent::LegendsBack:
                openTalk({"とおくで ふしぎな こえが した…", "たおした でんせつの ちびがみが\nもとの ばしょに もどってきた！"});
                break;
            case FieldEvent::TowerWonLegends:
            case FieldEvent::TowerWon: {
                const int f = g_.towerFloor;
                Lines l = {"{N}は " + std::to_string(f) + "かいを とっぱ した！"};
                if (ev == FieldEvent::TowerWonLegends) l.push_back("たおした でんせつの ちびがみが\nもとの ばしょに もどってきた！");
                if (f % kTowerRest == 0) {
                    const TowerPrize p = towerPrize(f);
                    g_.item(p.item) = std::min(kItemMax, g_.item(p.item) + p.count);
                    g_.healParty();
                    l.push_back("ごほうびに " + std::string(itemDef(p.item).name) + "を\n" + std::to_string(p.count) + "こ もらった！");
                    if (const CharmId ch = takeTowerCharm(g_, f); ch != CharmId::None) l.push_back(charmGotLine(ch));
                    l.push_back("ひとやすみして\nちびがみが げんきに なった！");
                }
                l.push_back("つぎは " + std::to_string(f + 1) + "かい。" + ((f + 1) % 10 == 0 ? "\n『とうの ぬし』が まっている！" : "") );
                l.push_back("このまま すすみますか？");
                openTalk(l, true);
                pendingAction_ = Action::Tower;
                after_ = After::DoAction;
                break;
            }
            case FieldEvent::TowerLost:
                openTalk({g_.towerFloor > 0 ? "よく がんばりました！\nこんかいは " + std::to_string(g_.towerFloor) + "かいまで のぼりました。"
                                            : std::string("ざんねん…！\nとうの しゅぎょうしゃは つよいのです。"),
                          "ちびがみは やすませて おきました。\nまた いどんで くださいね。"});
                g_.towerFloor = 0;
                break;
        }
    }

    void update(Console& c) override {
        updateField(c);
        if (sato_.on()) satoProbe() = {g_.sato, sato_.folk(), player_.x, player_.y, mode_ == Mode::Walk && !player_.moving(), sato_.storming(), sato_.festing()};
        if (trial_.kind != TrialKind::None) trialProbe() = {trial_, player_.x, player_.y, mode_ == Mode::Walk && !player_.moving() && trial_.busy == 0, mode_ == Mode::Drum, mode_ == Mode::Drum ? drum_.due() : '\0'};
    }
    void updateField(Console& c) {
        if (event_ >= FieldEvent::ShadowWon && event_ <= FieldEvent::ZenosLost) {  // かげの まきの つづきへ
            const int tale = event_ == FieldEvent::ShadowWon || event_ == FieldEvent::ZenosWon ? 1 : 2, stage = event_ >= FieldEvent::ZenosWon ? 2 : 1;
            event_ = FieldEvent::None;
            c.goTo(makeShade(g_, stage, tale), 16);
            return;
        }
        ++g_.playFrames;
        now_ = c.localTime();
        g_.tod = todOf(now_.tm_hour);
        g_.wday = now_.tm_wday;
        sato_.setHour(now_.tm_hour);
        // ばしょの きょく (バトルに はいる ときは バトルの きょく)
        if (mode_ != Mode::Encounter && mode_ != Mode::Drum) c.audio().playMusic(sato_.festing() ? &music::greatMatsuri() : sato_.storming() ? &music::magatsu() : &music::forMap(g_.map));
        ++frame_;
        if (gotSound_) {
            gotSound_ = false;
            c.audio().play(sfx::save());
        }
        if (bannerT_ > 0) --bannerT_;
        if (autoMarkT_ > 0) --autoMarkT_;

        switch (mode_) {
            case Mode::Warp: updateWarp(c); break;
            case Mode::Walk: updateWalk(c); break;
            case Mode::Talk: updateTalk(c); break;
            case Mode::Menu: updateMenu(c); break;
            case Mode::Party: updateParty(c); break;
            case Mode::Zukan: updateZukan(c); break;
            case Mode::Box: updateBox(c); break;
            case Mode::Bag: updateBag(c); break;
            case Mode::Shop: updateShop(c); break;
            case Mode::Spotted: updateSpotted(c); break;
            case Mode::Choose: updateChoose(c); break;
            case Mode::Detail: updateDetail(c); break;
            case Mode::Fly: updateFly(c); break;
            case Mode::Flying: updateFlying(c); break;
            case Mode::Option: updateOption(c); break;
            case Mode::Drum: updateDrum(c); break;
            case Mode::Sleep: updateSleep(c); break;
            case Mode::SatoMenuOpen:
                if (satoMenu_.update(c, g_)) {
                    mode_ = Mode::Walk;
                    if (satoMenu_.changed) satoRefresh();
                }
                break;
            case Mode::SatoName:
                name_.update(c);
                if (name_.done()) satoNamed(c);
                break;
            case Mode::SatoNight: updateSatoNight(c); break;
            case Mode::SatoFest:
                if (!sato_.festing()) mode_ = Mode::Walk;
                break;
            case Mode::Encounter:
                if (++encT_ >= (hasCutIn(pendingBattle_.kind) ? 96 : 40)) {
                    mode_ = Mode::Walk;
                    c.goTo(makeBattle(g_, pendingBattle_), 1);
                }
                break;
            case Mode::Card:
                if (c.input().pressed(kA) || c.input().pressed(kLeft) || c.input().pressed(kRight)) {
                    cardPage_ ^= 1;
                    c.audio().play(uri::sfx::cursor());
                } else if (cardPage_ == 1 && (c.input().repeat(kUp) || c.input().repeat(kDown))) {
                    const int n = static_cast<int>(knownQuests().size());
                    noteTop_ = std::clamp(noteTop_ + (c.input().repeat(kDown) ? 1 : -1), 0, std::max(0, n - kNoteRows));
                } else if (c.input().pressed(kB)) {
                    c.audio().play(uri::sfx::cancel());
                    mode_ = Mode::Menu;
                }
                break;
            case Mode::Exclaim:
                if (--exclaimT_ <= 0) {
                    openTalk(northGateLines(g_));
                    after_ = After::PushBack;
                }
                break;
        }
        if (mode_ == Mode::Walk || mode_ == Mode::Warp) updateNpcs();
        if (mode_ != Mode::Encounter) sato_.update(g_, player_.x, player_.y, mode_ == Mode::Walk, frame_);
        g_.x = player_.x;
        g_.y = player_.y;
        g_.dir = player_.dir;
    }

    void draw(Console&, Screen& s) override {
        int camX = player_.px() - kPlayerScreenX;
        int camY = player_.py() - kPlayerScreenY;
        // 画面より小さい部屋は まんなかに おく
        if (map_->w() * kTile <= kScreenW) camX = (map_->w() * kTile - kScreenW) / 2;
        if (map_->h() * kTile <= kScreenH - 64) camY = (map_->h() * kTile - (kScreenH - 64)) / 2;

        // 地面
        const int tx0 = static_cast<int>(std::floor(camX / 16.0));
        const int ty0 = static_cast<int>(std::floor(camY / 16.0));
        for (int ty = ty0; ty <= ty0 + kScreenH / kTile + 1; ++ty)
            for (int tx = tx0; tx <= tx0 + kScreenW / kTile + 1; ++tx)
                if (const char t = tile(tx, ty); isTrialTile(t)) drawTrialTile(s, trial_, t, tx, ty, tx * kTile - camX, ty * kTile - camY, frame_);
                else drawTile(s, t, tx * kTile - camX, ty * kTile - camY, frame_);

        drawTrialUnder(s, trial_, camX, camY, frame_);
        sato_.drawGround(s, g_, camX, camY, frame_);

        // 建物
        for (const auto& b : houses_)
            drawBuilding(s, b.style, b.x * kTile - camX, b.y * kTile - camY, b.w, b.h, b.doorCol);
        sato_.drawHouses(s, g_, camX, camY, frame_);

        // 人物と小物を 足元の高さ順に
        struct Item { int baseY; int order; int kind; int index; };
        std::vector<Item> items;
        for (size_t i = 0; i < map_->toriis.size(); ++i)
            items.push_back({(map_->toriis[i].y + 2) * kTile, 0, 0, static_cast<int>(i)});
        for (size_t i = 0; i < map_->props.size(); ++i)
            if (map_->props[i].kind != PropKind::Hidden && (!map_->props[i].show || map_->props[i].show(g_)))
                items.push_back({map_->props[i].y * kTile, 0, 1, static_cast<int>(i)});
        for (size_t i = 0; i < npcs_.size(); ++i) items.push_back({npcs_[i].py(), 1, 2, static_cast<int>(i)});
        for (size_t i = 0; i < map_->legends.size(); ++i)
            if (legendHere(map_->legends[i])) items.push_back({map_->legends[i].y * kTile, 1, 4, static_cast<int>(i)});
        items.push_back({player_.py(), 2, 3, 0});
        const auto satoItems = sato_.items(g_);
        for (size_t i = 0; i < satoItems.size(); ++i) items.push_back({satoItems[i].baseY, 1, 5, static_cast<int>(i)});
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            return a.baseY != b.baseY ? a.baseY < b.baseY : a.order < b.order;
        });
        for (const auto& it : items) {
            switch (it.kind) {
                case 0: {
                    const auto& t = map_->toriis[static_cast<size_t>(it.index)];
                    drawTorii(s, t.x * kTile - camX, t.y * kTile - camY);
                    break;
                }
                case 1: {
                    const auto& p = map_->props[static_cast<size_t>(it.index)];
                    if (p.kind == PropKind::Sign) drawSign(s, p.x * kTile - camX, p.y * kTile - camY);
                    else if (p.kind == PropKind::Stall) drawStall(s, p.x * kTile - camX, p.y * kTile - camY);
                    else if (p.kind == PropKind::Hokora) drawHokora(s, p.x * kTile - camX, p.y * kTile - camY);
                    else if (p.kind == PropKind::Lantern) drawPoleLantern(s, p.x * kTile - camX, p.y * kTile - camY, frame_);
                    else if (p.kind == PropKind::Gate) drawShadeGate(s, p.x * kTile - camX, p.y * kTile - camY, frame_);
                    else if (p.kind == PropKind::Treasure) drawTreasure(s, p.x * kTile - camX, p.y * kTile - camY, g_.beat(kTreasureBit + p.treasure));
                    else drawMailbox(s, p.x * kTile - camX, p.y * kTile - camY);
                    break;
                }
                case 2: drawActor(s, npcs_[static_cast<size_t>(it.index)], camX, camY); break;
                case 5: sato_.drawItem(s, g_, satoItems[static_cast<size_t>(it.index)], camX, camY, frame_); break;
                case 4: {
                    const auto& L = map_->legends[static_cast<size_t>(it.index)];
                    const int bob = static_cast<int>(std::lround(2 * std::sin(frame_ * 0.06)));
                    const int lx = L.x * kTile - camX - 8, ly = L.y * kTile - camY - 16 + bob;
                    // ひかりの わ
                    for (int k = 0; k < 8; ++k) {
                        const double a = frame_ * 0.04 + k * 0.785;
                        s.fillRect(lx + 16 + static_cast<int>(18 * std::cos(a)), ly + 18 + static_cast<int>(8 * std::sin(a)), 2, 2,
                                   hex(0xFFF0A0));
                    }
                    drawChibi(s, L.species, lx, ly, 1);
                    break;
                }
                case 3:
                    if (mode_ == Mode::Flying || landT_ > 0) {
                        drawFlying(s, camX, camY);
                        break;
                    }
                    drawActor(s, player_, camX, camY);
                    // くさむらに いると 足もとが かくれる
                    if (!player_.moving() && tile(player_.x, player_.y) == '"') {
                        drawTallGrassFront(s, player_.x * kTile - camX, player_.y * kTile - camY);
                    }
                    break;
            }
        }

        if (hasSky(g_.map)) {
            const Tod tod = sato_.on() ? sato_.tod(g_) : g_.tod;
            std::vector<Light> lights;
            if (tod == Tod::Night || tod == Tod::Evening) {
                sato_.lights(g_, lights, camX, camY);
                for (const auto& b : houses_) {
                    if (sato_.on() && g_.sato.main <= kSatoWaitHut) break;  // まだ だれも すんで いない
                    const int by = (b.y + b.h) * kTile - camY;
                    lights.push_back({(b.x + b.doorCol) * kTile + 8 - camX, by - 8, 38, 8});
                    for (int k = 0; k < b.w; ++k)  // まどの あかり
                        if (k != b.doorCol && k % 2 != b.doorCol % 2) lights.push_back({(b.x + k) * kTile + 8 - camX, by - 11, 16, 9});
                }
                for (const auto& p : map_->props)
                    if ((p.kind == PropKind::Stall || p.kind == PropKind::Hokora || p.kind == PropKind::Lantern) && (!p.show || p.show(g_)))
                        lights.push_back({p.x * kTile + 8 - camX, p.y * kTile + 4 - camY, 34, 8});
                for (const auto& L : map_->legends)
                    if (legendHere(L)) lights.push_back({L.x * kTile + 8 - camX, L.y * kTile - camY, 36, 8});
                lights.push_back({player_.px() + 8 - camX, player_.py() + 6 - camY, 40, 4});  // ちょうちん
            }
            drawTod(s, tod, lights, 0, 0, kScreenW, kScreenH);
            if (g_.tod == Tod::Night && g_.map != MapId::Shirayuki && g_.map != MapId::Yukimi && g_.map != MapId::FireMt && g_.map != MapId::Olyun && !sato_.storming())
                drawFireflies(s, camX, camY, frame_);
        }

        sato_.drawOver(s, g_, camX, camY, frame_);
        drawTrialOver(s, trial_, camX, camY, player_.px(), player_.py(), frame_);

        // 「！」
        if ((mode_ == Mode::Exclaim || (mode_ == Mode::Spotted && spotT_ < 36)) && exclaimNpc_ >= 0) {
            const Actor& a = npcs_[static_cast<size_t>(exclaimNpc_)];
            const int x = a.px() - camX + 4;
            const int y = a.py() - camY - 22;
            s.roundRect(x, y, 9, 13, kWhite, hex(0x303040));
            s.fillRect(x + 3, y + 2, 3, 6, ui::kAccent);
            s.fillRect(x + 3, y + 9, 3, 2, ui::kAccent);
        }

        drawBanner(s);
        if (mode_ == Mode::Menu || mode_ == Mode::Card) drawMenu(s);
        if (mode_ == Mode::Card) drawCard(s);
        if (mode_ == Mode::Bag) { drawMenu(s); drawBag(s); }
        if (mode_ == Mode::Party) drawParty(s);
        if (mode_ == Mode::Detail) drawDetail(s);
        if (mode_ == Mode::Fly) drawFly(s);
        if (mode_ == Mode::Option) drawOption(s);
        if (inSky()) drawSky(s);
        drawAutoMark(s);
        if (mode_ == Mode::Zukan) drawZukan(s);
        if (mode_ == Mode::Box) drawBox(s);
        if (mode_ == Mode::Shop) drawShop(s);
        if (mode_ == Mode::Choose || (mode_ == Mode::Talk && after_ == After::ConfirmStarter)) drawChoose(s);
        if (mode_ == Mode::Encounter && encT_ >= 16 && hasCutIn(pendingBattle_.kind)) {
            drawCutIn(s);
        } else if (mode_ == Mode::Encounter) {
            // くさむらから とびだしてくる: しろく ちかちか → くろい しま
            if (encT_ < 24) {
                if ((encT_ / 4) % 2 == 0) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, 12);
            } else {
                const int w = (encT_ - 24) * kScreenW / 16;
                for (int y = 0; y < kScreenH; y += 16) {
                    if ((y / 16) % 2) s.fillRect(kScreenW - w, y, w, 16, hex(0x101018));
                    else s.fillRect(0, y, w, 16, hex(0x101018));
                }
            }
        }
        if (mode_ == Mode::Drum) drum_.draw(s, frame_);
        if (mode_ == Mode::SatoMenuOpen) satoMenu_.draw(s, g_, frame_);
        if (mode_ == Mode::SatoName) name_.draw(s, frame_);
        msg_.draw(s, frame_);

        if (fade_ > 0) s.blendRect(0, 0, kScreenW, kScreenH, hex(0x000000), fade_);
    }

private:
    // ------------------------------------------------------------ マップ
    void loadMap(MapId id, int x, int y, Dir dir) {
        g_.map = id;
        if (id != MapId::Tower) g_.towerFloor = 0;  // とうを でたら 1かいから
        map_ = &mapDef(id);
        g_.visited.set(static_cast<size_t>(id));
        trial_.enter(g_, id);
        sato_.setHour(now_.tm_hour);
        sato_.enter(g_, id, rand());
        houses_ = sato_.on() ? sato_.buildings(g_) : map_->buildings;
        player_ = Actor{};
        player_.x = x;
        player_.y = y;
        player_.dir = dir;
        player_.look = Look::Hero;
        npcs_.clear();
        for (const auto& n : map_->npcs) {
            if (n.show && !n.show(g_)) continue;
            Actor a;
            a.x = a.homeX = n.x;
            a.y = a.homeY = n.y;
            a.dir = n.dir;
            a.look = n.look;
            a.def = &n;
            a.timer = 60 + static_cast<int>(rand() % 120);
            npcs_.push_back(a);
        }
    }

    uint32_t rand() {
        rng_ ^= rng_ << 13;
        rng_ ^= rng_ >> 17;
        rng_ ^= rng_ << 5;
        return rng_;
    }

    const BuildingDef* buildingAt(int x, int y) const {
        for (const auto& b : houses_)
            if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return &b;
        return nullptr;
    }
    static bool isDoor(const BuildingDef& b, int x, int y) { return y == b.y + b.h - 1 && x == b.x + b.doorCol; }

    // 'O' (がけくずれの いわ) は どかしたあとは くさはら
    char tile(int x, int y) const {
        const char t = map_->at(x, y);
        if (sato_.on()) return satoTile(g_, x, y);
        if (g_.map == MapId::Town && t == ':' && y == 19 && x < 4 && !satoOpen(g_)) return x < 2 ? 'T' : '.';  // にしの もりの みち
        return (t == 'O' && rocksCleared(g_)) ? '.' : t;
    }

    bool blocked(int x, int y, const Actor* self) const {
        if (tileSolid(tile(x, y)) || trial_.solid(tile(x, y), x, y) || sato_.solid(g_, x, y, self == &player_)) return true;
        if (const BuildingDef* b = buildingAt(x, y)) {
            if (!isDoor(*b, x, y)) return true;
            if (b->to == MapId::Count) return true;  // かぎの かかった いえ
            if (self != &player_) return true;  // NPC は 家に はいらない
        }
        for (const auto& t : map_->toriis)
            if (y == t.y + 2 && (x == t.x || x == t.x + 2)) return true;
        for (const auto& L : map_->legends)
            if (L.x == x && L.y == y && legendHere(L)) return true;
        for (const auto& p : map_->props)
            if (p.x == x && p.y == y && (!p.show || p.show(g_))) return true;
        auto occupies = [&](const Actor& a) {
            if (a.x == x && a.y == y) return true;
            if (a.moving()) {  // うごいている途中は もとのマスも ふさぐ
                const int fx = a.x - dirDx(a.dir) * (a.span / kTile);
                const int fy = a.y - dirDy(a.dir) * (a.span / kTile);
                if (fx == x && fy == y) return true;
            }
            return false;
        };
        for (const auto& n : npcs_)
            if (&n != self && occupies(n)) return true;
        if (self != &player_ && occupies(player_)) return true;
        return false;
    }

    // ------------------------------------------------------------ あるく
    void updateWalk(Console& c) {
        Input& in = c.input();
        Actor& p = player_;
        if (sato_.on() && !p.moving())
            if (const SatoOut o = sato_.poll(g_); o.any()) return satoDo(c, o);

        if (trial_.kind != TrialKind::None && trialTick(trial_, p.x, p.y, !p.moving())) {
            flameOut(c, "ぽたっ！ じゅうう…\nしずくで ひが きえてしまった！");
            return;
        }
        if (trial_.busy > 0) {  // てつが ながれる・ゆきだるまが すべる
            if (--trial_.busy > 0) return;
            const Lines l = trialBusyEnd(trial_);
            if (l.empty()) return;
            c.audio().play(trial_.goal || trial_.bridge ? sfx::save() : sfx::bump());
            openTalk(l);
            return;
        }
        if (trial_.kind == TrialKind::Night && trialNight(trial_, p.x, p.y)) {
            c.audio().play(sfx::bump());
            p.x = trial_.safeX;
            p.y = trial_.safeY;
            p.remain = 0;
            p.sliding = p.jumping = false;
            p.dir = Dir::Up;
            trial_.dark = 0;
            chain_ = false;
            openTalk({"やみに のまれて しまった…\nきがつくと やすんだ ゆかに いた。"});
            return;
        }
        if (p.moving()) {
            advance(p);
            if (!p.moving()) onArrive(c);
            return;
        }

        if (in.pressed(kStart) && sato_.storming()) {
            c.audio().play(uri::sfx::buzz());  // あらしの あいだは それどころでは ない
        } else if (in.pressed(kStart)) {
            c.audio().play(sfx::menuOpen());
            mode_ = Mode::Menu;
            return;
        }
        if (in.pressed(kA)) {
            if (interact(c)) return;
        }

        Dir want;
        bool any = true;
        if (in.held(kUp)) want = Dir::Up;
        else if (in.held(kDown)) want = Dir::Down;
        else if (in.held(kLeft)) want = Dir::Left;
        else if (in.held(kRight)) want = Dir::Right;
        else any = false;

        if (!any) {
            chain_ = false;
            turnT_ = 0;
            return;
        }
        // ちょんと押すと その場で向きをかえる
        if (want != p.dir && !chain_) {
            p.dir = want;
            turnT_ = 6;
            return;
        }
        if (turnT_ > 0) {
            --turnT_;
            return;
        }
        p.dir = want;

        // でぐちマットで 下 → そとへ
        if (want == Dir::Down) {
            for (const auto& e : map_->exits)
                if (e.x == p.x && e.y == p.y) {
                    startWarp(c, e.to, e.toX, e.toY, Dir::Down);
                    return;
                }
        }
        tryMove(c, p, in.held(kB) != (g_.opt.run == 1) ? 2 : 1);
    }

    void tryMove(Console& c, Actor& a, int speed) {
        const int nx = a.x + dirDx(a.dir);
        const int ny = a.y + dirDy(a.dir);
        // だんさ: 下むきにだけ 飛びおりられる
        if (a.dir == Dir::Down && tile(nx, ny) == '_') {
            if (!blocked(nx, ny + 1, &a)) {
                a.x = nx;
                a.y = ny + 1;
                a.span = a.remain = 2 * kTile;
                a.speed = 2;
                a.jumping = true;
                c.audio().play(sfx::jump());
                chain_ = true;
                return;
            }
        }
        if (int gx = a.x, gy = a.y, n = 0; &a == &player_ && trialGlide(trial_, gx, gy, dirDx(a.dir), dirDy(a.dir), n)) {
            a.x = gx;
            a.y = gy;
            a.span = a.remain = n * kTile;
            a.jumping = trial_.kind == TrialKind::Wind;
            a.sliding = !a.jumping;
            a.speed = 3;
            bumpT_ = 0;
            chain_ = !a.jumping;
            if (a.jumping || n > 1) c.audio().play(sfx::jump());
            return;
        }
        if (blocked(nx, ny, &a)) {
            // ぶつかった: その場で足ぶみ
            if (bumpT_ <= 0) {
                c.audio().play(sfx::bump());
                bumpT_ = 20;
                if (sato_.on() && ++satoBump_ >= 2) { sato_.push(); satoBump_ = 0; }  // さとの ひとは みちを ゆずって くれる
            }
            --bumpT_;
            chain_ = true;
            return;
        }
        bumpT_ = 0;
        a.x = nx;
        a.y = ny;
        a.span = a.remain = kTile;
        a.speed = speed;
        a.jumping = false;
        a.parity = !a.parity;
        chain_ = true;
    }

    // あるくと すこしずつ なかよく なる
    void walkBond() {
        for (auto& m : g_.party)
            if (m.mood > 0) --m.mood;
        if (++steps_ % 32 != 0) return;
        bool lead = true;  // せんとうの げんきな こは すこし おおめ
        for (auto& m : g_.party) {
            if (m.fainted()) continue;
            gainBond(m, lead ? 2 : 1);
            lead = false;
        }
    }

    static void advance(Actor& a) {
        a.remain -= a.speed;
        if (a.remain <= 0) {
            a.remain = 0;
            a.jumping = a.sliding = false;
            a.span = kTile;
        }
    }

    void onArrive(Console& c) {
        Actor& p = player_;
        walkBond();
        if (trial_.kind != TrialKind::None) {
            if (trialStep(trial_, p.x, p.y)) return flameOut(c, "ひだねが もえつきて しまった…");
            if (p.y >= trialHallY(g_.map) - 1) trial_.fair = true;
            if (p.y < kTrialGateY) trial_.fair = false;
            if (p.y == kTrialGateY && trial_.fair && !trialDone(g_, g_.map)) return trialClear(c);
        }
        if (const BuildingDef* b = buildingAt(p.x, p.y)) {
            if (isDoor(*b, p.x, p.y)) {
                startWarp(c, b->to, b->toX, b->toY, Dir::Up);
                return;
            }
        }
        for (const auto& w : map_->warps) {
            if (w.x == p.x && w.y == p.y) {
                if (sato_.storming()) return openTalk({"いまは さとを はなれられない！"});
                startWarp(c, w.to, w.toX, w.toY, w.face, false);
                return;
            }
        }
        for (const auto& t : map_->triggers) {
            if (p.x >= t.x && p.x < t.x + t.w && p.y >= t.y && p.y < t.y + t.h) {
                if (t.id == kTriggerNorthGate && !northGateOpen(g_)) {
                    // みはりばんが 「！」
                    exclaimNpc_ = -1;
                    for (size_t i = 0; i < npcs_.size(); ++i)
                        if (npcs_[i].look == Look::Guard) exclaimNpc_ = static_cast<int>(i);
                    if (exclaimNpc_ >= 0) {
                        Actor& gd = npcs_[static_cast<size_t>(exclaimNpc_)];
                        gd.dir = (p.x < gd.x) ? Dir::Left : (p.x > gd.x ? Dir::Right : Dir::Up);
                    }
                    c.audio().play(sfx::exclaim());
                    exclaimT_ = 36;
                    mode_ = Mode::Exclaim;
                    chain_ = false;
                    return;
                }
            }
        }
        if (checkTrainers(c)) return;
        checkEncounter(c);
    }

    // ------------------------------------------------------------ みちの ひと
    // しせんに はいったら 「！」→ ちかづいてきて うでくらべ
    bool checkTrainers(Console& c) {
        if (!g_.partyAlive()) return false;
        for (size_t i = 0; i < npcs_.size(); ++i) {
            const Actor& n = npcs_[i];
            if (!n.def || n.def->trainer < 0 || g_.beat(n.def->trainer) || n.moving()) continue;
            int x = n.x, y = n.y;
            for (int k = 1; k <= trainerDef(n.def->trainer).sight; ++k) {
                x += dirDx(n.dir);
                y += dirDy(n.dir);
                if (x == player_.x && y == player_.y) {
                    exclaimNpc_ = static_cast<int>(i);
                    spotT_ = 0;
                    mode_ = Mode::Spotted;
                    chain_ = false;
                    c.audio().play(sfx::exclaim());
                    return true;
                }
                if (blocked(x, y, &n)) break;
            }
        }
        return false;
    }

    void updateSpotted(Console&) {
        ++spotT_;
        if (spotT_ < 40) return;
        Actor& n = npcs_[static_cast<size_t>(exclaimNpc_)];
        if (n.moving()) {
            advance(n);
            return;
        }
        if (std::abs(n.x - player_.x) + std::abs(n.y - player_.y) > 1) {
            const int nx = n.x + dirDx(n.dir), ny = n.y + dirDy(n.dir);
            if (!blocked(nx, ny, &n)) {
                n.x = nx;
                n.y = ny;
                n.span = n.remain = kTile;
                n.speed = 1;
                n.parity = !n.parity;
                return;
            }
        }
        player_.dir = opposite(n.dir);
        beginTrainerTalk(n);
    }

    void beginTrainerTalk(const Actor& n) {
        const int id = n.def->trainer;
        if (g_.beat(id)) {
            if (const CharmId ch = takeLeaderCharm(g_, id); ch != CharmId::None) {
                openTalk({"「これを もっていきなさい。\nきっと やくに たつだろう。」", charmGotLine(ch),
                          "なかまの『ようす』から\nちびがみに もたせられるよ。"});
                gotSound_ = true;
                return;
            }
            if (canRematch(g_, id) && g_.partyAlive()) {
                Lines l = {trainerDef(id).after.front(), "もういちど ほんきの しょうぶを\nもうしこみますか？"};
                openTalk(l, true);
                after_ = After::StartRematch;
                pendingTrainer_ = id;
                pendingTrainerLook_ = n.look;
                return;
            }
            openTalk(trainerDef(id).after);
            return;
        }
        openTalk(trainerDef(id).before);
        after_ = After::StartTrainer;
        pendingTrainer_ = id;
        pendingTrainerLook_ = n.look;
    }

    void checkEncounter(Console& c) {
        const char here = tile(player_.x, player_.y);
        if (map_->encounters.empty() || (here != '"' && here != 'Q' && here != 'g' && here != 'J' && here != 'E') || !g_.partyAlive()) return;
        if (rand() % 100 >= 12) return;
        const auto table = encountersAt(g_.map, g_.tod);
        int total = 0;
        for (const auto& e : table) total += e.weight;
        int r = static_cast<int>(rand() % static_cast<uint32_t>(total));
        for (const auto& e : table) {
            if ((r -= e.weight) >= 0) continue;
            const int lv = e.minLevel + static_cast<int>(rand() % static_cast<uint32_t>(e.maxLevel - e.minLevel + 1));
            BattleSetup b;
            b.enemies = {makeChibi(e.species, lv)};
            const bool kagami = !g_.party.empty() && g_.party[0].charm == CharmId::Kagami;
            b.enemies[0].kira = rand() % static_cast<uint32_t>(kagami ? kKiraRate / 2 : kKiraRate) == 0;
            b.enemies[0].nature = static_cast<int>(rand() % kNatureCount);
            startBattle(c, b);
            return;
        }
    }

    void startBattle(Console& c, const BattleSetup& b) {
        pendingBattle_ = b;
        BattleSetup& p = pendingBattle_;
        p.map = g_.map;
        p.tod = hasSky(g_.map) ? g_.tod : Tod::Day;
        const bool magatsu = p.trainerName.rfind("まがつしゅう", 0) == 0;
        if (!p.trainer) p.kind = p.legendBit >= 0 ? BattleKind::Legend : BattleKind::Wild;
        else if (p.trainerId == kTrainerYasomaga) p.kind = BattleKind::Last;
        else if (magatsu) p.kind = p.boss ? BattleKind::Boss : BattleKind::Magatsu;
        else if (p.trainerName == "ミナモ") p.kind = BattleKind::Rival;
        else p.kind = p.boss ? BattleKind::Boss : BattleKind::Trainer;
        if (!p.enemies.empty()) p.color = typeColor(p.enemies.back().def().type);
        if (magatsu || p.kind == BattleKind::Last) p.color = hex(0x603080);
        if (p.kind == BattleKind::Rival) p.color = hex(0x3890D8);
        c.audio().playMusic(&battleSong(p.kind));
        encT_ = 0;
        mode_ = Mode::Encounter;
        chain_ = false;
        c.audio().play(sfx::exclaim());
    }

    bool interact(Console& c) {
        const Actor& p = player_;
        const int fx = p.x + dirDx(p.dir);
        const int fy = p.y + dirDy(p.dir);
        for (auto& n : npcs_) {
            if (n.x == fx && n.y == fy && !n.moving()) {
                n.dir = opposite(p.dir);
                c.audio().play(sfx::talk());
                if (n.def->trainer >= 0) {
                    if (!g_.partyAlive() && !g_.beat(n.def->trainer)) openTalk({"ちびがみが げんきに なったら\nまた おいで！"});
                    else if (Talk w = g_.beat(n.def->trainer) ? musubiLeaderTalk(g_, n.def->trainer) : Talk{}; !w.lines.empty()) openTalkWithAction(w);
                    else beginTrainerTalk(n);
                } else {
                    openTalkWithAction(n.def->talk(g_));
                }
                return true;
            }
        }
        for (size_t i = 0; i < map_->legends.size(); ++i) {
            const auto& L = map_->legends[i];
            if (L.x == fx && L.y == fy && legendHere(L)) {
                if (!g_.partyAlive()) { openTalk({"…いまは ちかづかない ほうが\nよさそうだ。"}); return true; }
                c.audio().play(cry(L.species));
                Talk t = L.talk(g_);
                openTalk(t.lines);
                pendingLegend_ = static_cast<int>(i);
                after_ = After::StartLegend;
                return true;
            }
        }
        for (const auto& pr : map_->props) {
            if (pr.x == fx && pr.y == fy && (!pr.show || pr.show(g_))) {
                // かんばんは 下から (正面から) しか よめない
                if (pr.kind == PropKind::Sign && p.dir != Dir::Up) continue;
                c.audio().play(sfx::talk());
                openTalkWithAction(pr.read(g_));
                return true;
            }
        }
        if (sato_.on()) {
            const SatoOut o = sato_.use(g_, fx, fy, p.dir);
            if (!o.any() && o.arg >= 0) return false;
            satoDo(c, o);
            return true;
        }
        return useTrial(c, fx, fy);
    }

    // ------------------------------------------------------------ さとづくり (sato.h)
    void satoRefresh() {
        houses_ = sato_.buildings(g_);
        sato_.enter(g_, g_.map, rand());
    }
    // さとに ついた。ひが かわって いたら (まつ だんかいなら でかけて もどるだけで) ときが すすむ
    void satoArrive(bool walked) {
        if (!sato_.on()) return;
        SatoState& s = g_.sato;
        const int today = satoDate(now_), gone = s.date > 0 ? today - s.date : 0;
        s.date = today;
        if (gone > 0) s.gift = 0;
        if (s.main < kSatoWaitShige) return;
        const bool lately = g_.playFrames - s.frames < 60 * 180;
        if (gone > 0 || (walked && (satoWaiting(s.main) || !lately))) {
            satoLines_ = satoTick(g_, std::max(1, gone));
            if (gone >= 2 && s.main != kSatoMissing && s.main != kSatoFumi && s.main != kSatoWarm)
                satoLines_.insert(satoLines_.begin(), satoSay(g_, {"コヨミ「おかえり！ " + std::to_string(std::min(gone, 999)) + "にちぶり だね。ちゃんと あかりの ばん してたよ。」"}).front());
            satoRefresh();
        }
    }
    void satoHello() {
        if (g_.map == MapId::Town && satoOpen(g_) && !g_.sato.has(kMemoIntro) && g_.has(kFlagGotStarter)) {
            g_.sato.memo |= kMemoIntro;
            openTalk({"…？ にしの もりの ほうから\nだれかの こえが した きが する。", "きのうまで やぶ だった ところに\nほそい みちが のびて いる…"});
            return;
        }
        if (!sato_.on()) return;
        if (g_.sato.main == kSatoNew && player_.x > 20) {
            openTalk(satoSay(g_, {"もりの おくに さとが あった。", "いえは くずれ、みちは くさに うもれて いる。だれも すんで いない… はず なのに。", "ほこらの まえに ちいさな ひとかげが みえる。"}));
            return;
        }
        if (!satoLines_.empty()) {
            openTalk(satoLines_);
            satoLines_.clear();
        }
    }
    void satoDo(Console& c, const SatoOut& o) {
        switch (o.sound) {
            case SatoOut::Talk: c.audio().play(sfx::talk()); break;
            case SatoOut::Get: c.audio().play(sfx::save()); break;
            case SatoOut::Bump: c.audio().play(sfx::bump()); break;
            case SatoOut::Cry: c.audio().play(cry(o.cry)); break;
        }
        satoOut_ = o;
        chain_ = false;
        if (o.lines.empty()) return satoAct(c);
        openTalk(o.lines, o.ask);
        if (o.ask) msg_.labels(o.yes, o.no);
        after_ = After::Sato;
    }
    void satoClosed(Console& c) {
        const SatoOut o = satoOut_;
        if (o.code > 0) {
            if (const SatoOut n = sato_.answer(g_, o.code, o.ask ? msg_.answerYes() : true); n.any()) return satoDo(c, n);
        }
        satoAct(c);
    }
    void satoAct(Console& c) {
        const SatoOut o = satoOut_;
        satoOut_ = {};
        switch (o.act) {
            case SatoOut::None: break;
            case SatoOut::Menu:
                c.audio().play(sfx::menuOpen());
                satoMenu_.open(o.arg >= 100 ? static_cast<int>(SatoMenu::Build) : o.arg, o.arg >= 100 ? o.arg - 100 : -1);
                mode_ = Mode::SatoMenuOpen;
                break;
            case SatoOut::Name:
                name_.resetAsk("この さとの なまえは？");
                mode_ = Mode::SatoName;
                break;
            case SatoOut::Night:
                satoNightT_ = 0;
                satoStormNight_ = o.arg == 1;
                mode_ = Mode::SatoNight;
                break;
            case SatoOut::Fight: startBattle(c, sato_.fight(g_)); break;
            case SatoOut::Fest:
                loadMap(MapId::Sato, 16, 18, Dir::Up);
                sato_.startFest(g_);
                mode_ = Mode::SatoFest;
                break;
        }
    }
    void satoNamed(Console& c) {
        g_.sato.name = name_.name();
        g_.sato.main = kSatoWaitShige;
        satoNote(g_, 4, g_.sato.name);
        c.audio().play(sfx::save());
        openTalk(satoSay(g_, {"コヨミ「{S}… {S}の さと！」", "コヨミ「すてき。なまえが あると、よんで もらえるね。」", "コヨミ「きょうは もう おそいから、ひのそばで やすんで いって。さとの つぎの ひまで いっしょに いよう。」"}));
    }
    void updateSatoNight(Console& c) {
        ++satoNightT_;
        if (satoNightT_ <= 16) fade_ = satoNightT_;
        if (satoNightT_ == 24) c.audio().play(sfx::save());
        if (satoNightT_ == 70) {
            g_.healParty();
            satoLines_ = satoTick(g_, 1);
            std::vector<std::string> head = {"さとの " + std::to_string(g_.sato.day) + "にちめ。"};
            if (satoStormNight_) head = {"…あらしは さった。", "うそみたいに あおい そら。みんな ぶじだ。", "でも、ほこらの ほうが… くらい。"};
            Lines l = satoSay(g_, head);
            l.insert(l.end(), satoLines_.begin(), satoLines_.end());
            satoLines_ = l;
            loadMap(MapId::Sato, satoStormNight_ ? 21 : 15, 6, Dir::Down);
            autoSave(c);
        }
        if (satoNightT_ > 70) fade_ = std::max(0, 16 - (satoNightT_ - 70));
        if (satoNightT_ >= 86) {
            fade_ = 0;
            mode_ = Mode::Walk;
            satoHello();
        }
    }

    // ------------------------------------------------------------ やしろの しれん (trial.h)
    void flameOut(Console& c, const char* why) {
        c.audio().play(sfx::bump());
        openTalk({why, trial_.lit.empty() ? "いりぐちの ひだねを\nもらいなおそう。" : "ひの ついた とうろうから\nまた ひを もらおう。"});
    }
    void trialClear(Console& c) {
        const Lines l = trialReward(g_, g_.map);
        trial_.open = trial_.done = true;
        c.audio().play(sfx::save());
        openTalk(l);
    }
    bool useTrial(Console& c, int x, int y) {
        if (trial_.kind == TrialKind::None || (!isTrialTile(map_->at(x, y)) && !trial_.solid(map_->at(x, y), x, y))) return false;
        const TrialUse u = trialUse(g_, trial_, x, y, player_.x, player_.y);
        if (u.lines.empty() && u.drum < 0 && !u.acted) return false;
        c.audio().play(u.sound == TrialUse::Lever ? sfx::door() : u.sound == TrialUse::None ? sfx::talk() : sfx::save());
        if (u.drum >= 0) {
            drumStage_ = u.drum;
            if (u.lines.empty()) startDrum(c, false);
        }
        if (!u.lines.empty()) openTalk(u.lines, u.ask);
        if (u.ask) after_ = After::TrialHelp;
        else if (u.drum >= 0 && !u.lines.empty()) after_ = After::StartDrum;
        else after_ = After::None;
        return true;
    }
    void startDrum(Console& c, bool wide) {
        c.audio().stopMusic();
        drum_.start(drumStage_, wide);
        mode_ = Mode::Drum;
    }
    void updateDrum(Console& c) {
        const auto r = drum_.update(c);
        if (r == DrumGame::Result::None) return;
        mode_ = Mode::Walk;
        if (r == DrumGame::Result::Quit) return;
        const bool first = trial_.drums == drumStage_;
        trial_.drums = std::max(trial_.drums, drumStage_ + 1);
        c.audio().play(sfx::save());
        if (first) openTalk({"いなずまが たいこに やどった！", drumStage_ < 2 ? "ごごご… おくの とびらが ひらいた！" : "ごごご… ぬしの まへの\nとびらが ひらいた！"});
        else openTalk({"どどん！ いい おとが ひびいた！"});
    }

    // ------------------------------------------------------------ NPC
    void updateNpcs() {
        for (auto& n : npcs_) {
            if (n.moving()) {
                advance(n);
                continue;
            }
            if (!n.def || !n.def->wander || mode_ != Mode::Walk) continue;
            if (--n.timer > 0) continue;
            n.timer = 50 + static_cast<int>(rand() % 140);
            n.dir = static_cast<Dir>(rand() % 4);
            if (rand() % 3 == 0) continue;  // むきを かえるだけ
            const int nx = n.x + dirDx(n.dir);
            const int ny = n.y + dirDy(n.dir);
            if (std::abs(nx - n.homeX) > 2 || std::abs(ny - n.homeY) > 2) continue;
            if (blocked(nx, ny, &n)) continue;
            n.x = nx;
            n.y = ny;
            n.span = n.remain = kTile;
            n.speed = 1;
            n.parity = !n.parity;
        }
    }

    // ------------------------------------------------------------ 会話
    void openTalk(const Lines& lines, bool ask = false) {
        askedLast_ = ask;
        msg_.open(lines, g_.name, ask);
        mode_ = Mode::Talk;
    }
    void openTalkWithAction(const Talk& t) {
        openTalk(t.lines, t.ask);
        if (t.action == Action::Got) {
            gotSound_ = true;
            after_ = After::None;
            return;
        }
        pendingAction_ = t.action;
        after_ = t.action == Action::None ? After::None : After::DoAction;
    }

    void updateTalk(Console& c) {
        msg_.update(c);
        if (!msg_.justClosed()) return;
        const After a = after_;
        after_ = After::None;
        mode_ = Mode::Walk;
        chain_ = false;
        switch (a) {
            case After::None: break;
            case After::PushBack:
                // 1 歩 もどされる
                player_.dir = Dir::Down;
                tryMove(c, player_, 1);
                chain_ = false;
                break;
            case After::AskReport:
                if (msg_.answerYes()) {
                    saveGame(c, g_);
                    c.audio().play(sfx::save());
                    openTalk({"{N}は きょうの できごとを\nたびにっきに つけた！"});
                } else {
                    mode_ = Mode::Menu;
                }
                break;
            case After::AskQuit:
                if (msg_.answerYes()) {
                    after_ = After::Quit;
                    c.goToMenu(0);
                } else {
                    mode_ = Mode::Menu;
                }
                break;
            case After::Quit: break;
            case After::DoAction:
                if (msg_.answerYes() || !askedLast_) doAction(c, pendingAction_);
                else if (pendingAction_ == Action::Tower && g_.towerFloor > 0) {
                    openTalk({"おつかれさまでした！\nきろくは " + std::to_string(g_.towerFloor) + "かい です。"});
                    g_.towerFloor = 0;
                }
                break;
            case After::ConfirmStarter:
                if (msg_.answerYes()) {
                    const SpeciesId sp = kStarters[static_cast<size_t>(chooseSel_)];
                    g_.party = {makeChibi(sp, 5)};
                    g_.party[0].nature = static_cast<int>(rand() % kNatureCount);
                    g_.party[0].bond = 40;
                    g_.own(sp);
                    c.audio().play(cry(sp));
                    Lines l = {"{N}は " + std::string(speciesDef(sp).name) + "と\nであった！"};
                    for (const auto& x : starterChosenLines(sp)) l.push_back(x);
                    openTalk(l);
                    after_ = After::StartRival;
                } else {
                    mode_ = Mode::Choose;
                }
                break;
            case After::StartRival: {
                BattleSetup b;
                b.trainer = true;
                b.rival = true;
                b.trainerName = "ミナモ";
                b.trainerLook = Look::Girl;
                b.enemies = {makeChibi(rivalStarterFor(g_.party[0].species), 5)};
                startBattle(c, b);
                break;
            }
            case After::AfterRival: break;
            case After::StartLegend: {
                const auto& L = map_->legends[static_cast<size_t>(pendingLegend_)];
                BattleSetup b;
                b.enemies = {makeChibi(L.species, L.level)};
                b.enemies[0].nature = static_cast<int>(rand() % kNatureCount);
                b.legendBit = L.bit;
                startBattle(c, b);
                break;
            }
            case After::TrialHelp:
                if (msg_.answerYes()) {
                    trialAnswer(g_, trial_);
                    c.audio().play(cry(trial_.helper));
                }
                break;
            case After::StartDrum: startDrum(c, true); break;
            case After::Sato: satoClosed(c); break;
            case After::StartRematch:
                if (msg_.answerYes()) startRematch(c);
                break;
            case After::StartTrainer: {
                const TrainerDef& t = trainerDef(pendingTrainer_);
                BattleSetup b;
                b.trainer = true;
                b.trainerName = t.name;
                b.trainerLook = pendingTrainerLook_;
                for (const auto& m : t.team) b.enemies.push_back(makeChibi(m.species, m.level));
                b.trainerId = pendingTrainer_;
                b.loseLine = t.lose;
                b.reward = t.reward;
                b.prizeLine = t.prize;
                b.boss = !t.prize.empty() || pendingTrainer_ == kTrainerYasomaga;
                startBattle(c, b);
                break;
            }
        }
    }

    // クリアの あと: さいごまで しんかした つよい てもちで もういちど
    void startRematch(Console& c) {
        const TrainerDef& t = trainerDef(pendingTrainer_);
        BattleSetup b;
        b.trainer = true;
        b.trainerName = t.name;
        b.trainerLook = pendingTrainerLook_;
        for (const auto& m : rematchTeam(pendingTrainer_)) b.enemies.push_back(makeChibi(m.species, m.level));
        b.trainerId = pendingTrainer_;
        b.loseLine = t.lose;
        b.reward = 5000;
        b.boss = true;
        startBattle(c, b);
    }

    void doAction(Console& c, Action a) {
        switch (a) {
            case Action::None:
            case Action::Got: break;
            case Action::Tower: startBattle(c, towerBattle(g_.towerFloor + 1, rand())); break;
            case Action::BuyCharm: {
                const CharmId ch = charmOfDay(g_.wday);
                if (g_.money < charmDef(ch).price) {
                    openTalk({"おまもりや「おっと、おかねが\nたりない みたいだよ。」"});
                } else if (g_.charms[static_cast<int>(ch)] >= 9) {
                    openTalk({"おまもりや「そんなに いっぱい\nもってるなら もう いいでしょ！」"});
                } else {
                    g_.money -= charmDef(ch).price;
                    g_.addCharm(ch);
                    gotSound_ = true;
                    openTalk({"おまもりや「まいど あり！\nだいじに してあげてね。」"});
                }
                break;
            }
            case Action::RematchMinamo:
                if (!g_.partyAlive()) {
                    openTalk({"ちびがみが げんきに なったら\nまた おいで！"});
                    break;
                }
                pendingTrainer_ = kTrainerMinamo5;
                for (int i = 0; i < 3; ++i)
                    if (g_.beat(kTrainerMinamo5 + i)) pendingTrainer_ = kTrainerMinamo5 + i;
                pendingTrainerLook_ = Look::Girl;
                startRematch(c);
                break;
            case Action::Heal:
                g_.healParty();
                c.audio().play(sfx::save());
                openTalk({"{N}の ちびがみは\nすっかり げんきに なった！"});
                break;
            case Action::Supply: {
                g_.healParty();
                c.audio().play(sfx::save());
                Lines l = {"{N}の ちびがみは\nすっかり げんきに なった！"};
                if (g_.refillItems()) l.push_back("おばば「おだんごと やくそうも\nわけてあげようね。」");
                openTalk(l);
                break;
            }
            case Action::Box:
                mode_ = Mode::Box;
                boxSort_ = 0;
                boxCol_ = 0;
                boxSel_[0] = boxSel_[1] = 0;
                boxTop_ = 0;
                pop_.close();
                partyNoteT_ = 0;
                break;
            case Action::Shop:
                mode_ = Mode::Shop;
                shopSel_ = 0;
                shopQtyMode_ = false;
                shopNoteT_ = 0;
                break;
            case Action::Sleep:
                mode_ = Mode::Sleep;
                sleepT_ = 0;
                break;
            case Action::ChooseStarter:
                mode_ = Mode::Choose;
                chooseSel_ = 0;
                break;
            case Action::Shade:
                c.audio().stopMusic();
                c.goTo(makeShade(g_), 3);
                break;
            case Action::OlyunBack: startWarp(c, MapId::Town, 16, 22, Dir::Down, false); break;
            case Action::Musubi: c.goTo(makeMusubi(g_, false), 3); break;
            case Action::ThreadPlay: c.goTo(makeMusubi(g_, true), 3); break;
            case Action::Matsuri:
                c.audio().stopMusic();
                c.goTo(makeMatsuri(g_), 3);
                break;
            case Action::Ending:
                c.audio().stopMusic();
                c.goTo(makeEnding(g_), 3);
                break;
        }
    }

    // ------------------------------------------------------------ ねむる
    void updateSleep(Console& c) {
        ++sleepT_;
        if (sleepT_ <= 16) fade_ = sleepT_;
        if (sleepT_ == 20) c.audio().play(sfx::save());
        if (sleepT_ == 90) {
            firstNight_ = !g_.has(kFlagDay2);
            g_.set(kFlagDay2);
        }
        if (sleepT_ > 90) fade_ = std::max(0, 16 - (sleepT_ - 90));
        if (sleepT_ >= 106) {
            fade_ = 0;
            openTalk({"{N}は ぐっすり ねむった。", firstNight_ ? "…あさに なった！" : "からだが かるく なった！"});
        }
    }

    // ------------------------------------------------------------ ぎしき: ちびがみを えらぶ
    static constexpr std::array<SpeciesId, 3> kStarters = {SpeciesId::Honoko, SpeciesId::Shizumaru,
                                                           SpeciesId::Mebuki};
    void updateChoose(Console& c) {
        Input& in = c.input();
        if (in.repeat(kLeft)) { chooseSel_ = (chooseSel_ + 2) % 3; c.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kRight)) { chooseSel_ = (chooseSel_ + 1) % 3; c.audio().play(uri::sfx::cursor()); }
        if (in.pressed(kA)) {
            const SpeciesId sp = kStarters[static_cast<size_t>(chooseSel_)];
            c.audio().play(cry(sp));
            openTalk({std::string(typeName(speciesDef(sp).type)) + "の ちびがみ " + std::string(speciesDef(sp).name) +
                      "。\nこの こに する？"},
                     true);
            after_ = After::ConfirmStarter;
        }
    }

    void drawChoose(Screen& s) const {
        const int x = 6, y = 20, w = kScreenW - 12, h = 182;
        ui::window(s, x, y, w, h);
        s.text(x + 14, y + 12, "どの ちびがみに する？", ui::kText, ui::kTextShadow);
        for (int i = 0; i < 3; ++i) {
            const int cx = x + 12 + i * 74;
            const int cy = y + 30;
            const bool sel = i == chooseSel_;
            s.roundRect(cx, cy, 68, 76, sel ? hex(0xFFF0C8) : hex(0xF0ECE0), sel ? ui::kAccent : hex(0xC8C0A8));
            const SpeciesId sp = kStarters[static_cast<size_t>(i)];
            const int bob = sel ? ((frame_ / 10) % 2) : 0;
            drawChibi(s, sp, cx + 2, cy + 4 - bob, 2);
        }
        const SpeciesDef& d = speciesDef(kStarters[static_cast<size_t>(chooseSel_)]);
        const int ty = y + 116;
        s.text(x + 14, ty, d.name, ui::kText, ui::kTextShadow);
        const int tw = Screen::textWidth(typeName(d.type)) + 12;
        s.roundRect(x + w - tw - 14, ty - 3, tw, 14, typeColor(d.type), mix(typeColor(d.type), 0, 6));
        s.text(x + w - tw - 8, ty, typeName(d.type), kWhite, kClear);
        s.text(x + 14, ty + 20, d.about, ui::kText, ui::kTextShadow, 16);
    }

    // ------------------------------------------------------------ メニュー
    void updateMenu(Console& c) {
        Input& in = c.input();
        if (in.repeat(kUp)) {
            menuSel_ = (menuSel_ + kMenuCount - 1) % kMenuCount;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.repeat(kDown)) {
            menuSel_ = (menuSel_ + 1) % kMenuCount;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB) || in.pressed(kStart)) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Walk;
            return;
        }
        if (!in.pressed(kA)) return;
        c.audio().play(uri::sfx::confirm());
        switch (menuSel_) {
            case 0:
                if (g_.party.empty()) openTalk({"まだ なかまの ちびがみが いない。"});
                else { mode_ = Mode::Party; partySel_ = 0; partyForItem_ = false; partyNoteT_ = 0; pop_.close(); swapFrom_ = -1; }
                break;
            case 1: mode_ = Mode::Bag; break;
            case 2: mode_ = Mode::Zukan; break;
            case 3: mode_ = Mode::Card; cardPage_ = 0; noteTop_ = 0; break;
            case 4:
                openFly();
                break;
            case 6: mode_ = Mode::Option; optSel_ = 0; break;
            case 5:
                openTalk({"きょうの できごとを\nたびにっきに つけますか？"}, true);
                after_ = After::AskReport;
                break;
            case 7:
                openTalk({"ゲームを おわって\nうりぼーいの メニューに もどる？",
                          "たびにっきに つけていない ぶんは\nきえてしまうよ。 いい？"},
                         true);
                after_ = After::AskQuit;
                break;
            case 8: mode_ = Mode::Walk; break;
        }
    }

    // ------------------------------------------------------------ ずかん
    // しぼりこんだ ずかんの ばんごう
    std::vector<int> zukanList() const {
        std::vector<int> v;
        for (int no = 1; no <= kZukanSize; ++no) {
            const SpeciesId sp = speciesAtZukan(no);
            const bool caught = sp != SpeciesId::None && g_.hasCaught(sp), seen = sp != SpeciesId::None && g_.hasSeen(sp);
            if (zukanFilter_ == 0 || (zukanFilter_ == 1 && seen && !caught) || (zukanFilter_ == 2 && caught)) v.push_back(no);
        }
        return v;
    }
    void updateZukan(Console& c) {
        Input& in = c.input();
        if (in.pressed(kSelect)) {
            const int no = zukanList()[static_cast<size_t>(zukanSel_)];
            do zukanFilter_ = (zukanFilter_ + 1) % 3;
            while (zukanList().empty());
            const auto v = zukanList();
            zukanSel_ = 0;
            for (size_t k = 0; k < v.size(); ++k)
                if (v[k] <= no) zukanSel_ = static_cast<int>(k);
            zukanTop_ = std::max(0, zukanSel_ - 4);
            c.audio().play(uri::sfx::confirm());
        }
        const auto list = zukanList();
        int sel = zukanSel_;
        if (in.repeat(kUp)) sel -= 1;
        if (in.repeat(kDown)) sel += 1;
        if (in.repeat(kLeft)) sel -= kZukanRows;
        if (in.repeat(kRight)) sel += kZukanRows;
        sel = std::clamp(sel, 0, static_cast<int>(list.size()) - 1);
        if (sel != zukanSel_) {
            zukanSel_ = sel;
            c.audio().play(uri::sfx::cursor());
        }
        if (zukanSel_ < zukanTop_) zukanTop_ = zukanSel_;
        if (zukanSel_ >= zukanTop_ + kZukanRows) zukanTop_ = zukanSel_ - kZukanRows + 1;
        const SpeciesId cur = speciesAtZukan(list[static_cast<size_t>(zukanSel_)]);
        if (in.pressed(kStart) && cur != SpeciesId::None && g_.kira.test(static_cast<size_t>(cur))) {
            zukanKira_ = !zukanKira_;
            c.audio().play(uri::sfx::confirm());
        } else if (in.pressed(kB) || in.pressed(kStart)) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Menu;
        } else if (in.pressed(kA)) {
            if (cur != SpeciesId::None && g_.hasSeen(cur)) {
                zukanWhere_ = !zukanWhere_;
                c.audio().play(cry(cur));
            }
        }
    }

    // すみか: どこの くさむらに いつ でるか
    void drawHabitat(Screen& s, SpeciesId sp) const {
        const auto v = habitatsOf(sp);
        if (v.empty()) {
            const char* t = "ふしぎな であいを まとう…";
            for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i)
                if (speciesDef(static_cast<SpeciesId>(i)).evolvesTo == sp) t = "しんかすると であえるよ。";
            for (auto st : kStarters)
                if (st == sp) t = "おばばの ぎしきで であう。";
            s.text(16, 118, t, ui::kText, kClear);
            return;
        }
        static const char* const when[] = {"あさ", "ひる", "ゆう", "よる"};
        for (size_t k = 0; k < v.size() && k < 3; ++k) {
            std::string l(mapDef(v[k].map).name);
            if (v[k].when != 15) {
                l += " (";
                for (int t = 0; t < 4; ++t)
                    if (v[k].when & (1 << t)) l += when[t];
                l += ")";
            }
            if (k == 2 && v.size() > 3) l += " ほか";
            s.text(16, 113 + static_cast<int>(k) * 12, l, ui::kText, kClear);
        }
    }

    void drawZukan(Screen& s) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xC84838), hex(0x983028));
        int seen = 0, caught = 0;
        for (int i = 0; i < static_cast<int>(SpeciesId::Count); ++i) {
            seen += g_.hasSeen(static_cast<SpeciesId>(i));
            caught += g_.hasCaught(static_cast<SpeciesId>(i));
        }
        static const char* const filterName[] = {"", "[まだの こ]", "[なかま]"};
        s.text(10, 7, zukanFilter_ ? filterName[zukanFilter_] : "ちびがみ ずかん", kWhite, hex(0x702018));
        const std::string cnt = "みつけた" + std::to_string(seen) + " なかま" + std::to_string(caught);
        s.text(kScreenW - 10 - Screen::textWidth(cnt), 7, cnt, hex(0xFFE8C0), hex(0x702018));

        // うえ: えと せつめい
        const auto list = zukanList();
        const int curNo = list[static_cast<size_t>(std::clamp(zukanSel_, 0, static_cast<int>(list.size()) - 1))];
        const SpeciesId sp = speciesAtZukan(curNo);
        const bool isSeen = sp != SpeciesId::None && g_.hasSeen(sp);
        const bool isCaught = sp != SpeciesId::None && g_.hasCaught(sp);
        ui::window(s, 4, 22, kScreenW - 8, 128);
        s.roundRect(12, 30, 80, 80, hex(0xE8F0E0), hex(0xB8C0A8));
        if (isSeen) {
            const bool hasKira = g_.kira.test(static_cast<size_t>(sp));
            drawChibi(s, sp, 20, 38, 2, false, isCaught ? kClear : hex(0x506050), 1 << 20, hasKira && zukanKira_);
            if (hasKira) {
                ui::star(s, 14, 32);
                s.text(102, 90, "START:いろを かえる", hex(0xB08020), kClear);
            }
        }
        char no[24];
        std::snprintf(no, sizeof no, "No.%03d", curNo);
        s.text(102, 32, no, ui::kText, ui::kTextShadow);
        if (isSeen) {
            const SpeciesDef& d = speciesDef(sp);
            s.text(160, 32, d.name, ui::kText, ui::kTextShadow);
            const int tw = Screen::textWidth(typeName(d.type)) + 12;
            s.roundRect(102, 48, tw, 14, typeColor(d.type), mix(typeColor(d.type), 0, 6));
            s.text(108, 51, typeName(d.type), kWhite, kClear);
            if (zukanWhere_) {
                drawHabitat(s, sp);
            } else if (isCaught) {
                s.text(16, 118, d.about, ui::kText, kClear, 14);
                if (d.evolvesTo != SpeciesId::None)
                    s.text(102, 72, "Lv" + std::to_string(d.evolveLevel) + "で しんか", hex(0x807870), kClear);
                else
                    s.text(102, 72, "しんか しない", hex(0x807870), kClear);
            } else {
                s.text(16, 118, "まだ なかまに していない。", hex(0x807870), kClear);
            }
        } else {
            s.text(160, 32, "？？？", ui::kText, ui::kTextShadow);
            s.text(16, 118, "まだ みつけていない。", hex(0x807870), kClear);
        }

        // した: リスト
        const int ly = 154;
        ui::window(s, 4, ly, kScreenW - 8, kScreenH - ly - 4);
        s.text(kScreenW - 20 - Screen::textWidth(isSeen ? (zukanWhere_ ? "A:せつめい" : "A:すみか") : ""), 139,
               isSeen ? (zukanWhere_ ? "A:せつめい" : "A:すみか") : "", hex(0xA06848), kClear);
        for (int r = 0; r < kZukanRows; ++r) {
            const int i = zukanTop_ + r;
            if (i >= static_cast<int>(list.size())) break;
            const int no2 = list[static_cast<size_t>(i)];
            const int y = ly + 9 + r * 12;
            const SpeciesId e = speciesAtZukan(no2);
            std::snprintf(no, sizeof no, "%03d", no2);
            const bool on = i == zukanSel_;
            if (on) s.fillRect(10, y - 2, kScreenW - 20, 12, hex(0xF8E0B0));
            s.text(34, y, no, ui::kText, kClear);
            const bool es = e != SpeciesId::None && g_.hasSeen(e);
            s.text(66, y, es ? std::string(speciesDef(e).name) : std::string("ーーーーー"), es ? ui::kText : hex(0xA8A0A0), kClear);
            if (e != SpeciesId::None && g_.kira.test(static_cast<size_t>(e))) ui::star(s, 152, y);
            if (e != SpeciesId::None && g_.hasCaught(e)) {
                // なかまの しるし (おだんご)
                s.hline(164, y + 4, 28, hex(0x8A5A38));
                s.fillRect(168, y + 1, 6, 6, hex(0xF0A0B0));
                s.fillRect(175, y + 1, 6, 6, hex(0xF8E8A0));
                s.fillRect(182, y + 1, 6, 6, hex(0x90D070));
            }
            if (on) ui::cursor(s, 14, y, frame_);
        }
        // スクロールバー
        const int total = std::max(kZukanRows + 1, static_cast<int>(list.size()));
        const int bh = std::min(kZukanRows * 12 - 4, (kZukanRows * 12) * kZukanRows / total + 4);
        const int by = ly + 8 + (kZukanRows * 12 - bh) * std::min(zukanTop_, total - kZukanRows) / (total - kZukanRows);
        s.fillRect(kScreenW - 14, ly + 8, 3, kZukanRows * 12, hex(0xE0D0B8));
        s.fillRect(kScreenW - 14, by, 3, bh, ui::kFrame);
    }

    void drawMenu(Screen& s) const {
        const int w = 92, x = kScreenW - w - 4, y = 4;
        const int h = kMenuCount * 18 + 14;
        ui::window(s, x, y, w, h);
        for (int i = 0; i < kMenuCount; ++i) {
            const std::string label = expandName(kMenuItems[i], g_.name);
            s.text(x + 22, y + 11 + i * 18, label, i == 4 && !(canFly() && rider()) ? hex(0xB0A898) : ui::kText, i == 4 && !(canFly() && rider()) ? kClear : ui::kTextShadow);
        }
        ui::cursor(s, x + 10, y + 11 + menuSel_ * 18, frame_);
        // とけい
        char clock[16];
        std::snprintf(clock, sizeof clock, "%d:%02d", now_.tm_hour, now_.tm_min);
        const std::string tm = std::string(todName(g_.tod)) + " " + clock;
        ui::window(s, 4, 4, 100, 28);
        const bool dark = g_.tod == Tod::Night;
        const Color body = dark ? hex(0xF8E080) : g_.tod == Tod::Evening ? hex(0xF07838) : hex(0xF8B030);
        s.roundRect(13, 12, 12, 12, body, body);
        if (dark) s.roundRect(17, 10, 10, 11, hex(0xFFF8EC), hex(0xFFF8EC));
        s.text(32, 14, tm, ui::kText, ui::kTextShadow);
    }

    void updateParty(Console& c) {
        if (partyNoteT_ > 0 && pop_.open) --partyNoteT_;
        if (pop_.open) {
            const int r = pop_.update(c);
            if (r < 0) return;
            if (!pop_.question.empty()) {
                if (r == 0) doRelease(c);
                return;
            }
            partyPopChosen(c, r);
            return;
        }
        Input& in = c.input();
        const int n = static_cast<int>(g_.party.size());
        if (in.repeat(kUp)) { partySel_ = (partySel_ + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (in.repeat(kDown)) { partySel_ = (partySel_ + 1) % n; c.audio().play(uri::sfx::cursor()); }
        if (partyNoteT_ > 0) --partyNoteT_;
        if (swapFrom_ >= 0) {  // いれかえる あいてを えらぶ
            if (in.pressed(kB)) {
                c.audio().play(uri::sfx::cancel());
                partySel_ = swapFrom_;
                swapFrom_ = -1;
            } else if (in.pressed(kA)) {
                if (partySel_ != swapFrom_) {
                    std::swap(g_.party[static_cast<size_t>(swapFrom_)], g_.party[static_cast<size_t>(partySel_)]);
                    partyNote(c, "じゅんばんを いれかえた！", true);
                } else {
                    c.audio().play(uri::sfx::cancel());
                }
                swapFrom_ = -1;
            }
            return;
        }
        if (in.pressed(kB) || (partyItemDone_ && in.pressed(kA))) {
            c.audio().play(uri::sfx::cancel());
            partyItemDone_ = false;
            mode_ = partyForItem_ ? Mode::Bag : Mode::Menu;
            return;
        }
        if (!in.pressed(kA)) return;
        Chibi& m = g_.party[static_cast<size_t>(partySel_)];
        if (partyForItem_) {
            const auto id = static_cast<ItemId>(partyItem_);
            std::string note;
            const bool ok = applyMedicine(id, m, note);
            partyNote(c, note, ok);
            if (ok && --g_.item(id) <= 0) partyItemDone_ = true;
            return;
        }
        pop_.show({"ようす", "せんとうに", "いれかえ", "にがす", "やめる"});
    }

    // なかま がめんの ポップアップで えらんだ あと
    void partyPopChosen(Console& c, int item) {
        Chibi& m = g_.party[static_cast<size_t>(partySel_)];
        if (item == 0) {
            mode_ = Mode::Detail;
            detSel_ = 0;
            petT_ = 0;
            charmPick_ = naming_ = false;
            partyNoteT_ = 0;
            return;
        }
        --item;
        if (item == 0) {
            if (partySel_ == 0) {
                partyNote(c, std::string(m.name()) + "は もう せんとうだ", false);
                return;
            }
            std::swap(g_.party[0], g_.party[static_cast<size_t>(partySel_)]);
            partySel_ = 0;
            partyNote(c, std::string(g_.party[0].name()) + "を せんとうに した！", true);
        } else if (item == 1) {
            if (g_.party.size() < 2) {
                partyNote(c, "いれかえる なかまが いない", false);
                return;
            }
            swapFrom_ = partySel_;
        } else if (item == 2) {
            askRelease(c, true, partySel_);
        }
    }

    // にがす: たしかめて から
    void askRelease(Console& c, bool fromParty, int idx) {
        const Chibi& m = fromParty ? g_.party[static_cast<size_t>(idx)] : g_.box[static_cast<size_t>(idx)];
        if (fromParty && !canLeaveParty(idx)) {
            partyNote(c, "げんきな なかまが いなくなっちゃう！", false);
            return;
        }
        pop_.show({"はい", "いいえ"}, "ほんとうに " + std::string(m.name()) + "を にがす？");
        releaseFromParty_ = fromParty;
        releaseIdx_ = idx;
    }
    void doRelease(Console& c) {
        auto& list = releaseFromParty_ ? g_.party : g_.box;
        const std::string n(list[static_cast<size_t>(releaseIdx_)].name());
        g_.addCharm(list[static_cast<size_t>(releaseIdx_)].charm);  // おまもりは かえしてくれる
        list.erase(list.begin() + releaseIdx_);
        partySel_ = std::min(partySel_, static_cast<int>(g_.party.size()) - 1);
        boxSel_[0] = std::min(boxSel_[0], std::max(0, static_cast<int>(g_.party.size()) - 1));
        boxSel_[1] = std::min(boxSel_[1], std::max(0, static_cast<int>(g_.box.size()) - 1));
        if (g_.box.empty()) boxCol_ = 0;
        partyNote(c, n + "は やまへ かえっていった…", true);
    }
    // idx が いなくなっても げんきな なかまが のこるか
    bool canLeaveParty(int idx) const {
        for (int i = 0; i < static_cast<int>(g_.party.size()); ++i)
            if (i != idx && !g_.party[static_cast<size_t>(i)].fainted()) return true;
        return false;
    }

    // ------------------------------------------------------------ ようす (せいかく・なかよし・おまもり・なまえ)
    std::vector<CharmId> charmChoices() const {
        std::vector<CharmId> v;
        if (g_.party[static_cast<size_t>(partySel_)].charm != CharmId::None) v.push_back(CharmId::None);  // はずす
        for (int i = 1; i < kCharmCount; ++i)
            if (g_.charms[i] > 0) v.push_back(static_cast<CharmId>(i));
        return v;
    }
    void updateDetail(Console& c) {
        Input& in = c.input();
        if (partyNoteT_ > 0) --partyNoteT_;
        Chibi& m = g_.party[static_cast<size_t>(partySel_)];
        if (naming_) {
            name_.update(c);
            if (!name_.done()) return;
            naming_ = false;
            if (name_.cancelled()) return;
            m.nick = name_.name() == m.def().name ? std::string() : name_.name();
            partyNote(c, m.nick.empty() ? "もとの なまえに もどした" : m.nick + "と なづけた！", true);
            return;
        }
        if (petT_ > 0) {
            ++petT_;
            if (petT_ > 40 && (in.pressed(kA) || in.pressed(kB))) petT_ = 0;
            return;
        }
        if (charmPick_) {
            const auto v = charmChoices();
            const int n = static_cast<int>(v.size());
            if (in.repeat(kUp) || in.repeat(kDown)) {
                charmSel_ = (charmSel_ + (in.repeat(kUp) ? n - 1 : 1)) % n;
                c.audio().play(uri::sfx::cursor());
            }
            if (in.pressed(kB)) {
                c.audio().play(uri::sfx::cancel());
                charmPick_ = false;
            } else if (in.pressed(kA)) {
                const CharmId id = v[static_cast<size_t>(charmSel_)];
                g_.addCharm(m.charm);
                m.charm = id;
                if (id != CharmId::None) --g_.charms[static_cast<int>(id)];
                partyNote(c, id == CharmId::None ? "おまもりを はずした" : std::string(charmDef(id).name) + "を もたせた！", true);
                charmPick_ = false;
            }
            return;
        }
        const int n = static_cast<int>(g_.party.size());
        if (n > 1 && (in.pressed(kUp) || in.pressed(kDown))) {
            partySel_ = (partySel_ + (in.pressed(kUp) ? n - 1 : 1)) % n;
            c.audio().play(uri::sfx::cursor());
            return;
        }
        if (in.repeat(kLeft) || in.repeat(kRight)) {
            detSel_ = (detSel_ + (in.repeat(kLeft) ? 2 : 1)) % 3;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            partyNoteT_ = 0;
            mode_ = Mode::Party;
            return;
        }
        if (!in.pressed(kA)) return;
        if (detSel_ == 0) {
            if (m.fainted()) {
                partyNote(c, "めを まわしている…", false);
            } else if (m.mood > 0) {  // まんぞく している: いまの ようすを みる (なかよしは ふえない)
                petUp_ = false;
                petLine_ = bondLines(g_, m, rand())[0];
                petT_ = 1;
            } else {
                c.audio().play(cry(m.species));
                petUp_ = gainBond(m, 5);
                m.mood = 120;
                petLine_ = petLines(m, rand())[0];
                petT_ = 1;
            }
        } else if (detSel_ == 1) {
            if (charmChoices().empty()) {
                partyNote(c, "まだ おまもりを もっていない", false);
                return;
            }
            c.audio().play(uri::sfx::confirm());
            charmPick_ = true;
            charmSel_ = 0;
        } else {
            c.audio().play(uri::sfx::confirm());
            naming_ = true;
            name_.resetFor(m);
        }
    }

    void drawDetail(Screen& s) const {
        if (naming_) {
            name_.draw(s, frame_);
            return;
        }
        const Chibi& m = g_.party[static_cast<size_t>(partySel_)];
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xF8E0D8), hex(0xE0B8B0));
        s.text(12, 8, "ちびがみの ようす", hex(0x6A4428), hex(0xF8ECD8));
        const std::string hint = g_.party.size() > 1 ? "↑↓:つぎの こ" : "B:もどる";
        s.text(kScreenW - 10 - Screen::textWidth(hint), 8, hint, hex(0x8A6A48), kClear);
        // だれ
        ui::window(s, 4, 20, kScreenW - 8, 92);
        s.roundRect(12, 28, 72, 76, mix(typeColor(m.def().type), kWhite, 11), mix(typeColor(m.def().type), kWhite, 5));
        const int bob = petT_ > 0 ? static_cast<int>(std::abs(std::sin(petT_ * 0.25)) * 8) : (frame_ / 20) % 2;
        drawChibi(s, m.species, 16, 38 - bob, 2, false, kClear, 1 << 20, m.kira);
        if (petT_ > 0)
            for (int k = 0; k < 5; ++k) {
                const int t = petT_ - k * 9;
                if (t > 0 && t < 50) drawHeart(s, 20 + (k * 23) % 56 + static_cast<int>(3 * std::sin(t * 0.2)), 84 - t, true);
            }
        s.text(92, 30, m.name(), ui::kText, ui::kTextShadow);
        if (m.kira) ui::star(s, 94 + Screen::textWidth(m.name()), 29);
        const std::string lv = "Lv" + std::to_string(m.level);
        s.text(kScreenW - 14 - Screen::textWidth(lv), 30, lv, ui::kText, ui::kTextShadow);
        const int tw = Screen::textWidth(typeName(m.def().type)) + 12;
        s.roundRect(92, 42, tw, 14, typeColor(m.def().type), mix(typeColor(m.def().type), 0, 6));
        s.text(98, 45, typeName(m.def().type), kWhite, kClear);
        if (!m.nick.empty()) s.text(96 + tw, 45, m.def().name, hex(0x908880), kClear);
        s.text(92, 62, "せいかく", hex(0x8A6A48), kClear);
        s.text(140, 62, natureDef(m.nature).name, ui::kText, kClear);
        s.text(92, 77, "なかよし", hex(0x8A6A48), kClear);
        drawHearts(s, 140, 77, hearts(m));
        s.text(92, 92, m.level >= kMaxLevel ? std::string("さいこうの レベル！") : "つぎの Lvまで " + std::to_string(std::max(0, expForLevel(m.level + 1) - m.exp)),
               hex(0x807870), kClear);
        // のうりょく と おまもり
        ui::window(s, 4, 114, kScreenW - 8, 58);
        const NatureDef& nd = natureDef(m.nature);
        auto stat = [&](int x, int y, const char* label, int v, int d) {
            s.text(x, y, label, hex(0x8A6A48), kClear);
            s.text(x + 52, y, std::to_string(v), ui::kText, kClear);
            if (d != 0) s.text(x + 80, y, d > 0 ? "▲" : "▼", d > 0 ? hex(0xD84838) : hex(0x4870C8), kClear);
        };
        s.text(16, 123, "HP", hex(0x8A6A48), kClear);
        s.text(68, 123, std::to_string(m.hp) + "/" + std::to_string(m.maxHp()), ui::kText, kClear);
        stat(126, 123, "こうげき", m.atk(), nd.atk);
        stat(16, 138, "ぼうぎょ", m.defense(), nd.def);
        stat(126, 138, "すばやさ", m.spd(), nd.spd);
        s.text(16, 154, "おまもり", hex(0x8A6A48), kClear);
        s.text(68, 154, charmDef(m.charm).name, m.charm == CharmId::None ? hex(0xA8A0A0) : ui::kText, kClear);
        // わざ
        ui::window(s, 4, 174, kScreenW - 8, 66);
        for (int i = 0; i < 4; ++i) {
            const MoveId id = m.moves[static_cast<size_t>(i)];
            if (id == MoveId::None) continue;
            const MoveDef& mv = moveDef(id);
            const int y = 183 + i * 13;
            s.fillRect(16, y + 1, 7, 7, typeColor(mv.type));
            s.text(28, y, mv.name, ui::kText, kClear);
            const std::string p = mv.power > 0 ? "いりょく " + std::to_string(mv.power) : std::string("へんか");
            s.text(kScreenW - 18 - Screen::textWidth(p), y, p, hex(0x807870), kClear);
        }
        static const char* const btn[] = {"かまう", "おまもり", "なまえ"};
        for (int i = 0; i < 3; ++i) {
            const int x = 6 + i * 77;
            const bool on = i == detSel_;
            s.roundRect(x, 246, 74, 22, on ? hex(0xFFF4D8) : hex(0xF0E0D4), on ? ui::kAccent : hex(0xB89888));
            s.text(x + (74 - Screen::textWidth(btn[i])) / 2, 253, btn[i], on ? ui::kText : hex(0x908078), kClear);
        }
        s.text(12, 274, "←→:えらぶ  A:けってい  B:もどる", hex(0x8A6A58), kClear);
        if (charmPick_) {
            const auto v = charmChoices();
            const int n = static_cast<int>(v.size());
            constexpr int kRows = 6;
            const int top = std::clamp(charmSel_ - 2, 0, std::max(0, n - kRows));
            ui::window(s, 24, 72, kScreenW - 48, 168);
            s.text(40, 82, "どの おまもりを もたせる？", hex(0x6A4428), kClear);
            for (int k = 0; k < kRows && top + k < n; ++k) {
                const CharmId id = v[static_cast<size_t>(top + k)];
                const int y = 100 + k * 15;
                s.text(54, y, id == CharmId::None ? "はずす" : charmDef(id).name, ui::kText, kClear);
                if (id != CharmId::None) {
                    const std::string q = "x" + std::to_string(g_.charms[static_cast<int>(id)]);
                    s.text(kScreenW - 38 - Screen::textWidth(q), y, q, hex(0x808088), kClear);
                }
                if (top + k == charmSel_) ui::cursor(s, 40, y, frame_);
            }
            if (top > 0) s.text(kScreenW / 2, 91, "▲", hex(0xA08868), kClear);
            if (top + kRows < n) s.text(kScreenW / 2, 189, "▼", hex(0xA08868), kClear);
            s.hline(34, 200, kScreenW - 68, hex(0xD8C8B0));
            const CharmId id = v[static_cast<size_t>(charmSel_)];
            s.text(40, 207, id == CharmId::None ? "おまもりを バッグに もどす。" : charmDef(id).desc, ui::kText, kClear, 14);
        }
        if (petT_ > 0) {
            ui::window(s, 4, kScreenH - 70, kScreenW - 8, 66);
            s.text(16, kScreenH - 58, petLine_, ui::kText, ui::kTextShadow, 18);
            if (petUp_ && petT_ > 40) s.text(16, kScreenH - 20, "もっと なかよく なった！", hex(0xD04870), kClear);
        }
        drawNote(s, 268);
    }

    // ------------------------------------------------------------ ポップアップ (ちいさな せんたく)
    struct Pop {
        std::vector<std::string> items;
        std::string question;  // はい/いいえ の しつもん
        int sel = 0;
        bool open = false;
        void show(std::vector<std::string> it, std::string q = {}) {
            items = std::move(it);
            question = std::move(q);
            sel = 0;
            open = true;
        }
        void close() { open = false; }
        // えらんだら その ばんごう、B なら -2、まだ なら -1
        int update(Console& c) {
            Input& in = c.input();
            const int n = static_cast<int>(items.size());
            if (in.repeat(kUp)) { sel = (sel + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
            if (in.repeat(kDown)) { sel = (sel + 1) % n; c.audio().play(uri::sfx::cursor()); }
            if (in.pressed(kB)) { c.audio().play(uri::sfx::cancel()); open = false; return -2; }
            if (in.pressed(kA)) { c.audio().play(uri::sfx::confirm()); open = false; return sel; }
            return -1;
        }
        void draw(Screen& s, int x, int y, uint32_t frame) const {
            if (!open) return;
            int w = 0;
            for (const auto& it : items) w = std::max(w, Screen::textWidth(it));
            w += 36;
            const int h = static_cast<int>(items.size()) * 16 + 14;
            if (!question.empty()) {
                const int qw = Screen::textWidth(question) + 24;
                const int qx = (kScreenW - qw) / 2;
                ui::window(s, qx, y - 30, qw, 26);
                s.text(qx + 12, y - 21, question, ui::kText, ui::kTextShadow);
            }
            x = std::min(x, kScreenW - w - 4);
            ui::window(s, x, y, w, h);
            for (size_t i = 0; i < items.size(); ++i)
                s.text(x + 22, y + 9 + static_cast<int>(i) * 16, items[i], ui::kText, ui::kTextShadow);
            ui::cursor(s, x + 10, y + 9 + sel * 16, frame);
        }
    };

    // ------------------------------------------------------------ おやしろ (あずける・つれていく)
    void updateBox(Console& c) {
        if (partyNoteT_ > 0) --partyNoteT_;
        if (pop_.open) {
            const int r = pop_.update(c);
            if (r < 0) return;
            if (!pop_.question.empty()) {  // にがす？ はい/いいえ
                if (r == 0) doRelease(c);
                return;
            }
            boxPopChosen(c, r);
            return;
        }
        Input& in = c.input();
        const int nParty = static_cast<int>(g_.party.size());
        const int nBox = static_cast<int>(g_.box.size());
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Walk;
            return;
        }
        if (in.pressed(kLeft) || in.pressed(kRight)) {
            const int col = in.pressed(kLeft) ? 0 : 1;
            if (col != boxCol_ && (col == 0 || nBox > 0)) {
                boxCol_ = col;
                c.audio().play(uri::sfx::cursor());
            }
        }
        const int n = boxCol_ == 0 ? nParty : nBox;
        int& sel = boxSel_[boxCol_];
        if (n > 0) {
            if (in.repeat(kUp)) { sel = (sel + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
            if (in.repeat(kDown)) { sel = (sel + 1) % n; c.audio().play(uri::sfx::cursor()); }
        }
        if (in.pressed(kStart) && nBox > 1) {  // ならべかえ: ずかんの ばんごう じゅん → つよい じゅん
            boxSort_ = boxSort_ == 1 ? 2 : 1;
            std::stable_sort(g_.box.begin(), g_.box.end(), [this](const Chibi& a, const Chibi& b) {
                return boxSort_ == 2 ? a.level > b.level : zukanNo(a.species) < zukanNo(b.species);
            });
            boxSel_[1] = boxTop_ = 0;
            partyNote(c, boxSort_ == 2 ? "つよい じゅんに ならべた" : "ずかんの ばんごう じゅんに ならべた", true);
        }
        if (boxSel_[1] < boxTop_) boxTop_ = boxSel_[1];
        if (boxSel_[1] >= boxTop_ + kBoxRows) boxTop_ = boxSel_[1] - kBoxRows + 1;
        if (in.pressed(kA) && n > 0) {
            c.audio().play(uri::sfx::confirm());
            if (boxCol_ == 0) pop_.show({"あずける", "にがす", "やめる"});
            else pop_.show({"つれていく", "にがす", "やめる"});
        }
    }

    void boxPopChosen(Console& c, int item) {
        if (item == 2) return;
        if (boxCol_ == 0) {
            const int i = boxSel_[0];
            if (item == 1) { askRelease(c, true, i); return; }
            if (!canLeaveParty(i)) { partyNote(c, "げんきな なかまが いなくなっちゃう！", false); return; }
            if (static_cast<int>(g_.box.size()) >= kBoxMax) { partyNote(c, "おやしろが いっぱいだ！", false); return; }
            Chibi m = g_.party[static_cast<size_t>(i)];
            m.heal();
            g_.box.push_back(m);
            g_.party.erase(g_.party.begin() + i);
            boxSel_[0] = std::min(i, static_cast<int>(g_.party.size()) - 1);
            partyNote(c, std::string(m.name()) + "を あずけた", true);
        } else {
            const int i = boxSel_[1];
            if (item == 1) { askRelease(c, false, i); return; }
            if (static_cast<int>(g_.party.size()) >= kPartyMax) { partyNote(c, "てもちが いっぱいだ！", false); return; }
            const Chibi m = g_.box[static_cast<size_t>(i)];
            g_.party.push_back(m);
            g_.box.erase(g_.box.begin() + i);
            boxSel_[1] = std::max(0, std::min(i, static_cast<int>(g_.box.size()) - 1));
            if (g_.box.empty()) boxCol_ = 0;
            partyNote(c, std::string(m.name()) + "を つれていく", true);
        }
    }

    void drawBox(Screen& s) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xE8E0F0), hex(0xC8B8D8));
        s.text(10, 7, "ちびがみの おやしろ", hex(0x503868), hex(0xF8F0FF));
        const std::string cnt = "あずけている " + std::to_string(g_.box.size()) + "/" + std::to_string(kBoxMax);
        s.text(kScreenW - 10 - Screen::textWidth(cnt), 7, cnt, hex(0x705888), kClear);
        // ひだり: てもち
        const int ty = 22, th = kBoxRows * 14 + 22;
        ui::window(s, 4, ty, 112, th);
        s.text(14, ty + 8, "てもち", hex(0x8A6A48), kClear);
        for (int i = 0; i < static_cast<int>(g_.party.size()); ++i) {
            const Chibi& m = g_.party[static_cast<size_t>(i)];
            const int y = ty + 22 + i * 22;
            const bool on = boxCol_ == 0 && boxSel_[0] == i;
            if (on) s.fillRect(10, y - 2, 100, 21, hex(0xF8E0B0));
            s.text(26, y + 2, m.name(), ui::kText, kClear);
            s.text(26, y + 12, "Lv" + std::to_string(m.level), hex(0x807870), kClear);
            if (on) ui::cursor(s, 14, y + 2, frame_);
        }
        // みぎ: おやしろ
        ui::window(s, 120, ty, kScreenW - 124, th);
        s.text(130, ty + 8, "おやしろ", hex(0x8A6A48), kClear);
        if (g_.box.empty()) s.text(130, ty + 26, "まだ だれも いない", hex(0xA8A0A0), kClear);
        for (int r = 0; r < kBoxRows; ++r) {
            const int i = boxTop_ + r;
            if (i >= static_cast<int>(g_.box.size())) break;
            const Chibi& m = g_.box[static_cast<size_t>(i)];
            const int y = ty + 22 + r * 14;
            const bool on = boxCol_ == 1 && boxSel_[1] == i;
            if (on) s.fillRect(126, y - 2, kScreenW - 136, 12, hex(0xF8E0B0));
            s.text(142, y, m.name(), ui::kText, kClear);
            if (m.kira) ui::star(s, 144 + Screen::textWidth(m.name()), y);
            const std::string lv = "Lv" + std::to_string(m.level);
            s.text(kScreenW - 14 - Screen::textWidth(lv), y, lv, hex(0x807870), kClear);
            if (on) ui::cursor(s, 130, y, frame_);
        }
        // した: えらんでいる こ
        const int dy = ty + th + 4;
        ui::window(s, 4, dy, kScreenW - 8, kScreenH - dy - 4);
        const Chibi* m = nullptr;
        if (boxCol_ == 0 && !g_.party.empty()) m = &g_.party[static_cast<size_t>(boxSel_[0])];
        if (boxCol_ == 1 && !g_.box.empty()) m = &g_.box[static_cast<size_t>(boxSel_[1])];
        if (m) {
            drawChibi(s, m->species, 14, dy + 10, 2, false, kClear, 1 << 20, m->kira);
            if (m->kira) ui::star(s, 74, dy + 12);
            s.text(88, dy + 14, std::string(m->name()) + "  Lv" + std::to_string(m->level), ui::kText, ui::kTextShadow);
            const int tw = Screen::textWidth(typeName(m->def().type)) + 12;
            s.roundRect(88, dy + 30, tw, 14, typeColor(m->def().type), mix(typeColor(m->def().type), 0, 6));
            s.text(94, dy + 33, typeName(m->def().type), kWhite, kClear);
            char no[16];
            std::snprintf(no, sizeof no, "No.%03d", zukanNo(m->species));
            s.text(94 + tw, dy + 33, no, hex(0x807870), kClear);
            s.text(88, dy + 52, "HP " + std::to_string(m->hp) + "/" + std::to_string(m->maxHp()), ui::kText, kClear);
        }
        s.text(14, kScreenH - 18, "A:えらぶ  START:ならべかえ  B:おわる", hex(0x8A7A68), kClear);
        pop_.draw(s, boxCol_ == 0 ? 60 : 150, 120, frame_);
        drawNote(s, 116);
    }

    void drawNote(Screen& s, int y) const {
        if (partyNoteT_ <= 0) return;
        const int nw = Screen::textWidth(partyNote_) + 24;
        s.roundRect((kScreenW - nw) / 2, y, nw, 18, hex(0xFFF8E0), ui::kAccent);
        s.text((kScreenW - nw) / 2 + 12, y + 5, partyNote_, ui::kText, kClear);
    }

    void partyNote(Console& c, std::string text, bool good) {
        partyNote_ = std::move(text);
        partyNoteT_ = 90;
        c.audio().play(good ? sfx::save() : sfx::bump());
    }

    // ------------------------------------------------------------ だんごや
    int shopMaxQty(ItemId id) const {
        const int byMoney = g_.money / itemDef(id).price;
        return std::max(0, std::min(kItemMax - g_.item(id), byMoney));
    }

    // しるしが ふえると しなものも ふえる
    std::vector<ItemId> shopStock() const {
        std::vector<ItemId> v;
        const int b = badgeCount(g_);
        for (int i = 0; i < kItemCount; ++i)
            if (itemDef(static_cast<ItemId>(i)).badges <= b) v.push_back(static_cast<ItemId>(i));
        return v;
    }

    void updateShop(Console& c) {
        Input& in = c.input();
        if (shopNoteT_ > 0) --shopNoteT_;
        const auto stock = shopStock();
        if (!shopQtyMode_) {
            const int n = static_cast<int>(stock.size()) + 1;  // さいごは やめる
            if (in.repeat(kUp)) { shopSel_ = (shopSel_ + n - 1) % n; c.audio().play(uri::sfx::cursor()); }
            if (in.repeat(kDown)) { shopSel_ = (shopSel_ + 1) % n; c.audio().play(uri::sfx::cursor()); }
            if (in.pressed(kB) || (in.pressed(kA) && shopSel_ == n - 1)) {
                c.audio().play(uri::sfx::cancel());
                openTalk({"だんごやの おじさん「まいど！\nまた きておくれ！」"});
                return;
            }
            if (in.pressed(kA)) {
                const auto id = stock[static_cast<size_t>(shopSel_)];
                if (shopMaxQty(id) <= 0) {
                    c.audio().play(sfx::bump());
                    shopNote(g_.item(id) >= kItemMax ? "もう もちきれない！" : "おかねが たりない…");
                    return;
                }
                c.audio().play(uri::sfx::confirm());
                shopQtyMode_ = true;
                shopQty_ = 1;
            }
            return;
        }
        const auto id = stock[static_cast<size_t>(shopSel_)];
        const int mx = std::max(1, shopMaxQty(id));
        int q = shopQty_;
        if (in.repeat(kUp)) ++q;
        if (in.repeat(kDown)) --q;
        if (in.repeat(kRight)) q += 10;
        if (in.repeat(kLeft)) q -= 10;
        if (q > mx) q = in.repeat(kUp) ? 1 : mx;  // うえで いっしゅう
        if (q < 1) q = in.repeat(kDown) ? mx : 1;
        if (q != shopQty_) {
            shopQty_ = q;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            shopQtyMode_ = false;
            return;
        }
        if (in.pressed(kA)) {
            g_.money -= itemDef(id).price * shopQty_;
            g_.item(id) += shopQty_;
            c.audio().play(sfx::save());
            shopNote("まいどあり！");
            shopQtyMode_ = false;
        }
    }

    void shopNote(std::string t) {
        shopNote_ = std::move(t);
        shopNoteT_ = 80;
    }

    void drawShop(Screen& s) const {
        // おかね
        ui::window(s, 4, 4, 112, 40);
        s.text(14, 12, "おかね", hex(0x6A4428), kClear);
        const std::string m = std::to_string(g_.money) + "もん";
        s.text(108 - Screen::textWidth(m), 26, m, ui::kText, ui::kTextShadow);
        // しなもの (ながいときは スクロール)
        const auto stock = shopStock();
        const int n = static_cast<int>(stock.size());
        constexpr int kRows = 6;
        const int rows = std::min(kRows, n + 1);
        const int top = std::clamp(shopSel_ - 3, 0, std::max(0, n + 1 - kRows));
        const int x = 82, y = 46, w = kScreenW - x - 4, h = rows * 18 + 16;
        ui::window(s, x, y, w, h);
        for (int k = 0; k < rows; ++k) {
            const int i = top + k;
            const int cy = y + 10 + k * 18;
            if (i == n) {
                s.text(x + 22, cy, "やめる", ui::kText, ui::kTextShadow);
                continue;
            }
            const auto id = stock[static_cast<size_t>(i)];
            s.text(x + 22, cy, itemDef(id).name, ui::kText, ui::kTextShadow);
            const std::string p = std::to_string(itemDef(id).price) + "もん";
            s.text(x + w - 10 - Screen::textWidth(p), cy, p, ui::kText, ui::kTextShadow);
        }
        if (top > 0) s.text(x + w / 2 - 4, y + 1, "▲", hex(0xA08868), kClear);
        if (top + rows < n + 1) s.text(x + w / 2 - 4, y + h - 9, "▼", hex(0xA08868), kClear);
        ui::cursor(s, x + 10, y + 10 + (shopSel_ - top) * 18, frame_);
        // せつめい
        const int dy = kScreenH - 72;
        ui::window(s, 4, dy, kScreenW - 8, 68);
        if (shopSel_ < n) {
            const auto id = stock[static_cast<size_t>(shopSel_)];
            s.text(16, dy + 14, itemDef(id).desc, ui::kText, ui::kTextShadow, 18);
            const std::string have = "もっている かず " + std::to_string(g_.item(id));
            s.text(kScreenW - 16 - Screen::textWidth(have), dy + 50, have, hex(0x808088), kClear);
        } else {
            s.text(16, dy + 14, "かいものを おわる。", ui::kText, ui::kTextShadow);
        }
        // かず
        if (shopQtyMode_) {
            const auto id = stock[static_cast<size_t>(shopSel_)];
            const int qx = 100, qy = y + h + 4, qw = kScreenW - qx - 4;
            ui::window(s, qx, qy, qw, 40);
            s.text(qx + 12, qy + 14, "x" + std::to_string(shopQty_), ui::kText, ui::kTextShadow);
            const std::string total = std::to_string(itemDef(id).price * shopQty_) + "もん";
            s.text(qx + qw - 12 - Screen::textWidth(total), qy + 14, total, ui::kText, ui::kTextShadow);
            s.text(qx + 44, qy + 2, "▲", hex(0xA08868), kClear);
            s.text(qx + 44, qy + 26, "▼", hex(0xA08868), kClear);
        }
        if (shopNoteT_ > 0) {
            const int nw = Screen::textWidth(shopNote_) + 24;
            s.roundRect((kScreenW - nw) / 2, dy - 26, nw, 18, hex(0xFFF8E0), ui::kAccent);
            s.text((kScreenW - nw) / 2 + 12, dy - 21, shopNote_, ui::kText, kClear);
        }
    }

    // ------------------------------------------------------------ バッグ
    void updateBag(Console& c) {
        Input& in = c.input();
        const auto own = g_.ownedItems();
        const int n = static_cast<int>(own.size());
        bagSel_ = std::clamp(bagSel_, 0, std::max(0, n - 1));
        if (n > 1 && (in.repeat(kUp) || in.repeat(kDown))) {
            bagSel_ = (bagSel_ + (in.repeat(kUp) ? n - 1 : 1)) % n;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB)) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Menu;
            return;
        }
        if (!in.pressed(kA)) return;
        if (n == 0) {
            c.audio().play(sfx::bump());
            return;
        }
        const auto id = own[static_cast<size_t>(bagSel_)];
        c.audio().play(uri::sfx::confirm());
        if (isMedicine(id) && !g_.party.empty()) {
            mode_ = Mode::Party;
            partySel_ = 0;
            partyForItem_ = true;
            partyItem_ = static_cast<int>(id);
            partyItemDone_ = false;
            partyNoteT_ = 0;
            return;
        }
        openTalk({isDango(id) ? "くさむらで であった ちびがみに\nさしだしてみよう。" : "たたかいの さいちゅうに\nつかうと よさそうだ。"});
    }

    void drawBag(Screen& s) const {
        const auto own = g_.ownedItems();
        const int n = static_cast<int>(own.size());
        const int x = 8, y = 88, w = kScreenW - 16, h = 144;
        ui::window(s, x, y, w, h);
        s.text(x + 12, y + 8, "バッグ", hex(0x6A4428), hex(0xF8ECD8));
        if (n == 0) {
            s.text(x + 24, y + 30, "からっぽだ。", ui::kText, kClear);
            return;
        }
        constexpr int kRows = 5;
        const int sel = std::clamp(bagSel_, 0, n - 1);
        const int top = std::clamp(sel - 2, 0, std::max(0, n - kRows));
        for (int k = 0; k < kRows && top + k < n; ++k) {
            const auto id = own[static_cast<size_t>(top + k)];
            const int cy = y + 26 + k * 16;
            s.text(x + 24, cy, itemDef(id).name, ui::kText, kClear);
            const std::string c = "x" + std::to_string(g_.item(id));
            s.text(x + 136 - Screen::textWidth(c), cy, c, ui::kText, kClear);
        }
        if (top > 0) s.text(x + 146, y + 26, "▲", hex(0xA08868), kClear);
        if (top + kRows < n) s.text(x + 146, y + 90, "▼", hex(0xA08868), kClear);
        ui::cursor(s, x + 12, y + 26 + (sel - top) * 16, frame_);
        s.hline(x + 8, y + 108, w - 16, hex(0xD8C8B0));
        s.text(x + 12, y + 114, itemDef(own[static_cast<size_t>(sel)]).desc, ui::kText, kClear, 14);
    }

    void drawParty(Screen& s) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xF0E4C8), hex(0xD8C49C));
        s.text(12, 8, partyForItem_ ? std::string("だれに つかう？ ") + itemDef(static_cast<ItemId>(partyItem_)).name : std::string("なかまの ちびがみ"), hex(0x6A4428), hex(0xF8ECD8));
        const std::string hint = partyForItem_ ? "A:つかう B:もどる" : swapFrom_ >= 0 ? "どこと いれかえる？" : "A:えらぶ";
        s.text(kScreenW - 10 - Screen::textWidth(hint), 8, hint, hex(0x8A6A48), kClear);
        const int n = static_cast<int>(g_.party.size());
        for (int i = 0; i < n; ++i) {
            const Chibi& m = g_.party[static_cast<size_t>(i)];
            const int y = 24 + i * 30;
            const bool sel = i == partySel_;
            const bool from = i == swapFrom_;
            s.roundRect(6, y, kScreenW - 12, 28, from ? hex(0xD8ECFF) : sel ? hex(0xFFF4D8) : hex(0xF4ECDC),
                        sel ? ui::kAccent : from ? hex(0x5888C8) : hex(0xB8A888));
            if (sel && swapFrom_ >= 0) ui::cursor(s, 1, y + 10, frame_);
            drawChibi(s, m.species, 8, y - 3, 1, false, kClear, 1 << 20, m.kira);
            if (m.kira) ui::star(s, 34, y + 2);
            s.text(44, y + 4, m.name(), ui::kText, ui::kTextShadow);
            s.text(124, y + 4, "Lv" + std::to_string(m.level), ui::kText, ui::kTextShadow);
            ui::statusBadge(s, 44, y + 15, m.status);
            const int bw = 70;
            s.fillRect(160, y + 6, bw + 2, 6, hex(0x404048));
            const int fill = bw * m.hp / std::max(1, m.maxHp());
            s.fillRect(161, y + 7, fill, 4, m.hp * 5 <= m.maxHp() ? hex(0xF05048) : m.hp * 2 <= m.maxHp() ? hex(0xF8C030) : hex(0x58D068));
            const std::string hp = std::to_string(m.hp) + "/" + std::to_string(m.maxHp());
            s.text(kScreenW - 12 - Screen::textWidth(hp), y + 16, hp, ui::kText, kClear);
        }
        // くわしく
        const Chibi& m = g_.party[static_cast<size_t>(partySel_)];
        const int y = 24 + 6 * 30 + 2;
        ui::window(s, 4, y, kScreenW - 8, kScreenH - y - 4);
        const int tw = Screen::textWidth(typeName(m.def().type)) + 12;
        s.roundRect(14, y + 10, tw, 14, typeColor(m.def().type), mix(typeColor(m.def().type), 0, 6));
        s.text(20, y + 13, typeName(m.def().type), kWhite, kClear);
        const std::string st = "こうげき" + std::to_string(m.atk()) + " ぼうぎょ" + std::to_string(m.defense()) +
                               " すばやさ" + std::to_string(m.spd());
        s.text(20 + tw, y + 13, st, ui::kText, kClear);
        for (int i = 0; i < 4; ++i) {
            const MoveId id = m.moves[static_cast<size_t>(i)];
            if (id == MoveId::None) continue;
            s.text(20 + (i % 2) * 110, y + 34 + (i / 2) * 18, moveDef(id).name, ui::kText, ui::kTextShadow);
        }
        drawNote(s, y - 22);
        pop_.draw(s, 150, std::min(24 + partySel_ * 30 + 4, 150), frame_);
    }

    // てちょうの 2まいめ: おねがいごと・つづら・とうの きろく
    static constexpr int kNoteRows = 6;
    std::vector<int> knownQuests() const {
        std::vector<int> todo, done;
        for (int i = 0; i < static_cast<int>(quests().size()); ++i) {
            if (questDone(g_, i)) done.push_back(i);
            else if (g_.beat(kQuestAskedBit + i)) todo.push_back(i);
        }
        todo.insert(todo.end(), done.begin(), done.end());
        return todo;
    }
    void drawNotebook(Screen& s) const {
        const int x = 8, y = 28, w = kScreenW - 16, h = 232;
        ui::window(s, x, y, w, h);
        s.fillRect(x + 6, y + 6, w - 12, 18, hex(0xE8D0A8));
        s.text(x + 14, y + 11, "おねがい てちょう", hex(0x6A4428), hex(0xF8ECD8));
        const std::string cnt = std::to_string(questDoneCount(g_)) + "/" + std::to_string(quests().size());
        s.text(x + w - 14 - Screen::textWidth(cnt), y + 11, cnt, hex(0x6A4428), kClear);
        const auto list = knownQuests();
        if (list.empty()) s.text(x + 16, y + 34, "まちの ひとの おねがいを\nきくと ここに のるよ。", hex(0x908880), kClear, 16);
        for (int r = 0; r < kNoteRows && noteTop_ + r < static_cast<int>(list.size()); ++r) {
            const int i = list[static_cast<size_t>(noteTop_ + r)];
            const QuestDef& q = quests()[static_cast<size_t>(i)];
            const bool done = questDone(g_, i);
            const int cy = y + 30 + r * 26;
            s.roundRect(x + 10, cy, 10, 10, done ? hex(0xF07040) : kWhite, hex(0x8A5A38));
            if (done) s.text(x + 11, cy + 1, "○", kWhite, kClear);
            s.text(x + 26, cy + 1, q.title, done ? hex(0x908880) : ui::kText, kClear);
            const std::string sub = done ? std::string("かなえた！") : std::string(q.goal);
            s.text(x + 26, cy + 13, sub, done ? hex(0xC06838) : hex(0x806850), kClear);
            const std::string at(mapDef(q.map).name);
            s.text(x + w - 12 - Screen::textWidth(at), cy + 1, at, hex(0xA09080), kClear);
        }
        if (noteTop_ > 0) s.text(x + w / 2, y + 23, "▲", hex(0xA08868), kClear);
        if (noteTop_ + kNoteRows < static_cast<int>(list.size())) s.text(x + w / 2, y + 184, "▼", hex(0xA08868), kClear);
        s.hline(x + 10, y + 194, w - 20, hex(0xD8C8B0));
        s.text(x + 14, y + 200, "つづら " + std::to_string(treasureCount(g_)) + "/" + std::to_string(treasures().size()), ui::kText, kClear);
        s.text(x + 110, y + 200, "とうの きろく " + (g_.towerBest > 0 ? std::to_string(g_.towerBest) + "かい" : std::string("ー")), ui::kText, kClear);
        s.text(x + 14, y + 216, "A:もどす  B:とじる", hex(0x808088), kClear);
    }

    void drawCard(Screen& s) const {
        if (cardPage_ == 1) {
            drawNotebook(s);
            return;
        }
        const int x = 12, y = 48, w = kScreenW - 24, h = 168;
        ui::window(s, x, y, w, h);
        s.fillRect(x + 6, y + 6, w - 12, 18, hex(0xE8D0A8));
        s.text(x + 14, y + 11, "ぼうけんの てちょう", hex(0x6A4428), hex(0xF8ECD8));
        s.fillRect(x + w - 66, y + 34, 52, 60, hex(0xC8E0F0));
        s.rect(x + w - 66, y + 34, 52, 60, hex(0x8A5A38));
        drawPortrait(s, Look::Hero, x + w - 56, y + 42, 2);
        s.text(x + 16, y + 38, "なまえ", ui::kText, ui::kTextShadow);
        s.text(x + 72, y + 38, g_.name, ui::kText, ui::kTextShadow);
        s.text(x + 16, y + 56, "じかん", ui::kText, ui::kTextShadow);
        s.text(x + 72, y + 56, playTimeText(g_.playFrames), ui::kText, ui::kTextShadow);
        s.text(x + 16, y + 74, "おかね", ui::kText, ui::kTextShadow);
        s.text(x + 72, y + 74, std::to_string(g_.money) + "もん", ui::kText, ui::kTextShadow);
        s.text(x + 16, y + 92, "ちびがみ", ui::kText, ui::kTextShadow);
        s.text(x + 80, y + 92, std::to_string(g_.party.size()) + "ひき", ui::kText, ui::kTextShadow);
        s.text(x + 16, y + 110, "しるし", ui::kText, ui::kTextShadow);
        {
            // 8つ そろっても はみでないよう、はばが たりなければ つぎの だんへ
            int bx = x + 72, by = y + 107;
            bool any = false;
            for (const auto& b : badges()) {
                if (!g_.beat(b.trainer)) continue;
                const int bw = Screen::textWidth(b.name) + 12;
                if (bx + bw > x + w - 10) {
                    bx = x + 72;
                    by += 17;
                }
                s.roundRect(bx, by, bw, 14, typeColor(b.type), mix(typeColor(b.type), 0, 6));
                s.text(bx + 6, by + 3, b.name, kWhite, kClear);
                bx += bw + 3;
                any = true;
            }
            if (!any) s.text(x + 72, y + 110, "まだ ない", hex(0x908880), kClear);
        }
        s.hline(x + 12, y + 142, w - 24, hex(0xD8C8B0));
        s.text(x + 16, y + 150, "A:おねがい てちょう  B:もどる", hex(0x808088), kClear);
    }

    // ------------------------------------------------------------ ばしょ移動
    void startWarp(Console& c, MapId to, int x, int y, Dir d, bool door = true) {
        if (door) c.audio().play(sfx::door());
        bannerNext_ = !door && !mapDef(to).indoor;
        warpTo_ = to;
        warpX_ = x;
        warpY_ = y;
        warpDir_ = d;
        fadeDir_ = +1;
        mode_ = Mode::Warp;
        chain_ = false;
    }

    void updateWarp(Console& c) {
        fade_ += fadeDir_ * 2;
        if (fadeDir_ > 0 && fade_ >= 16) {
            fade_ = 16;
            loadMap(warpTo_, warpX_, warpY_, warpDir_);
            satoArrive(true);
            autoSave(c);
            if (landT_ > 0) player_.dir = Dir::Down;
            if (bannerNext_) bannerT_ = 150;
            bannerNext_ = false;
            fadeDir_ = -1;
        } else if (fadeDir_ < 0 && fade_ <= 0) {
            fade_ = 0;
            if (landT_ > 0) {  // そらから おりてくる
                --landT_;
                return;
            }
            fadeDir_ = 0;
            mode_ = Mode::Walk;
            afterBattleEvent();
            if (mode_ == Mode::Walk) trialWelcome();
            if (mode_ == Mode::Walk) satoHello();
        }
    }

    // ------------------------------------------------------------ オートにっき
    // ばしょが かわる たびに、じぶんの たびにっきとは べつの ところに つける
    void autoSave(Console& c) {
        if (!g_.opt.autosave || !g_.has(kFlagGotStarter) || g_.map == MapId::Tower) return;
        g_.x = player_.x;
        g_.y = player_.y;
        g_.dir = player_.dir;
        saveGame(c, g_, kAutoKey);
        autoMarkT_ = 70;
    }
    void drawAutoMark(Screen& s) const {
        if (autoMarkT_ <= 0 || mode_ == Mode::Encounter) return;
        const int x = kScreenW - 22, y = 8;
        s.roundRect(x, y, 14, 14, hex(0xFFF8E8), hex(0x8A5A38));  // ちいさな てちょう
        s.vline(x + 3, y + 1, 12, hex(0xD04830));
        for (int i = 0; i < 3; ++i) {
            const int w = std::clamp((70 - autoMarkT_) / 4 - i * 4, 0, 6);
            if (w > 0) s.hline(x + 5, y + 4 + i * 3, w, hex(0x806850));
        }
    }

    // ------------------------------------------------------------ ひとっとび
    std::vector<FlySpot> flyList() const {
        std::vector<FlySpot> v;
        for (const auto& f : flySpots())
            if (g_.visited.test(static_cast<size_t>(f.map))) v.push_back(f);
        return v;
    }
    void updateFly(Console& c) {
        Input& in = c.input();
        const auto v = flyList();
        const int n = static_cast<int>(v.size());
        if (in.pressed(kB) || n == 0) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Menu;
            return;
        }
        if (n > 1 && (in.repeat(kUp) || in.repeat(kDown))) {
            flySel_ = (flySel_ + (in.repeat(kUp) ? n - 1 : 1)) % n;
            c.audio().play(uri::sfx::cursor());
        }
        if (!in.pressed(kA)) return;
        flyTo_ = v[static_cast<size_t>(flySel_)];
        c.audio().play(cry(rider()->species));
        flyT_ = 0;
        mode_ = Mode::Flying;
    }
    // のせてくれる ちびがみ: げんきな かぜタイプ (いなければ つかれている こ)
    const Chibi* rider() const {
        const Chibi* tired = nullptr;
        for (const auto& m : g_.party) {
            if (speciesDef(m.species).type != Type::Wind) continue;
            if (!m.fainted()) return &m;
            if (!tired) tired = &m;
        }
        return tired;
    }
    bool canFly() const { return g_.beat(kTrainerSoramaru); }
    void openFly() {
        const bool cave = g_.map == MapId::Mine || g_.map == MapId::Yomi || g_.map == MapId::Iwayado;
        if (!canFly()) return openTalk({"『かぜの しるし』を もらうと\nそらを とべるように なるよ。"});
        if (!rider()) return openTalk({"のせてくれる ちびがみが いない。", "かぜタイプの ちびがみを\nつれていこう。"});
        if (map_->indoor || cave) return openTalk({"そらの みえる ところで\nつかおう。"});
        mode_ = Mode::Fly;
        flySel_ = 0;
        const auto v = flyList();
        for (size_t i = 0; i < v.size(); ++i)
            if (v[i].map == g_.map) flySel_ = static_cast<int>(i);
    }
    static constexpr int kFlyRise = 64, kFlyEnd = 160;  // とびたつ → そらの たび
    void updateFlying(Console& c) {
        ++flyT_;
        if (flyT_ > kFlyRise && flyT_ < kFlyEnd && (c.input().pressed(kA) || c.input().pressed(kB))) flyT_ = kFlyEnd;  // とばす
        if (flyT_ < kFlyEnd) return;
        startWarp(c, flyTo_.map, flyTo_.x, flyTo_.y, Dir::Down, false);
        landT_ = 40;
    }
    // そらの たびを うつすか (くらく なるまで つづける)
    bool inSky() const { return (mode_ == Mode::Flying && flyT_ > kFlyRise) || (landT_ > 0 && fadeDir_ > 0); }
    void drawFlying(Screen& s, int camX, int camY) const {
        const Chibi* m = rider();
        if (!m) return;
        const int x = player_.px() - camX, y = player_.py() - camY;
        const bool land = landT_ > 0;
        // のぼる: だんだん はやく / おりる: だんだん ゆっくり
        const int rise = std::max(0, flyT_ - 26);
        const int up = land ? landT_ * landT_ / 6 : rise * rise / 5;
        const int flap = static_cast<int>(std::lround(2 * std::sin(frame_ * 0.45)));
        const int sx = std::max(6, 26 - up / 8);  // かげ
        s.blendRect(x + 8 - sx / 2, y + 12, sx, 4, hex(0x203028), 6);
        if (!land && flyT_ < 12) {  // ぽんっと あらわれる
            drawPerson(s, Look::Hero, Dir::Down, 0, x, y - 4);
            s.roundRect(x + 8 - flyT_, y + 4 - flyT_ / 2, flyT_ * 2 + 1, flyT_ + 1, kWhite, hex(0xC8E8F0));
            return;
        }
        const int by = y - 14 - up + (up > 0 ? flap : 0);
        drawChibi(s, m->species, x - 8, by, 1, false, kClear, 1 << 20, m->kira);
        const int hop = land ? 0 : std::max(0, 8 - std::abs(flyT_ - 19));
        drawPerson(s, Look::Hero, Dir::Down, 0, x, by - 13 - hop);
        for (int i = 0; i < 4 && up > 0; ++i) {  // かぜの すじ
            const int t = (static_cast<int>(frame_) * 2 + i * 11) % 44;
            s.vline(x - 14 + i * 14, by + 24 + t / 2, 8, hex(0xE8FAFF));
        }
    }
    // くもの うえを とんでいく
    void drawSky(Screen& s) const {
        const Chibi* m = rider();
        if (!m) return;
        const bool night = g_.tod == Tod::Night, eve = g_.tod == Tod::Evening;
        s.gradientV(0, 0, kScreenW, kScreenH, night ? hex(0x101838) : eve ? hex(0x7868A8) : hex(0x58A8E8), night ? hex(0x405890) : eve ? hex(0xF8B078) : hex(0xD0F0F8));
        const int t = static_cast<int>(frame_);
        if (night)
            for (int i = 0; i < 30; ++i) s.pset((i * 53 + 17) % kScreenW, (i * 37 + 5) % 200, hex(0xF8F0C8));
        const Color c0 = night ? hex(0x8898C0) : eve ? hex(0xFFE0D0) : hex(0xFFFFFF), c1 = night ? hex(0x6878A8) : eve ? hex(0xE8B0B0) : hex(0xC8E0F0);
        auto cloud = [&](int x, int y, int w) {
            s.roundRect(x, y, w, w / 4, c1, c1);
            s.roundRect(x + w / 5, y - w / 7, w / 2, w / 3, c0, c0);
            s.roundRect(x, y - 2, w, w / 4, c0, c0);
        };
        for (int i = 0; i < 4; ++i) cloud(280 - (t * 2 + i * 83) % 330, 48 + i * 52, 34 + i * 4);
        for (int i = 0; i < 9; ++i) {  // かぜの すじ
            const int x = 260 - (t * 9 + i * 71) % 320;
            s.hline(x, 40 + (i * 47) % 200, 24, c0);
        }
        const int bx = kScreenW / 2 - 32, by = 118 + static_cast<int>(std::lround(7 * std::sin(t * 0.09)));
        drawChibi(s, m->species, bx, by, 2, false, kClear, 1 << 20, m->kira);
        drawPersonBig(s, Look::Hero, bx + 16, by - 26, 2, false);
        for (int i = 0; i < 4; ++i) cloud(300 - (t * 5 + i * 97) % 400, 226 + i * 17, 64 + i * 12);
        const std::string l = std::string(mapDef(flyTo_.map).name) + "へ！";
        const int w = Screen::textWidth(l) + 28;
        ui::window(s, (kScreenW - w) / 2, 14, w, 28);
        s.text((kScreenW - w) / 2 + 14, 24, l, ui::kText, ui::kTextShadow);
    }
    void drawFly(Screen& s) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0x78B8E8), hex(0xC8E8F8));
        for (int i = 0; i < 5; ++i) {  // ながれる くも
            const int x = static_cast<int>((frame_ / 3 + static_cast<uint32_t>(i) * 67) % 300) - 40;
            s.roundRect(x, 30 + i * 55, 38, 9, hex(0xE8F6FF), hex(0xE8F6FF));
            s.roundRect(x + 9, 25 + i * 55, 16, 9, hex(0xE8F6FF), hex(0xE8F6FF));
        }
        s.text(12, 8, "ひとっとび ー どこへ いく？", kWhite, hex(0x3878A8));
        const auto v = flyList();
        const int n = static_cast<int>(v.size());
        // ひだり: いきさき
        ui::window(s, 4, 22, 104, 10 * 18 + 18);
        constexpr int kRows = 10;
        const int top = std::clamp(flySel_ - kRows / 2, 0, std::max(0, n - kRows));
        for (int i = top; i < n && i < top + kRows; ++i) {
            const int y = 33 + (i - top) * 18;
            if (i == flySel_) {
                s.fillRect(10, y - 3, 92, 15, hex(0xF8E0B0));
                ui::cursor(s, 13, y, frame_);
            }
            const FlySpot& f = v[static_cast<size_t>(i)];
            s.text(24, y, mapDef(f.map).name, f.town ? ui::kText : hex(0x3C7848), kClear);
        }
        if (top > 0) s.text(50, 23, "▲", ui::kAccent, kClear);
        if (top + kRows < n) s.text(50, 210, "▼", ui::kAccent, kClear);
        // みぎ: ちず
        const int mx = 112, my = 22, mw = kScreenW - mx - 4, mh = 198;
        ui::window(s, mx, my, mw, mh);
        s.fillRect(mx + 6, my + 6, mw - 12, mh - 12, hex(0xD8ECC0));
        auto px = [&](MapPos p) { return mx + 14 + p.x * (mw - 28) / 100; };
        auto py = [&](MapPos p) { return my + 10 + p.y * (mh - 24) / 100; };
        static const MapId links[][2] = {
            {MapId::Town, MapId::Sato}, {MapId::Town, MapId::Route1}, {MapId::Route1, MapId::Forest}, {MapId::Forest, MapId::Kawase}, {MapId::Kawase, MapId::Inaho},
            {MapId::Inaho, MapId::Hinomoto}, {MapId::Hinomoto, MapId::FireMt}, {MapId::FireMt, MapId::Pass}, {MapId::Pass, MapId::Narukami},
            {MapId::Narukami, MapId::Mine}, {MapId::Mine, MapId::Tatara}, {MapId::Tatara, MapId::Kazahaya}, {MapId::Kazahaya, MapId::Shirayuki},
            {MapId::Shirayuki, MapId::Yukimi}, {MapId::Kazahaya, MapId::Tsumuji}, {MapId::Tsumuji, MapId::Tsukimi}, {MapId::Tsukimi, MapId::Lake},
            {MapId::Lake, MapId::Yomi}, {MapId::Tsukimi, MapId::Asahi}, {MapId::Asahi, MapId::Kakehashi}, {MapId::Kakehashi, MapId::Iwayado},
            {MapId::Iwayado, MapId::Takama}};
        auto been = [&](MapId m) { return g_.visited.test(static_cast<size_t>(m)); };
        for (const auto& l : links) {
            const MapPos a = worldPos(l[0]), b = worldPos(l[1]);
            const bool on = been(l[0]) && been(l[1]);
            for (int k = 0; k <= 24; ++k) {
                if (!on && k % 4 > 1) continue;
                s.fillRect((px(a) * (24 - k) + px(b) * k) / 24, (py(a) * (24 - k) + py(b) * k) / 24, 2, 2, on ? hex(0xC89860) : hex(0xB8CCA0));
            }
        }
        for (int m = 0; m < static_cast<int>(MapId::Count); ++m) {
            const MapPos p = worldPos(static_cast<MapId>(m));
            if (p.x < 0 || mapDef(static_cast<MapId>(m)).indoor || !been(static_cast<MapId>(m))) continue;
            const bool town = std::any_of(v.begin(), v.end(), [&](const FlySpot& f) { return f.town && static_cast<int>(f.map) == m; });
            if (town) s.roundRect(px(p) - 3, py(p) - 3, 8, 8, hex(0xE86040), hex(0x803020));
            else s.roundRect(px(p) - 2, py(p) - 2, 6, 6, hex(0x58B868), hex(0x285830));
        }
        if (n > 0) {
            const MapPos p = worldPos(v[static_cast<size_t>(flySel_)].map);
            const int r = 6 + static_cast<int>(frame_ / 10 % 3);
            s.rect(px(p) + 1 - r, py(p) + 1 - r, r * 2, r * 2, hex(0xFFFFFF));
            s.rect(px(p) - r, py(p) - r, r * 2 + 2, r * 2 + 2, ui::kAccent);
        }
        if (const MapPos p = worldPos(g_.map); p.x >= 0 && (frame_ / 16) % 2) {
            s.text(px(p) - 3, py(p) - 14, "▼", hex(0x2860C0), kWhite);
        }
        ui::window(s, 4, 226, kScreenW - 8, 58);
        if (const Chibi* m = rider()) {
            drawChibi(s, m->species, 196, 238 + static_cast<int>(frame_ / 16 % 2), 1, false, kClear, 1 << 20, m->kira);
            s.text(16, 238, std::string(m->name()) + "に のって\nそらを ひとっとび！", ui::kText, kClear, 16);
        }
        s.text(16, 270, "A:とぶ  B:もどる", hex(0x808088), kClear);
    }

    // ------------------------------------------------------------ せってい
    static constexpr int kOptCount = 6;
    int* optValue(int i, int& hi) {
        int* const p[kOptCount] = {&g_.opt.text, &g_.opt.battle, &g_.opt.run, &g_.opt.autosave, &g_.opt.bgm, &g_.opt.se};
        static const int his[kOptCount] = {2, 1, 1, 1, 3, 3};
        hi = his[i];
        return p[i];
    }
    void updateOption(Console& c) {
        Input& in = c.input();
        if (in.repeat(kUp) || in.repeat(kDown)) {
            optSel_ = (optSel_ + (in.repeat(kUp) ? kOptCount - 1 : 1)) % kOptCount;
            c.audio().play(uri::sfx::cursor());
        }
        if (in.pressed(kB) || in.pressed(kStart)) {
            c.audio().play(uri::sfx::cancel());
            mode_ = Mode::Menu;
            return;
        }
        const int d = in.pressed(kLeft) ? -1 : in.pressed(kRight) || in.pressed(kA) ? 1 : 0;
        if (d == 0) return;
        int hi = 1;
        int* v = optValue(optSel_, hi);
        *v = (*v + d + hi + 1) % (hi + 1);
        applyOptions(c, g_.opt);
        c.audio().play(uri::sfx::confirm());
    }
    void drawOption(Screen& s) const {
        s.gradientV(0, 0, kScreenW, kScreenH, hex(0xD8E8D0), hex(0xA8C8A8));
        s.text(12, 8, "せってい", hex(0x386048), hex(0xF0F8E8));
        static const char* const label[kOptCount] = {"もじの はやさ", "バトルの はやさ", "いつも はしる", "オートにっき", "おんがく", "こうかおん"};
        static const char* const val[4][3] = {{"ゆっくり", "ふつう", "いっき"}, {"ふつう", "はやい", ""}, {"しない", "する", ""}, {"しない", "する", ""}};
        static const char* const help[kOptCount] = {
            "はなしの もじが でる はやさ。", "たたかいの うごきを\nはやく する。", "ボタンを おさなくても はしる。\n(Bを おすと あるく)",
            "ばしょが かわる たびに じどうで\nつける。じぶんの にっきは のこる。", "きょくの おおきさ。", "ボタンや わざの おとの\nおおきさ。"};
        const int vals[kOptCount] = {g_.opt.text, g_.opt.battle, g_.opt.run, g_.opt.autosave, g_.opt.bgm, g_.opt.se};
        ui::window(s, 4, 22, kScreenW - 8, kOptCount * 24 + 18);
        for (int i = 0; i < kOptCount; ++i) {
            const int y = 36 + i * 24;
            const bool on = i == optSel_;
            if (on) {
                s.fillRect(10, y - 6, kScreenW - 20, 20, hex(0xF8E0B0));
                ui::cursor(s, 14, y, frame_);
            }
            s.text(26, y, label[i], ui::kText, kClear);
            if (i < 4) {
                const std::string t = val[i][vals[i]];
                const int cx = 184 - Screen::textWidth(t) / 2;
                s.text(cx, y, t, on ? ui::kAccent : hex(0x6A7A70), kClear);
            } else {
                for (int k = 0; k < 3; ++k) s.fillRect(166 + k * 14, y + 6 - k * 3, 10, 3 + k * 3, k < vals[i] ? hex(0x58A868) : hex(0xD0D0C8));
                if (vals[i] == 0) s.text(170, y, "なし", hex(0x908880), kClear);
            }
            if (on) {
                s.text(142, y, "←", hex(0xA08868), kClear);
                s.text(218, y, "→", hex(0xA08868), kClear);
            }
        }
        ui::window(s, 4, 222, kScreenW - 8, 58);
        s.text(16, 232, help[optSel_], ui::kText, kClear, 15);
        s.text(16, 264, "←→:かえる  B:もどる", hex(0x808088), kClear);
    }

    // ------------------------------------------------------------ 描画
    void drawActor(Screen& s, const Actor& a, int camX, int camY) const {
        const int x = a.px() - camX;
        const int y = a.py() - camY;
        if (a.jumping) s.blendRect(x + 3, y + 13, 10, 2, 0, 6);
        drawPerson(s, a.look, a.dir, a.step(), x, y - a.lift());
    }

    // つよい あいて: ななめの おびが はしって、かおが せまってくる
    void drawCutIn(Screen& s) const {
        const BattleSetup& b = pendingBattle_;
        const int t = encT_ - 16;
        const bool legend = b.kind == BattleKind::Legend;
        const int close = std::min(kScreenH / 2, t * 12);
        const Color dark = mix(b.color, 0, 11), mid = mix(b.color, 0, 4);
        const int mid0 = kScreenH / 2 - 62, mid1 = kScreenH / 2 + 62;
        s.fillRect(0, 0, kScreenW, std::min(close, mid0), hex(0x08080C));
        s.fillRect(0, kScreenH - std::min(close, kScreenH - mid1), kScreenW, kScreenH, hex(0x08080C));
        if (close < mid0) return;
        for (int y = mid0; y < mid1; ++y)
            for (int x = 0; x < kScreenW; ++x) {
                const int k = (x + y / 2 + t * 6) % 48;
                s.pset(x, y, k < 24 ? mid : k < 28 ? b.color : dark);
            }
        s.fillRect(0, mid0, kScreenW, 3, kWhite);
        s.fillRect(0, mid1 - 3, kScreenW, 3, kWhite);
        const int in = std::max(0, 30 - t) * 8;  // すべりこむ
        if (legend) {
            const SpeciesId sp = b.enemies[0].species;
            const bool shine = t > 30 && t < 40;
            drawChibi(s, sp, 56 + in, mid0 - 4, 4, false, t < 40 ? (shine ? kWhite : hex(0x101018)) : kClear);
        } else {
            drawPersonBig(s, b.trainerLook, 138 + in, mid0 + 18, 5, false);
            drawPersonBig(s, Look::Hero, 18 - in, mid0 + 18, 5, true);
            if (t > 32) s.bigText(kScreenW / 2 - Screen::textWidth("VS") * 3 / 2, kScreenH / 2 - 14, "VS", kWhite, hex(0x101018), 3);
        }
        if (t > 32) {
            // 「かんぬしの ミズキ」→ かたがき (ちいさく) と なまえ (おおきく)
            std::string n = legend ? std::string(b.enemies[0].name()) : b.trainerName;
            std::string head = legend ? "でんせつの ちびがみ" : "";
            if (const size_t sp = n.rfind(' '); sp != std::string::npos) {
                head = n.substr(0, sp);
                n = n.substr(sp + 1);
            }
            const Color shade = mix(b.color, 0, 6);
            s.text((kScreenW - Screen::textWidth(head)) / 2, mid1 + 12, head, hex(0xFFE8B0), shade);
            s.bigText((kScreenW - Screen::textWidth(n) * 3) / 2, mid1 + 28, n, kWhite, shade, 3);
        }
        if (t < 4 || t > 74) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, t < 4 ? 10 : std::min(16, (t - 74) * 4));
    }

    void drawBanner(Screen& s) const {
        if (bannerT_ <= 0) return;
        // 左上から すべりおりる 木の ふだ
        const int t = 150 - bannerT_;
        int slide = 0;
        if (t < 12) slide = (12 - t) * 3;
        else if (bannerT_ < 12) slide = (12 - bannerT_) * 3;
        const std::string name = expandName(map_->name, g_.name);
        const int w = Screen::textWidth(name) + 28;
        const int y = 4 - slide;
        s.roundRect(4, y, w, 26, hex(0xE8C890), hex(0x5A3420));
        s.hline(6, y + 1, w - 4, hex(0xF8E4B8));
        s.hline(6, y + 23, w - 4, hex(0xB89058));
        s.text(18, y + 9, name, hex(0x4A2C18), hex(0xF8E0B0));
    }

    GameState g_;
    bool showBanner_;
    FieldEvent event_ = FieldEvent::None;
    Action pendingAction_ = Action::None;
    int pendingLegend_ = -1;
    bool legendHere(const LegendDef& L) const {
        return !legendGone(g_, L.bit) && (!L.show || L.show(g_));
    }
    bool askedLast_ = false;
    BattleSetup pendingBattle_;
    int spotT_ = 0, pendingTrainer_ = 0;
    Look pendingTrainerLook_ = Look::Kid;
    int shopSel_ = 0, shopQty_ = 1, shopNoteT_ = 0;
    bool shopQtyMode_ = false;
    std::string shopNote_;
    std::tm now_{};
    bool firstNight_ = false;
    bool gotSound_ = false;
    int cardPage_ = 0, noteTop_ = 0;
    int autoMarkT_ = 0, flySel_ = 0, flyT_ = 0, landT_ = 0, optSel_ = 0;
    FlySpot flyTo_{};
    int zukanFilter_ = 0;   // 0 ぜんぶ / 1 まだ なかまでない / 2 なかま
    bool zukanWhere_ = false;
    uint32_t steps_ = 0;
    int detSel_ = 0, petT_ = 0, charmSel_ = 0;
    bool petUp_ = false, charmPick_ = false, naming_ = false;
    std::string petLine_;
    NameEntry name_;
    int encT_ = 0, sleepT_ = 0, chooseSel_ = 0, partySel_ = 0, bagSel_ = 0, partyNoteT_ = 0;
    bool partyForItem_ = false;
    int partyItem_ = 0;           // つかう くすり (ItemId)
    bool partyItemDone_ = false;  // さいごの 1つを つかった
    std::string partyNote_;
    bool bannerNext_ = false;
    bool zukanKira_ = true;
    const MapDef* map_ = nullptr;
    Actor player_;
    std::vector<Actor> npcs_;
    TrialState trial_;
    SatoLife sato_;
    SatoMenu satoMenu_;
    SatoOut satoOut_;
    Lines satoLines_;                   // さとの あさの しらせ
    std::vector<BuildingDef> houses_;   // いまの マップの たてもの
    int satoBump_ = 0, satoNightT_ = 0;
    bool satoStormNight_ = false;
    DrumGame drum_;
    int drumStage_ = 0;
    MessageBox msg_;
    Mode mode_ = Mode::Walk;
    After after_ = After::None;
    uint32_t frame_ = 0;
    uint32_t rng_ = 0x2545F491u;
    bool chain_ = false;
    int turnT_ = 0;
    int bumpT_ = 0;
    int menuSel_ = 0;
    Pop pop_;
    int swapFrom_ = -1;  // なかま がめんで いれかえる もとの こ (-1 = いれかえ ちゅう でない)
    int boxSort_ = 0;  // 0 そのまま / 1 ばんごう / 2 つよい
    int boxCol_ = 0, boxSel_[2] = {0, 0}, boxTop_ = 0;
    bool releaseFromParty_ = true;
    int releaseIdx_ = 0;
    int zukanSel_ = 0, zukanTop_ = 0;
    int bannerT_ = 0;
    int exclaimT_ = 0;
    int exclaimNpc_ = -1;
    int fade_ = 0;
    int fadeDir_ = 0;
    MapId warpTo_ = MapId::Town;
    int warpX_ = 0, warpY_ = 0;
    Dir warpDir_ = Dir::Down;
};

}  // namespace

std::unique_ptr<Scene> makeField(const GameState& g, bool showBanner, FieldEvent ev) {
    return std::make_unique<FieldScene>(g, showBanner, ev);
}

}  // namespace uri::rpg
