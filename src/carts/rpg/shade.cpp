#include "shade.h"

#include <algorithm>
#include <cmath>

#include "../../core/input.h"

namespace uri::rpg {

Boon boonOf(Type t) {
    switch (t) {
        case Type::Wind: case Type::Spirit: case Type::Night: return Boon::Wind;
        case Type::Fire: case Type::Thunder: case Type::Light: return Boon::Flame;
        case Type::Earth: case Type::Metal: case Type::Normal: return Boon::Rock;
        default: return Boon::Drop;  // みず・ゆき・き
    }
}
const char* boonName(Boon b) {
    static const char* const n[] = {"", "はごろも", "ともしび", "いわくだき", "しずく"};
    return n[static_cast<int>(b)];
}
const char* boonHelp(Boon b) {
    static const char* const n[] = {"", "そらで Bを おしつづけると\nふわりと まいおりる。", "Bで ひのたまを とばす。\nいばらも もやせる。",
                                    "Bで いわを くだいて つっこむ。\nひびの はいった かべも こわす。", "そらで Bを おすと\nもういちど とびあがる。"};
    return n[static_cast<int>(b)];
}
Color boonColor(Boon b) {
    static const Color c[] = {hex(0x808090), hex(0x70D8D0), hex(0xF88840), hex(0xD8B060), hex(0x60A8F8)};
    return c[static_cast<int>(b)];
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
}  // namespace

const std::vector<std::string>& shadeStage() {
    static const std::vector<std::string> out = [] {
        std::vector<std::string> o(ShadeSim::kRows);
        for (const auto& s : segs()) {
            const size_t w = s.r.back().size(), top = ShadeSim::kRows - s.r.size();
            for (size_t j = 0; j < o.size(); ++j) {
                std::string l = j < top ? std::string() : s.r[j - top];
                l.resize(w, ' ');
                o[j] += l;
            }
        }
        return o;
    }();
    return out;
}

ShadeSim::ShadeSim() : rows(shadeStage()) {
    crumble.assign(rows.size() * rows[0].size(), 0);
    int liftNo = 0;
    for (int j = 0; j < kRows; ++j)
        for (int i = 0; i < width(); ++i) {
            char& c = rows[static_cast<size_t>(j)][static_cast<size_t>(i)];
            const float cx = i * 16.f + 8, foot = j * 16.f + 16;
            auto foe = [&](Foe::Kind k, float vx0) {
                foes.push_back({k, cx, foot, vx0, 0, cx, foot, i * 7, false});
                c = ' ';
            };
            if (c == 'E') foe(Foe::Amphora, -0.5f);
            else if (c == 'H') foe(Foe::Harpy, 0);
            else if (c == 'G') foe(Foe::Gorgon, 0);
            else if (c == 'M') { lifts.push_back({i * 16.f, j * 16.f, i * 16.f, 0, liftNo++ * 128}); c = ' '; }
            else if (c == '[') { pathA = i; c = ' '; }
            else if (c == ']') { pathB = i; c = ' '; }
            else if (c == 'A') { arena = i + 11; c = ' '; }
            else if (c == 'Z') { bx = cx; by = foot; c = ' '; }
        }
    checkX = 40;
    checkY = 15 * 16;
    respawn(true);
}

char ShadeSim::at(int cx, int cy) const {
    if (cx < 0 || cx >= width()) return '#';
    if (cy < 0 || cy >= kRows) return ' ';
    return rows[static_cast<size_t>(cy)][static_cast<size_t>(cx)];
}
bool ShadeSim::solidAt(int cx, int cy) const {
    const char c = at(cx, cy);
    if (c == '#' || c == 'B' || c == 'T') return true;
    // もんばんが いる あいだは いりぐちも ふさがる
    return boss != Boss::Off && boss != Boss::Down && cx == arena - 1 && cy < 15;
}

void ShadeSim::setBoon(Boon b, int mx) {
    boon = b;
    gaugeMax = mx;
    gauge = std::min(gauge, static_cast<float>(mx));
    gliding = false;
}

void ShadeSim::respawn(bool full) {
    x = checkX;
    y = checkY;
    vx = vy = 0;
    dir = 1;
    dash = 0;
    lift = -1;
    invul = 60;
    gauge = static_cast<float>(gaugeMax);
    chase = -1000;
    if (full) life = kLifeMax;
    if (boss != Boss::Down) {
        if (boss != Boss::Off) {
            bx = (arena + 12) * 16.f;
            bhp = 3;
        }
        boss = Boss::Off;
        bdir = -1;
    }
    std::fill(crumble.begin(), crumble.end(), 0);
    foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.kind >= Foe::Orb; }), foes.end());
}

void ShadeSim::hurt(int n) {
    if (invul > 0 || dash > 0) return;
    life = std::max(0, life - n);
    invul = 80;
    vy = -2.6f;
    vx = -dir * 1.4f;
    ground = false;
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
        if (!solidAt(cx, cy)) continue;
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
            if (solidAt(cx, cy)) {
                y = (cy + 1) * 16.f + kTall;
                vy = 0;
                return;
            }
        return;
    }
    const int cy = static_cast<int>(std::floor(y / 16.f));
    for (int cx = x0; cx <= x1; ++cx) {
        const char c = at(cx, cy);
        const bool oneWay = c == '=' || (c == 'D' && crumble[static_cast<size_t>(cy * width() + cx)] < 36);
        if (!solidAt(cx, cy) && !(oneWay && before <= cy * 16.f + 0.5f)) continue;
        y = cy * 16.f;
        vy = 0;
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
}

void ShadeSim::touchTiles() {
    // かがりび: とびこえても ともる
    const int col = std::clamp(static_cast<int>(x) / 16, 0, width() - 1);
    for (int cy = 0; cy < kRows; ++cy) {
        char& c = rows[static_cast<size_t>(cy)][static_cast<size_t>(col)];
        if (c != 'C') continue;
        c = 'c';
        checkX = col * 16.f + 8;
        checkY = cy * 16.f + 16;
        events |= EvCheck;
    }
    const int cx0 = static_cast<int>(std::floor((x - kHalfW) / 16.f)), cx1 = static_cast<int>(std::floor((x + kHalfW) / 16.f));
    for (int cy = std::max(0, static_cast<int>(y - kTall) / 16); cy <= std::min(kRows - 1, static_cast<int>(y - 1) / 16); ++cy)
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
                    for (int i = 0; i < cx; ++i)
                        for (const auto& r : shadeStage()) no += r[static_cast<size_t>(i)] == 'S';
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
        if (f.dead || std::fabs(f.x - x) > 200) continue;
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
            case Foe::Gorgon:
                stomp = false;
                hw = 7;
                h = 16;
                if (f.t % 150 == 0 && std::fabs(f.x - x) < 130) born.push_back({Foe::Orb, f.x, f.y - 5, x < f.x ? -1.1f : 1.1f, 0, f.x, f.y, 0, false});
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
                    if (!o.dead && o.kind <= Foe::Gorgon && std::fabs(o.x - f.x) < 11 && std::fabs(o.y - 8 - f.y + 4) < 13) {
                        o.dead = f.dead = true;
                        events |= EvStomp;
                    }
                continue;
            }
        }
        if (f.dead || !overlap(f.x, f.y, hw, h)) continue;
        if (dash > 0 && f.kind <= Foe::Gorgon) {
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

void ShadeSim::stepBoss() {
    if (boss == Boss::Down) return;
    if (boss == Boss::Off) {
        if (x < arena * 16 + 30) return;
        boss = Boss::Idle;
        bt = 0;
        bhp = 3;
        bdir = -1;
        checkX = (arena - 5) * 16.f;  // へやの まえから やりなおし
        checkY = 15 * 16;
        events |= EvArena;
    }
    ++bt;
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
                for (int i = 0; i < (bhp == 1 ? 3 : 2); ++i) foes.push_back({Foe::Bark, bx + bdir * 20, by - 8 - i * 17.f, bdir * (1.3f + i * 0.25f), 0, bx, by, 0, false});
            }
            if (bt > 80) { boss = Boss::Idle; bt = 0; }
            break;
        default: break;
    }
    if (!overlap(bx, by, 19, 26)) return;
    if (boss == Boss::Stun) {
        if ((vy > 0.2f && y < by - 12) || dash > 0) {
            --bhp;
            vy = -4.2f;
            dash = 0;
            invul = std::max(invul, 50);
            vx = x < bx ? -1.5f : 1.5f;
            events |= EvBossHit;
            boss = bhp <= 0 ? Boss::Down : Boss::Bark;
            bt = bhp <= 0 ? 0 : -30;
            if (bhp <= 0) {
                events |= EvBossDown;
                for (auto& f : foes) f.dead = f.dead || f.kind >= Foe::Orb;  // のこった たまも きえる
                foes.erase(std::remove_if(foes.begin(), foes.end(), [](const Foe& f) { return f.dead; }), foes.end());
            }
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

void ShadeSim::step(uint16_t held, uint16_t pressed) {
    ++t;
    events = 0;
    if (life <= 0) return;
    if (invul > 0) --invul;
    if (cast > 0) --cast;
    if (buffer > 0) --buffer;
    if (pressed & kA) buffer = 7;

    for (auto& l : lifts) {
        const float nx = l.homeX + std::sin((t + l.phase) * 0.0245f) * 26;
        l.dx = nx - l.x;
        l.x = nx;
    }
    for (auto& c : crumble)
        if (c > 0 && ++c > 170) c = 0;  // しばらくすると もどる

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
            vx = std::clamp(vx, -1.65f, 1.65f);
            ++anim;
        } else if (!stagger) {
            vx *= ground ? 0.72f : 0.94f;
            if (std::fabs(vx) < 0.05f) vx = 0;
            anim = 0;
        }
    }

    // ジャンプ
    if (ground) { coyote = 6; bubbled = false; }
    else if (coyote > 0) --coyote;
    if (buffer > 0 && coyote > 0) {
        vy = -4.65f;
        buffer = coyote = 0;
        ground = false;
        lift = -1;
        events |= EvJump;
    }

    // かみおろし
    gliding = false;
    if (boon == Boon::Wind && (held & kB) && !ground && vy > 0 && gauge > 0) {
        gliding = true;
        gauge -= 0.8f;
        rest = 12;
        cast = std::max(cast, 2);
    }
    if (pressed & kB) {
        const float cost = boon == Boon::Flame ? 18 : boon == Boon::Rock ? 26 : 30;
        if (boon != Boon::None && boon != Boon::Wind && gauge >= cost && dash == 0) {
            if (boon == Boon::Flame) {
                foes.push_back({Foe::Flame, x + dir * 8, y - 7, dir * 3.4f, 0, x, y, 0, false});
                events |= EvFlame;
                gauge -= cost;
                cast = 18;
            } else if (boon == Boon::Rock) {
                dash = 15;
                events |= EvDash;
                gauge -= cost;
                cast = 18;
            } else if (boon == Boon::Drop && !ground && !bubbled) {
                vy = -4.3f;
                bubbled = true;
                events |= EvBubble;
                gauge -= cost;
                cast = 18;
            }
            rest = 24;
        }
    }
    if (rest > 0) --rest;
    else if (ground) gauge = std::min(static_cast<float>(gaugeMax), gauge + 0.6f);

    // たて
    if (dash == 0) {
        vy += vy < 0 && (held & kA) ? 0.215f : vy < 0 ? 0.42f : 0.26f;
        vy = std::min(vy, gliding ? 0.7f : 4.4f);
    }
    if (lift >= 0) moveX(lifts[static_cast<size_t>(lift)].dx);
    if (vx != 0) moveX(vx);
    ground = false;
    lift = -1;
    moveY(vy);

    touchTiles();
    stepFoes();
    stepBoss();

    // ふりかえらずの みち: ひだりを むくと かげの なみが おしよせる
    if (chasing()) {
        if (chase < pathA * 16.f - 200) chase = std::max(pathA * 16.f - 90, x - 150);
        chase += dir < 0 ? 5.f : 0.85f;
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

    if (y > kRows * 16 + 8 || (at(static_cast<int>(x) / 16, static_cast<int>(y) / 16) == '~' && y > 16 * 16)) {  // おちた
        events |= EvFall;
        ++falls;
        life = std::max(0, life - 1);
        if (life > 0) respawn(false);
    }
}

}  // namespace uri::rpg
