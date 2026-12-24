#include "shade.h"

#include <algorithm>
#include <cmath>

#include "../../core/input.h"

namespace uri::rpg {

Boon boonOf(Type t) { return static_cast<Boon>(static_cast<int>(t) + 1); }
const char* boonName(Boon b) {
    static const char* const n[] = {"", "かけっこ", "ひのたま", "みずばしら", "つるのて", "はごろも", "いわくだき", "らくらい", "こおりのいき", "くろがね", "ひかりのはし", "かげぬけ", "ひとだま"};
    return n[static_cast<int>(b)];
}
const char* boonHelp(Boon b) {
    static const char* const n[] = {"",
                                    "Bを おしながら はしると\nはやい！ とおくへ とべる。",
                                    "Bで ひのたまを とばす。\nいばらも もやせる。",
                                    "Bで みずが ふきあげる！\nそらでも もういちど とべる。",
                                    "Bで つるを のばして\nたかい ゆかへ とびうつる。",
                                    "Bで かぜに のって まいあがる。\nおしつづけると とんで いく。",
                                    "Bで つっこんで てきも\nひびの かべも くだく。",
                                    "Bで ちかくの てきに\nかみなりを おとす。",
                                    "Bで てきも かわも こおる。\nこおりの うえに のれる。",
                                    "Bを おしている あいだ むてき！\nとげも たまも へいき。",
                                    "Bで あしもとに ひかりの\nはしを かける。",
                                    "Bで かげに なって てきも\nいばらも ひびも すりぬける。",
                                    "Bで ひとだまが まわって\nてきを たおし オリーブを あつめる。"};
    return n[static_cast<int>(b)];
}
Color boonColor(Boon b) {
    if (b == Boon::None) return hex(0x808090);
    if (b == Boon::Night) return hex(0xA088F0);  // よるいろは そらに とける
    return typeColor(static_cast<Type>(static_cast<int>(b) - 1));
}

// ---------------------------------------------------------------- ステージ
//   # ゆか・かべ  = すりぬける ゆか  D くずれる ゆか  B ひびの かべ  T いばら  ^ とげ  ~ くろい かわ
//   | はしら(かざり)  Y いとすぎ(かざり)  o オリーブ  S かげの かけら  P ざくろ  C かがりび
//   E つぼの へいし  H ハルピィ  G いしの かお  M うごく ゆか  [ ] ふりかえらずの みち  A もんばんの へや  Z もんばん
namespace {
// したから そろえて ならべる。ひだりから つなぐ
struct Seg { std::vector<std::string> r; };
const std::vector<Seg>& segs() {
    static const std::vector<Seg> v = {
        // はじまり
        {{"                        ",
          "               o o o    ",
          "   |    |  Y   |    | Y ",
          "########################",
          "########################",
          "########################"}},
        // つぼの へいしと だいざ
        {{"             ooo          ",
          "                          ",
          "            =====         ",
          "  |  Y  E         ##  E   ",
          "##########################",
          "##########################",
          "##########################"}},
        // くろい かわ
        {{"      o          o         ",
          "     o o        o o        ",
          "                           ",
          " |          C  Y         | ",
          "#####   ########   ########",
          "#####~~~########~~~########",
          "#####~~~########~~~########"}},
        // いばらの へや (ほのお)
        {{"          #######         ",
          "          T     #         ",
          "          T  S  #         ",
          "      === #######         ",
          "                          ",
          " |  ##        E    |  Y   ",
          "##########################",
          "##########################",
          "##########################"}},
        // うごく ゆか
        {{"         H        H         ",
          "                            ",
          "                            ",
          "         o        o         ",
          "  |                       C ",
          "#####    M      M     ######",
          "#####~~~~~~~~~~~~~~~~~######",
          "#####~~~~~~~~~~~~~~~~~######"}},
        // いしの かおと はなれじま (かぜ・しずく)
        {{"                    S                ",
          "         ===   o o o   o             ",
          "                    ###              ",
          "    ===                              ",
          "                                     ",
          "===                                  ",
          "  Y   |           G     |     E   Y  ",
          "#####################################",
          "#####################################",
          "#####################################"}},
        // ひびの かべ (いわ)
        {{"       #########          ",
          "       B       #          ",
          "    #  B    S  #  P   C   ",
          "##########################",
          "##########################",
          "##########################"}},
        // くずれる ゆか
        {{"          o   o   o             ",
          "         DDD DDD DDD            ",
          "                                ",
          " |  Y                     |  E  ",
          "#######                 ########",
          "#######~~~~~~~~~~~~~~~~~########",
          "#######~~~~~~~~~~~~~~~~~########"}},
        // とげと ハルピィ
        {{"             H             ",
          "                           ",
          "                           ",
          "            oo             ",
          "        ==      ==         ",
          " | Y ##^^^^^^^^^^^^##   C  ",
          "###########################",
          "###########################",
          "###########################"}},
        // ふりかえらずの みち
        {{"                                                                   ",
          "           o             o              o             o            ",
          "          ===                          ===                         ",
          "   [ Y         ##    |        ## |            ##  |         ]  C   ",
          "#####################   ##############   ##########################",
          "#####################~~~##############~~~##########################",
          "#####################~~~##############~~~##########################"}},
        // しんでんの かいだんと もんばんの へや
        {{"            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "                            #",
          "      |  P                  #",
          "   A                    Z   #",
          "#############################",
          "#############################",
          "#############################"}},
    };
    return v;
}

// オリュンの みやこ
//   W ふきあげる かぜ  1 2 こうたいで きえる ゆか  K うごく せきぞう  Q ゆみの こ  V…v てんまの くるま と おりば
const std::vector<Seg>& citySegs() {
    static const std::vector<Seg> v = {
        // もんを くぐって
        {{"                o o o       ",
          "                            ",
          "    |    Y  |        |  Y   ",
          "############################",
          "############################",
          "############################"}},
        // かぜの はしらで じょうへきを こえる
        {{"           o                      ",
          "          WWW                     ",
          "          WWW                     ",
          "          WWW   o  o  o           ",
          "          WWW##########           ",
          "          WWW##########           ",
          "          WWW##########           ",
          "          WWW##########           ",
          "          WWW##########           ",
          " |  Y     WWW##########   E  Y  C ",
          "##################################",
          "##################################",
          "##################################"}},
        // いろの ゆか
        {{"         o      o      o      o         ",
          "                                        ",
          "        1111   2222   1111   2222       ",
          "  |                                  C  ",
          "######                           #######",
          "######~~~~~~~~~~~~~~~~~~~~~~~~~~~#######",
          "######~~~~~~~~~~~~~~~~~~~~~~~~~~~#######"}},
        // せきぞうの ひろま
        {{"           o           o            o          ",
          "                                               ",
          "          ====        ====                     ",
          "                                               ",
          "  Y   |  K      |    K     |    K  |   Y   P   ",
          "###############################################",
          "###############################################",
          "###############################################"}},
        // いばらの くら (ひ・よる)
        {{"          #######         ",
          "          T     #         ",
          "          T  S  #    Q    ",
          "      === #######         ",
          "                          ",
          " |  ##           |    Y C ",
          "##########################",
          "##########################",
          "##########################"}},
        // てんまの くるま
        {{"                                H                 Q                 ",
          "                                                                    ",
          "                o o                                                 ",
          "                          H             o o o           H           ",
          "                                                                    ",
          "      V                                                    v     C  ",
          "######                                                        ######",
          "######~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~######",
          "######~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~######"}},
        // かぜの はなれじま (かぜ・みず・き・ひかり)
        {{"                          S               ",
          "         ===        o  o                  ",
          "     WWW                 ###              ",
          "     WWW                                  ",
          "     WWW                                  ",
          "     WWW                                  ",
          "     WWW                         Q        ",
          "  Y  WWW  |    G     E     |    K     Y   ",
          "##########################################",
          "##########################################",
          "##########################################"}},
        // とげの ほりと かくしべや (かね・よる など)
        {{"             o  o  o             ",
          "                                 ",
          "       ##############            ",
          "                    #            ",
          "   ==               #            ",
          "        ^^^^^^^^^ S #     P  C   ",
          "#################################",
          "#################################",
          "#################################"}},
        // いろの ゆかと くるまの さいごの さか
        {{"            Q                       ",
          "                   o     o          ",
          "                                    ",
          "                  2222              ",
          "            1111        1111        ",
          "       222                          ",
          "  |                              C  ",
          "#####                          #####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~~~~#####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~~~~#####"}},
        // きゅうでんの まえ: せいどうの きょじん
        {{"            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "            #               #",
          "                            #",
          "   |  |  P                  #",
          "   A               Z        #",
          "#############################",
          "#############################",
          "#############################"}},
    };
    return v;
}
// あけがたの とう (うえから したへ)。N くもの はずむ ゆか  R まわる くるま  L せいか  [ ] かげが せりあがる あいだ
const std::vector<std::string>& towerRows() {
    static const std::vector<std::string> v = {
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "               ",
        "       L       ",
        "     =====     ",
        "  L         L  ",
        " ====     ==== ",
        "               ",
        "######===######",
        "#####     #####",
        "####  ===  ####",
        "#             #",
        "#   ===       #",
        "#             #",
        "#        ===  #",
        "#             #",
        "#             #",
        "#             #",
        "#      R      #",
        "#             #",
        "#             #",
        "#             #",
        "#             #",
        "#  ===        #",
        "#      ########",
        "#==    B      #",
        "#      B   S  #",
        "#  ====########",
        "#             #",
        "#==  C P      #",
        "#########   ###",
        "#        ===  #",
        "#             #",
        "#   2222      #",
        "#           Q #",
        "#       1111  #",
        "#             #",
        "#  2222       #",
        "#             #",
        "#      1111   #",
        "#             #",
        "#  ===        #",
        "#K            #",
        "######        #",
        "#     #  ===  #",
        "# S   #       #",
        "# ==  #   === #",
        "#     #       #",
        "#     #  ===  #",
        "#     #       #",
        "#         === #",
        "#  C     P    #",
        "######   ######",
        "#             #",
        "#            ]#",
        "#             #",
        "#  H          #",
        "#             #",
        "#             #",
        "#     NN      #",
        "#             #",
        "#  ===        #",
        "#        H    #",
        "#             #",
        "#             #",
        "#             #",
        "#             #",
        "#        NN   #",
        "#             #",
        "#      ===    #",
        "#             #",
        "#  ===        #",
        "#             #",
        "#      DDD    #",
        "#             #",
        "#         DDD #",
        "#             #",
        "#     M       #",
        "#             #",
        "# ===      H  #",
        "#             #",
        "#     DDD     #",
        "#          C  #",
        "#  o      === #",
        "#             #",
        "#     ===     #",
        "#             #",
        "# DDD         #",
        "#             #",
        "#  WW DDD     #",
        "#  WW         #",
        "#  WW   ===   #",
        "#  WW         #",
        "#  WW         #",
        "#  WW         #",
        "#  WW   o     #",
        "#  WW         #",
        "#  WW         #",
        "#  WW    ===  #",
        "#             #",
        "#     ===     #",
        "#            [#",
        "########      #",
        "#   T      ===#",
        "# S T         #",
        "#######===    #",
        "#             #",
        "#         === #",
        "#             #",
        "#      ===    #",
        "#             #",
        "#  ===        #",
        "#             #",
        "#  Y      Y   #",
        "###############",
        "###############",
        "###############",
    };
    return v;
}
// かえりみち: ひだりを むくと かげの なみが おしよせる。X もんの まえ
const std::vector<Seg>& homeSegs() {
    static const std::vector<Seg> v = {
        {{"        o  o  o       ",
          "                      ",
          "                      ",
          "    [     |      Y    ",
          "######################",
          "######################",
          "######################"}},
        {{"      o       o        ",
          "                       ",
          "                       ",
          "     DDDDD   DDDDD     ",
          " Y                     ",
          "#####             #####",
          "#####~~~~~~~~~~~~~#####",
          "#####~~~~~~~~~~~~~#####"}},
        {{"            o                o       ",
          "                                     ",
          "     |      ^^     Y      ^^^    |   ",
          "#####################################",
          "#####################################",
          "#####################################"}},
        {{"                H                ",
          "        o       o        o       ",
          "                                 ",
          "      DDDD    DDDDD   DDDD       ",
          "                                 ",
          "   |                          C  ",
          "#####                       #####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~#####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~#####"}},
        {{"            o o              ",
          "                             ",
          "          ######       ###   ",
          "    Y     ######   E   ###   ",
          "#############################",
          "#############################",
          "#############################"}},
        {{"         o      o      o         ",
          "                                 ",
          "       1111   2222   1111        ",
          "                                 ",
          "  |                            Y ",
          "#####                       #####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~#####",
          "#####~~~~~~~~~~~~~~~~~~~~~~~#####"}},
        {{"         o   o   o             o   o   o        ",
          "                                                ",
          "      |     ^^        E       ^^^      Y    C   ",
          "################################################",
          "################################################",
          "################################################"}},
        {{"       H        H        ",
          "         o   o           ",
          "                         ",
          "      ===  DDD  ===      ",
          "                         ",
          "                         ",
          "#####               #####",
          "#####~~~~~~~~~~~~~~~#####",
          "#####~~~~~~~~~~~~~~~#####"}},
        {{"       o   o   o   o   o   o   o                    ",
          "                                                    ",
          "   |      Y       |      Y       |       X      ]   ",
          "####################################################",
          "####################################################",
          "####################################################"}},
    };
    return v;
}
}  // namespace

const std::vector<std::string>& shadeStage(int stage) {
    auto join = [](const std::vector<Seg>& in) {
        std::vector<std::string> o(ShadeSim::kRows);
        for (const auto& s : in) {
            const size_t w = s.r.back().size(), top = ShadeSim::kRows - s.r.size();
            for (size_t j = 0; j < o.size(); ++j) {
                std::string l = j < top ? std::string() : s.r[j - top];
                l.resize(w, ' ');
                o[j] += l;
            }
        }
        return o;
    };
    static const std::vector<std::string> temple = join(segs()), city = join(citySegs()), home = join(homeSegs());
    return stage == 1 ? city : stage == 2 ? towerRows() : stage == 3 ? home : temple;
}

ShadeSim::ShadeSim(int st) : stage(st), rows(shadeStage(st)) {
    crumble.assign(rows.size() * rows[0].size(), 0);
    frozen.assign(rows[0].size(), 0);
    int liftNo = 0;
    for (int j = 0; j < height(); ++j)
        for (int i = 0; i < width(); ++i) {
            char& c = rows[static_cast<size_t>(j)][static_cast<size_t>(i)];
            const float cx = i * 16.f + 8, foot = j * 16.f + 16;
            auto foe = [&](Foe::Kind k, float vx0) {
                foes.push_back({k, cx, foot, vx0, 0, cx, foot, i * 7, false, 0});
                c = ' ';
            };
            if (c == 'E') foe(Foe::Amphora, -0.5f);
            else if (c == 'H') foe(Foe::Harpy, 0);
            else if (c == 'G') foe(Foe::Gorgon, 0);
            else if (c == 'Q') foe(Foe::Archer, 0);
            else if (c == 'K') foe(Foe::Statue, 0);
            else if (c == 'V') {
                const size_t to = rows[static_cast<size_t>(j)].find('v', static_cast<size_t>(i));
                lifts.push_back({i * 16.f, j * 16.f, i * 16.f, 0, 0, static_cast<float>(to) * 16.f, false});
                rows[static_cast<size_t>(j)][to] = ' ';
                c = ' ';
            }
            else if (c == 'M') { lifts.push_back({i * 16.f, j * 16.f, i * 16.f, 0, liftNo++ * 128, 0, false}); c = ' '; }
            else if (c == 'R') {
                for (int k = 0; k < 4; ++k) lifts.push_back({cx - 24, foot, cx - 24, 0, k, 0, false, foot - 8, 0, 44});
                c = ' ';
            }
            else if (c == 'L') { torches.push_back({cx, foot, false}); c = ' '; }
            else if (c == 'X') { goal = i; c = ' '; }
            else if (c == '[') { pathA = tower() ? j : i; c = ' '; }
            else if (c == ']') { pathB = tower() ? j : i; c = ' '; }
            else if (c == 'A') { arena = i + 11; c = ' '; }
            else if (c == 'Z') { bx = cx; by = foot; c = ' '; }
        }
    checkX = 40;
    checkY = (height() - 3) * 16.f;
    respawn(true);
}

char ShadeSim::at(int cx, int cy) const {
    if (cx < 0 || cx >= width()) return '#';
    if (cy < 0 || cy >= height()) return ' ';
    return rows[static_cast<size_t>(cy)][static_cast<size_t>(cx)];
}
bool ShadeSim::solidAt(int cx, int cy) const {
    const char c = at(cx, cy);
    if (c == '#' || c == 'B' || c == 'T') return true;
    if (!tower() && cy == 15 && c == ' ' && cx >= 0 && cx < width() && frozen[static_cast<size_t>(cx)] > 0) return true;
    // もんばんが いる あいだは いりぐちも ふさがる
    return boss != Boss::Off && boss != Boss::Down && cx == arena - 1 && cy < 15;
}

bool ShadeSim::blocks(int cx, int cy) const {
    if (phase > 0 && (at(cx, cy) == 'T' || at(cx, cy) == 'B')) return false;
    return solidAt(cx, cy);
}

void ShadeSim::setBoon(Boon b, int mx) {
    boon = b;
    gaugeMax = mx;
    gauge = std::min(gauge, static_cast<float>(mx));
    gliding = swift = iron = false;
}

void ShadeSim::respawn(bool full) {
    x = checkX;
    y = checkY;
    vx = vy = 0;
    dir = 1;
    dash = phase = vine = souls = 0;
    spring = bubbled = gliding = iron = swift = false;
    bridges.clear();
    std::fill(frozen.begin(), frozen.end(), 0);
    lift = -1;
    invul = 60;
    gauge = static_cast<float>(gaugeMax);
    chase = -1000;
    tide = 1e6f;
    if (full) life = kLifeMax;
    if (boss != Boss::Down) resetBoss();
    for (auto& l : lifts)
        if (l.endX > 0) {
            l.x = l.homeX;
            l.run = false;
        }
    std::fill(crumble.begin(), crumble.end(), 0);
    foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.kind >= Foe::Orb; }), foes.end());
}

void ShadeSim::resetBoss() {
    bx = tower() ? 120.f : (arena + (stage == 1 ? 8 : 12)) * 16.f;
    by = tower() ? 96 : stage == 1 ? 132 : 240;
    volley = 0;
    for (auto& f : torches) f.lit = false;
    bvx = 0;
    bhp = bossHp();
    boss = Boss::Off;
    bdir = -1;
    bt = 0;
    combo = false;
}

void ShadeSim::hurt(int n) {
    if (iron) {
        if (t % 12 == 0) events |= EvClang;
        return;
    }
    if (invul > 0 || dash > 0 || phase > 0 || vine > 0) return;
    life = std::max(0, life - n);
    invul = 80;
    vy = -2.6f;
    vx = -dir * 1.4f;
    ground = gliding = spring = false;
    lift = -1;
    events |= EvHurt;
}

bool ShadeSim::overlap(float fx, float fy, float hw, float h) const {
    return std::fabs(fx - x) < hw + kHalfW && fy - h < y && fy > y - kTall;
}

void ShadeSim::breakCell(int cx, int cy, char what) {
    if (at(cx, cy) != what) return;
    rows[static_cast<size_t>(cy)][static_cast<size_t>(cx)] = ' ';
    events |= EvBreak;
    breakCell(cx, cy - 1, what);  // うえと したも いっしょに
    breakCell(cx, cy + 1, what);
}

void ShadeSim::moveX(float d) {
    x += d;
    const int side = d > 0 ? 1 : -1;
    const int cx = static_cast<int>(std::floor((x + side * kHalfW) / 16.f));
    for (int cy = static_cast<int>(y - kTall + 1) / 16; cy <= static_cast<int>(y - 1) / 16; ++cy) {
        if (dash > 0 && at(cx, cy) == 'B') breakCell(cx, cy, 'B');
        if (!blocks(cx, cy)) continue;
        x = side > 0 ? cx * 16.f - kHalfW - 0.01f : (cx + 1) * 16.f + kHalfW + 0.01f;
        vx = 0;
        if (dash > 0) dash = 1;
        return;
    }
}

void ShadeSim::moveY(float d) {
    const float before = y;
    y += d;
    const int x0 = static_cast<int>(std::floor((x - kHalfW + 1) / 16.f)), x1 = static_cast<int>(std::floor((x + kHalfW - 1) / 16.f));
    if (d < 0) {
        const int cy = static_cast<int>(std::floor((y - kTall) / 16.f));
        for (int cx = x0; cx <= x1; ++cx)
            if (blocks(cx, cy)) {
                y = (cy + 1) * 16.f + kTall;
                vy = 0;
                return;
            }
        return;
    }
    const int cy = static_cast<int>(std::floor(y / 16.f));
    for (int cx = x0; cx <= x1; ++cx) {
        const char c = at(cx, cy);
        const bool oneWay = c == '=' || c == 'N' || ((c == '1' || c == '2') && beatOn(c)) || (c == 'D' && crumble[static_cast<size_t>(cy * width() + cx)] < 36);
        if (!blocks(cx, cy) && !(oneWay && before <= cy * 16.f + 0.5f)) continue;
        y = cy * 16.f;
        vy = 0;
        if (c == 'N') {  // くもに はずむ
            vy = -7.4f;
            spring = true;
            bubbled = false;
            coyote = buffer = 0;
            events |= EvBounce;
            return;
        }
        ground = true;
        if (c == 'D')
            for (int k = cx; at(k, cy) == 'D'; --k) crumble[static_cast<size_t>(cy * width() + k)] = std::max(1, crumble[static_cast<size_t>(cy * width() + k)]);
        if (c == 'D')
            for (int k = cx; at(k, cy) == 'D'; ++k) crumble[static_cast<size_t>(cy * width() + k)] = std::max(1, crumble[static_cast<size_t>(cy * width() + k)]);
    }
    if (ground) return;
    for (size_t i = 0; i < lifts.size(); ++i) {
        const Lift& l = lifts[i];
        if (x + kHalfW > l.x && x - kHalfW < l.x + 48 && before <= l.y + 1 && y >= l.y) {
            y = l.y;
            vy = 0;
            ground = true;
            lift = static_cast<int>(i);
            return;
        }
    }
    auto onTop = [&](float left, float right, float top) {  // ひかりの はし・こおった てき
        if (x + kHalfW <= left || x - kHalfW >= right || before > top + 1.5f || y < top) return;
        y = top;
        vy = 0;
        ground = true;
    };
    for (const auto& b : bridges) onTop(b.x, b.x + kBridgeW, b.y);
    for (const auto& f : foes)
        if (f.ice > 0 && f.kind <= Foe::Gorgon) onTop(f.x - 9, f.x + 9, f.y - 17);
        else if (f.stone && !f.dead) onTop(f.x - 9, f.x + 9, f.y - 26);
}

void ShadeSim::touchTiles() {
    // かがりび: とびこえても ともる
    const int col = std::clamp(static_cast<int>(x) / 16, 0, width() - 1);
    for (int cy = 0; cy < height(); ++cy) {
        if (tower() && std::fabs(cy * 16.f + 16 - y) > 20) continue;
        char& c = rows[static_cast<size_t>(cy)][static_cast<size_t>(col)];
        if (c != 'C') continue;
        c = 'c';
        checkX = col * 16.f + 8;
        checkY = cy * 16.f + 16;
        events |= EvCheck;
    }
    const int cx0 = static_cast<int>(std::floor((x - kHalfW) / 16.f)), cx1 = static_cast<int>(std::floor((x + kHalfW) / 16.f));
    for (int cy = std::max(0, static_cast<int>(y - kTall) / 16); cy <= std::min(height() - 1, static_cast<int>(y - 1) / 16); ++cy)
        for (int cx = std::max(0, cx0); cx <= std::min(width() - 1, cx1); ++cx) {
            char& c = rows[static_cast<size_t>(cy)][static_cast<size_t>(cx)];
            switch (c) {
                case 'o': ++olives; c = ' '; events |= EvOlive; break;
                case 'P':
                    if (life >= kLifeMax) break;
                    life = std::min(kLifeMax, life + 2);
                    c = ' ';
                    events |= EvHeal;
                    break;
                case 'S': {
                    int no = 0;  // ひだりから なんばんめの かけらか
                    if (tower())  // とうでは したから
                        for (int j = cy + 1; j < height(); ++j) no += static_cast<int>(std::count(shadeStage(stage)[static_cast<size_t>(j)].begin(), shadeStage(stage)[static_cast<size_t>(j)].end(), 'S'));
                    for (int i = 0; i < cx && !tower(); ++i)
                        for (const auto& r : shadeStage(stage)) no += r[static_cast<size_t>(i)] == 'S';
                    shards |= 1 << no;
                    c = ' ';
                    events |= EvShard;
                    break;
                }
                case '^':
                    if (y > cy * 16.f + 6) hurt(1);
                    break;
                default: break;
            }
        }
}

void ShadeSim::stepFoes() {
    std::vector<Foe> born;
    for (auto& f : foes) {
        if (f.dead || std::fabs(f.x - x) > 200 || (tower() && std::fabs(f.y - y) > 220)) continue;
        if (f.ice > 0) {  // こおっている: うごかない・いたくない
            --f.ice;
            continue;
        }
        ++f.t;
        float hw = 6, h = 14;
        bool stomp = true;
        switch (f.kind) {
            case Foe::Amphora: {
                const float nx = f.x + f.vx;
                const int side = f.vx > 0 ? 1 : -1;
                const int cx = static_cast<int>(std::floor((nx + side * 7) / 16.f)), cy = static_cast<int>(f.y) / 16;
                if (solidAt(cx, cy - 1) || !solidAt(cx, cy) || std::fabs(nx - f.homeX) > 56) f.vx = -f.vx;
                else f.x = nx;
                break;
            }
            case Foe::Harpy:
                f.vx = std::cos(f.t * 0.035f) * 1.5f;
                f.x = f.homeX + std::sin(f.t * 0.035f) * 44;
                f.y = f.homeY + std::sin(f.t * 0.07f) * 12;
                h = 12;
                break;
            case Foe::Archer: {
                f.y = f.homeY + std::sin(f.t * 0.05f) * 8;
                const float dx = x - f.x, far = std::fabs(dx);
                if (f.t % 130 == 0 && far < 150) born.push_back({Foe::Orb, f.x, f.y - 5, dx < 0 ? -1.9f : 1.9f, std::clamp((y - 6 - f.y) / std::max(far, 30.f) * 1.9f, -0.9f, 0.9f), f.x, f.y, 0, false, 0});
                break;
            }
            case Foe::Statue: {  // みられて いる あいだは いしの まま。みていないと おいかけて くる
                stomp = false;
                hw = 7;
                h = 26;
                const float dx = x - f.x;
                const bool above = std::fabs(dx) < 15 && y <= f.y - 25;
                f.stone = above || (-dx) * dir > 0 || std::fabs(dx) > 170 || std::fabs(y - f.y) > 70;
                if (f.stone) continue;
                const float nx = f.x + (dx > 0 ? 1.35f : -1.35f);
                const int cx = static_cast<int>(std::floor((nx + (dx > 0 ? 7 : -7)) / 16.f)), cy = static_cast<int>(f.y) / 16;
                if (std::fabs(dx) > 2 && !solidAt(cx, cy - 1) && solidAt(cx, cy)) f.x = nx;
                break;
            }
            case Foe::Gorgon:
                stomp = false;
                hw = 7;
                h = 16;
                if (f.t % 150 == 0 && std::fabs(f.x - x) < 130) born.push_back({Foe::Orb, f.x, f.y - 5, x < f.x ? -1.1f : 1.1f, 0, f.x, f.y, 0, false, 0});
                break;
            case Foe::Orb: case Foe::Bark:
                stomp = false;
                hw = 4;
                h = 8;
                f.x += f.vx;
                f.y += f.vy;
                if (f.t > 170 || solidAt(static_cast<int>(f.x) / 16, static_cast<int>(f.y - 4) / 16)) f.dead = true;
                break;
            case Foe::Flame: {
                f.x += f.vx;
                const int cx = static_cast<int>(f.x) / 16, cy = static_cast<int>(f.y - 4) / 16;
                if (at(cx, cy) == 'T') {
                    breakCell(cx, cy, 'T');
                    f.dead = true;
                } else if (f.t > 50 || solidAt(cx, cy)) {
                    f.dead = true;
                }
                for (auto& o : foes)
                    if (!o.dead && o.kind != Foe::Flame && std::fabs(o.x - f.x) < 11 && std::fabs(o.y - 8 - f.y + 4) < 13) {
                        o.dead = f.dead = true;
                        events |= EvStomp;
                    }
                if (!f.dead && boss == Boss::Stun && std::fabs(f.x - bx) < 24 && f.y > by - 40) {
                    f.dead = true;
                    hitBoss();
                }
                continue;
            }
        }
        // ひとだま: ちかづく てきと たまを けす
        if (!f.dead && souls > 0 && std::fabs(f.x - x) < 34 && std::fabs(f.y - 7 - (y - 10)) < 34) {
            f.dead = true;
            --souls;
            events |= EvStomp;
        }
        if (f.dead || !overlap(f.x, f.y, hw, h)) continue;
        if (iron && f.kind >= Foe::Orb) {  // はねかえす
            f = {Foe::Flame, f.x, f.y, f.vx > 0 ? -3.4f : 3.4f, 0, f.x, f.y, 0, false, 0};
            events |= EvClang;
        } else if ((dash > 0 || iron) && f.kind <= Foe::Gorgon) {
            f.dead = true;
            events |= EvStomp;
        } else if (f.kind <= Foe::Gorgon && vy > 0.2f && y < f.y - h + 9) {
            vy = -3.6f;
            bubbled = false;
            events |= EvStomp;
            if (stomp) f.dead = true;
        } else {
            hurt(1);
        }
    }
    foes.insert(foes.end(), born.begin(), born.end());
    foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.dead; }), foes.end());
}

void ShadeSim::hitBoss() {
    if (boss != Boss::Stun) return;
    --bhp;
    events |= EvBossHit;
    boss = bhp <= 0 ? Boss::Down : Boss::Bark;
    bt = bhp <= 0 ? 0 : -30;
    if (bhp > 0) return;
    events |= EvBossDown;
    for (auto& f : foes) f.dead = f.dead || f.kind >= Foe::Orb;  // のこった たまも きえる (あとで かたづける)
}

// つるの て: ななめ うえの ゆかの はしを つかんで とびうつる。とどかなければ まえの てきを うつ
void ShadeSim::castVine() {
    vineFromX = x;
    vineFromY = y - 10;
    auto open = [&](int cx, int cy) { return !solidAt(cx, cy) && !solidAt(cx, cy - 1); };
    for (const auto& slope : {std::pair<float, float>{0.75f, 1.f}, {1.f, 0.7f}, {0.45f, 1.f}, {1.f, 0.4f}, {0.15f, 1.f}, {1.f, 0.15f}})
        for (float d = 12; d < 108; d += 3) {
            const float px = x + dir * slope.first * d, py = y - 10 - slope.second * d;
            const int cx = static_cast<int>(std::floor(px / 16)), cy = static_cast<int>(std::floor(py / 16));
            const char c = at(cx, cy);
            const bool edge = c == '#' && open(cx - dir, cy) && cy > 0;
            if ((c == '=' || c == 'D' || edge) && cy * 16 < y - 12 && open(cx, cy - 1)) {
                vineX = cx * 16.f + 8;
                vineY = cy * 16.f;
                vine = vineLen = 10 + static_cast<int>(d / 9);
                return;
            }
            if (solidAt(cx, cy)) break;
        }
    vineLen = 0;
    vine = 12;
    vineX = x + dir * 72;
    vineY = y - 10;
    for (auto& f : foes)
        if (f.kind != Foe::Flame && (f.x - x) * dir > 0 && (f.x - x) * dir < 78 && std::fabs(f.y - 8 - vineY) < 18) {
            f.dead = true;
            events |= EvStomp;
        }
    if (boss == Boss::Stun && (bx - x) * dir > 0 && (bx - x) * dir < 90) hitBoss();
}

void ShadeSim::useBoon(uint16_t held, uint16_t pressed) {
    const bool b = (held & kB) != 0, tap = (pressed & kB) != 0;
    // おしている あいだ
    swift = boon == Boon::Normal && b && gauge > 0 && (held & (kLeft | kRight));
    if (swift) gauge -= 0.3f;
    iron = boon == Boon::Metal && b && gauge > 0;
    if (iron) gauge -= 0.45f;
    gliding = boon == Boon::Wind && b && bubbled && !ground && gauge > 0;
    if (gliding) gauge -= 0.42f;
    if (swift || iron || gliding) {
        rest = 10;
        cast = std::max(cast, 2);
    }
    if (!tap || boon == Boon::None || boon == Boon::Normal || boon == Boon::Metal || dash > 0 || phase > 0 || vine > 0) return;
    static constexpr float kCost[] = {0, 0, 13, 22, 20, 14, 20, 20, 20, 0, 22, 24, 34};
    const float cost = kCost[static_cast<int>(boon)];
    if (gauge < cost || (bubbled && (boon == Boon::Water || boon == Boon::Wind))) {
        events |= EvEmpty;
        return;
    }
    gauge -= cost;
    rest = 20;
    cast = 24;
    auto leap = [&](float v) {
        vy = v;
        spring = bubbled = true;
        ground = false;
        coyote = buffer = 0;
        lift = -1;
    };
    switch (boon) {
        case Boon::Fire:
            foes.push_back({Foe::Flame, x + dir * 8, y - 7, dir * 3.4f, 0, x, y, 0, false, 0});
            events |= EvFlame;
            break;
        case Boon::Water:  // じめんなら とても たかく、そらでも ふつうの ジャンプより たかく
            leap(ground ? -6.1f : -5.2f);
            for (auto& f : foes)
                if (f.kind != Foe::Flame && std::fabs(f.x - x) < 20 && f.y > y - 8 && f.y - y < 64) f.dead = true;
            if (boss == Boss::Stun && std::fabs(bx - x) < 30) hitBoss();
            events |= EvBubble;
            break;
        case Boon::Grass: castVine(); events |= EvVine; break;
        case Boon::Wind:
            leap(-4.4f);
            vx = dir * 2.6f;
            gliding = true;
            events |= EvGust;
            break;
        case Boon::Earth: dash = 16; events |= EvDash; break;
        case Boon::Thunder: {
            events |= EvBolt;
            bool any = false;
            for (int k = 0; k < 2; ++k) {
                Foe* best = nullptr;
                for (auto& f : foes)
                    if (!f.dead && f.kind != Foe::Flame && std::fabs(f.x - x) < 130 && std::fabs(f.y - y) < 180 && (!best || std::fabs(f.x - x) < std::fabs(best->x - x))) best = &f;
                if (!best) break;
                best->dead = any = true;
                flashes.push_back({best->x, best->y, 18});
            }
            if (std::fabs(bx - x) < 180 && boss != Boss::Off && boss != Boss::Down) {
                flashes.push_back({bx, by - 24, 18});
                any = true;
                hitBoss();
            }
            if (!any) flashes.push_back({x + dir * 48, 240, 18});
            break;
        }
        case Boon::Snow: {
            events |= EvIce;
            for (auto& f : foes) {
                const float d = (f.x - x) * dir;
                if (d < -8 || d > 96 || std::fabs(f.y - y) > 56 || f.kind == Foe::Flame) continue;
                if (f.kind >= Foe::Orb) f.dead = true;
                else f.ice = 300;
            }
            for (int k = -1; k <= 7; ++k) {
                const int cx = static_cast<int>(x) / 16 + k * dir;
                if (cx >= 0 && cx < width() && river(cx)) frozen[static_cast<size_t>(cx)] = 300;
            }
            if (boss == Boss::Stun && std::fabs(bx - x) < 100) hitBoss();
            break;
        }
        case Boon::Light:
            bridges.push_back({dir > 0 ? x - 12 : x + 12 - kBridgeW, y + (ground ? 0.f : 2.f), 240});
            if (bridges.size() > 3) bridges.erase(bridges.begin());
            if (vy > 0) vy = 0;
            events |= EvBridge;
            break;
        case Boon::Night: phase = 44; events |= EvPhase; break;
        case Boon::Spirit: souls = 3; soulT = 420; events |= EvSoul; break;
        default: break;
    }
}

void ShadeSim::stepBoss() {
    if (boss == Boss::Down) return;
    if (stage == 3) {  // もんに つけば おしまい
        if (x < goal * 16 || !ground) return;
        boss = Boss::Down;
        events |= EvBossDown;
        return;
    }
    if (boss == Boss::Off) {
        if (tower() ? !ground || y > 241 : x < arena * 16 + 30) return;
        boss = Boss::Idle;
        bt = 0;
        bhp = bossHp();
        bdir = -1;
        checkX = (arena - 5) * 16.f;  // へやの まえから やりなおし
        checkY = 15 * 16;
        if (tower()) checkX = 120;
        events |= EvArena;
    }
    ++bt;
    if (stage == 1) return stepGiant();
    if (tower()) return stepSun();
    const float left = arena * 16 + 24, right = (arena + 14) * 16 - 24;
    switch (boss) {
        case Boss::Idle:
            bdir = x < bx ? -1 : 1;
            if (bt > 50) { boss = Boss::Aim; bt = 0; events |= EvBossRoar; }
            break;
        case Boss::Aim:  // みがまえる
            if (bt > 44 - (3 - bhp) * 8) { boss = Boss::Charge; bt = 0; bvx = bdir * (2.5f + (3 - bhp) * 0.35f); }
            break;
        case Boss::Charge:
            bx += bvx;
            if (bx < left || bx > right) {
                bx = std::clamp(bx, left, right);
                boss = Boss::Stun;
                bt = 0;
                events |= EvBreak;
            }
            break;
        case Boss::Stun:  // かべに ぶつかって めを まわす: いまが チャンス
            if (bt > 110) { boss = bhp < 3 ? Boss::Bark : Boss::Idle; bt = 0; }
            break;
        case Boss::Bark:
            bdir = x < bx ? -1 : 1;
            if (bt == 24) {
                events |= EvBossRoar;
                for (int i = 0; i < (bhp == 1 ? 3 : 2); ++i) foes.push_back({Foe::Bark, bx + bdir * 20, by - 8 - i * 17.f, bdir * (1.3f + i * 0.25f), 0, bx, by, 0, false, 0});
            }
            if (bt > 80) { boss = Boss::Idle; bt = 0; }
            break;
        default: break;
    }
    if (souls > 0 && boss == Boss::Stun && std::fabs(bx - x) < 50) {
        --souls;
        hitBoss();
        return;
    }
    if (!overlap(bx, by, 19, 26)) return;
    if (boss == Boss::Stun) {
        if ((vy > 0.2f && y < by - 12) || dash > 0) {
            vy = -4.2f;
            dash = 0;
            invul = std::max(invul, 50);
            vx = x < bx ? -1.5f : 1.5f;
            hitBoss();
        }
        return;  // めを まわして いるあいだは さわっても へいき
    }
    if (vy > 0.2f && y < by - 16) {
        vy = -3.8f;  // はねかえる (きかない)
        events |= EvStomp;
    } else {
        hurt(1);
    }
}

// せいどうの きょじん: こぶしが あたまの うえに きて、おちて、ささる
void ShadeSim::stepGiant() {
    constexpr float kUp = 132;
    const int mad = bossHp() - bhp;  // おこるほど はやい
    const float left = arena * 16 + 22, right = (arena + 14) * 16 - 22;
    switch (boss) {
        case Boss::Idle:
            by += (kUp - by) * 0.15f;
            bx = std::clamp(bx + std::clamp(x - bx, -1.7f - mad * 0.2f, 1.7f + mad * 0.2f), left, right);
            if (bt > (combo ? 26 : 76 - mad * 8)) { boss = Boss::Aim; bt = 0; events |= EvBossRoar; }
            break;
        case Boss::Aim:  // ぶるぶる ふるえたら おちる
            if (bt > 32 - mad * 3) { boss = Boss::Charge; bt = 0; bvx = 0; }
            break;
        case Boss::Charge:
            bvx += 0.7f;
            by = std::min(240.f, by + bvx);
            if (by < 240) break;
            events |= EvSlam;
            for (int d : {-1, 1}) foes.push_back({Foe::Bark, bx + d * 20, 240, d * 1.7f, 0, bx, by, 0, false, 0});  // じめんを はしる しょうげき
            bt = 0;
            if (mad >= 2 && !combo) {
                combo = true;
                boss = Boss::Bark;
            } else {
                combo = false;
                boss = Boss::Stun;
            }
            break;
        case Boss::Stun:  // ささって ぬけない: いまが チャンス
            if (bt > 120) { boss = Boss::Bark; bt = 0; }
            break;
        case Boss::Bark:  // ひきぬく
            by = std::max(kUp, by - 3.2f);
            if (bt > 34) { boss = Boss::Idle; bt = 0; }
            break;
        default: break;
    }
    if (souls > 0 && boss == Boss::Stun && std::fabs(bx - x) < 50) {
        --souls;
        hitBoss();
        return;
    }
    if (!overlap(bx, by, 17, 32)) return;
    if (boss == Boss::Charge) hurt(1);
    else if (boss == Boss::Stun && ((vy > 0.2f && y < by - 14) || dash > 0)) {
        vy = -4.6f;
        dash = 0;
        invul = std::max(invul, 50);
        hitBoss();
    }
}

int ShadeSim::litTorches() const {
    int n = 0;
    for (const auto& f : torches) n += f.lit ? 1 : 0;
    return n;
}

// くろい おひさま: 3つの せいかを ともすと、まぶしくて おちて くる
void ShadeSim::stepSun() {
    constexpr float kUp = 96;
    const int mad = bossHp() - bhp;
    auto orb = [&](float vx0, float vy0) { foes.push_back({Foe::Orb, bx, by - 10, vx0, vy0, bx, by, 0, false, 0}); };
    const bool up = boss == Boss::Idle || boss == Boss::Aim || boss == Boss::Charge;
    if (up)
        for (auto& f : torches)
            if (!f.lit && std::fabs(f.x - x) < 13 && y > f.y - 20 && y - kTall < f.y) {
                f.lit = true;
                events |= EvTorch;
            }
    if (up && litTorches() == static_cast<int>(torches.size())) {
        boss = Boss::Stun;
        bt = 0;
        bvx = 0;
        for (auto& f : foes) f.dead = f.dead || f.kind == Foe::Orb;
        events |= EvBossRoar;
    }
    switch (boss) {
        case Boss::Idle: {
            const float to = 120 + std::sin(t * 0.017f) * 78;
            bx += std::clamp(to - bx, -1.4f, 1.4f);
            by += (kUp + std::sin(t * 0.05f) * 6 - by) * 0.1f;
            if (bt > 92 - mad * 14) { boss = Boss::Aim; bt = 0; ++volley; }
            break;
        }
        case Boss::Aim:  // ふくらんだら くる あいず
            if (bt < 34) break;
            bt = 0;
            if (mad > 0 && volley % 3 == 0) {  // ゆかを なぎはらう
                boss = Boss::Charge;
                bdir = x > 120 ? -1 : 1;
                events |= EvBossRoar;
                break;
            }
            boss = Boss::Idle;
            events |= EvFlame;
            if (volley % 2) {
                const float dx = x - bx, dy = y - 10 - by, n = std::max(20.f, std::sqrt(dx * dx + dy * dy)), sp = 1.35f + mad * 0.15f;
                orb(dx / n * sp, dy / n * sp);
                if (mad > 0)
                    for (float a : {-0.45f, 0.45f}) orb((dx * std::cos(a) - dy * std::sin(a)) / n * sp, (dx * std::sin(a) + dy * std::cos(a)) / n * sp);
            } else {
                for (int k = -2 - (mad > 1); k <= 2 + (mad > 1); ++k) orb(k * 0.55f, 0.95f);
            }
            break;
        case Boss::Charge: {  // はしへ よけてから、ゆかの うえを よこぎる
            const float from = bdir > 0 ? 22.f : 218.f;
            if (bt < 60) {
                bx += (from - bx) * 0.09f;
                by += (238 - by) * 0.07f;
            } else {
                bx += bdir * 2.5f;
                if (bx < 18 || bx > 222) { boss = Boss::Idle; bt = 0; }
            }
            break;
        }
        case Boss::Stun:
            bvx += 0.25f;
            by = std::min(240.f, by + bvx);
            bx = std::clamp(bx, 60.f, 180.f);
            if (bt > 260) {
                boss = Boss::Bark;
                bt = 0;
            }
            break;
        case Boss::Bark:  // のぼって せいかを ふきけす
            by = std::max(kUp, by - 2.6f);
            if (bt == 0)
                for (auto& f : torches) f.lit = false;
            if (bt > 40) { boss = Boss::Idle; bt = 0; }
            break;
        default: break;
    }
    if (souls > 0 && boss == Boss::Stun && std::fabs(bx - x) < 50) {
        --souls;
        hitBoss();
        return;
    }
    if (!overlap(bx, by, 15, 30)) return;
    if (boss == Boss::Stun) {
        if ((vy > 0.2f && y < by - 12) || dash > 0) {
            vy = -4.4f;
            dash = 0;
            invul = std::max(invul, 50);
            hitBoss();
        }
    } else if (boss != Boss::Bark) {
        hurt(1);
    }
}

// かげの なみ: とまって いると おいついて くる。はなれすぎも しない
void ShadeSim::stepTide() {
    if (!tiding()) {
        if (y >= pathA * 16) tide = 1e6f;
        return;
    }
    if (tide > 9e5f) tide = y + 170;
    tide = std::min(tide - 0.36f, y + 215);
    if (y < tide + 4) return;
    events |= EvFall;
    ++falls;
    life = std::max(0, life - 1);
    if (life > 0) respawn(false);
}

void ShadeSim::step(uint16_t held, uint16_t pressed) {
    ++t;
    events = 0;
    if (life <= 0) return;
    if (invul > 0) --invul;
    if (cast > 0) --cast;
    if (buffer > 0) --buffer;
    if (pressed & kA) buffer = 7;

    for (size_t i = 0; i < lifts.size(); ++i) {
        Lift& l = lifts[i];
        if (l.endX <= 0) continue;
        l.dx = 0;
        if (lift == static_cast<int>(i) && !l.run && l.x < l.endX) {
            l.run = true;
            events |= EvCart;
        }
        if (l.run && l.x < l.endX) {
            l.dx = std::min(1.35f, l.endX - l.x);
            l.x += l.dx;
        }
        if (l.run && ground && lift < 0 && x < l.homeX) {  // のりおくれたら もどって くる
            l.x = l.homeX;
            l.run = false;
        }
    }
    for (auto& l : lifts) {
        if (l.endX > 0) continue;
        if (l.wheel > 0) {
            const float a = t * 0.011f + l.phase * 1.5708f, nx = l.homeX + std::cos(a) * l.wheel, ny = l.homeY + std::sin(a) * l.wheel;
            l.dx = nx - l.x;
            l.dy = ny - l.y;
            l.x = nx;
            l.y = ny;
            continue;
        }
        const float nx = l.homeX + std::sin((t + l.phase) * 0.0245f) * 26;
        l.dx = nx - l.x;
        l.x = nx;
    }
    for (auto& c : crumble)
        if (c > 0 && ++c > 170) c = 0;  // しばらくすると もどる
    for (auto& f : frozen) f = std::max(0, f - 1);
    for (auto& b : bridges) --b.t;
    bridges.erase(std::remove_if(bridges.begin(), bridges.end(), [](const Bridge& b) { return b.t <= 0; }), bridges.end());
    for (auto& f : flashes) --f.t;
    flashes.erase(std::remove_if(flashes.begin(), flashes.end(), [](const Flash& f) { return f.t <= 0; }), flashes.end());
    if (souls > 0 && --soulT <= 0) souls = 0;
    if (souls > 0)  // ひとだまが オリーブと ざくろを ひろう
        for (int j = -3; j <= 2; ++j)
            for (int i = -3; i <= 3; ++i) {
                const int cx = static_cast<int>(x) / 16 + i, cy = static_cast<int>(y) / 16 + j;
                if (at(cx, cy) != 'o') continue;
                rows[static_cast<size_t>(cy)][static_cast<size_t>(cx)] = ' ';
                ++olives;
                events |= EvOlive;
            }
    if (phase > 0) {
        bool inside = false;  // かべの なかでは おわらない
        for (int sx : {-kHalfW, kHalfW})
            for (int k : {1, 9, kTall - 1}) {
                const char c = at(static_cast<int>(x + sx) / 16, static_cast<int>(y - k) / 16);
                inside = inside || c == 'T' || c == 'B';
            }
        phase = std::max(inside ? 1 : 0, phase - 1);
    }

    // よこ
    const int want = (held & kRight) ? 1 : (held & kLeft) ? -1 : 0;
    if (dash > 0) {
        --dash;
        vx = dir * 4.2f;
        vy = 0;
        if (dash == 0) vx = dir * 1.6f;
    } else {
        const bool stagger = invul > 66;  // いたい! の あいだ
        if (want && !stagger) {
            dir = want;
            vx += want * (ground ? 0.16f : 0.13f);
            const float top = swift || gliding ? 2.7f : phase > 0 ? 2.3f : iron ? 1.2f : 1.65f;
            if (swift) vx += want * 0.12f;
            vx = std::clamp(vx, -top, top);
            ++anim;
        } else if (!stagger) {
            vx *= ground ? 0.72f : gliding ? 1.f : 0.94f;
            if (std::fabs(vx) < 0.05f) vx = 0;
            anim = 0;
        }
    }

    // ジャンプ
    if (ground) { coyote = 6; bubbled = spring = false; }
    else if (coyote > 0) --coyote;
    if (buffer > 0 && coyote > 0) {
        vy = swift ? -5.0f : -4.65f;
        buffer = coyote = 0;
        ground = false;
        lift = -1;
        events |= EvJump;
    }

    // かみおろし
    useBoon(held, pressed);
    if (rest > 0) --rest;
    else if (ground) gauge = std::min(static_cast<float>(gaugeMax), gauge + 0.9f);

    // たて
    if (vine > 0) --vine;
    if (vineLen > 0) {  // つるに ひかれて とびうつる
        const float k = 1.f - static_cast<float>(vine) / static_cast<float>(vineLen);
        x = vineFromX + (vineX - vineFromX) * k;
        y = vineFromY + 10 + (vineY - vineFromY - 10) * k - 14 * std::sin(k * 3.14159f);
        ground = false;
        lift = -1;
        vx = vy = 0;
        if (vine == 0) {
            vineLen = 0;
            vy = 0.1f;
        }
    } else {
        if (dash == 0) {
            const bool light = (held & kA) || spring || phase > 0;
            vy += vy < 0 && light ? 0.215f : vy < 0 ? 0.42f : 0.26f;
            if (vy >= 0) spring = false;
            vy = std::min(vy, gliding ? 0.22f : 4.4f);  // かぜに のって ほとんど まっすぐ
            if (!iron && at(static_cast<int>(x) / 16, static_cast<int>(y - 8) / 16) == 'W') {  // ふきあげる かぜ
                vy = std::max(vy - 0.62f, -3.1f);
                bubbled = false;
            }
        }
        if (lift >= 0) {
            y += lifts[static_cast<size_t>(lift)].dy;
            moveX(lifts[static_cast<size_t>(lift)].dx);
        }
        if (vx != 0) moveX(vx);
        ground = false;
        lift = -1;
        moveY(vy);
        if (y < kTall + 4) {
            y = kTall + 4;
            vy = std::max(vy, 0.f);
        }
    }

    touchTiles();
    stepFoes();
    stepBoss();

    if (tower()) stepTide();
    // ふりかえらずの みち: ひだりを むくと かげの なみが おしよせる
    if (chasing()) {
        if (chase < pathA * 16.f - 200) chase = std::max(pathA * 16.f - 90, x - 150);
        chase += dir < 0 ? 5.f : stage == 3 ? 1.12f : 0.85f;
        chase = std::max(chase, x - 170);
        if (chase > x - 6) {
            events |= EvFall;
            ++falls;
            life = std::max(0, life - 1);
            if (life > 0) respawn(false);
        }
    } else {
        chase = -1000;
    }

    if (y > height() * 16 + 8 || (at(static_cast<int>(x) / 16, static_cast<int>(y) / 16) == '~' && y > 16 * 16)) {  // おちた
        events |= EvFall;
        ++falls;
        life = std::max(0, life - 1);
        if (life > 0) respawn(false);
    }
}

}  // namespace uri::rpg
