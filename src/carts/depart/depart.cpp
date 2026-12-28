// よふかしデパート: がめんの ながれと そうさ
#include <algorithm>
#include <sstream>
#include <tuple>
#include <cmath>
#include <cstdlib>

#include "../../core/art.h"
#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "book.h"
#include "home.h"
#include "sound.h"
#include "story.h"
#include "view.h"

namespace uri::depart {
namespace {
using namespace view;

constexpr auto kTitle = "よふかしデパート";
constexpr auto kBookKey = "depart.book";
constexpr auto kRunKey = "depart.run";

enum class Mode { Title, Story, Home, Works, Album, Ready, News, Play, Bag, Action, Aim, Combine, Team, Shop, Perk, Join, Skill, Lair, Gate, Map, Pause, Help, Last, Parade, Talk };
// シャッターの むこうで すること
enum class Go { Title, Climb, Lair, Resume, Night, Story, Announce, Ticket, Home, Parade, Last };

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
            case Mode::Story: story(c); break;
            case Mode::Home: home(c); break;
            case Mode::Works: facilities(c); break;
            case Mode::Album: album(c); break;
            case Mode::Ready: readyUp(c); break;
            case Mode::Team: team(c); break;
            case Mode::Join: join(c); break;
            case Mode::Skill: skillPick(c); break;
            case Mode::Lair: lair(c); break;
            case Mode::Gate: gate(c); break;
            case Mode::Last: last(c); break;
            case Mode::Parade: parade(c); break;
            case Mode::Talk: talk(c); break;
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
        }
    }

    void draw(Console&, Screen& s) override {
        switch (mode_) {
            case Mode::Title: drawTitle(s); break;
            case Mode::Story: drawStory(s); break;
            case Mode::Home: case Mode::Works: case Mode::Ready: drawHome(s); break;
            case Mode::Talk:
                if (dream_) drawDream(s);
                else if (after_ == Mode::Home) drawHome(s), drawTalk(s);
                else drawGame(s), drawTalk(s);
                break;
            case Mode::Album: drawAlbum(s); break;
            case Mode::Last: drawLast(s); break;
            case Mode::Parade: drawParade(s); break;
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
    int wipe_ = 0;
    Go next_ = Go::Title;
    int cur_ = 0, sub_ = 0, slot_ = 0, page_ = 0, helpPage_ = 0, typed_ = 0;
    int dash_ = -1, tab_ = 0, tale_ = 0, held_ = -1;
    bool walking_ = false, dirty_ = false, hasRun_ = false, darkWay_ = false, won_ = false;
    Shop shop_;
    std::vector<Ally> home_;        // こんや つれて かえった こ
    std::vector<int> fresh2_;       // はじめて きた こ (home_ と おなじ ならび)
    std::vector<int> guests_;       // おみせから つれていく こ
    int earned_ = 0, paradeAt_ = 0;
    std::vector<Say> lines_;        // おしゃべりちゅうの セリフ
    size_t said_ = 0;
    int talker_ = 0, greeted_ = 0, turn_[FoeCount] = {};
    Mode after_ = Mode::Play;
    bool dream_ = false;
    std::string bark_;              // ざんぞうの さけび
    int barkX_ = 0, barkY_ = 0, barkT_ = -200;
    int voiceWho_ = 0, voiceT_ = -200;  // なかまの ひとこと
    const char* voice_ = "";
    int lastHp_ = 0, lastKills_ = 0, lastSleepy_ = 0, tiredMask_ = 0;
    int ticket_ = -1;                   // ひじょうぐちへ くるのに つかう エレベーターけん
    bool raged_ = false, revisit_ = false, cameBack_ = false, visiting_ = false;
    int owner_ = 0;                     // いま きている おきゃくさん (losts の ばんごう)

    std::vector<int> crew() const {
        std::vector<int> v;
        for (size_t i = 0; i < kTeam; ++i)
            if (g_.active(i)) v.push_back(g_.party[i].kind);
        return v;
    }
    void speak(int kind, int what) {
        if (t_ < voiceT_ + 90) return;
        voiceWho_ = kind, voice_ = voices[kind][what], voiceT_ = animEnd_;
    }
    // ターンの けっかを みて、なかまが ひとこと いう
    void react() {
        const auto on = crew();
        int tired = 0;
        for (size_t i = 0; i < std::min<size_t>(kTeam, g_.party.size()); ++i)
            if (g_.party[i].tired) {
                tired |= 1 << g_.party[i].kind;
                if (!(tiredMask_ >> g_.party[i].kind & 1)) g_.log.push_back(std::string(cast[g_.party[i].kind].name) + "「" + voices[g_.party[i].kind][VoiceTired] + "」");
            }
        tiredMask_ = tired;
        if (!on.empty() && g_.phase == Phase::Play) {
            const int who = on[static_cast<size_t>(g_.turns) % on.size()];
            if (g_.hp * 10 < g_.maxHp * 3 && lastHp_ * 10 >= g_.maxHp * 3) speak(who, VoicePinch);
            else if (g_.sleepy >= 700 && lastSleepy_ < 700) speak(who, VoiceDrowsy);
            else if (g_.kills > lastKills_ && g_.kills % 4 == 0) speak(who, VoiceWin);
        }
        lastHp_ = g_.hp, lastKills_ = g_.kills, lastSleepy_ = g_.sleepy;
        if (const Foe* b = g_.boss(); b && !raged_ && b->hp * 2 < g_.foeMaxHp(*b)) raged_ = true, bark_ = b->kind == Boss ? rageCry : nushis[b->kind - Cake].rage, barkX_ = b->x, barkY_ = b->y, barkT_ = animEnd_;
    }
    void settleVoice() {
        lastHp_ = g_.hp, lastKills_ = g_.kills, lastSleepy_ = g_.sleepy, voiceT_ = -200, tiredMask_ = 0;
        for (auto& a : g_.party) tiredMask_ |= a.tired << a.kind;
        const Foe* b = g_.boss();
        raged_ = b && b->hp * 2 < g_.foeMaxHp(*b);
    }
    // わすれものを ひろった
    void pickUp(Console& c) {
        const int n = g_.found - 1;
        g_.found = 0;
        book_.lost |= 1u << n;
        c.saveData(kBookKey, book_.encode());
        const auto on = crew();
        const bool pal = std::find(on.begin(), on.end(), losts[n].pal) != on.end();
        std::vector<Say> v;
        for (auto& q : losts[n].find)
            if (q.text && (q.who == Narrator || pal)) v.push_back(q);
        if (v.size() == 1) v.push_back({Narrator, "だれかの たいせつな もの みたいだ。きみは ポケットに しまった。"});
        talkTo(losts[n].pal, v.data(), static_cast<int>(v.size()), Mode::Play);
    }
    // ぬしの ことば。いっしょに いない こ の セリフは とばす
    void nushiTalk(int n, const Lines& l) {
        const auto on = crew();
        std::vector<Say> v;
        for (auto& q : l)
            if (q.text && (q.who < 0 || q.who >= Cake || std::find(on.begin(), on.end(), q.who) != on.end())) v.push_back(q);
        talkTo(Cake + n, v.data(), static_cast<int>(v.size()), Mode::Play);
    }
    void enterLair(Console& c) {
        g_.enterLair();
        settleVoice();
        fresh_ = 0;
        c.audio().playMusic(&sound::nushi);
        store(c);
        const int n = nushiOn(g_.floor);
        if (book_.pieces >> n & 1) one(Cake + n, nushis[n].again, Mode::Play);
        else nushiTalk(n, nushis[n].meet);
    }
    void parted(Console& c) {
        const int n = nushiOn(g_.floor);
        g_.beaten = 0;
        c.audio().playMusic(sound::forFloor(g_.floor));
        if (book_.pieces >> n & 1) one(Cake + n, nushis[n].bye, Mode::Play);
        else {
            nushiTalk(n, nushis[n].calm);
            book_.pieces |= 1u << n;
            hint_ = std::string("「") + nushis[n].piece + "」を もらった。だいじに もって いよう。";
            lines_.push_back({Narrator, hint_.c_str()});
        }
        c.saveData(kBookKey, book_.encode());
        store(c);
    }
    // おくじょう: おおどけいと つれてきた こ の もんどう
    void roofTalk() {
        const auto on = crew();
        const int scene = book_.ending ? 3 : !book_.missing() ? 2 : book_.wins || revisit_ ? 1 : 0;
        talkTo(Boss, hello[scene], 4, Mode::Play);
        if (on.empty()) return;
        const int k = on[static_cast<size_t>(t_) % on.size()];
        lines_.push_back({k, roof[k].say}), lines_.push_back({Boss, roof[k].reply});
    }
    // なおしやへ かえった ときの できごと。おきゃくさん → よるの おしゃべり
    void homeScene(Console& c) {
        if (book_.ending)
            for (int i = 0; i < kLost; ++i) {
                if (!(book_.lost >> i & 1) || (book_.back >> i & 1)) continue;
                owner_ = i, book_.back |= 1u << i;
                c.saveData(kBookKey, book_.encode());
                shop_.stage({losts[i].pal, i == 8 ? static_cast<int>(Boss) : losts[i].pal}, *losts[i].owner ? losts[i].look : -1);
                visiting_ = true;
                c.audio().play(sound::chime());
                return talkTo(losts[i].pal, losts[i].back, 6, Mode::Home);
            }
        if (!cameBack_) return;
        cameBack_ = false;
        for (int i = 0; i < kEvenings; ++i) {
            const Evening& e = evenings[i];
            if (book_.nightsTalk >> i & 1 || !book_.count[e.a] || !book_.count[e.b] || (e.c >= 0 && !book_.count[e.c])) continue;
            book_.nightsTalk |= 1u << i;
            c.saveData(kBookKey, book_.encode());
            shop_.stage({e.a, e.b, e.c});
            return talkTo(e.a, e.say, 6, Mode::Home);
        }
    }

    // ------------------------------------------------------------ おしゃべり
    void talkTo(int who, const Say* say, int n, Mode after, bool dream = false) {
        lines_.clear();
        for (int i = 0; i < n && say[i].text; ++i) lines_.push_back({say[i].who == Self ? who : say[i].who, say[i].text});
        talker_ = who, said_ = 0, typed_ = 0, after_ = after, dream_ = dream;
        mode_ = lines_.empty() ? after : Mode::Talk;
        walking_ = false, dash_ = -1;
    }
    void one(int who, const char* text, Mode after) {
        const Say x{who, text};
        talkTo(who, &x, 1, after);
    }
    void talk(Console& c) {
        const int all = letters(lines_[said_].text);
        if (typed_ < all) {
            if (++typed_ % 4 == 0 && lines_[said_].who >= 0) c.audio().play(sfx::cursor());
        }
        if (c.input().pressed(kStart)) said_ = lines_.size() - 1, typed_ = all;
        else if (!c.input().pressed(kA | kB)) return;
        else if (typed_ < all) { typed_ = all; return; }
        if (++said_ < lines_.size()) { typed_ = 0; return; }
        const bool memory = dream_;
        mode_ = after_, dream_ = false;
        if (memory) c.audio().playMusic(&sound::home);
        if (visiting_) {
            visiting_ = false, shop_.leave();
            if (book_.back == (1u << kLost) - 1 && book_.story < 10) book_.story = 10, c.saveData(kBookKey, book_.encode()), tale_ = 7, go(Go::Story);
        }
    }
    // あるいている とちゅうの できごと: おねがいが かなう・きの あう ふたり・うりばへ ついた ひとこと
    bool chatter(Console& c) {
        if (g_.beaten) return parted(c), true;
        if (g_.found) return pickUp(c), true;
        const bool summit = g_.floor == kRoof && !g_.floorTurns;  // おくじょうでは はじめに かならず はなす
        if (g_.threatened() && !summit) return false;
        std::vector<size_t> on;
        for (size_t i = 0; i < kTeam; ++i)
            if (g_.active(i)) on.push_back(i);
        for (size_t i : on) {
            const int k = g_.party[i].kind;
            if (book_.heard[k] < 1 || (book_.wishes >> k & 1) || !g_.granted(k)) continue;
            book_.wishes |= 1u << k, g_.wishes |= static_cast<int>(1u << k);
            c.saveData(kBookKey, book_.encode());
            dirty_ = true;
            sfxOf(Snd::Join);
            talkTo(k, cast[k].granted, 6, Mode::Play);
            lines_.push_back({Narrator, wishText_ = wishDone(k)});
            return true;
        }
        for (int i = 0; i < kCombos; ++i) {
            if (book_.chats >> i & 1) continue;
            int have = 0;
            for (size_t p : on) have += g_.party[p].kind == combos[i].a || g_.party[p].kind == combos[i].b;
            if (have < 2) continue;
            book_.chats |= 1u << i;
            c.saveData(kBookKey, book_.encode());
            talkTo(combos[i].a, chats[i], 3, Mode::Play);
            return true;
        }
        if (summit && greeted_ != g_.floor) return greeted_ = g_.floor, roofTalk(), true;
        if (greeted_ != g_.floor && g_.floorTurns >= 3 && g_.floor < kRoof) {
            greeted_ = g_.floor;
            if (on.empty()) return false;
            size_t who = on[static_cast<size_t>(t_) % on.size()];
            for (size_t p : on)
                if (homeFloor(g_.party[p].kind) && zoneOf(homeFloor(g_.party[p].kind)) == zoneOf(g_.floor)) who = p;  // じぶんの うりばの こ が ゆうせん
            one(g_.party[who].kind, cast[g_.party[who].kind].floors[zoneOf(g_.floor)], Mode::Play);
            return true;
        }
        return false;
    }
    const char* wishText_ = "";
    static const char* wishDone(int k) {
        static std::string text;
        static constexpr const char* what[] = {"わざが 2ばい はやく たまる", "きみの こうげき +3", "きみの まもり +2", "たいりょくが はやく かいふくする", "ねむけが はんぶんに なる", "コインが 1.5ばい", "なかまが ふえやすい"};
        text = std::string("おねがいが かなった! ") + cast[k].name + "の「" + cast[k].trait + "」\nいっしょに いると " + what[static_cast<int>(cast[k].gift)] + "。";
        return text.c_str();
    }
    std::vector<int> menu_;
    std::string notice_;
    int shiny_ = 0, roomSeen_ = -1, roomAt_ = -200;

    void sfxOf(Snd s) { con_->audio().play(sound::make(s)); }

    // ------------------------------------------------------------ セーブ
    void store(Console& c) {
        c.saveData(kRunKey, g_.phase == Phase::Play ? g_.encode() : "");
        dirty_ = false;
        merge(c);
    }
    void merge(Console& c) {
        Book b = book_;
        b.recipes |= g_.bookRecipes, b.foes |= g_.bookFoes, b.combos |= g_.bookCombos;
        b.best = std::max(b.best, g_.floor);
        if (b.encode() != book_.encode()) book_ = b, c.saveData(kBookKey, book_.encode());
    }
    void go(Go to) { next_ = to, wipe_ = 32; }
    void toTitle(Console& c) {
        mode_ = Mode::Title;
        cur_ = 0, live_.clear();
        Game probe;
        hasRun_ = probe.decode(c.loadData(kRunKey));
        dirty_ = false;
        c.audio().playMusic(&sound::title);
        buildMenu();
    }
    uint32_t seed(Console& c) const {
        const std::tm n = c.localTime();
        return static_cast<uint32_t>(n.tm_yday * 86400 + n.tm_hour * 3600 + n.tm_min * 60 + n.tm_sec) * 2654435761u + c.frame() * 2246822519u + static_cast<uint32_t>(t_);
    }

    // ------------------------------------------------------------ タイトル
    enum { Resume, Begin, HelpItem, Quit };
    void buildMenu() {
        menu_.clear();
        if (hasRun_) menu_.push_back(Resume);
        else menu_.push_back(Begin);
        for (int i : {HelpItem, Quit}) menu_.push_back(i);
    }
    void quit(Console& c) {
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
            case Resume: go(Go::Resume); break;
            case Begin:
                if (book_.nights) go(Go::Home);
                else tale_ = 0, go(Go::Story);
                break;
            case HelpItem: mode_ = Mode::Help, back_ = Mode::Title, helpPage_ = 0; break;
            case Quit: quit(c); break;
        }
    }
    void afterWipe(Console& c) {
        live_.clear();
        barkT_ = -200, roomSeen_ = -1;
        dash_ = -1, walking_ = false;
        acted_ = -100, animEnd_ = 0;
        switch (next_) {
            case Go::Title: toTitle(c); break;
            case Go::Lair: enterLair(c); break;
            case Go::Climb: g_.climb(darkWay_), announce(c); break;
            case Go::Ticket: g_.climb(false), announce(c); break;
            case Go::Announce: announce(c); break;
            case Go::Resume:
                if (g_.decode(c.loadData(kRunKey))) resumeRun(c);
                else toTitle(c);
                break;
            case Go::Night: startNight(c); break;
            case Go::Story:
                mode_ = Mode::Story, page_ = typed_ = 0;
                c.audio().playMusic(tale_ == 5 ? &sound::dawn : &sound::title);
                break;
            case Go::Home: enterHome(c); break;
            case Go::Parade:
                mode_ = Mode::Parade, page_ = 0, paradeAt_ = t_;
                c.audio().playMusic(&sound::home);
                break;
            case Go::Last:
                mode_ = Mode::Last, cur_ = 0;
                c.audio().stopMusic();
                break;
        }
    }
    void startNight(Console& c) {
        Loadout kit = book_.loadout();
        for (int k : guests_) {
            Ally a;
            a.kind = k, a.star = std::max(1, book_.star[k]), a.shiny = book_.shiny >> k & 1;
            kit.guests.push_back(a);
        }
        g_.start(seed(c), kit);
        if (!book_.rescued()) g_.waiting.push_back(Ally{});  // さいしょの よるは エビフライが まっている
        ++book_.nights;
        c.saveData(kBookKey, book_.encode());
        greeted_ = 0;
        announce(c);
    }
    void resumeRun(Console& c) {
        mode_ = Mode::Play;
        fresh_ = 0;
        greeted_ = g_.floor;
        settleVoice();
        g_.log = {"つづきから はじめよう"};
        c.audio().playMusic(g_.lair == 1 ? &sound::nushi : sound::forFloor(g_.floor));
    }
    void announce(Console& c) {
        mode_ = Mode::News, typed_ = page_ = 0;
        revisit_ = book_.best >= g_.floor;
        settleVoice();
        fresh_ = 0;
        c.audio().playMusic(sound::forFloor(g_.floor));
        c.audio().play(sound::chime());
        store(c);
    }
    void news(Console& c) {
        const int all = letters(newsText());
        if (t_ % 2 == 0 && typed_ < all) ++typed_;
        if (c.input().pressed(kA | kB | kStart)) {
            if (typed_ < all) typed_ = all;
            else if (!page_ && g_.event) page_ = 1, typed_ = 0;
            else mode_ = Mode::Play, walking_ = false;
        }
    }
    // ほうそう: はじめての かい → いちど きた かい → エンディングの あと。2ページめは できごと
    std::string newsText() const {
        if (page_) return flow(eventNews[g_.event], 26);
        return book_.ending ? flow(newsDream[g_.floor], 26) : revisit_ ? flow(newsLater[g_.floor], 26) : ::uri::depart::news[g_.floor];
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
    // おばあちゃんの てがみを みつけて いれば エンディングの 2ページめの あとに よむ
    bool hasLetter() const { return tale_ == 5 && (book_.lost >> (kLost - 1) & 1); }
    int scenePage() const { return hasLetter() && page_ >= 2 ? page_ < 4 ? 1 : page_ - 2 : page_; }
    const char* taleText() const { return hasLetter() && (page_ == 2 || page_ == 3) ? letter[page_ - 2] : tales[tale_].text[scenePage()]; }
    void story(Console& c) {
        const int all = letters(taleText()), pages = tales[tale_].pages + (hasLetter() ? 2 : 0);
        if (t_ % 3 == 0 && typed_ < all) ++typed_;
        auto& in = c.input();
        const bool skip = in.pressed(kStart) && tale_ != 5;
        if (!skip && !in.pressed(kA)) return;
        if (!skip && typed_ < all) { typed_ = all; return; }
        if (!skip && page_ + 1 < pages) { ++page_, typed_ = 0; return; }
        if (tale_ == 0) guests_.clear(), go(Go::Night);
        else go(Go::Home);
    }

    // ------------------------------------------------------------ おみせ
    void enterHome(Console& c) {
        mode_ = Mode::Home, held_ = -1;
        shop_.enter(book_, static_cast<uint32_t>(t_) + c.frame());
        c.audio().playMusic(&sound::home);
        int news = 0;
        for (int k = 0; k < kFriends; ++k) news += book_.heard[k] < book_.star[k];
        visiting_ = false;
        notice_ = news ? "！の こ が おもいでを はなしたがっている" : book_.ending ? "きょうも おみせは おおにぎわい" : book_.missing() ? "あと " + std::to_string(book_.missing()) + "しゅるいの こが まってる" : "みんな そろった! おおどけいを むかえに いこう";
        homeScene(c);
    }
    void home(Console& c) {
        auto& in = c.input();
        if (in.pressed(kB | kStart)) return go(Go::Title);
        switch (shop_.update(in)) {
            case Shop::Door: {
                guests_.clear(), cur_ = 0;
                c.audio().play(sfx::confirm());
                mode_ = Mode::Ready;
                break;
            }
            case Shop::Counter: mode_ = Mode::Works, sub_ = 0, notice_ = "おばあちゃんの どうぐを なおそう", c.audio().play(sfx::confirm()); break;
            case Shop::Shelves: mode_ = Mode::Album, tab_ = sub_ = 0, c.audio().play(sfx::confirm()); break;
            case Shop::Friend: chat(c, shop_.friendKind()); break;
            default: break;
        }
    }
    // おみせの こ と はなす。あたらしい おもいでが あれば まず それを きく
    void chat(Console& c, int k) {
        sfxOf(Snd::Pick);
        if (k == Tsugi) return one(k, tsugiSays[tsugiTurn_++ % 6], Mode::Home);
        const Cast& f = cast[k];
        if (k != Boss && book_.heard[k] < book_.star[k]) {
            const int n = book_.heard[k]++;
            c.saveData(kBookKey, book_.encode());
            c.audio().playMusic(&sound::dawn);
            return talkTo(k, f.memory[n], 6, Mode::Home, true);
        }
        int& n = turn_[k];
        const bool want = k != Boss && !(book_.wishes >> k & 1);
        if (book_.ending && *f.after && n % 4 == 0) one(k, f.after, Mode::Home);
        else if (want && n % 2 == 0) hint_ = std::string("おねがい: ") + f.hint + (f.wish == Wish::Item ? "。いっしょに いる ときに てに いれよう。" : "。よびりんで さそって つれていこう。"), one(Narrator, hint_.c_str(), Mode::Home);
        else one(k, f.home[n / (want ? 2 : 1) % 3], Mode::Home);
        ++n;
    }
    std::string hint_;
    int tsugiTurn_ = 0;
    void facilities(Console& c) {
        auto& in = c.input();
        list(FacilityCount, sub_);
        if (in.pressed(kB | kStart)) return enterHome(c);
        if (!in.pressed(kA)) return;
        int& lv = book_.fac[sub_];
        if (lv >= 3 || book_.coins < works[sub_].cost[lv]) {
            notice_ = lv >= 3 ? "もう じゅうぶん りっぱ!" : "コインが たりない";
            return c.audio().play(sfx::buzz());
        }
        book_.coins -= works[sub_].cost[lv++];
        c.saveData(kBookKey, book_.encode());
        notice_ = std::string(works[sub_].name) + "が よくなった!";
        sfxOf(Snd::StarUp);
    }
    std::vector<int> residents() const {
        std::vector<int> v;
        for (int k = 0; k < kFriends; ++k)
            if (book_.count[k]) v.push_back(k);
        return v;
    }
    void readyUp(Console& c) {
        auto& in = c.input();
        const auto v = residents();
        const int most = book_.fac[AtBell], n = static_cast<int>(v.size());
        if (in.pressed(kB)) return enterHome(c);
        if (most && n) {
            const int d = (in.repeat(kRight) ? 1 : 0) - (in.repeat(kLeft) ? 1 : 0) + ((in.repeat(kDown) ? 7 : 0) - (in.repeat(kUp) ? 7 : 0));
            if (d) cur_ = std::clamp(cur_ + d, 0, n - 1), c.audio().play(sfx::cursor());
            if (in.pressed(kA)) {
                const int k = v[static_cast<size_t>(cur_)];
                const auto it = std::find(guests_.begin(), guests_.end(), k);
                if (it != guests_.end()) guests_.erase(it);
                else if (static_cast<int>(guests_.size()) < most) guests_.push_back(k);
                else return c.audio().play(sfx::buzz());
                return c.audio().play(sfx::confirm());
            }
        } else if (in.pressed(kA)) {
            sfxOf(Snd::Stairs);
            return go(Go::Night);
        }
        if (in.pressed(kStart)) sfxOf(Snd::Stairs), go(Go::Night);
    }

    // ------------------------------------------------------------ ぼうけん
    void acted(bool quick = false) {
        // えんしゅつを ならべる
        acted_ = t_;
        moveLen_ = quick ? 2 : 8;
        if (g_.hold) quick = false;
        animEnd_ = t_ + (quick ? std::max(2, g_.clock - 6) : g_.clock);
        int shiny = 0;
        for (auto& f : g_.foes) shiny += f.shiny && g_.visible(f.x, f.y);
        if (shiny > shiny_) sfxOf(Snd::Shiny), g_.log.push_back("きんいろに ひかる こが いる!!");
        shiny_ = shiny;
        react();
        for (auto& f : g_.foes) {  // はじめて みえた ざんぞうが さけぶ
            if (f.met || f.how == Sleep || huge(f.kind) || !g_.visible(f.x, f.y) || (f.kind == Jack && !f.state)) continue;
            f.met = true;
            if (t_ < barkT_ + 100) continue;
            bark_ = cast[f.kind].shadow, barkX_ = f.x, barkY_ = f.y, barkT_ = animEnd_;
        }
        if (const int room = g_.roomAt(g_.x, g_.y); room != roomSeen_) {
            roomSeen_ = room;
            if (room != kHall) roomAt_ = t_;
        }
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
        if (g_.phase == Phase::Play && !g_.waiting.empty()) {
            mode_ = Mode::Join, cur_ = 0, sub_ = t_, notice_.clear();
            sfxOf(g_.waiting[0].shiny ? Snd::Shiny : Snd::Join);
            return;
        }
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
        if (dash_ < 0 && chatter(c)) return;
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
                if (g_.gate() && !g_.lair) mode_ = Mode::Lair, cur_ = 0, sub_ = t_, c.audio().play(sound::make(Snd::Alarm));
                else if (g_.gate()) openGate();
                else sfxOf(Snd::Stairs), darkWay_ = false, go(Go::Climb);
            } else if (nx == g_.shopX && ny == g_.shopY) {
                step(g_.face, false);
            } else {
                mode_ = Mode::Skill;
                c.audio().play(sfx::cursor());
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
            notice_ = "うりぼうは とけいを みない しゅぎ なんだ!";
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
    // ------------------------------------------------------------ であいと わかれみち
    void join(Console& c) {
        auto& in = c.input();
        const bool room = g_.room4() > 0;
        const int n = room ? 2 : static_cast<int>(g_.party.size()) + 1;
        list(n, cur_);
        if (!in.pressed(kA) || t_ < sub_ + 24) return;
        mark();
        const bool bye = cur_ == n - 1;
        const int kind = g_.waiting[0].kind;
        g_.welcome(bye ? -2 : room ? -1 : cur_);
        if (!bye) sfxOf(Snd::StarUp);
        dirty_ = true, cur_ = 0;
        mode_ = Mode::Play;
        if (!bye && !book_.count[kind]) talkTo(kind, cast[kind].join + 1, 5, Mode::Play);
    }
    void skillPick(Console& c) {
        auto& in = c.input();
        if (in.pressed(kA | kB)) { mode_ = Mode::Play; return; }
        static constexpr uint16_t keys[3] = {kLeft, kUp, kRight};
        for (int i = 0; i < 3; ++i)
            if (in.pressed(keys[i])) {
                if (!g_.ready(static_cast<size_t>(i))) return c.audio().play(sfx::buzz());
                mode_ = Mode::Play;
                mark();
                if (g_.skill(i)) acted();
                return;
            }
        if (in.pressed(kDown)) {
            if (g_.comboReady() < 0) return c.audio().play(sfx::buzz());
            mode_ = Mode::Play;
            mark();
            if (g_.combo()) acted(), store(c);
        }
    }
    void openGate(int ticket = -1) { mode_ = Mode::Gate, cur_ = 0, sub_ = t_, ticket_ = ticket; }
    // かけらを もらった ぬしは とおして くれる
    bool known() const { return book_.pieces >> nushiOn(g_.floor) & 1; }
    void lair(Console& c) {
        auto& in = c.input();
        list(2, cur_);
        if (in.pressed(kB)) { mode_ = Mode::Play; return; }
        if (!in.pressed(kA) || t_ < sub_ + 15) return;
        c.audio().play(sfx::confirm());
        mode_ = Mode::Play;
        if (known() && cur_ == 0) return openGate();
        if (known() || cur_ == 0) go(Go::Lair);
    }
    void gate(Console& c) {
        auto& in = c.input();
        list(g_.floor == kRoof - 1 ? 2 : 3, cur_);
        if (in.pressed(kB)) { mode_ = Mode::Play; return; }
        if (!in.pressed(kA) || t_ < sub_ + 15) return;
        if (ticket_ >= 0) g_.discard(ticket_), ticket_ = -1;
        if (cur_ == 0) return comeHome(c, g_.party, g_.coins);
        darkWay_ = cur_ == 2;
        mode_ = Mode::Play;
        sfxOf(Snd::Stairs), go(Go::Climb);
    }
    // つれて かえった こを おみせに むかえる
    void comeHome(Console& c, const std::vector<Ally>& who, int coins) {
        merge(c);
        home_.clear(), fresh2_.clear();
        earned_ = coins;
        for (auto& a : who) {
            if (a.guest) {  // おみせの こは つよくなって もどってくる
                book_.star[a.kind] = std::max(book_.star[a.kind], a.star);
                if (a.shiny) book_.shiny |= 1u << a.kind;
                continue;
            }
            home_.push_back(a);
            fresh2_.push_back(!book_.count[a.kind] ? 1 : a.shiny && !(book_.shiny >> a.kind & 1) ? 2 : book_.star[a.kind] < 3 ? 3 : 0);
            book_.take(a);
            earned_ += 20 + a.star * 10 + a.shiny * 100;
        }
        book_.coins += earned_;
        c.saveData(kBookKey, book_.encode());
        c.saveData(kRunKey, "");
        dirty_ = false;
        go(Go::Parade);
    }
    void finishRun(Console& c) {
        merge(c);
        c.saveData(kRunKey, "");
        dirty_ = false;
        won_ = g_.phase == Phase::Won;
        if (won_) {
            ++book_.wins;
            return comeHome(c, g_.party, g_.coins + 300);
        }
        go(Go::Last);
    }
    // たおれた とき、ひとりだけ てを はなさない
    std::vector<Ally> strays() const {
        std::vector<Ally> v;
        for (auto& a : g_.party)
            if (!a.guest) v.push_back(a);
        return v;
    }
    void last(Console& c) {
        const auto v = strays();
        list(static_cast<int>(v.size()), cur_);
        if (!c.input().pressed(kA)) return;
        std::vector<Ally> keep;
        for (auto& a : g_.party)
            if (a.guest) keep.push_back(a);
        if (!v.empty()) keep.push_back(v[static_cast<size_t>(cur_)]);
        won_ = false;
        comeHome(c, keep, g_.coins / 2);
    }
    void parade(Console& c) {
        auto& in = c.input();
        const int n = static_cast<int>(home_.size());
        const int k = t_ - paradeAt_;
        if (page_ < n) {
            if (k == 1) sfxOf(fresh2_[static_cast<size_t>(page_)] ? Snd::Join : Snd::StarUp);
            if ((in.pressed(kA | kStart) && k > 12) || k > 150) ++page_, paradeAt_ = t_;
            return;
        }
        if (!in.pressed(kA | kB | kStart) || k < 12) return;
        // つぎの おはなし
        tale_ = -1;
        const int n2 = book_.rescued();
        if (won_ && !book_.missing() && !book_.ending) tale_ = 5, book_.ending = 1, book_.count[Boss] = 1, book_.star[Boss] = 3, book_.story = 9;
        else if (won_ && !book_.ending) tale_ = 4;
        else if (book_.story < 1 && n2) tale_ = 1, book_.story = 1;
        else if (book_.story < 2 && n2 >= 4) tale_ = 2, book_.story = 2;
        else if (book_.story < 3 && n2 >= 8) tale_ = 3, book_.story = 3;
        else if (book_.story < 4 && !book_.missing()) tale_ = 6, book_.story = 4;
        else if (book_.tsugi < 1 && book_.pieces) tale_ = 8, book_.tsugi = 1;
        else if (book_.tsugi == 1 && book_.pieces == (1u << kNushi) - 1) tale_ = 9, book_.tsugi = 2;
        won_ = false, cameBack_ = true;
        c.saveData(kBookKey, book_.encode());
        go(tale_ >= 0 ? Go::Story : Go::Home);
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
        if (in.pressed(kLeft | kRight)) { mode_ = Mode::Team, sub_ = 0, held_ = -1, c.audio().play(sfx::cursor()); return; }
        if (in.pressed(kA) && n) mode_ = Mode::Action, sub_ = 0, slot_ = cur_, c.audio().play(sfx::confirm());
    }
    void team(Console& c) {
        auto& in = c.input();
        list(static_cast<int>(g_.party.size()), sub_);
        if (in.pressed(kLeft | kRight)) { mode_ = Mode::Bag, notice_.clear(), c.audio().play(sfx::cursor()); return; }
        if (in.pressed(kB) && held_ >= 0) { held_ = -1; return; }
        if (in.pressed(kB | kStart)) { mode_ = Mode::Play; return; }
        if (!in.pressed(kA) || g_.party.empty()) return;
        c.audio().play(sfx::confirm());
        if (held_ < 0) held_ = sub_;
        else {
            if (held_ != sub_) g_.trade(held_, sub_), dirty_ = true;
            held_ = -1;
        }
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
                if (g_.gate()) { openGate(slot_); return; }
                g_.discard(slot_);
                sfxOf(Snd::Stairs), mode_ = Mode::Play;
                go(Go::Ticket);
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
        else if (sub_ == 2) store(c), go(Go::Title);
        else store(c), quit(c);
    }
    static constexpr int kTabs = 6;
    void album(Console& c) {
        auto& in = c.input();
        const int d = (in.pressed(kR) ? 1 : 0) - (in.pressed(kL) ? 1 : 0);
        if (d) tab_ = (tab_ + d + kTabs) % kTabs, sub_ = 0, c.audio().play(sfx::cursor());
        if (tab_ == 0) {
            const int m = (in.repeat(kRight) ? 1 : 0) - (in.repeat(kLeft) ? 1 : 0) + (in.repeat(kDown) ? 5 : 0) - (in.repeat(kUp) ? 5 : 0);
            if (m) sub_ = (sub_ + m + FoeCount) % FoeCount, c.audio().play(sfx::cursor());
        } else {
            list(tab_ == 1 ? kCombos : tab_ == 2 ? kRecipes : tab_ == 3 ? kRoof : tab_ == 4 ? kLost : kNushi, sub_);
        }
        if (in.pressed(kB | kStart)) enterHome(c);
    }

    // ------------------------------------------------------------ えがく
    void cursorAt(Screen& s, int x, int y) const { uri::art::drawArrow(s, x + (t_ / 12 % 2), y, 0, gold); }

    void drawTitle(Screen& s) {
        facade(s, t_, book_.ending ? 16 : 0, book_.nights > 0);
        mid(s, 14, "よふかし", gold, 3, hex(0x501c58));
        mid(s, 42, "デパート", paper, 3, hex(0x501c58));
        const int n = static_cast<int>(menu_.size()), y0 = 216;
        panel(s, 52, y0 - 10, 136, n * 15 + 15);
        const char* names[] = {"つづきから", book_.nights ? "なおしやへ" : "はじめる", "あそびかた", "ホームへ もどる"};
        for (int i = 0; i < n; ++i) {
            s.text(76, y0 + i * 15, names[menu_[static_cast<size_t>(i)]], i == cur_ ? gold : paper);
            if (i == cur_) cursorAt(s, 63, y0 + i * 15);
        }
        if (book_.nights) mid(s, 276, "たすけた こ " + std::to_string(book_.rescued()) + "/" + std::to_string(kFriends) + "  よる " + std::to_string(book_.nights), sky);
    }
    void drawStory(Screen& s) {
        const int page = scenePage();
        const int dawn = tale_ == 7 ? 16 : tale_ == 5 ? std::clamp((page - 4) * 6, 0, 16) : 0;
        facade(s, t_, dawn, tale_ > 0);
        auto photo = [&] {  // おばあちゃんの しゃしん
            s.fillRect(84, 70, 72, 88, hex(0x6c4028)), s.fillRect(90, 76, 60, 76, hex(0xe8dcc0));
            s.blit(depart::art::gran(), 96, 88, {false, 3, kClear});
        };
        if (tale_ == 0 && page == 1) photo();
        if (tale_ == 0 && page >= 2) s.blit(depart::art::hero(page == 4 ? 1 : 0, page == 4 ? t_ / 6 : 0), 96, 112, {false, 3, kClear});
        if ((tale_ == 2 && page > 0) || tale_ == 3 || (tale_ == 5 && page == 1) || (tale_ == 5 && page == 8)) photo();
        if (tale_ == 2 && page == 0) for (int i = 0; i < 4; ++i) s.blit(depart::art::foe(i == 3 ? Robot : i), 40 + i * 42, 122 - (t_ / 14 + i) % 2 * 2, {false, 2, kClear});
        if (tale_ == 4 || (tale_ == 5 && (page == 0 || page == 2 || page == 4))) s.blit(depart::art::bossArt(), 88, 84, {false, 2, kClear});
        if (tale_ == 5 && page == 4) s.blit(depart::art::hero(2, 0), 58, 116, {true, 3, kClear});
        if ((tale_ == 5 && (page == 3 || page == 5 || page == 7)) || (tale_ == 6 && page != 1))
            for (int i = 0; i < 9; ++i) s.blit(depart::art::foe(i), 46 + i * 16, 84 - ((t_ / 14 + i) % 2));
        if (tale_ == 1 && page == 0) s.blit(depart::art::hero(0, 0), 60, 100, {false, 3, kClear}), s.blit(depart::art::foe(firstFriend()), 124, 100 - (t_ / 14 % 2) * 3, {false, 3, kClear});
        if (tale_ == 7)
            for (int i = 0; i < 6; ++i) s.blit(depart::art::person(i), 30 + i * 32, 142 - (t_ / 16 + i) % 2), s.blit(depart::art::foe(i * 2), 46 + i * 32, 144 - (t_ / 14 + i) % 2);
        if (tale_ == 8) {
            if (page == 2) photo();
            else for (int i = 0; i < kNushi; ++i) if (page == 1 || book_.pieces >> i & 1) s.blit(page == 1 ? depart::art::nushi(Cake + i, i ? 0 : 5) : depart::art::piece(i), 34 + i * 36, 112, {false, page == 1 ? 1 : 2, page == 1 ? hex(0x181038) : kClear});
        }
        if (tale_ == 9) {
            if (page < 3) for (int i = 0; i < kNushi; ++i) s.blit(depart::art::piece(i), 40 + i * 34, 120 + static_cast<int>(std::sin(static_cast<float>(t_ + i * 20) * .06f) * 4.f), {false, 2, kClear});
            if (page < 3) for (int i = 0; i < 160 * std::min(typed_, 60) / 60 * (page > 0); ++i) s.pset(40 + i, 150 + static_cast<int>(std::sin(static_cast<float>(i) * .2f) * 3.f), red), s.pset(40 + i, 151 + static_cast<int>(std::sin(static_cast<float>(i) * .2f) * 3.f), red);
            if (page >= 3) s.blit(depart::art::tsugi(), 93, page == 3 ? 104 : 104 - std::abs(t_ % 40 - 20) / 3, {false, 3, page == 3 ? hex(0xfff0b0) : kClear});
        }
        panel(s, 6, 164, 228, 112);
        const char* text = taleText();
        s.text(18, 174, upto(flow(text, 25), typed_), paper, kClear, 11);
        if (typed_ >= letters(text) && t_ % 40 < 26) uri::art::drawArrow(s, 220, 264, 2, gold);
    }
    int firstFriend() const {
        for (int k = 0; k < kFriends; ++k) if (book_.count[k]) return k;
        return Shrimp;
    }
    static const char* nameOf(int who) { return who == Visitor ? "" : who == Gran ? "なおしやさん" : who == Tsugi ? "ツギ" : who >= Cake && who < BreedCount ? breeds[who].name : who >= 0 && who < FoeCount ? cast[who].name : ""; }
    void face(Screen& s, int x, int y, int who, int z) {
        if (who == Visitor) s.blit(depart::art::person(losts[owner_].look), x, y, {false, z, kClear});
        else if (who == Gran) s.blit(depart::art::gran(), x, y, {false, z, kClear});
        else if (who == Tsugi) s.blit(depart::art::tsugi(), x - 2, y - 2, {false, z, kClear});
        else if (who >= Cake) s.blit(depart::art::nushi(who, who == Cake ? 5 : 0), x + 4, y + 4, {false, 1, kClear});
        else if (who >= 0) portrait(s, x, y, who, book_.shiny >> who & 1, z);
    }
    void drawTalk(Screen& s) {
        const Say& l = lines_[std::min(said_, lines_.size() - 1)];
        s.fillRect(0, 222, 240, 66, ink), s.hline(0, 222, 240, gold), s.hline(0, 224, 240, dusk);
        const bool who = l.who >= 0;
        const int x = who ? 62 : 14, w = who ? 21 : 26, up = typed_ < letters(l.text) && t_ / 5 % 2;
        if (who) {
            face(s, 7, 231 - up * 2, l.who, 3);
            s.text(x, 229, l.who == Visitor ? losts[owner_].owner : nameOf(l.who), gold);
        }
        s.text(x, who ? 243 : 234, upto(flow(l.text, w), typed_), paper, kClear, 11);
        if (typed_ >= letters(l.text) && t_ % 40 < 26) uri::art::drawArrow(s, 228, 279, 2, gold);
    }
    // おもいでの ばめん: セピアいろの デパート
    void drawDream(Screen& s) {
        const Say& l = lines_[std::min(said_, lines_.size() - 1)];
        s.gradientV(0, 0, 240, 200, hex(0x5c4430), hex(0xc89858));
        for (int x = 0; x < 240; x += 40) s.fillRect(x, 22, 26, 60, hex(0xe8c888)), s.fillRect(x + 12, 22, 2, 60, hex(0x8c6840)), s.fillRect(x, 50, 26, 2, hex(0x8c6840));
        s.fillRect(0, 150, 240, 60, hex(0x8c6440));
        for (int y = 156; y < 210; y += 10) s.hline(0, y, 240, hex(0x7c5838));
        for (int i = 0; i < 24; ++i) {  // ひかりの ほこり
            const int a = (i * 53 + t_ / 3 * (1 + i % 2)) % 240, b = (i * 37 + 200 - t_ / 5 % 200) % 200;
            s.blendRect(a, b, 2, 2, paper, 5 + i % 6);
        }
        bool gran = false;
        for (auto& q : lines_) gran = gran || q.who == Gran;
        const int bob = typed_ < letters(l.text) ? t_ / 6 % 2 * 2 : 0;
        if (gran) {
            face(s, 34, 78 - (l.who == Gran ? bob : 0), Gran, 5);
            face(s, 134, 94 - (l.who == talker_ ? bob : 0), talker_, 4);
            s.fillRect(110, 140, 30, 1, red), s.fillRect(140, 134, 1, 7, red);  // あかい いと
        } else {
            face(s, 80, 74 - bob, talker_, 5);
        }
        s.fillRect(0, 0, 240, 16, ink), s.fillRect(0, 204, 240, 84, ink), s.hline(0, 204, 240, gold);
        mid(s, 4, std::string(cast[talker_].name) + "の おもいで " + std::to_string(book_.heard[talker_]) + "/3", gold);
        s.text(14, 212, nameOf(l.who), gold);
        s.text(14, l.who >= 0 ? 228 : 216, upto(flow(l.text, 26), typed_), paper, kClear, 13);
        if (typed_ >= letters(l.text) && t_ % 40 < 26) uri::art::drawArrow(s, 226, 276, 2, gold);
    }
    void portrait(Screen& s, int x, int y, int kind, int shiny, int z, bool known = true) {
        BlitOpts o;
        o.scale = z;
        if (!known) o.solid = hex(0x383468);
        if (kind == Boss) o.scale = std::max(1, z / 2), s.blit(depart::art::bossArt(), x, y, o);
        else s.blit(depart::art::pal(kind, known && shiny), x, y, o);
    }
    void stars(Screen& s, int x, int y, int n) {
        for (int i = 0; i < n; ++i) s.text(x + i * 9, y, "★", gold);
    }
    void drawHome(Screen& s) {
        shop_.draw(s, book_, t_, mode_ == Mode::Home);
        s.fillRect(0, 236, 240, 52, ink), s.hline(0, 236, 240, dusk);
        if (mode_ == Mode::Works) return drawWorks(s);
        if (mode_ == Mode::Ready) return drawReady(s);
        s.text(6, 242, notice_, gold);
        s.text(6, 257, "たすけた こ " + std::to_string(book_.rescued()) + "/" + std::to_string(kFriends) + "  コイン " + std::to_string(book_.coins), paper);
        const Shop::Spot n = shop_.near();
        s.text(6, 272, n == Shop::Door ? "A よるの デパートへ" : n == Shop::Counter ? "A おみせの どうぐを なおす" : n == Shop::Shelves ? "A アルバム" : n == Shop::Friend ? "A はなす" : "うえ: とびら  ひだり: レジ  みぎ: アルバム", sky);
    }
    void drawWorks(Screen& s) {
        panel(s, 6, 20, 228, 212);
        s.text(18, 30, "おみせの どうぐを なおす", gold);
        const std::string c = std::to_string(book_.coins) + "コイン";
        s.text(222 - Screen::textWidth(c), 30, c, gold);
        for (int i = 0; i < FacilityCount; ++i) {
            const int y = 46 + i * 30, lv = book_.fac[i];
            s.roundRect(12, y, 216, 28, i == sub_ ? dusk : ink, i == sub_ ? gold : dusk);
            s.text(20, y + 4, works[i].name, paper);
            for (int k = 0; k < 3; ++k) s.fillRect(128 + k * 8, y + 5, 6, 6, k < lv ? mint : navy);
            const std::string p = lv >= 3 ? "MAX" : std::to_string(works[i].cost[lv]);
            s.text(220 - Screen::textWidth(p), y + 4, p, lv >= 3 ? mint : book_.coins >= works[i].cost[lv] ? gold : red);
            s.text(20, y + 16, works[i].desc[std::min(lv, 2)], dim);
        }
        s.text(6, 246, notice_, gold), s.text(6, 270, "A そだてる  B もどる", sky);
    }
    void drawReady(Screen& s) {
        panel(s, 6, 40, 228, 192);
        mid(s, 50, "だい " + std::to_string(book_.nights + 1) + "や", gold, 2);
        const int most = book_.fac[AtBell];
        const auto v = residents();
        if (!most) {
            mid(s, 86, "よるの デパートへ でかける?", paper);
            mid(s, 112, "「よびりん」が あると おみせの", dim), mid(s, 124, "なかまと いっしょに いけます", dim);
            mid(s, 164, "まだ むかえに いっていない こ", sky);
            int x = 120 - std::min(7, book_.missing()) * 14, n = 0;
            for (int k = 0; k < kNeeded && n < 7; ++k)
                if (!book_.count[k]) portrait(s, x + 6 + n++ * 28, 180, k, 0, 1, false);
        } else {
            mid(s, 74, "だれと いく? " + std::to_string(guests_.size()) + "/" + std::to_string(most), paper);
            for (size_t i = 0; i < v.size(); ++i) {
                const int x = 16 + static_cast<int>(i) % 7 * 30, y = 88 + static_cast<int>(i) / 7 * 34, k = v[i];
                const bool on = std::find(guests_.begin(), guests_.end(), k) != guests_.end();
                s.roundRect(x, y, 27, 31, on ? hex(0x2c6048) : ink, static_cast<int>(i) == cur_ ? gold : on ? mint : dusk);
                portrait(s, x + 5, y + 3, k, book_.shiny >> k & 1, 1);
                for (int q = 0; q < book_.star[k]; ++q) s.fillRect(x + 6 + q * 6, y + 23, 4, 4, gold);
            }
            if (!v.empty()) {
                const int k = v[static_cast<size_t>(cur_)];
                s.text(18, 162, cast[k].name, gold), s.text(120, 162, talents[k].skill, mint);
                s.text(18, 176, talents[k].desc, paper);
            }
            for (int i = 0; i < kCombos; ++i) {
                const bool a = std::find(guests_.begin(), guests_.end(), combos[i].a) != guests_.end(), b = std::find(guests_.begin(), guests_.end(), combos[i].b) != guests_.end();
                if (a && b) mid(s, 208, std::string("がったい: ") + (book_.combos >> i & 1 ? combos[i].name : "なにか おきそう…!"), gold);
            }
        }
        s.text(6, 250, most ? "A えらぶ  START しゅっぱつ" : "A しゅっぱつ", gold), s.text(6, 270, "B もどる", sky);
    }
    void drawJoin(Screen& s) {
        const Ally& a = g_.waiting[0];
        s.blendRect(0, kTop, 240, kViewH, night, 8);
        const int in = std::max(0, 10 - (t_ - sub_)) * 6;
        for (int i = 0; i < 16; ++i) {  // うしろの ひかり
            const float w = static_cast<float>(i) * .3927f + static_cast<float>(t_) * .02f;
            for (int k = 34; k < 62; ++k) s.fillRect(58 + static_cast<int>(std::cos(w) * static_cast<float>(k)), 106 + static_cast<int>(std::sin(w) * static_cast<float>(k)), 2, 2, a.shiny ? gold : i % 2 ? hex(0xff88b0) : mint);
        }
        portrait(s, 26, 74 + in, a.kind, a.shiny, 4);
        panel(s, 122, 44, 114, 104);
        s.text(130, 52, a.shiny ? "☆ひかる" : breeds[a.kind].name, a.shiny ? gold : sky);
        s.text(130, 64, cast[a.kind].name, gold);
        s.text(130, 82, talents[a.kind].skill, mint);
        s.text(130, 98, wrap(talents[a.kind].desc, 12), paper, kClear, 11);
        if (!book_.count[a.kind]) s.text(24, 46, "NEW!", t_ % 20 < 14 ? red : gold, ink);
        panel(s, 4, 154, 232, 78);
        s.text(14, 160, flow(book_.count[a.kind] ? "のこって いた おもいでの かけらだ。つれて かえれば ほんにんの ★が ふえる" : cast[a.kind].join[0].text, 26), paper, kClear, 11);
        if (g_.room4() > 0) {
            const char* names[] = {g_.party.size() < kTeam ? "いっしょに いこう!" : "カートに のって!", "またね"};
            for (int i = 0; i < 2; ++i) {
                s.text(36, 198 + i * 15, names[i], i == cur_ ? gold : paper);
                if (i == cur_) cursorAt(s, 24, 198 + i * 15);
            }
        } else {
            const int n = static_cast<int>(g_.party.size());
            s.text(14, 183, cur_ < n ? std::string(cast[g_.party[static_cast<size_t>(cur_)].kind].name) + "と かわる" : "この こと おわかれ する", gold);
            for (int i = 0; i <= n; ++i) {
                const int x = 12 + i * 21;
                if (i == cur_) s.rect(x - 1, 196, 19, 27, gold);
                if (i < n) portrait(s, x, 198, g_.party[static_cast<size_t>(i)].kind, g_.party[static_cast<size_t>(i)].shiny, 1);
                else s.text(x + 5, 204, "×", red);
                if (i < n) for (int q = 0; q < g_.party[static_cast<size_t>(i)].star; ++q) s.fillRect(x + 2 + q * 5, 217, 3, 3, gold);
            }
        }
    }
    static std::string wrap(std::string_view m, int width) {
        std::string o;
        int n = 0;
        for (size_t i = 0; i < m.size();) {
            const size_t from = i;
            const uint32_t cp = nextCodepoint(m, i);
            if (cp == '\n' || n == width) o += '\n', n = 0;
            if (cp == '\n' || (cp == ' ' && !n)) continue;
            o += m.substr(from, i - from), ++n;
        }
        return o;
    }
    void drawSkill(Screen& s) {
        s.blendRect(0, kTop, 240, kViewH, night, 6);
        const int pair = g_.comboPair();
        static constexpr const char* arrow[] = {"←", "↑", "→"};
        for (int i = 0; i < kTeam; ++i) {
            const auto k = static_cast<size_t>(i);
            const int y = 40 + i * 38;
            const bool on = g_.ready(k);
            s.roundRect(8, y, 224, 35, on ? hex(0x4c3c18) : ink, on ? gold : dusk);
            s.text(15, y + 13, arrow[i], on ? gold : dim);
            if (k >= g_.party.size()) { s.text(48, y + 13, "あいている", dim); continue; }
            const Ally& a = g_.party[k];
            portrait(s, 28, y + 9, a.kind, a.shiny, 1);
            s.text(50, y + 4, talents[a.kind].skill, on ? paper : dim);
            if (!on) {
                const std::string left = a.tired ? "へとへと" : "あと" + std::to_string((talents[a.kind].turns - a.charge + g_.perks[Cheer]) / (1 + g_.perks[Cheer]));
                s.text(226 - Screen::textWidth(left), y + 4, left, dim);
            }
            s.text(50, y + 15, talents[a.kind].desc, on ? sky : dim, kClear, 9);
        }
        const bool go = g_.comboReady() >= 0;
        s.roundRect(8, 158, 224, 52, go ? hex(0x8c1848) : ink, go && t_ % 16 < 10 ? gold : dusk);
        s.text(15, 180, "↓", go ? gold : dim);
        if (pair >= 0) {
            const bool known = book_.combos >> pair & 1;
            s.text(30, 164, "がったいわざ", go ? paper : dim);
            s.text(30, 177, known ? combos[pair].name : "？？？ なにか おきそう!", go ? gold : dim);
            s.text(30, 189, known ? combos[pair].desc : go ? "ふたりの ちからが みなぎっている" : "ふたりの ちからが たまるのを まとう", go ? paper : dim, kClear, 10);
        } else {
            s.text(30, 170, "がったいわざ", dim), s.text(30, 186, "きの あう ふたりを ならべてみよう", dim);
        }
        mid(s, 218, "むきボタンで だす   B もどる", sky);
    }
    bool gateNext() const { return g_.floor + 1 == kRoof - 1; }  // つぎの かいにも ひじょうぐちが ある
    void drawLair(Screen& s) {
        const int n = nushiOn(g_.floor);
        const Nushi& q = nushis[n];
        panel(s, 14, 70, 212, 130);
        const bool met = book_.foes >> (Cake + n) & 1;
        s.blit(depart::art::nushi(Cake + n, n ? 0 : 5), 26, 82, {false, 1, met ? kClear : hex(0x504090)});
        s.text(68, 84, met ? breeds[Cake + n].name : "おおきな けはいが する", gold);
        s.text(68, 98, known() ? "かおを みて うなずいた" : "この かいの ぬしが いる", paper);
        const std::string a[] = {known() ? "とおして もらう" : "ぬしの まへ すすむ", known() ? "もう いちど てあわせ する" : "まだ もどる"};
        const std::string b[] = {known() ? "ひじょうぐちの まえへ" : "かつまで もどれない。よういは いい?", known() ? std::string(stuff[q.gift].name) + "などが もらえる" : "エレベーターけんでも とおれる"};
        for (int i = 0; i < 2; ++i) {
            const int y = 124 + i * 33;
            s.roundRect(22, y, 196, 30, i == cur_ ? dusk : ink, i == cur_ ? gold : dusk);
            s.text(32, y + 5, a[i], paper), s.text(32, y + 17, b[i], i == cur_ ? sky : dim);
        }
    }
    void drawGate(Screen& s) {
        panel(s, 4, 32, 232, 200);
        s.fillRect(14, 42, 22, 28, hex(0x208858)), s.fillRect(18, 46, 14, 24, paper), s.fillRect(22, 50, 4, 4, hex(0x208858)), s.fillRect(20, 55, 8, 3, hex(0x208858)), s.fillRect(22, 58, 3, 7, hex(0x208858));
        s.text(44, 44, "ひじょうぐち", mint, kClear), s.text(44, 58, "いまなら みんなで かえれる。", paper);
        const auto v = strays();
        for (size_t i = 0; i < v.size(); ++i) portrait(s, 16 + static_cast<int>(i) * 22, 78 - (t_ / 12 + static_cast<int>(i)) % 2, v[i].kind, v[i].shiny, 1);
        if (v.empty()) s.text(16, 82, "まだ だれも つれていない…", dim);
        s.text(16, 99, v.size() > 1 ? "たおれると つれて かえれるのは 1たいだけ" : "", red);
        const bool top = g_.floor == kRoof - 1;
        const char* names[] = {"なおしやへ かえる", top ? "おくじょうへ いどむ" : "あかるい みちを すすむ", "くらい みちを すすむ"};
        const std::string notes[] = {"コイン " + std::to_string(g_.coins) + "と " + std::to_string(v.size()) + "たいを つれて かえる",
                                     top ? "おおどけいが まっている" : std::to_string(g_.floor + 1) + "かい " + floorNames[g_.floor + 1] + "へ", "あいては つよい。ひかる こが いるかも"};
        for (int i = 0; i < (top ? 2 : 3); ++i) {
            const int y = 112 + i * 27;
            s.roundRect(12, y, 216, 25, i == cur_ ? dusk : ink, i == cur_ ? gold : dusk);
            s.text(22, y + 3, names[i], i == 2 ? hex(0xd0a0ff) : paper), s.text(22, y + 14, notes[i], i == cur_ ? sky : dim);
        }
        s.text(16, 198, top ? "この うえに いる" : "この さきで あえそうな こ", gold);
        int n = 0;
        for (int k = 0; k < FoeCount; ++k)
            if (top ? k == Boss : (lives(k, g_.floor + 1) || (!gateNext() && lives(k, g_.floor + 2)))) {
                if (k == Boss) s.blit(depart::art::bossArt(), 150, 194);
                else portrait(s, 16 + n * 34, 210, k, 0, 1, book_.count[k] > 0);
                if (k != Boss && !book_.count[k]) s.text(16 + n * 34 + 17, 212, "!", t_ % 30 < 20 ? red : gold);
                ++n;
            }
    }
    void drawTeam(Screen& s) {
        panel(s, 4, 32, 232, 252);
        s.text(14, 40, "もちもの", dim), s.text(70, 40, "なかま", gold), s.text(196, 40, "←→", sky);
        const int n = static_cast<int>(g_.party.size());
        if (!n) mid(s, 120, "まだ だれも いない", dim);
        for (int i = 0; i < n; ++i) {
            const int y = 54 + i * 19 + (i >= kTeam ? 10 : 0);
            const Ally& a = g_.party[static_cast<size_t>(i)];
            if (i == kTeam) s.text(14, y - 9, "カート", dim);
            if (i == sub_) s.fillRect(8, y - 1, 224, 19, dusk);
            if (i == held_) s.rect(8, y - 1, 224, 19, gold);
            portrait(s, 14, y, a.kind, a.shiny, 1);
            s.text(36, y + 5, cast[a.kind].name, i == held_ ? gold : paper);
            stars(s, 122, y + 5, a.star);
            s.text(156, y + 5, a.tired ? "へとへと" : std::to_string(a.hp) + "/" + std::to_string(g_.allyMax(a)), a.tired ? red : mint);
        }
        s.hline(12, 232, 216, dusk);
        if (n) {
            const int k = g_.party[static_cast<size_t>(std::min(sub_, n - 1))].kind;
            s.text(14, 237, talents[k].skill, mint), s.text(14, 248, talents[k].desc, paper, kClear, 10);
        }
        s.text(14, 271, held_ >= 0 ? "だれと いれかえる?" : "A いれかえ  B とじる", sky);
    }
    void drawLast(Screen& s) {
        s.gradientV(0, 0, 240, 288, night, navy);
        mid(s, 22, "おやすみ…", gold, 2);
        mid(s, 46, "かねが なる。まきもどしが はじまる", dim);
        const auto v = strays();
        if (v.empty()) {
            mid(s, 110, "めを さますと なおしやの まえだった。", paper), mid(s, 128, "つぎは だれかを つれて かえろう。", paper);
        } else {
            mid(s, 68, "うすれる いしきの なかで", paper), mid(s, 82, "ひとりの てを ぎゅっと にぎった。", paper);
            const Ally& a = v[static_cast<size_t>(cur_)];
            portrait(s, 88, 102, a.kind, a.shiny, 4);
            mid(s, 172, cast[a.kind].name, gold);
            mid(s, 186, !book_.count[a.kind] ? "はじめての こ!" : a.shiny ? "ひかる こ!" : "★" + std::to_string(a.star), mint);
            for (size_t i = 0; i < v.size(); ++i) {
                const int x = 120 - static_cast<int>(v.size()) * 12 + static_cast<int>(i) * 24;
                if (static_cast<int>(i) == cur_) s.rect(x, 204, 22, 22, gold);
                portrait(s, x + 3, 207, v[i].kind, v[i].shiny, 1);
            }
            mid(s, 236, "だれを つれて かえる? (うえ・した)", paper);
        }
        mid(s, 262, "A なおしやへ", sky);
    }
    void drawParade(Screen& s) {
        s.gradientV(0, 0, 240, 288, hex(0x40305c), hex(0x90583c));
        for (int i = 0; i < 40; ++i) s.fillRect(i * 71 % 240, (i * 47 + t_ * (1 + i % 3)) % 288, 3, 3, i % 3 ? gold : i % 2 ? red : mint);
        const int n = static_cast<int>(home_.size());
        if (page_ < n) {
            const Ally& a = home_[static_cast<size_t>(page_)];
            const int k = t_ - paradeAt_, jump = k < 24 ? std::abs(12 - k % 24) * 2 : 24;
            for (int i = 0; i < 14; ++i) {
                const float w = static_cast<float>(i) * .449f + static_cast<float>(t_) * .03f;
                for (int d = 56; d < 100; d += 2) s.fillRect(120 + static_cast<int>(std::cos(w) * static_cast<float>(d)), 118 + static_cast<int>(std::sin(w) * static_cast<float>(d)), 3, 3, a.shiny ? gold : hex(0xffb0c8));
            }
            portrait(s, 72, 48 + jump, a.kind, a.shiny, 6);
            const int f = fresh2_[static_cast<size_t>(page_)];
            if (f) mid(s, 20, f == 1 ? "NEW!" : f == 2 ? "ひかる こ!" : "★アップ", gold, 3);
            panel(s, 14, 206, 212, 54);
            mid(s, 214, f == 1 ? std::string(cast[a.kind].name) + "が なおしやに きた!" : f == 3 ? std::string(cast[a.kind].name) + "の おもいでが もどった!" : std::string(cast[a.kind].name) + "が かえってきた", paper);
            if (f == 1 || f == 3) mid(s, 246, "おみせで はなしを きいてみよう", sky);
            const int st = book_.star[a.kind];
            for (int q = 0; q < st; ++q) s.text(120 - st * 5 + q * 10, 230, "★", gold);
            return;
        }
        panel(s, 14, 40, 212, 200);
        mid(s, 52, won_ ? "だい せいこう!" : n ? "ただいま!" : "ただいま…", gold, 2);
        for (int i = 0; i < n; ++i) portrait(s, 120 - n * 11 + i * 22, 82 - (t_ / 12 + i) % 2, home_[static_cast<size_t>(i)].kind, home_[static_cast<size_t>(i)].shiny, 1);
        const std::pair<const char*, std::string> rows[] = {{"たどりついた かい", g_.floor == kRoof ? "おくじょう" : std::to_string(g_.floor) + "かい"},
            {"てに いれた コイン", "+" + std::to_string(earned_)}, {"おみせの なかま", std::to_string(book_.rescued()) + "/" + std::to_string(kFriends)}};
        for (int i = 0; i < 3; ++i) s.text(28, 114 + i * 18, rows[i].first, sky), s.text(212 - Screen::textWidth(rows[i].second), 114 + i * 18, rows[i].second, paper);
        for (int i = 0; i < kFriends; ++i) portrait(s, 30 + i % 7 * 26, 172 + i / 7 * 20, i, book_.shiny >> i & 1, 1, book_.count[i] > 0);
        mid(s, 222, "A なおしやへ", sky);
    }
    void drawGame(Screen& s) {
        const int since = t_ - acted_;
        field(s, g_, live_, t_, std::clamp((since - g_.hold) * 256 / moveLen_, 0, 256), since);
        if (g_.phase == Phase::Play) {
            for (auto& f : g_.foes)
                if (f.x == barkX_ && f.y == barkY_ && t_ > barkT_ && t_ < barkT_ + 80) bubble(s, (f.x - g_.x) * 16 + kMeX + 8, (f.y - g_.y) * 16 + kMeY, bark_);
            if (t_ > voiceT_ && t_ < voiceT_ + 80)
                for (size_t i = 0; i < kTeam; ++i)
                    if (g_.active(i) && g_.party[i].kind == voiceWho_ && g_.party[i].x >= 0) bubble(s, (g_.party[i].x - g_.x) * 16 + kMeX + 8, (g_.party[i].y - g_.y) * 16 + kMeY, voice_);
            const int r = g_.roomAt(g_.x, g_.y), k = t_ - roomAt_;
            if (r != kHall && g_.floor < kRoof && !g_.lair && k < 110 && mode_ == Mode::Play) {  // コーナーの かんばん
                const int c = g_.rooms[static_cast<size_t>(r)].corner;
                const char* name = c >= 0 ? corners[c].name : "うりぼうの ばいてん";
                const int w = Screen::textWidth(name) + 24, y = kTop + 6 - std::max(0, 6 - k) * 4 - std::max(0, k - 104) * 4;
                s.roundRect(120 - w / 2, y, w, 16, accent(c), paper), mid(s, y + 4, name, paper);
            }
        }
        cutin(s, g_, since);
        hud(s, g_, t_);
        messages(s, g_, fresh_, t_);
        switch (mode_) {
            case Mode::News: {
                panel(s, 6, 86, 228, 96);
                const std::string text = newsText();
                s.text(16, 95, page_ ? "♪おしらせ" : "♪ピンポンパンポーン", gold);
                s.text(16, 114, upto(text, typed_), paper, kClear, 14);
                if (typed_ >= letters(text) && t_ % 40 < 26) uri::art::drawArrow(s, 220, 170, 2, gold);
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
                s.fillRect(170, 245, 6, 6, red), s.text(180, 244, "ざんぞう", paper);
                if (!(book_.lost >> (g_.floor - 1) & 1) && g_.floor < kRoof) s.text(22, 220, "わすれものが どこかに ある", sky);
                if (g_.floor < kRoof) {  // コーナーの いろと なまえ (みつけた へやだけ)
                    int y = 256;
                    for (int q : {layout[g_.floor][0], layout[g_.floor][1], layout[g_.floor][2], static_cast<int>(StaffRoom)}) {
                        bool seen = false;
                        for (auto& m : g_.rooms) seen = seen || (m.corner == q && g_.known[static_cast<size_t>(Game::id(m.x + m.w / 2, m.y + m.h / 2))]);
                        const int x = q == layout[g_.floor][0] || q == layout[g_.floor][2] ? 8 : 124;
                        s.fillRect(x, y + 1, 6, 6, seen ? accent(q) : dusk), s.text(x + 10, y, seen ? corners[q].name : "？？？", seen ? sky : dim);
                        if (x == 124) y += 12;
                    }
                }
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
            case Mode::Join: drawJoin(s); break;
            case Mode::Skill: drawSkill(s); break;
            case Mode::Lair: drawLair(s); break;
            case Mode::Gate: drawGate(s); break;
            case Mode::Team: drawTeam(s); break;
            default: break;
        }
    }
    void drawBag(Screen& s) {
        panel(s, 4, 32, 232, 252);
        const bool mixing = mode_ == Mode::Combine;
        s.text(14, 40, mixing ? "あわせる" : "もちもの", gold);
        if (!mixing) s.text(70, 40, "なかま ←→", dim);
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
        mid(s, 66, g_.level ? "レベル " + std::to_string(g_.level + 1) + "!" : std::string("こうぐばこ"), gold, 2);
        mid(s, 88, "とくぎを 1つ えらぼう", paper);
        for (int i = 0; i < 3; ++i) {
            const int y = 104 + i * 35;
            const int p = g_.offer[i];
            s.roundRect(22, y, 196, 31, i == cur_ ? dusk : ink, i == cur_ ? gold : dusk);
            s.text(32, y + 5, skills[p].name, i == cur_ ? gold : paper);
            s.text(32, y + 18, skills[p].desc, i == cur_ ? paper : dim);
        }
    }
    void drawHelp(Screen& s) {
        panel(s, 6, 14, 228, 260);
        static constexpr const char* heads[3] = {"そうさ", "デパートの きまり", "いきのこる コツ"};
        static constexpr const char* text[3] = {
            "じゅうじ  あるく・ぶつかって こうげき\n\nA  なかまの わざ\n(かいだんの うえでは のぼる)\n\nB  もちもの ← → なかま\n\nR+じゅうじ  はしる\n\nL  1ターン まつ\n(ながおしで やすむ)\n\nSELECT  ちず\n\nSTART  ひとやすみ・セーブ",
            "おそってくるのは むかしの よるの\nざんぞう。おちつかせると、かくれて\nいた ほんにんが でてくる ことも。\n\n3たいまで いっしょに たたかい\nのこりは カートに のる。\n\n2・4・6・8・9かいの かいだんには\nぬしが いる。その さきが ひじょうぐち。\n\nかえれば みんな たすかる。\nたおれると たすかるのは 1たい。\n\nたべものは どの かいでも\nきゅうけいしつに ある。",
            "がったいわざは きの あう ふたりで。\nいろいろ ならべて ためそう。\nおなじ こ の ざんぞうを つれて\nかえると ★と おもいでが ふえる。\n\nおねがいを かなえると とくべつな\nちからを かしてくれる。\n\nどの かいにも わすれものが 1つ。\nいつか もちぬしが くるかも。\n\nもちものの「あわせる」で\nつよい どうぐを つくれる。\n\nねむけは コーヒーや パンで さます。\nコインで おみせの どうぐを なおすと\nつぎの よるが らくに なる。"};
        mid(s, 26, heads[helpPage_], gold);
        s.text(15, 46, text[helpPage_], paper);
        mid(s, 258, "← " + std::to_string(helpPage_ + 1) + "/3 →   B もどる", sky);
    }
    void drawAlbum(Screen& s) {
        s.gradientV(0, 0, 240, 288, navy, ink);
        static constexpr const char* tabs[] = {"なかま", "がったい", "あわせわざ", "フロア", "わすれもの", "ぬし"};
        static constexpr int tabX[] = {6, 40, 82, 132, 166, 216};
        for (int i = 0; i < kTabs; ++i) s.text(tabX[i], 8, tabs[i], i == tab_ ? gold : dim);
        s.text(200, 275, "L R", sky), s.hline(8, 20, 224, dusk);
        if (tab_ == 0) {
            for (int i = 0; i < FoeCount; ++i) {
                const int x = 14 + i % 5 * 44, y = 28 + i / 5 * 46;
                s.roundRect(x, y, 38, 42, i == sub_ ? dusk : ink, i == sub_ ? gold : dusk);
                portrait(s, x + 3, y + 3, i, book_.shiny >> i & 1, 2, book_.count[i] > 0);
                for (int q = 0; q < book_.star[i]; ++q) s.fillRect(x + 12 + q * 6, y + 36, 4, 4, gold);
            }
            const bool met = book_.foes >> sub_ & 1, home = book_.count[sub_] > 0;
            panel(s, 6, 170, 228, 96);
            s.text(16, 180, home ? cast[sub_].name : met ? breeds[sub_].name : "？？？", gold);
            if (home) s.text(108, 180, cast[sub_].title, sky);
            if (home && sub_ < kFriends) s.text(16, 196, std::string("おねがい: ") + (!book_.heard[sub_] ? "まだ きいていない" : book_.wishes >> sub_ & 1 ? "かなった!" : cast[sub_].hint), paper), s.text(16, 209, book_.wishes >> sub_ & 1 ? std::string("とくべつ: ") + cast[sub_].trait : std::string("おもいで ") + std::to_string(book_.heard[sub_]) + "/3", gold);
            else if (met || home) s.text(16, 196, breeds[sub_].desc, paper, kClear, 12);
            if (home && sub_ < kFriends) s.text(16, 226, talents[sub_].skill, mint), s.text(16, 238, talents[sub_].desc, paper, kClear, 11);
            else if (!home) s.text(16, 226, sub_ == Boss ? "みんなが そろったら…" : sub_ == Guard ? "おなじ かいで ながく まつと くる" : std::to_string(homeFloor(sub_)) + "かい " + floorNames[homeFloor(sub_)] + "で まっている", sky);
        } else if (tab_ == 1) {
            for (int i = 0; i < kCombos; ++i) {
                const int y = 25 + i * 20;
                const bool known = book_.combos >> i & 1;
                if (i == sub_) s.fillRect(8, y - 1, 224, 19, dusk);
                portrait(s, 12, y, combos[i].a, 0, 1, known || book_.count[combos[i].a]), portrait(s, 34, y, combos[i].b, 0, 1, known);
                s.text(58, y + 5, known ? combos[i].name : "？？？", known ? paper : dim);
            }
            panel(s, 6, 230, 228, 40);
            s.text(14, 238, book_.combos >> sub_ & 1 ? combos[sub_].desc : "ふたりを ならべて ためそう", paper);
        } else if (tab_ == 5) {  // ぬし
            for (int i = 0; i < kNushi; ++i) {
                const int y = 25 + i * 40;
                const bool met = book_.foes >> (Cake + i) & 1, have = book_.pieces >> i & 1;
                if (i == sub_) s.fillRect(8, y - 1, 224, 39, dusk);
                s.text(14, y + 15, std::to_string(nushis[i].floor) + "F", met ? gold : dim);
                s.blit(depart::art::nushi(Cake + i, i ? 0 : 5), 34, y + 2, {false, 1, met ? kClear : hex(0x383468)});
                s.text(78, y + 8, met ? breeds[Cake + i].name : "？？？", met ? paper : dim);
                if (have) s.blit(depart::art::piece(i), 78, y + 20);
                s.text(94, y + 23, have ? nushis[i].piece : "かけらは まだ ない", have ? gold : dim);
            }
            panel(s, 6, 230, 228, 40);
            s.text(14, 237, flow(book_.pieces >> sub_ & 1 ? nushis[sub_].note : book_.foes >> (Cake + sub_) & 1 ? nushis[sub_].tip : "エスカレーターの まえに いる", 26), paper, kClear, 13);
        } else if (tab_ == 4) {  // わすれもの
            for (int i = 0; i < kLost; ++i) {
                const int y = 25 + i * 22;
                const bool have = book_.lost >> i & 1, back = book_.back >> i & 1;
                if (i == sub_) s.fillRect(8, y - 1, 224, 21, dusk);
                s.text(14, y + 6, std::to_string(i + 1) + "F", have ? gold : dim);
                if (have) keepsake(s, 34, y + 1, t_);
                s.text(56, y + 6, have ? losts[i].name : "？？？", have ? paper : dim);
                if (back && *losts[i].owner) s.blit(depart::art::person(losts[i].look), 210, y + 2);
                else if (back) s.text(214, y + 6, "○", gold);
            }
            panel(s, 6, 230, 228, 40);
            s.text(14, 237, book_.lost >> sub_ & 1 ? flow(losts[sub_].note, 26) : "この かいの どこかに ある", paper, kClear, 13);
        } else if (tab_ == 3) {  // フロアあんない。うえの かいから ならべる
            for (int i = 0; i < kRoof; ++i) {
                const int f = kRoof - i, y = 25 + i * 20;
                const bool seen = book_.best >= f;
                if (i == sub_) s.fillRect(8, y - 1, 224, 19, dusk);
                s.fillRect(10, y + 1, 20, 15, f == kRoof ? red : accent(layout[f][0])), s.text(f == kRoof ? 16 : 12, y + 5, f == kRoof ? "R" : std::to_string(f) + "F", ink);
                s.text(38, y + 5, seen ? floorNames[f] : "？？？", seen ? paper : dim);
                int x = 214;
                for (int k = kFriends - 1; k >= 0; --k)
                    if (lives(k, f)) portrait(s, x, y, k, 0, 1, book_.count[k] > 0), x -= 18;
            }
            panel(s, 6, 230, 228, 40);
            const int f = kRoof - sub_;
            std::string goods;
            if (f < kRoof) for (int q : layout[f]) goods += std::string(goods.empty() ? "" : " ") + corners[q].name;
            s.text(14, 236, book_.best < f ? "まだ いったことが ない" : f == kRoof ? "おおどけいの いる ところ" : flow(goods, 26), paper, kClear, 13);
        } else {
            for (int i = 0; i < kRecipes; ++i) {
                const int y = 25 + i * 14;
                const bool known = book_.recipes >> i & 1;
                if (i == sub_) s.fillRect(8, y - 1, 224, 14, dusk);
                const Recipe& q = recipes[i];
                if (known) {
                    s.blit(depart::art::icon(q.a), 14, y), s.text(29, y + 3, "+", paper), s.blit(depart::art::icon(q.b), 40, y);
                    s.text(56, y + 3, "=", paper), s.blit(depart::art::icon(q.out), 68, y), s.text(86, y + 3, stuff[q.out].name, paper);
                } else {
                    s.text(16, y + 3, "？ + ？ = ？？？", dim);
                }
            }
            panel(s, 6, 230, 228, 40);
            s.text(14, 238, book_.recipes >> sub_ & 1 ? stuff[recipes[sub_].out].desc : std::string("ヒント: ") + stuff[recipes[sub_].a].name + "と なにか", paper);
        }
        mid(s, 275, "B もどる", sky);
    }
};

class Cart final : public Cartridge {
    std::string_view title() const override { return kTitle; }
    std::string_view description() const override { return "しょうひんたちを つれだそう\nローグライク  A:きどう"; }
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
