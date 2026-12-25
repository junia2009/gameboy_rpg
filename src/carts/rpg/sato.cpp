// やおよろず: さとづくり … きろく・ときの すすみかた・ものがたりの だんかい・ちず
#include "sato.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>

#include "bond.h"
#include "extras.h"
#include "game.h"
#include "ui.h"

namespace uri::rpg {

const char* satoWhoName(int who) {
    static const char* const n[] = {"コヨミ", "シゲ", "ナエ", "マメ", "クロベ", "おばば"};
    return n[who >= 0 && who < kSatoPeople ? who : 0];
}

const SatoHouseDef& satoHouseDef(int k) {
    static const SatoHouseDef d[] = {
        {"あきち", "", 0, 0},
        {"ちゃや", "ゆうがた みんなが あつまる。\nまいにち おだんごを くれる。", 6, 2},
        {"かじば", "クワや なべを なおす。\nまいにち おこづかいが できる。", 4, 6},
        {"ゆや", "おゆに つかると ちびがみが\nすっかり げんきに なる。", 5, 5},
        {"まなびや", "マメや ちびがみが まなぶ。\nすむ こが なかよく なりやすい。", 7, 2},
        {"くすりや", "やくそうを ほして おく。\nまいにち くすりを くれる。", 5, 3},
        {"くら", "き・いし・みのりを しまう。\nまいにち すこし おおく ふえる。", 6, 4},
    };
    static_assert(std::size(d) == static_cast<size_t>(kHouseCount));
    return d[k >= 0 && k < kHouseCount ? k : 0];
}

bool satoWaiting(int s) {
    return s == kSatoWaitShige || s == kSatoWaitHut || s == kSatoWaitBuild || s == kSatoWaitWater || s == kSatoWaitKurobe || s == kSatoWaitLost;
}

int SatoState::room() const { return std::min(kSatoMates, main < kSatoInvite ? 0 : 2 + (main > kSatoWaitHut ? 1 : 0) + houses()); }

// ---------------------------------------------------------------- セーブ
std::string SatoState::pack() const {
    if (main == kSatoNew && memo == 0) return "";
    std::string o;
    auto put = [&](unsigned long long v) { o += (o.empty() ? "" : ".") + std::to_string(v); };
    for (int v : {main, sub, day, lived}) put(static_cast<unsigned long long>(v));
    put(weeds); put(junk); put(dig);
    for (int p : plot) put(static_cast<unsigned long long>(p));
    for (int v : {wood, stone, food}) put(static_cast<unsigned long long>(v));
    put(memo); put(static_cast<unsigned long long>(rice)); put(broken);
    for (int v : {ev, evA, evB, evStep, evLast}) put(static_cast<unsigned long long>(v));
    put(relics); put(guests); put(static_cast<unsigned long long>(date)); put(frames); put(gift);
    o += "/" + name + "/" + lamp + "/" + hero + "/";
    for (size_t i = 0; i < mates.size(); ++i)
        o += (i ? "," : "") + std::to_string(mates[i].days) + "." + std::to_string(mates[i].pal + 1) + "." + std::to_string(mates[i].kind);
    o += "/";
    for (size_t i = 0; i < notes.size(); ++i)
        o += (i ? "," : "") + std::to_string(notes[i].day) + "." + std::to_string(notes[i].id) + "." + notes[i].a + "." + notes[i].b;
    return o;
}

std::string SatoState::packMates() const {
    std::vector<Chibi> v;
    for (const auto& m : mates) v.push_back(m.c);
    return serializeParty(v);
}

namespace {
std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> v(1);
    for (char ch : s) {
        if (ch == d) v.emplace_back();
        else v.back() += ch;
    }
    return v;
}
}  // namespace

void SatoState::unpack(const std::string& s, const std::string& h) {
    *this = SatoState{};
    // すむ こは なにが あっても なくさない
    for (auto& c : deserializeParty(h, kSatoMates)) mates.push_back({c, 0, -1, 0});
    if (s.empty()) return;
    const auto part = split(s, '/');
    const auto num = split(part[0], '.');
    size_t k = 0;
    auto get = [&](long long lo, long long hi) -> long long {
        if (k >= num.size()) return lo;
        return std::clamp(std::strtoll(num[k++].c_str(), nullptr, 10), lo, hi);
    };
    auto i32 = [&](int lo, int hi) { return static_cast<int>(get(lo, hi)); };
    auto u32 = [&] { return static_cast<uint32_t>(get(0, 0xFFFFFFFFLL)); };
    main = i32(0, kSatoDone);
    sub = i32(0, 1 << 20);
    day = i32(0, 99999);
    lived = i32(0, 9999);
    weeds = u32();
    junk = u32();
    dig = static_cast<uint64_t>(get(0, (1LL << (kDigW * kDigH)) - 1));
    for (int& p : plot) {
        p = i32(0, kHouseCount - 1 + kSatoWork);
        if (p >= kHouseCount && p <= kSatoWork) p = 0;
    }
    wood = i32(0, 99);
    stone = i32(0, 99);
    food = i32(0, 99);
    memo = u32();
    rice = i32(0, 4);
    broken = u32() & 63u;
    ev = i32(0, kEvCount - 1);
    evA = i32(0, 63);
    evB = i32(0, 63);
    evStep = i32(0, 1023);
    evLast = i32(0, kEvCount - 1);
    relics = u32();
    guests = u32();
    date = i32(0, 1 << 28);
    frames = u32();
    gift = u32();
    if (part.size() > 1) name = part[1];
    if (part.size() > 2) lamp = part[2];
    if (part.size() > 3) hero = part[3];
    if (part.size() > 4 && !part[4].empty()) {
        const auto v = split(part[4], ',');
        for (size_t i = 0; i < v.size() && i < mates.size(); ++i) {
            const auto q = split(v[i], '.');
            if (q.size() < 3) continue;
            const int n = static_cast<int>(mates.size());
            mates[i].days = std::clamp(std::atoi(q[0].c_str()), 0, 99999);
            mates[i].pal = std::atoi(q[1].c_str()) - 1;
            mates[i].kind = std::clamp(std::atoi(q[2].c_str()), 0, 2);
            if (mates[i].pal < 0 || mates[i].pal >= n || mates[i].pal == static_cast<int>(i)) mates[i].pal = -1, mates[i].kind = 0;
        }
    }
    if (part.size() > 5 && !part[5].empty())
        for (const auto& e : split(part[5], ',')) {
            const auto q = split(e, '.');
            if (q.size() >= 4 && static_cast<int>(notes.size()) < kSatoNotes) notes.push_back({std::atoi(q[0].c_str()), std::atoi(q[1].c_str()), q[2], q[3]});
        }
    // こわれた きろくで とまらないように
    if (main >= kSatoInvite && name.empty() && main > kSatoName) name = "あかり";
    const int n = static_cast<int>(mates.size());
    if (ev != kEvNone && ((ev == kEvLostChild || ev == kEvRelic || ev == kEvQuarrel) && (evA >= n || (ev == kEvQuarrel && (evB >= n || evB == evA))))) ev = kEvNone;
}

// ---------------------------------------------------------------- ことば
Lines satoSay(const GameState& g, const std::vector<std::string>& pages) {
    constexpr int kWide = 18;
    Lines out;
    for (std::string p : pages) {
        auto swap = [&](std::string_view key, const std::string& v) {
            for (size_t i = p.find(key); i != std::string::npos; i = p.find(key, i + v.size())) p.replace(i, key.size(), v);
        };
        swap("{N}", g.name);
        swap("{S}", g.sato.call());
        std::vector<std::string> ls(1);
        std::string word;
        auto flush = [&] {
            if (word.empty()) return;
            while (codepointCount(word) > kWide) {  // ながい なまえが つづいた とき
                const std::string head(firstCodepoints(word, kWide));
                if (!ls.back().empty()) ls.emplace_back();
                ls.back() = head;
                word.erase(0, head.size());
            }
            std::string& l = ls.back();
            if (l.empty()) l = word;
            else if (codepointCount(l) + 1 + codepointCount(word) <= kWide) l += " " + word;
            else ls.push_back(word);
            word.clear();
        };
        for (char ch : p) {
            if (ch == ' ' || ch == '\n') {
                flush();
                if (ch == '\n') ls.emplace_back();
            } else {
                word += ch;
            }
        }
        flush();
        for (size_t i = 0; i < ls.size(); i += 2) out.push_back(ls[i] + (i + 1 < ls.size() ? "\n" + ls[i + 1] : ""));
    }
    return out;
}

const char* satoJob(Type t) {
    switch (t) {
        case Type::Fire: return "ひの ばん";
        case Type::Water: return "みずくみ";
        case Type::Grass: return "もりの せわ";
        case Type::Wind: return "おつかい";
        case Type::Earth: return "つちおこし";
        case Type::Thunder: return "みはり";
        case Type::Snow: return "ひむろばん";
        case Type::Metal: return "どうぐ みがき";
        case Type::Light: return "ひなたの ばん";
        case Type::Night: return "よまわり";
        case Type::Spirit: return "ほこらの ばん";
        default: return "おてつだい";
    }
}

// にっき。{a} {b} は なまえ
std::string satoNoteText(const GameState& g, const SatoNote& n) {
    static const char* const t[] = {
        /*0*/ "",
        "もりの おくで あかりの きえた さとを みつけた。",
        "{a}が ほこらに ひを ともした。40ねんぶりの あかり。",
        "{a}が すみはじめた。",
        "さとの なまえが {a}に きまった。",
        "あかりを みて だいくの シゲが やってきた。",
        "こやが なおった。みんなで はじめて やねの したで ねた。",
        "{a}を たてはじめた。",
        "{a}が できあがった！",
        "ナエと マメの おやこが やってきた。",
        /*10*/ "みずが かえってきた。うめの きも よろこんでいる。",
        "たうえを した。マメは 3かい ころんだ。",
        "ゆきだおれの クロベを たすけた。",
        "シゲの カンナと ナエの なべと マメの こまが きえた。",
        "はんにんは {a}。コヨミの いえを つくっていた！",
        "クロベに あやまった。クロベは わらって ゆるしてくれた。",
        "おおあらし。みんなで さとを まもった。",
        "ほこらの ひが きえて コヨミが いなくなった。",
        "おばばの ほんとうの なまえは フミ だった。",
        "みんなの あかりで コヨミが かえってきた！",
        /*20*/ "あかりまつり。フミと コヨミが 40ねんぶりに おどった。",
        "{a}が まいごに なった。みつけたら ねていた。",
        "{a}と {b}が けんか。はんぶんこして なかなおり。",
        "{a}と {b}が かけっこで しょうぶ。いまでは いい ライバル。",
        "マメが ねつを だした。やくそうが きいて よかった。",
        "{a}が むかしの {b}を ほりだした。",
        "おきゃくさん。{a}が とまりに きた。",
        "さとの めいぶつは {a}に きまり！",
        "はなみちに {a} はなを うえた。",
        "かくれんぼを した。{a}は かくれるのが うまい。",
        /*30*/ "うりぼの おやこに みのりを わけた。",
        "はたけを あらす いのししを おいはらった。",
        "いなほが みのった。みんなで いねかり！",
        "{a}と {b}が ひるねを していた。なかよく なったみたい。",
        "{a}と {b}が いつも きょうそう している。",
        "{a}が くんだ みずで ナエが おちゃを いれた。",
        "{a}が あさから みちを はいていた。だれに いわれた わけでもない。",
        "シゲと {a}が やねの うえで ゆうひを みていた。",
        "マメが {a}に じを おしえていた。ちょっと まちがっていた。",
        "クロベの つくった しるを {a}が 3ばい おかわりした。",
        /*40*/ "コヨミが {a}に むかしの うたを おしえた。",
        "よるに {a}の わらいごえが した。なにか たのしい ゆめを みたらしい。",
        "あめ。みんなで のきさきで あまおとを きいた。",
        "ナエの そでを {a}が ずっと つかんでいた。さむかったのかな。",
        "シゲが マメに ちいさな カナヅチを つくってあげた。",
        "ナエと シゲが あまもりの ことで いいあい。よるには わらっていた。",
        "マメが クロベの かたぐるまで かきを とった。",
        "クロベが だまって みんなの はしを なおして くれていた。",
        "{N}が るすの あいだ {a}が まいにち ひがしの みちを みていた。",
        "あらしで こわれた {a}を なおした。",
        /*50*/ "{a}は べつの ばしょへ たびだった。いつでも かえっておいで。",
    };
    std::string s = n.id > 0 && n.id < static_cast<int>(std::size(t)) ? t[n.id] : "";
    auto swap = [&](std::string_view key, const std::string& v) {
        for (size_t i = s.find(key); i != std::string::npos; i = s.find(key, i + v.size())) s.replace(i, key.size(), v);
    };
    swap("{a}", n.a);
    swap("{b}", n.b);
    swap("{N}", g.name);
    return s;
}

void satoNote(GameState& g, int id, const std::string& a, const std::string& b) {
    auto& v = g.sato.notes;
    // ものがたりの にっき (〜20) は のこして、くらしの にっきを ふるい じゅんに けす
    if (static_cast<int>(v.size()) >= kSatoNotes) {
        size_t k = 0;
        while (k + 1 < v.size() && v[k].id <= 20) ++k;
        v.erase(v.begin() + static_cast<std::ptrdiff_t>(k));
    }
    v.push_back({g.sato.day, id, a, b});
}

// ---------------------------------------------------------------- いま する こと
bool satoOpen(const GameState& g) { return g.beat(kTrainerMizuki); }

std::string satoGoal(const GameState& g) {
    const SatoState& s = g.sato;
    auto name = [&](int i) { return i >= 0 && i < static_cast<int>(s.mates.size()) ? std::string(s.mates[static_cast<size_t>(i)].c.name()) : std::string("だれか"); };
    switch (s.main) {
        case kSatoNew: case kSatoWeeds: return "ほこらの まわりの くさを Aボタンで かろう。おわったら コヨミに はなそう。";
        case kSatoFire: return "コヨミに はなして、ほこらに ひを ともそう。";
        case kSatoInvite: return "コヨミに はなして、さとに すむ ちびがみを よぼう。";
        case kSatoName: return "コヨミに はなして、さとの なまえを きめよう。";
        case kSatoWaitShige: case kSatoWaitHut: case kSatoWaitBuild: case kSatoWaitWater: case kSatoWaitKurobe: case kSatoWaitLost:
            return "つぎの ひを まとう。コヨミに『ひのそばで やすむ』と たのむか、さとの そとへ でかけよう。";
        case kSatoHut: return "ざいもくと いわを Aボタンで ひろおう。きが 6つ たまったら シゲに はなそう。";
        case kSatoBuild: return "あきちの くいを しらべて、すきな ばしょに すきな たてものを たてよう。";
        case kSatoWater: return "にしの いけから みぞを ほって、3ぼんの うめの そばを とおり、たんぼまで みずを ひこう。";
        case kSatoKurobe: return "ひがしの みちで だれかが たおれている。はなしかけよう。";
        case kSatoLost:
            if (s.has(kMemoStash)) return "クロベが さとを でて いこうと している。ひがしの みちへ いそごう。";
            if ((s.sub & 7) != 7) return "シゲ・ナエ・マメから なくなった ものの はなしを きこう。";
            if (!(s.sub & 8)) return "はなしを きいた。コヨミに そうだんしよう。";
            return "ちいさな あしあとが ある。たどって みよう。";
        case kSatoLive1: case kSatoLive2: {
            const int mates = 2, houses = s.main == kSatoLive1 ? 2 : 3;
            std::string t;
            if (s.ev) break;
            if (s.houses() < houses) t = "たてものを " + std::to_string(houses) + "けんに ふやそう。いま " + std::to_string(s.houses()) + "けん。";
            else if (static_cast<int>(s.mates.size()) < mates) t = "ちびがみを もう 1ぴき よぼう。ちょうめんの『すむ こ』から。";
            else t = "ゆっくり くらそう。つぎの ひには なにか おこりそうだ。";
            return t;
        }
        case kSatoStorm: return "あらしが くる！ したくが できたら シゲに はなそう。6つの ばしょを まもるんだ。";
        case kSatoMissing: return "コヨミが いない。きえた ほこらを しらべよう。";
        case kSatoFumi: return "ねっこむらの やしろへ いって、おばばに にっきを みせよう。";
        case kSatoWarm: return "さとの みんなに はなしかけて、ひとり ひとつずつ あかりを わけて もらおう。";
        case kSatoRelight: return "ほこらの まえの おばばに はなしかけよう。";
        case kSatoFest: return "コヨミに はなして、あかりまつりを はじめよう。";
        default: break;
    }
    switch (s.ev) {
        case kEvLostChild: return name(s.evA) + "が いない！ がさがさ うごく ところを さがそう。";
        case kEvQuarrel: return name(s.evA) + "と " + name(s.evB) + "が ひろばで けんか している。はなしを きこう。";
        case kEvFever: return "マメが ねつを だした。ナエに はなしかけよう。";
        case kEvRelic: return name(s.evA) + "が なにか みつけたらしい。きらっと ひかる ところを しらべよう。";
        case kEvGuest: return "ひろばに おきゃくさんが きている。はなしかけよう。";
        case kEvDish: return "ナエが さとの めいぶつを かんがえている。あじみを しよう。";
        case kEvFlowers: return s.evStep ? "ひろばの まわりの つちに Aボタンで たねを うえよう。" : "マメが はなの たねを もってきた。はなしかけよう。";
        case kEvHide: return s.evStep ? "かくれた 3にんを さがそう。がさがさ うごく ところが あやしい。" : "マメが かくれんぼに さそっている。はなしかけよう。";
        case kEvBoar: return "たんぼの そばに いのししが いる。はなしかけよう。";
        default: break;
    }
    return "いつもの さとの ひび。ときどき おもいがけない ことが おこる。";
}

bool satoCanBuild(const GameState& g, int k) {
    const SatoState& s = g.sato;
    if (k <= 0 || k >= kHouseCount || s.main < kSatoBuild) return false;
    for (int p : s.plot)
        if (p == k || p >= kSatoWork) return false;  // こうじは いちどに 1けん
    return s.wood >= satoHouseDef(k).wood && s.stone >= satoHouseDef(k).stone;
}

int satoDate(const std::tm& t) {
    int y = t.tm_year + 1900;
    const int m = t.tm_mon + 1, d = t.tm_mday;
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400;
    const int yoe = y - era * 400;
    const int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

// ---------------------------------------------------------------- ときが すすむ
namespace {
uint32_t mixed(uint32_t a, uint32_t b) {
    uint32_t h = a * 2654435761u + b * 0x9E3779B9u + 0x7F4A7C15u;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h;
}

// くらしの できごとを えらぶ
void rollEvent(GameState& g, uint32_t r) {
    SatoState& s = g.sato;
    const int n = static_cast<int>(s.mates.size());
    std::vector<int> v;
    auto add = [&](int e, int w) {
        if (e == s.evLast) return;
        for (int i = 0; i < w; ++i) v.push_back(e);
    };
    if (n >= 1) add(kEvLostChild, 2);
    if (n >= 2) add(kEvQuarrel, 3);
    if (!s.has(kMemoFever)) add(kEvFever, 3);
    if (n >= 1 && s.relics != 63u) add(kEvRelic, 3);
    add(kEvGuest, 2);
    if (!s.has(kMemoSweet) && !s.has(kMemoPickle)) add(kEvDish, 3);
    if (!s.has(kMemoYellow) && !s.has(kMemoRed)) add(kEvFlowers, 3);
    if (n >= 2) add(kEvHide, 2);
    if (!s.has(kMemoFed) && !s.has(kMemoChased) && s.rice >= 2) add(kEvBoar, 5);
    if (v.empty()) return;
    s.ev = v[mixed(r, 11) % v.size()];
    s.evStep = 0;
    s.evA = n ? static_cast<int>(mixed(r, 12) % static_cast<uint32_t>(n)) : 0;
    s.evB = n > 1 ? static_cast<int>((static_cast<uint32_t>(s.evA) + 1 + mixed(r, 13) % static_cast<uint32_t>(n - 1)) % static_cast<uint32_t>(n)) : 0;
    if (s.ev == kEvGuest) {  // しるしを もらった ぬしたち。いなければ たびの だんごや
        static const int who[] = {kTrainerMizuki, kTrainerHomura, kTrainerRaizou, kTrainerKanae, kTrainerSoramaru, kTrainerShizuri, kTrainerYoi, kTrainerAsahi};
        std::vector<int> c;
        for (int i = 0; i < 8; ++i)
            if (g.beat(who[i]) && !(s.guests >> i & 1)) c.push_back(i);
        if (c.empty()) c.push_back(8);
        s.evB = c[mixed(r, 14) % c.size()];
    }
}
}  // namespace

Lines satoTick(GameState& g, int away) {
    SatoState& s = g.sato;
    const int times = std::clamp(away, 1, 3);
    std::vector<std::string> out;
    ++s.day;
    s.frames = g.playFrames;
    const uint32_t seed = mixed(static_cast<uint32_t>(s.day) * 977u + static_cast<uint32_t>(s.date), g.playFrames);
    const int n = static_cast<int>(s.mates.size());
    auto cap = [](int& v, int add) { v = std::min(99, v + add); };

    // はたらいた ぶん
    for (int k = 0; k < times; ++k) {
        for (int i = 0; i < n; ++i) {
            const int more = hearts(s.mates[static_cast<size_t>(i)].c) >= 3 ? 2 : 1;
            switch (s.mates[static_cast<size_t>(i)].c.def().type) {
                case Type::Grass: case Type::Wind: case Type::Thunder: cap(s.wood, more); break;
                case Type::Earth: case Type::Metal: case Type::Snow: cap(s.stone, more); break;
                case Type::Water: case Type::Light: cap(s.food, more); break;
                default: cap(mixed(seed, static_cast<uint32_t>(i + k * 9)) % 2 ? s.wood : s.stone, more); break;
            }
        }
        if (s.main > kSatoWaitShige) { cap(s.wood, 1); cap(s.stone, 1); }
        if (s.main > kSatoWaitBuild) cap(s.food, 1);
        if (s.main > kSatoWaitKurobe) cap(s.wood, 1);
        if (s.built(kHouseStore)) { cap(s.wood, 1); cap(s.stone, 1); cap(s.food, 1); }
        if (s.rice > 0) ++s.rice;
    }
    for (auto& m : s.mates) {
        ++m.days;
        m.c.heal();
        gainBond(m.c, s.built(kHouseSchool) ? 3 : 2);
    }
    if (s.main > kSatoInvite)  // くさは みんなが すこしずつ かる
        for (int k = 0, i = 0; i < 24 && k < 2 + n; ++i)
            if (!(s.weeds >> i & 1)) { s.weeds |= 1u << i; ++k; }
    if (s.rice > 4) {
        s.rice = 1;
        cap(s.food, 8);
        satoNote(g, 32);
        out.push_back("いなほが みのった！ みんなで いねかりを した。みのりが 8つ ふえた！");
    }
    for (int& p : s.plot)
        if (p > kSatoWork) {
            p -= kSatoWork;
            satoNote(g, 8, satoHouseDef(p).name);
            out.push_back("とんてんかん… さいごの くぎが うたれて『" + std::string(satoHouseDef(p).name) + "』が できあがった！");
        }

    // なかよし・ライバルは しぜんに できる
    if (n >= 2 && mixed(seed, 3) % 2 == 0) {
        const size_t a = mixed(seed, 4) % static_cast<uint32_t>(n), b = (a + 1 + mixed(seed, 5) % static_cast<uint32_t>(n - 1)) % static_cast<uint32_t>(n);
        if (s.mates[a].pal < 0 && s.mates[b].pal < 0) {
            const int kind = mixed(seed, 6) % 3 == 0 ? 2 : 1;
            s.mates[a].pal = static_cast<int>(b);
            s.mates[b].pal = static_cast<int>(a);
            s.mates[a].kind = s.mates[b].kind = kind;
            satoNote(g, kind == 1 ? 33 : 34, std::string(s.mates[a].c.name()), std::string(s.mates[b].c.name()));
        }
    }

    // ものがたり
    const int was = s.main;
    switch (s.main) {
        case kSatoWaitShige:
            s.main = kSatoHut;
            satoNote(g, 5);
            out.push_back("あさ。しらない こえが きこえる。「こんな ところに あかりが… ゆめじゃ ねえよな？」");
            break;
        case kSatoWaitHut:
            s.main = kSatoBuild;
            satoNote(g, 6);
            out.push_back("こやの やねが あたらしく なった！ ちびがみたちが なかを はしりまわっている。");
            break;
        case kSatoWaitBuild:
            if (s.houses() < 1) break;
            s.main = kSatoWater;
            satoNote(g, 9);
            out.push_back("ひがしの みちから にもつを せおった おやこが あるいてきた。");
            break;
        case kSatoWaitWater:
            s.main = kSatoLive1;
            s.lived = 0;
            s.rice = 1;
            satoNote(g, 11);
            out.push_back("たんぼに みずが きらきら している。みんなで たうえを した！");
            out.push_back("ナエたちの いえも できていた。シゲが よるどおし はたらいたらしい。");
            break;
        case kSatoLive1:
            if (s.ev || s.lived < 1 || n < 2 || s.houses() < 2) break;
            s.main = kSatoKurobe;
            out.push_back("マメが かけてくる。「たいへん！ ひがしの みちで だれか たおれてる！」");
            break;
        case kSatoWaitKurobe:
            s.main = kSatoLost;
            s.sub = 0;
            s.hero = n ? std::string(s.mates[mixed(seed, 7) % static_cast<uint32_t>(n)].c.name()) : "ちびがみ";
            satoNote(g, 13);
            out.push_back("さとが ざわざわ している。だいじな ものが なくなったらしい。");
            break;
        case kSatoWaitLost:
            s.main = kSatoLive2;
            s.sub = 0;
            s.lived = 0;
            out.push_back("ほこらの となりに ちいさな いえが たった。コヨミが なんども とびらを あけしめ している。");
            break;
        case kSatoLive2:
            if (s.ev || s.lived < 1 || s.houses() < 3) break;
            s.main = kSatoStorm;
            out.push_back("なまぬるい かぜ。にしの そらが まっくろだ。シゲが くもを にらんでいる。");
            break;
        default: break;
    }
    // くらしの できごと
    if (s.ev == kEvGuest) s.ev = kEvNone;  // おきゃくさんは ひとばんで かえる
    const bool calm = was == s.main && (s.main == kSatoLive1 || s.main == kSatoLive2 || s.main == kSatoDone);
    if (calm && s.ev == kEvNone) {
        rollEvent(g, seed);
        if (s.ev == kEvBoar) out.push_back("がさがさ… たんぼの ほうで なにかの おとが する。");
        else if (s.ev == kEvLostChild) out.push_back("あさごはんの じかんなのに " + std::string(s.mates[static_cast<size_t>(s.evA)].c.name()) + "の すがたが みえない。");
        else if (s.ev == kEvGuest) out.push_back("ひろばが にぎやかだ。おきゃくさんが きたらしい！");
    }

    // なにも なかった ひも だれかが なにかを している
    if (n && s.main >= kSatoHut) {
        const std::string who(s.mates[mixed(seed, 8) % static_cast<uint32_t>(n)].c.name());
        std::vector<int> v = {36, 37, 41};
        if (away >= 2) v = {48};
        else {
            if (s.main > kSatoWaitBuild) v.insert(v.end(), {35, 38, 43, 44, 45});
            if (s.main > kSatoWaitKurobe && s.main != kSatoLost) v.insert(v.end(), {39, 46, 47});
            if (s.main < kSatoMissing || s.main > kSatoRelight) v.insert(v.end(), {40, 42});
        }
        int id = v[mixed(seed, 9) % v.size()];
        for (size_t i = s.notes.size(); i-- > 0 && i + 8 > s.notes.size();)  // さいきんと おなじ ことは かかない
            if (s.notes[i].id == id) { id = 0; break; }
        if (id) satoNote(g, id, who);
    }
    return satoSay(g, out);
}

// ---------------------------------------------------------------- ちず
const SatoPos kSatoPlotPos[kSatoPlots] = {{17, 8}, {9, 8}, {22, 8}, {17, 15}, {9, 15}, {22, 15}};
const SatoPos kStormPos[6] = {{3, 4}, {16, 14}, {20, 22}, {21, 5}, {4, 23}, {14, 3}};
const char* const kStormName[6] = {"すいもん", "ひろばの あかり", "おおくす", "こやの いた", "ナエの いえ", "ほこらの ひ"};

int satoDigMax(const GameState& g) {
    for (const auto& m : g.sato.mates)
        if (m.c.def().type == Type::Earth) return 19;
    return 16;
}
int satoDigCount(uint64_t d) {
    int n = 0;
    for (; d; d &= d - 1) ++n;
    return n;
}
uint64_t satoWet(const GameState& g) {
    const uint64_t dig = g.sato.dig;
    uint64_t wet = dig & 2u;  // いけの でぐち (3,5)
    for (bool more = true; more;) {
        more = false;
        for (int i = 0; i < kDigW * kDigH; ++i) {
            if (!(dig >> i & 1) || (wet >> i & 1)) continue;
            const int x = i % kDigW;
            const bool next = (x > 0 && (wet >> (i - 1) & 1)) || (x < kDigW - 1 && (wet >> (i + 1) & 1)) || (i >= kDigW && (wet >> (i - kDigW) & 1)) ||
                              (i + kDigW < kDigW * kDigH && (wet >> (i + kDigW) & 1));
            if (next) { wet |= 1ull << i; more = true; }
        }
    }
    return wet;
}
bool satoWatered(const GameState& g, int* ume) {
    const uint64_t wet = satoWet(g);
    auto at = [&](int x, int y) { return x >= 0 && x < kDigW && y >= 0 && y < kDigH && (wet >> (y * kDigW + x) & 1); };
    int n = 0;
    for (const auto& [x, y] : {SatoPos{1, 3}, SatoPos{5, 5}, SatoPos{2, 8}}) n += at(x - 1, y) || at(x + 1, y) || at(x, y - 1) || at(x, y + 1);
    if (ume) *ume = n;
    bool field = false;
    for (int x = 0; x < kDigW; ++x) field = field || at(x, kDigH - 1);
    return field && n == 3;
}

namespace {
const std::vector<std::string_view>& rows() {
    static const std::vector<std::string_view> r = {
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TT~~~~TTTTT......TT.....TTTT",
        "TT~~~~TTTT..............TTTT",
        "TT.~~..TT...,.::......,.TTTT",
        "TT..o....T....::..........TT",
        "TTo...........::::::::::..TT",
        "TT...o........::..........TT",
        "TT....o.......::..........TT",
        "TT............::..........TT",
        "TT.oo.........::..........TT",
        "TT............::..........TT",
        "TTo..o..::::::::::::::::::TT",
        "TT......::::::::::::::::::::",
        "TT............::..........TT",
        "TT======......::..........TT",
        "TT======......::..........TT",
        "TT======......::..........TT",
        "TT======......::..........TT",
        "TT.......::::::::::::::::.TT",
        "TT............::..........TT",
        "TT.....,......::..........TT",
        "TT............::........,.TT",
        "TT............::..........TT",
        "TT..::::::::::::......,...TT",
        "TT...,.............,......TT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
        "TTTTTTTTTTTTTTTTTTTTTTTTTTTT",
    };
    return r;
}
}  // namespace

char satoTile(const GameState& g, int x, int y) {
    if (x < 0 || y < 0 || x >= kSatoW || y >= kSatoH) return x >= kSatoW && y == 13 ? ':' : 'T';
    const char t = rows()[static_cast<size_t>(y)][static_cast<size_t>(x)];
    if (t == '=' && g.sato.main <= kSatoWaitWater) return '.';
    // さいしょは みちも くさに うもれている
    if (t == ':' && g.sato.main < kSatoHut && (x * 7 + y * 5) % 3 != 0) return ',';
    return t;
}

MapDef makeSato() {
    MapDef m;
    m.name = "もりの おくの さと";
    m.indoor = false;
    m.border = 'T';
    m.rows = rows();
    // こうりゃくぼんの え よう。あそぶ ときは SatoLife::buildings
    m.buildings = {{19, 2, 5, 4, BuildingStyle::Farm, 2, MapId::Count, 0, 0}, {2, 20, 5, 4, BuildingStyle::Farm, 2, MapId::Count, 0, 0}};
    m.warps = {{27, 13, MapId::Town, 1, 19, Dir::Right}};
    return m;
}

}  // namespace uri::rpg
