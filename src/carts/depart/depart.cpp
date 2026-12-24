// よふかしデパート: がめんの ながれと そうさ
#include <algorithm>
#include <sstream>
#include <tuple>

#include "../../core/art.h"
#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "book.h"
#include "sound.h"
#include "view.h"

namespace uri::depart {
namespace {
using namespace view;

constexpr auto kTitle = "よふかしデパート";
constexpr auto kBookKey = "depart.book";
constexpr auto kRunKey = "depart.run";

constexpr const char* kIntro[] = {
    "デパートの ベンチで うとうと…\n\nめを さますと あたりは\nまっくら だった。",
    "「へいてん」の ふだ。\nおりた シャッター。\n\n…ガサッ。\nだれも いないのに なにかが うごく。",
    "たなの エビフライが\nぴょこんと おきあがった!\n\n「あそぼう! あそぼう!」",
    "どうやら こんやは しょうひんが\nみんな めを さます よる らしい。\n\nいちばん うえの おくじょうを\nめざそう!"};
constexpr const char* kEnding[] = {
    "おおどけいの はりが とまり\nデパートは しずかに なった。",
    "「…おわらせたく なかったのです。\nあさに なれば みんな ばらばら。\nだれの こえも きこえなく なる」",
    "きみは ポケットから あんパンを\nだして はんぶんに わった。\n\n「じゃあ さいごに\nいっしょに たべよう」",
    "ボーン…\n\n50ねんで いちばん やさしい\nかねの おと。\nしょうひんたちが あつまって\nみんなで あさを まった。",
    "あさ。\nデパートは やくめを おえた。\n\nきみの へやには いま\nちいさな とけいが ひとつ ある。",
    "よふかしを すると とけいは\nちいさく ボーンと なる。\n\n「おやすみなさい。\n また あした」\n\n        おしまい"};

enum class Mode { Title, Kit, Story, News, Play, Bag, Action, Aim, Combine, Shop, Perk, Map, Pause, Help, Result, Book };

class Play final : public Scene {
public:
    void enter(Console& c) override {
        book_.decode(c.loadData(kBookKey));
        toTitle(c);
    }

    void update(Console& c) override {
        ++t_;
        con_ = &c;
        auto& a = c.audio();
        if (wipe_ > 0) {
            if (--wipe_ == 16) afterWipe(c);
            return;
        }
        for (auto& l : live_)
            if (l.f.type == Fx::Sound && l.t0 == t_) a.play(sound::make(l.f.snd));
        std::erase_if(live_, [&](const Live& l) { return t_ - l.t0 > 40; });
        if (dirty_ && t_ % 24 == 0 && mode_ != Mode::Title) store(c);
        switch (mode_) {
            case Mode::Title: title(c); break;
            case Mode::Kit: kit(c); break;
            case Mode::Story: story(c); break;
            case Mode::News: news(c); break;
            case Mode::Play: play(c); break;
            case Mode::Bag: bagMenu(c); break;
            case Mode::Action: action(c); break;
            case Mode::Aim: aim(c); break;
            case Mode::Combine: combining(c); break;
            case Mode::Shop: shop(c); break;
            case Mode::Perk: perk(c); break;
            case Mode::Map:
                if (c.input().pressed(kSelect | kA | kB | kStart)) mode_ = Mode::Play;
                break;
            case Mode::Pause: pause(c); break;
            case Mode::Help:
                if (c.input().pressed(kLeft)) helpPage_ = (helpPage_ + 2) % 3;
                if (c.input().pressed(kRight | kA)) helpPage_ = (helpPage_ + 1) % 3;
                if (c.input().pressed(kB | kStart)) mode_ = back_;
                break;
            case Mode::Result: result(c); break;
            case Mode::Book: bookPages(c); break;
        }
    }

    void draw(Console&, Screen& s) override {
        switch (mode_) {
            case Mode::Title: drawTitle(s); break;
            case Mode::Kit: drawKit(s); break;
            case Mode::Story: drawStory(s); break;
            case Mode::Book: drawBook(s); break;
            case Mode::Help:
                if (back_ == Mode::Title) facade(s, t_, 0);
                else drawGame(s);
                drawHelp(s);
                break;
            default: drawGame(s); break;
        }
        if (wipe_ > 0) {  // シャッターが おりて あがる
            const int k = wipe_ > 16 ? (32 - wipe_) : wipe_;
            const int h = 288 * k / 16;
            for (int y = 0; y < h; ++y) s.hline(0, y, 240, y % 12 < 2 ? hex(0x383860) : y % 12 < 4 ? hex(0x707098) : hex(0x505078));
            s.fillRect(0, h - 4, 240, 6, ink);
        }
    }

private:
    Game g_;
    Book book_;
    Console* con_ = nullptr;
    Mode mode_ = Mode::Title, back_ = Mode::Title;
    std::vector<Live> live_;
    int t_ = 0, acted_ = -100, animEnd_ = 0, moveLen_ = 8, fresh_ = 0;
    int wipe_ = 0, next_ = 0;  // next_: シャッターの むこうで すること
    int cur_ = 0, sub_ = 0, slot_ = 0, page_ = 0, helpPage_ = 0, kit_ = 0, typed_ = 0;
    int dash_ = -1, bookTab_ = 0;
    bool walking_ = false, dirty_ = false, hasRun_ = false, daily_ = false, hard_ = false, ending_ = false;
    uint32_t newRecipes_ = 0;
    std::vector<int> menu_;
    std::string notice_;

    void sfxOf(Snd s) { con_->audio().play(sound::make(s)); }

    // ------------------------------------------------------------ セーブ
    void store(Console& c) {
        c.saveData(kRunKey, g_.phase == Phase::Play ? g_.encode() : "");
        dirty_ = false;
        merge(c);
    }
    void merge(Console& c) {
        Book b = book_;
        b.recipes |= g_.bookRecipes, b.foes |= g_.bookFoes;
        if (!g_.daily) b.best = std::max(b.best, g_.floor);
        if (g_.daily && b.day == g_.daily) b.dayBest = std::max(b.dayBest, g_.floor);
        if (b.encode() != book_.encode()) book_ = b, c.saveData(kBookKey, book_.encode());
    }
    void toTitle(Console& c) {
        mode_ = Mode::Title;
        cur_ = 0, live_.clear();
        Game probe;
        hasRun_ = probe.decode(c.loadData(kRunKey));
        dirty_ = false;
        c.audio().playMusic(&sound::title);
        buildMenu();
    }
    static int today(Console& c) {
        const std::tm n = c.localTime();
        return (n.tm_year + 1900) * 10000 + (n.tm_mon + 1) * 100 + n.tm_mday;
    }
    uint32_t seed(Console& c) const {
        const std::tm n = c.localTime();
        return static_cast<uint32_t>(n.tm_yday * 86400 + n.tm_hour * 3600 + n.tm_min * 60 + n.tm_sec) * 2654435761u + c.frame() * 2246822519u + static_cast<uint32_t>(t_);
    }

    // ------------------------------------------------------------ タイトル
    enum { Resume, New, Daily, Hard, BookItem, HelpItem, Home };
    void buildMenu() {
        menu_.clear();
        if (hasRun_) menu_.push_back(Resume);
        menu_.push_back(New), menu_.push_back(Daily);
        if (book_.clears) menu_.push_back(Hard);
        for (int i : {BookItem, HelpItem, Home}) menu_.push_back(i);
    }
    void home(Console& c) {
        const auto& carts = c.cartridges();
        int i = 0;
        for (size_t k = 0; k < carts.size(); ++k)
            if (carts[k]->title() == kTitle) i = static_cast<int>(k);
        c.goToMenu(i);
    }
    bool list(int n, int& v) {
        auto& in = con_->input();
        const int d = (in.repeat(kDown) ? 1 : 0) - (in.repeat(kUp) ? 1 : 0);
        if (!d || n <= 0) return false;
        v = (v + d + n) % n;
        con_->audio().play(sfx::cursor());
        return true;
    }
    void title(Console& c) {
        auto& in = c.input();
        list(static_cast<int>(menu_.size()), cur_);
        if (!in.pressed(kA | kStart)) return;
        c.audio().play(sfx::confirm());
        switch (menu_[static_cast<size_t>(cur_)]) {
            case Resume:
                if (g_.decode(c.loadData(kRunKey))) next_ = 1, wipe_ = 32;
                else toTitle(c);
                break;
            case New: daily_ = hard_ = false, mode_ = Mode::Kit; break;
            case Hard: daily_ = false, hard_ = true, mode_ = Mode::Kit; break;
            case Daily: daily_ = true, hard_ = false, kit_ = 0, next_ = 2, wipe_ = 32; break;
            case BookItem: mode_ = Mode::Book, bookTab_ = 0, sub_ = 0; break;
            case HelpItem: mode_ = Mode::Help, back_ = Mode::Title, helpPage_ = 0; break;
            case Home: home(c); break;
        }
    }
    bool unlocked(int k) const { return k == 0 || (k == 1 && book_.best >= 4) || (k == 2 && book_.best >= 7) || (k == 3 && book_.clears); }
    void kit(Console& c) {
        auto& in = c.input();
        list(4, kit_);
        if (in.pressed(kB)) mode_ = Mode::Title;
        if (in.pressed(kA | kStart)) {
            if (!unlocked(kit_)) return c.audio().play(sfx::buzz());
            c.audio().play(sfx::confirm());
            next_ = 2, wipe_ = 32;
        }
    }
    void afterWipe(Console& c) {
        live_.clear();
        dash_ = -1, walking_ = false;
        acted_ = -100, animEnd_ = 0;
        if (next_ == 0) {  // うえの かいへ
            g_.climb();
            if (g_.phase == Phase::Play) announce(c);
        } else if (next_ == 1) {
            resumeRun(c);
        } else if (next_ == 2) {
            const int day = today(c);
            g_.start(daily_ ? static_cast<uint32_t>(day) * 2654435761u : seed(c), kit_, hard_);
            newRecipes_ = book_.recipes;
            ++book_.runs;
            if (daily_) {
                g_.daily = day;
                if (book_.day != day) book_.day = day, book_.dayBest = 0;
            }
            c.saveData(kBookKey, book_.encode());
            if (book_.runs == 1) {
                mode_ = Mode::Story, ending_ = false, page_ = typed_ = 0;
                return;
            }
            announce(c);
        } else if (next_ == 3) {
            toTitle(c);
        } else if (next_ == 4) {
            mode_ = Mode::Story, ending_ = true, page_ = typed_ = 0;
            c.audio().playMusic(&sound::dawn);
        } else if (next_ == 5) {
            announce(c);
        } else if (next_ == 6) {  // エレベーターけん
            g_.use(slot_, 0);
            announce(c);
        }
    }
    void resumeRun(Console& c) {
        mode_ = Mode::Play;
        fresh_ = 0;
        newRecipes_ = book_.recipes;
        g_.log = {"つづきから はじめよう"};
        c.audio().playMusic(sound::forFloor(g_.floor));
    }
    void announce(Console& c) {
        mode_ = Mode::News, typed_ = 0;
        fresh_ = 0;
        c.audio().playMusic(sound::forFloor(g_.floor));
        c.audio().play(sound::chime());
        store(c);
    }
    void news(Console& c) {
        const int all = letters(::uri::depart::news[g_.floor]);
        if (t_ % 2 == 0 && typed_ < all) ++typed_;
        if (c.input().pressed(kA | kB | kStart)) {
            if (typed_ < all) typed_ = all;
            else mode_ = Mode::Play, walking_ = false;
        }
    }
    static int letters(std::string_view m) {
        int n = 0;
        for (size_t i = 0; i < m.size(); ++n) nextCodepoint(m, i);
        return n;
    }
    static std::string_view upto(std::string_view m, int n) {
        size_t i = 0;
        while (i < m.size() && n-- > 0) nextCodepoint(m, i);
        return m.substr(0, i);
    }
    void story(Console& c) {
        const char* const* pages = ending_ ? kEnding : kIntro;
        const int count = ending_ ? 6 : 4, all = letters(pages[page_]);
        if (t_ % 3 == 0 && typed_ < all) ++typed_;
        auto& in = c.input();
        if (in.pressed(kStart) && !ending_) page_ = count - 1, typed_ = all;
        else if (!in.pressed(kA)) return;
        else if (typed_ < all) { typed_ = all; return; }
        if (++page_ < count) { typed_ = 0; return; }
        page_ = count - 1;
        if (ending_) mode_ = Mode::Result, cur_ = 0;
        else next_ = 5, wipe_ = 32;
    }

    // ------------------------------------------------------------ ぼうけん
    void acted(bool quick = false) {
        // えんしゅつを ならべる
        acted_ = t_;
        moveLen_ = quick ? 2 : 8;
        animEnd_ = t_ + (quick ? std::max(2, g_.clock - 6) : g_.clock);
        for (auto& f : g_.fx) {
            if (quick && f.type == Fx::Sound && f.snd == Snd::Step && g_.turns % 3) continue;
            live_.push_back({f, t_ + 1 + f.at});
        }
        g_.fx.clear();
        dirty_ = true;
    }
    // こうどうの まえに よぶ。ログの どこからが あたらしいか おぼえる
    size_t mark() {
        while (g_.log.size() > 20) g_.log.erase(g_.log.begin());
        fresh_ = static_cast<int>(g_.log.size());
        return g_.log.size();
    }
    void play(Console& c) {
        auto& in = c.input();
        if (t_ < animEnd_) return;
        if (g_.phase != Phase::Play) {
            if (t_ < animEnd_ + 70) {
                if (t_ == animEnd_ + 1) {
                    c.audio().stopMusic();
                    if (g_.phase == Phase::Dead) c.audio().play(sound::over());
                }
                return;
            }
            finishRun(c);
            return;
        }
        if (g_.pending) {
            mode_ = Mode::Perk, cur_ = 0, sub_ = t_;
            return;
        }
        if (dash_ >= 0) return dashOn();
        if (in.pressed(kB)) { mode_ = Mode::Bag, cur_ = std::min(cur_, std::max(0, static_cast<int>(g_.bag.size()) - 1)); notice_.clear(); return; }
        if (in.pressed(kStart)) { mode_ = Mode::Pause, sub_ = 0; return; }
        if (in.pressed(kSelect)) { mode_ = Mode::Map; return; }
        if (in.pressed(kL) || (in.held(kL) && !g_.threatened() && t_ % 4 == 0)) {
            mark();
            g_.rest();
            acted(true);
            return;
        }
        if (in.pressed(kA)) {
            const int nx = g_.x + DX[g_.face], ny = g_.y + DY[g_.face];
            if (g_.at(g_.x, g_.y) == Stairs) {
                next_ = 0, wipe_ = 32;
                sfxOf(Snd::Stairs);
            } else if ((nx == g_.shopX && ny == g_.shopY) || g_.foeAt(nx, ny)) {
                step(g_.face, false);
            }
            return;
        }
        static constexpr uint16_t keys[4] = {kDown, kUp, kLeft, kRight};
        for (int d = 0; d < 4; ++d) {
            if (!in.held(keys[d])) continue;
            const bool tap = in.repeat(keys[d]);
            if (in.held(kR) && tap && !g_.threatened()) {
                if (step(d, true)) dash_ = d;
                return;
            }
            // てきが いる ときは おしっぱなしで すすみすぎない
            if (tap || (walking_ && !g_.threatened())) {
                walking_ = step(d, false) && !g_.foeAt(g_.x + DX[d], g_.y + DY[d]);
                return;
            }
        }
        if (!in.held(kDown | kUp | kLeft | kRight)) walking_ = false;
    }
    bool step(int d, bool quick) {
        mark();
        const bool went = g_.move(d);
        if (g_.atShop) {
            mode_ = Mode::Shop, sub_ = 0, dash_ = -1, walking_ = false;
            notice_ = "いらっしゃい! よるも えいぎょうちゅう!";
            con_->audio().play(sfx::uriboCry());
            return false;
        }
        if (went) acted(quick);
        return went;
    }
    void dashOn() {
        const int d = dash_, hp = g_.hp;
        dash_ = -1;
        if (g_.threatened() || g_.at(g_.x, g_.y) != Floor || static_cast<int>(g_.log.size()) > fresh_ || !con_->input().held(kDown | kUp | kLeft | kRight)) return;
        auto can = [&](int e) { return g_.open(g_.x + DX[e], g_.y + DY[e]); };
        auto plain = [&](int e) { return g_.at(g_.x + DX[e], g_.y + DY[e]) == Floor || g_.at(g_.x + DX[e], g_.y + DY[e]) == Stairs; };
        int go = d;
        if (g_.roomAt(g_.x, g_.y) == kHall) {  // つうろは まがりかどを じどうで まがる。わかれみちで とまる
            int ways = 0, turn = -1;
            for (int e = 0; e < 4; ++e)
                if (e != (d ^ 1) && can(e)) ++ways, turn = e;
            if (ways != 1) return;
            go = turn;
        } else if (!can(d)) {
            return;
        }
        if (!plain(go) || g_.foeAt(g_.x + DX[go], g_.y + DY[go])) return;
        const int before = g_.roomAt(g_.x, g_.y);
        if (step(go, true) && g_.roomAt(g_.x, g_.y) == before && g_.hp >= hp) dash_ = go;
    }
    void finishRun(Console& c) {
        merge(c);
        c.saveData(kRunKey, "");
        dirty_ = false;
        if (g_.phase == Phase::Won) {
            ++book_.clears;
            if (g_.hard) ++book_.hardClears;
            if (!book_.bestTurns || g_.turns < book_.bestTurns) book_.bestTurns = g_.turns;
            c.saveData(kBookKey, book_.encode());
            next_ = 4, wipe_ = 32;
        } else {
            mode_ = Mode::Result, cur_ = 0;
        }
    }
    void result(Console& c) {
        if (c.input().pressed(kA | kB | kStart)) next_ = 3, wipe_ = 32;
    }

    // ------------------------------------------------------------ もちもの
    std::vector<int> actions(int slot) const {  // 0=つかう 1=なげる 2=あわせる 3=おく
        const Item& it = g_.bag[static_cast<size_t>(slot)];
        std::vector<int> v;
        if (it.kind != Battery) v.push_back(0);
        if (stuff[it.kind].cls != Toss) v.push_back(1);
        v.push_back(2), v.push_back(3);
        return v;
    }
    void bagMenu(Console& c) {
        auto& in = c.input();
        const int n = static_cast<int>(g_.bag.size());
        if (list(n, cur_)) notice_.clear();
        if (in.pressed(kB | kStart)) { mode_ = Mode::Play; return; }
        if (in.pressed(kA) && n) mode_ = Mode::Action, sub_ = 0, slot_ = cur_, c.audio().play(sfx::confirm());
    }
    void leaveBag(bool spent) {
        mode_ = Mode::Play, walking_ = false;
        if (spent) acted();
        else con_->audio().play(sfx::buzz());
        cur_ = std::clamp(cur_, 0, std::max(0, static_cast<int>(g_.bag.size()) - 1));
    }
    void action(Console& c) {
        auto& in = c.input();
        const auto v = actions(slot_);
        list(static_cast<int>(v.size()), sub_);
        if (in.pressed(kB)) { mode_ = Mode::Bag; return; }
        if (!in.pressed(kA)) return;
        const int what = v[static_cast<size_t>(sub_)];
        const Item it = g_.bag[static_cast<size_t>(slot_)];
        if (what == 0 && stuff[it.kind].cls != Toss) {
            if (it.kind == Ticket && g_.floor < kRoof) {  // シャッターを おろしてから かいを かえる
                sfxOf(Snd::Stairs);
                next_ = 6, wipe_ = 32, mode_ = Mode::Play;
                return;
            }
            mark();
            leaveBag(g_.use(slot_, g_.face));
        } else if (what <= 1) {
            mode_ = Mode::Aim;
        } else if (what == 2) {
            mode_ = Mode::Combine, sub_ = slot_, notice_ = "なにと あわせる?";
        } else {
            mark();
            leaveBag(g_.put(slot_));
        }
    }
    void aim(Console& c) {
        auto& in = c.input();
        if (in.pressed(kB)) { mode_ = Mode::Bag; return; }
        static constexpr uint16_t keys[4] = {kDown, kUp, kLeft, kRight};
        for (int d = 0; d < 4; ++d)
            if (in.pressed(keys[d])) {
                mark();
                leaveBag(g_.toss(slot_, d));
                return;
            }
        if (in.pressed(kA)) {
            mark();
            leaveBag(g_.toss(slot_, g_.face));
        }
    }
    void combining(Console& c) {
        auto& in = c.input();
        if (list(static_cast<int>(g_.bag.size()), sub_)) notice_ = "なにと あわせる?";
        if (in.pressed(kB)) { mode_ = Mode::Bag, notice_.clear(); return; }
        if (!in.pressed(kA)) return;
        mark();
        const int r = sub_ == slot_ ? -1 : g_.combine(slot_, sub_);
        if (r < 0) {
            notice_ = sub_ == slot_ ? "おなじ ものだよ" : "うまく くっつかない…";
            c.audio().play(sfx::buzz());
            return;
        }
        acted();
        const bool first = !(book_.recipes >> r & 1);
        merge(c);
        cur_ = static_cast<int>(g_.bag.size()) - 1;
        mode_ = Mode::Bag;
        notice_ = std::string(first ? "しんはつめい! " : "") + stuff[recipes[r].out].name + (first ? "" : "が できた!");
        if (first) sfxOf(Snd::Level);
        if (g_.phase != Phase::Play || g_.pending) mode_ = Mode::Play;
    }
    void shop(Console& c) {
        auto& in = c.input();
        const int n = static_cast<int>(g_.stock.size());
        list(n, sub_);
        if (in.pressed(kB | kStart)) { mode_ = Mode::Play; return; }
        if (in.pressed(kA) && n) {
            const bool full = static_cast<int>(g_.bag.size()) >= g_.capacity();
            if (g_.buy(sub_)) notice_ = "まいど ありー!", sfxOf(Snd::Coin), dirty_ = true;
            else notice_ = full ? "もちものが いっぱい だよ" : "コインが たりない みたい", c.audio().play(sfx::buzz());
            sub_ = std::clamp(sub_, 0, std::max(0, static_cast<int>(g_.stock.size()) - 1));
        }
    }
    void perk(Console& c) {
        list(3, cur_);
        if (c.input().pressed(kA) && t_ > sub_ + 20) {  // れんだで うっかり えらばない ように
            mark();
            g_.choose(cur_);
            sfxOf(Snd::Craft);
            dirty_ = true;
            cur_ = 0;
            mode_ = Mode::Play;
        }
    }
    void pause(Console& c) {
        auto& in = c.input();
        list(4, sub_);
        if (in.pressed(kB | kStart)) { mode_ = Mode::Play; return; }
        if (!in.pressed(kA)) return;
        c.audio().play(sfx::confirm());
        if (sub_ == 0) mode_ = Mode::Play;
        else if (sub_ == 1) mode_ = Mode::Help, back_ = Mode::Pause, helpPage_ = 0;
        else if (sub_ == 2) store(c), next_ = 3, wipe_ = 32;
        else store(c), home(c);
    }
    void bookPages(Console& c) {
        auto& in = c.input();
        if (in.pressed(kLeft | kRight | kL | kR)) bookTab_ ^= 1, sub_ = 0, c.audio().play(sfx::cursor());
        list(bookTab_ ? static_cast<int>(FoeCount) : kRecipes, sub_);
        if (in.pressed(kB | kStart)) mode_ = Mode::Title;
    }

    // ------------------------------------------------------------ えがく
    void cursorAt(Screen& s, int x, int y) const { uri::art::drawArrow(s, x + (t_ / 12 % 2), y, 0, gold); }

    void drawTitle(Screen& s) {
        facade(s, t_, 0);
        mid(s, 14, "よふかし", gold, 3, hex(0x501c58));
        mid(s, 42, "デパート", paper, 3, hex(0x501c58));
        const int n = static_cast<int>(menu_.size()), y0 = 272 - n * 14;
        panel(s, 52, y0 - 8, 136, n * 14 + 12);
        static constexpr const char* names[] = {"つづきから", "はじめから", "きょうの デパート", "しんやモード", "ずかん", "あそびかた", "ホームへ もどる"};
        for (int i = 0; i < n; ++i) {
            s.text(72, y0 + i * 14, names[menu_[static_cast<size_t>(i)]], i == cur_ ? gold : paper);
            if (i == cur_) cursorAt(s, 61, y0 + i * 14);
        }
        std::string line;
        const int pick = menu_[static_cast<size_t>(cur_)];
        if (pick == New && hasRun_) line = "とちゅうの ぼうけんは きえます";
        else if (pick == Daily) line = "いちにち おなじ かたちの デパート";
        else if (pick == Hard) line = "しょうひんが もっと げんき!";
        else if (book_.clears) line = "クリア " + std::to_string(book_.clears) + "かい";
        else if (book_.best) line = "さいこう " + std::to_string(book_.best) + "かい";
        mid(s, 276, line, sky);
    }
    void drawKit(Screen& s) {
        facade(s, t_, 0);
        panel(s, 6, 12, 228, 264);
        mid(s, 22, hard_ ? "しんやモード" : "なにを もって いく?", gold);
        for (int i = 0; i < 4; ++i) {
            const int y = 42 + i * 44;
            const bool ok = unlocked(i);
            s.roundRect(14, y, 212, 38, i == kit_ ? dusk : ink, i == kit_ ? gold : dusk);
            s.text(24, y + 6, ok ? starters[i].name : "？？？", ok ? paper : dim);
            if (!ok) s.text(24, y + 22, starters[i].need, dim);
            else {
                int x = 24;
                for (int k : starters[i].items)
                    if (k != None) s.blit(depart::art::icon(k), x, y + 20), x += 18;
                if (starters[i].coins) s.blit(depart::art::icon(Coin), x, y + 20), s.text(x + 16, y + 23, std::to_string(starters[i].coins), gold);
            }
        }
        if (hasRun_) mid(s, 224, "とちゅうの ぼうけんは きえます", red);
        mid(s, 244, "A けってい   B もどる", sky);
    }
    void drawStory(Screen& s) {
        const int dawn = ending_ ? std::min(16, page_ * 3 + 1) : 0;
        facade(s, t_, dawn);
        if (ending_ && page_ >= 3)  // おくじょうに あつまった みんな
            for (int i = 0; i < 9; ++i) s.blit(depart::art::foe(i), 46 + i * 16, 84 - ((t_ / 14 + i) % 2));
        panel(s, 6, 164, 228, 112);
        s.text(18, 176, upto((ending_ ? kEnding : kIntro)[page_], typed_), paper);
        if (typed_ >= letters((ending_ ? kEnding : kIntro)[page_]) && t_ % 40 < 26) uri::art::drawArrow(s, 220, 264, 2, gold);
    }
    void drawGame(Screen& s) {
        const int since = t_ - acted_;
        field(s, g_, live_, t_, std::clamp(since * 256 / moveLen_, 0, 256), since);
        hud(s, g_, t_);
        messages(s, g_, fresh_);
        switch (mode_) {
            case Mode::News: {
                panel(s, 6, 86, 228, 96);
                s.text(16, 95, "♪ピンポンパンポーン", gold);
                s.text(16, 114, upto(::uri::depart::news[g_.floor], typed_), paper, kClear, 14);
                if (typed_ >= letters(::uri::depart::news[g_.floor]) && t_ % 40 < 26) uri::art::drawArrow(s, 220, 170, 2, gold);
                break;
            }
            case Mode::Bag: case Mode::Action: case Mode::Combine: drawBag(s); break;
            case Mode::Aim: {
                const int k = t_ / 8 % 3;
                for (auto [x, y, m] : {std::tuple{kMeX + 4, kMeY + 20 + k, "↓"}, {kMeX + 4, kMeY - 15 - k, "↑"}, {kMeX - 13 - k, kMeY + 3, "←"}, {kMeX + 21 + k, kMeY + 3, "→"}})
                    s.text(x, y, m, gold, ink);
                panel(s, 30, 200, 180, 28);
                mid(s, 210, "どっちへ なげる?  B やめる", paper);
                break;
            }
            case Mode::Shop: drawShop(s); break;
            case Mode::Perk: drawPerk(s); break;
            case Mode::Map:
                panel(s, 14, 34, 212, 200);
                minimap(s, g_, 30, 39, 5, t_, true);
                s.fillRect(0, kMsgY + 1, 240, 51, ink);
                s.fillRect(8, 245, 6, 6, paper), s.text(18, 244, "きみ", paper);
                s.fillRect(60, 245, 6, 6, gold), s.text(70, 244, "かいだん", paper);
                s.fillRect(118, 245, 6, 6, mint), s.text(128, 244, "どうぐ", paper);
                s.fillRect(170, 245, 6, 6, red), s.text(180, 244, "しょうひん", paper);
                s.text(8, 262, "この かいに きて " + std::to_string(g_.floorTurns) + "ターン", dim);
                break;
            case Mode::Pause: {
                panel(s, 44, 78, 152, 132);
                mid(s, 88, "ひとやすみ", gold);
                static constexpr const char* names[] = {"つづける", "あそびかた", "セーブして タイトル", "セーブして ホーム"};
                for (int i = 0; i < 4; ++i) {
                    s.text(66, 106 + i * 16, names[i], i == sub_ ? gold : paper);
                    if (i == sub_) cursorAt(s, 55, 106 + i * 16);
                }
                s.text(56, 176, "こうげき " + std::to_string(g_.attack()) + "  まもり " + std::to_string(g_.defense()), sky);
                s.text(56, 190, "つぎの レベルまで " + std::to_string(g_.expNext() - g_.exp), sky);
                break;
            }
            case Mode::Result: drawResult(s); break;
            default: break;
        }
    }
    void drawBag(Screen& s) {
        panel(s, 4, 32, 232, 252);
        const bool mixing = mode_ == Mode::Combine;
        s.text(14, 40, mixing ? "あわせる" : "もちもの", gold);
        const int n = static_cast<int>(g_.bag.size());
        const std::string count = std::to_string(n) + "/" + std::to_string(g_.capacity());
        s.text(226 - Screen::textWidth(count), 40, count, dim);
        if (!n) mid(s, 120, "なにも もっていない", dim);
        const int at = mixing ? sub_ : cur_;
        for (int i = 0; i < n; ++i) {
            const int y = 53 + i * 14;
            const Item& it = g_.bag[static_cast<size_t>(i)];
            if (i == at) s.fillRect(8, y - 1, 224, 14, dusk), cursorAt(s, 11, y + 3);
            s.blit(depart::art::icon(it.kind), 20, y);
            s.text(38, y + 3, Game::label(it), mixing && i == slot_ ? gold : paper);
            if (i == g_.hand || i == g_.body) s.text(196, y + 3, "そうび", mint);
            else if (mixing && i != slot_) {
                const int r = recipeOf(g_.bag[static_cast<size_t>(slot_)].kind, it.kind);
                if (r >= 0 && (book_.recipes >> r & 1)) s.text(212, y + 3, "☆", gold);
            }
        }
        s.hline(12, 223, 216, dusk);
        if (n) s.text(14, 229, stuff[g_.bag[static_cast<size_t>(at)].kind].desc, paper);
        s.text(14, 255, notice_, gold);
        s.text(14, 269, mixing ? "A あわせる  B やめる" : "A えらぶ  B とじる", sky);
        if (mode_ == Mode::Action) {
            const auto v = actions(slot_);
            const int h = static_cast<int>(v.size()) * 15 + 12, y = std::clamp(50 + slot_ * 14, 50, 220 - h);
            panel(s, 146, y, 84, h);
            const Class k = stuff[g_.bag[static_cast<size_t>(slot_)].kind].cls;
            const bool worn = slot_ == g_.hand || slot_ == g_.body;
            const char* names[] = {k == Food ? "たべる" : k == Toss ? "なげる" : k >= Hand ? (worn ? "はずす" : "そうび") : "つかう", "なげる", "あわせる", "おく"};
            for (size_t i = 0; i < v.size(); ++i) {
                const int yy = y + 9 + static_cast<int>(i) * 15;
                s.text(166, yy, names[v[i]], static_cast<int>(i) == sub_ ? gold : paper);
                if (static_cast<int>(i) == sub_) cursorAt(s, 155, yy);
            }
        }
    }
    void drawShop(Screen& s) {
        panel(s, 10, 44, 220, 188);
        s.blit(depart::art::keeper(), 20, 52, {false, 2, kClear});
        s.text(62, 58, "よふかし ばいてん", gold);
        s.text(62, 74, "コイン " + std::to_string(g_.coins), paper);
        const int n = static_cast<int>(g_.stock.size());
        if (!n) mid(s, 130, "うりきれ!", dim);
        for (int i = 0; i < n; ++i) {
            const int y = 92 + i * 15;
            const Item& it = g_.stock[static_cast<size_t>(i)];
            if (i == sub_) s.fillRect(14, y - 1, 212, 14, dusk), cursorAt(s, 17, y + 3);
            s.blit(depart::art::icon(it.kind), 26, y);
            s.text(43, y + 3, Game::label(it), paper);
            const std::string p = std::to_string(g_.price(it));
            s.text(222 - Screen::textWidth(p), y + 3, p, g_.coins >= g_.price(it) ? gold : red);
        }
        s.hline(16, 184, 208, dusk);
        if (n) s.text(18, 190, stuff[g_.stock[static_cast<size_t>(sub_)].kind].desc, paper);
        s.text(18, 218, "A かう  B やめる", sky);
        s.fillRect(0, kMsgY + 1, 240, 51, ink);
        s.text(8, 250, "「" + notice_ + "」", paper);
    }
    void drawPerk(Screen& s) {
        panel(s, 14, 56, 212, 160);
        mid(s, 66, "レベル " + std::to_string(g_.level + 1) + "!", gold, 2);
        mid(s, 88, "とくぎを 1つ えらぼう", paper);
        for (int i = 0; i < 3; ++i) {
            const int y = 104 + i * 35;
            const int p = g_.offer[i];
            s.roundRect(22, y, 196, 31, i == cur_ ? dusk : ink, i == cur_ ? gold : dusk);
            s.text(32, y + 5, skills[p].name, i == cur_ ? gold : paper);
            for (int k = 0; k < g_.perks[p]; ++k) s.fillRect(208 - k * 6, y + 6, 4, 4, mint);
            s.text(32, y + 18, skills[p].desc, i == cur_ ? paper : dim);
        }
    }
    void drawResult(Screen& s) {
        const bool won = g_.phase == Phase::Won;
        s.blendRect(0, 0, 240, 288, night, 11);
        panel(s, 14, 34, 212, 220);
        mid(s, 46, won ? "おはよう!" : "おやすみ…", gold, 2);
        if (won) mid(s, 70, g_.hard ? "しんやの デパートを ぬけだした!" : "デパートを ぬけだした!", paper);
        else mid(s, 70, "ベンチで ぐっすり ねむって しまった", paper);
        if (!won) mid(s, 84, "(" + g_.cause + ")", dim);
        const std::pair<const char*, std::string> rows[] = {
            {"たどりついた かい", g_.floor == kRoof ? "おくじょう" : std::to_string(g_.floor) + "かい"},
            {"レベル", std::to_string(g_.level + 1)},
            {"ターン", std::to_string(g_.turns)},
            {"おとなしく させた かず", std::to_string(g_.kills)},
            {"コイン", std::to_string(g_.coins)},
            {"みつけた あわせわざ", std::to_string(count(book_.recipes)) + "/" + std::to_string(kRecipes)}};
        int y = 106;
        for (auto& [k, v] : rows) {
            s.text(28, y, k, sky);
            s.text(212 - Screen::textWidth(v), y, v, paper);
            y += 16;
        }
        const int fresh = count(book_.recipes & ~newRecipes_);
        if (g_.daily) mid(s, 208, "きょうの さいこう " + std::to_string(book_.dayBest) + "かい", gold);
        else if (fresh) mid(s, 208, "あたらしい あわせわざ " + std::to_string(fresh) + "こ!", gold);
        else if (won && book_.clears == 1) mid(s, 208, "「しんやモード」が あそべます!", gold);
        else if (!won) mid(s, 208, g_.floor < 4 ? "4かいで あたらしい もちものセット" : g_.floor < 7 ? "7かいで あたらしい もちものセット" : "おくじょうまで あと すこし!", gold);
        mid(s, 234, "A タイトルへ", sky);
    }
    static int count(uint32_t v) {
        int n = 0;
        for (; v; v &= v - 1) ++n;
        return n;
    }
    void drawHelp(Screen& s) {
        panel(s, 6, 14, 228, 260);
        static constexpr const char* heads[3] = {"そうさ", "デパートの きまり", "いきのこる コツ"};
        static constexpr const char* text[3] = {
            "じゅうじ  あるく・ぶつかって こうげき\n\nA  かいだんを のぼる・はなす\n\nB  もちもの\n\nR+じゅうじ  はしる\n(てきや わかれみちで とまる)\n\nL  1ターン まつ\n(ながおしで やすむ)\n\nSELECT  ちず\n\nSTART  ひとやすみ・セーブ",
            "きみが 1かい うごくと\nしょうひんも 1かい うごく。\n\nじっと すれば ゆっくり かいふく。\nでも うごくたび ねむけが ふえ\nいっぱいに なると からだが よわる。\nのみものや たべもので めを さまそう。\n\nたおれると もちものは なくなるが\nみつけた あわせわざは のこる。\n\nかいだんを さがして おくじょうへ!",
            "もちものの「あわせる」で 2つを\n1つの つよい どうぐに できる。\nぜんぶで 14しゅるい。\n\nつうろに はいれば 1たい ずつ\nたたかえる。\n\nあぶない ときは なげる・とめる・\nかくれる。どうぐは おしまない!\n\nガムテープを そのまま つかうと\nそうびが 1 つよくなる。\n\n3・6・9かいには ばいてんが ある。"};
        mid(s, 26, heads[helpPage_], gold);
        s.text(15, 46, text[helpPage_], paper);
        mid(s, 258, "← " + std::to_string(helpPage_ + 1) + "/3 →   B もどる", sky);
    }
    void drawBook(Screen& s) {
        s.gradientV(0, 0, 240, 288, navy, ink);
        s.text(12, 8, "あわせわざ", bookTab_ ? dim : gold);
        s.text(120, 8, "しょうひん", bookTab_ ? gold : dim);
        s.text(212, 8, "←→", sky);
        s.hline(8, 20, 224, dusk);
        if (!bookTab_) {
            for (int i = 0; i < kRecipes; ++i) {
                const int y = 26 + i * 15;
                const bool known = book_.recipes >> i & 1;
                if (i == sub_) s.fillRect(8, y - 1, 224, 14, dusk);
                const Recipe& r = recipes[i];
                if (known) {
                    s.blit(depart::art::icon(r.a), 14, y), s.text(29, y + 3, "+", paper), s.blit(depart::art::icon(r.b), 40, y);
                    s.text(56, y + 3, "=", paper), s.blit(depart::art::icon(r.out), 68, y), s.text(86, y + 3, stuff[r.out].name, paper);
                } else {
                    s.text(16, y + 3, "？ + ？ = ？？？", dim);
                }
            }
            const bool known = book_.recipes >> sub_ & 1;
            panel(s, 6, 240, 228, 42);
            const std::string hint = std::string("ヒント: ") + stuff[recipes[sub_].a].name + "と なにか";
            s.text(14, 248, known ? stuff[recipes[sub_].out].desc : hint, paper);
        } else {
            for (int i = 0; i < FoeCount; ++i) {
                const int x = 14 + i % 5 * 44, y = 30 + i / 5 * 46;
                const bool known = book_.foes >> i & 1;
                s.roundRect(x, y, 38, 40, i == sub_ ? dusk : ink, i == sub_ ? gold : dusk);
                BlitOpts o;
                if (!known) o.solid = hex(0x383468);
                if (i == Boss) s.blit(depart::art::bossArt(), x + 3, y + 4, o);
                else o.scale = 2, s.blit(depart::art::foe(i), x + 3, y + 4, o);
            }
            const bool known = book_.foes >> sub_ & 1;
            panel(s, 6, 176, 228, 72);
            s.text(16, 186, known ? breeds[sub_].name : "？？？", gold);
            if (known) {
                s.text(136, 186, "HP" + std::to_string(breeds[sub_].hp) + " ATK" + std::to_string(breeds[sub_].atk), sky);
                s.text(16, 204, breeds[sub_].desc, paper, kClear, 14);
            }
            std::string rec = "ぼうけん " + std::to_string(book_.runs) + "かい  クリア " + std::to_string(book_.clears) + "かい";
            s.text(12, 256, rec, dim);
            if (book_.bestTurns) s.text(12, 270, "さいたん " + std::to_string(book_.bestTurns) + "ターン", dim);
        }
    }
};

class Cart final : public Cartridge {
    std::string_view title() const override { return kTitle; }
    std::string_view description() const override { return "よるの デパート だっしゅつ\nローグライク  A:きどう"; }
    const Sprite& label() const override {
        static const Sprite art = [] {
            Sprite v{26, 14, std::vector<Color>(26 * 14, hex(0x202058))};
            auto put = [&](int x, int y, Color c) {
                if (x >= 0 && y >= 0 && x < 26 && y < 14) v.px[static_cast<size_t>(y * 26 + x)] = c;
            };
            for (int i = 0; i < 9; ++i) put(i * 7 % 26, i * 5 % 9, paper);
            for (int y = -3; y <= 3; ++y)
                for (int x = -3; x <= 3; ++x)
                    if (x * x + y * y < 12 && (x + 2) * (x + 2) + y * y > 7) put(22 + x, 4 + y, gold);
            for (int y = 5; y < 14; ++y)
                for (int x = 12; x < 26; ++x) put(x, y, y == 5 ? paper : (x % 3 && y % 3) ? ((x / 3 + y / 3) % 3 ? gold : hex(0x383078)) : hex(0x6050a0));
            const Sprite& h = depart::art::hero(0, 0);
            for (int y = 0; y < 14; ++y)
                for (int x = 0; x < 16; ++x)
                    if (!(h.at(x, y) & kClear)) put(x - 1, y + 1, h.at(x, y));
            return v;
        }();
        return art;
    }
    std::unique_ptr<Scene> boot() override { return std::make_unique<Play>(); }
};
std::unique_ptr<Cartridge> make() { return std::make_unique<Cart>(); }
URI_REGISTER_CARTRIDGE(60, "depart", make);

}  // namespace
}  // namespace uri::depart
