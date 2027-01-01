// DEEP OTHELLO の 画面と 進行。
#pragma once
#include "../../core/console.h"
#include "ai.h"
#include "match.h"
#include "ocean.h"
#include "save.h"
#include "view.h"

namespace uri::othello {

inline constexpr const char* kTitle = "DEEP OTHELLO";

enum class Page { Title, Match };
enum class Overlay { None, Pause, Awaken, Result };
enum TitleRow { RowMode, RowLevel, RowSide, RowStart, kTitleRows };
enum PauseRow { PauseResume, PauseHints, PauseRestart, PauseMenu, kPauseRows };

class Game final : public Scene {
public:
    void enter(Console& c) override;
    void update(Console& c) override;
    void draw(Console& c, Screen& s) override;

    // テストから みえるように 状態は 公開しておく
    Progress progress;
    Page page = Page::Title;
    Overlay overlay = Overlay::None;
    Match match;
    BoardView view;
    Ocean ocean;
    int row = RowStart, menu = 0, cursor = 19;

    bool cpuTurn() const { return !match.over && !progress.twoPlayers && match.turn != progress.human; }
    bool diving() const { return dive_ > 0; }

private:
    void titleInput(Console& c);
    void matchInput(Console& c);
    void pauseInput(Console& c);
    void resultInput(Console& c);
    void think(Console& c);
    void play(Console& c, int cell);
    void finish(Console& c);
    void startMatch(Console& c);
    void diveTo(Console& c, Page next);
    void jump(Console& c, int step);
    void openPause(Console& c);
    void save(Console& c) const { c.saveData(kSaveKey, progress.encode()); }

    void drawTitle(Screen& s) const;
    void drawMatch(Screen& s) const;
    void drawScore(Screen& s, Side side) const;
    void drawMenu(Screen& s, int y, std::initializer_list<std::string> items) const;
    void drawResult(Screen& s) const;
    void drawAwaken(Screen& s) const;
    void drawDive(Screen& s) const;

    Thinker thinker_;
    bool thinking_ = false;
    int waited_ = 0;              // CPU が かんがえはじめてからの フレーム
    int toast_ = 0;               // 「パス」の のこり 表示
    Side toastSide_ = Dark;
    int after_ = 0;               // 終局 / 覚醒 からの フレーム
    bool awakening_ = false;      // この きょくで ぬしが めざめた
    int dive_ = 0;                // 画面きりかえの のこり フレーム
    Page next_ = Page::Title;
    int angler_ = 0, knocks_ = 0, knockTime_ = 0;  // かくし: アンコウ
    uint32_t rng_ = 1;
};

}  // namespace uri::othello
