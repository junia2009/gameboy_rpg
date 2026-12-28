// ちいさな おみせ: たすけた こたちが くらす ばしょ
#pragma once
#include "../../core/input.h"
#include "book.h"
#include "view.h"
#include <cstdlib>

namespace uri::depart {

class Shop {
public:
    enum Spot { None, Door, Counter, Shelves, Friend };
    int who = -1;  // はなしている こ

    // よるの おしゃべり: でる こを きみの まえに ならべる
    void stage(const std::vector<int>& who, int look = -1) {
        guest_ = look;
        int n = 0;
        for (auto& p : pals_)
            if (std::find(who.begin(), who.end(), p.kind) != who.end()) p.x = 84 + n++ * 28, p.y = 118, p.wait = 400;
            else if (p.x > 66 && p.x < 168 && p.y > 92 && p.y < 150) p.y = 160 + p.y % 40;
        x_ = 112, y_ = look >= 0 ? 90 : 88, face_ = 0;
    }
    void leave() { guest_ = -1; }
    void enter(const Book& b, uint32_t seed) {
        guest_ = -1;
        rng_.s = seed | 1u;
        for (int i = 0; i < 6; ++i) rng_.next();
        pals_.clear();
        for (int k = 0; k < FoeCount; ++k)
            if (b.count[k]) {
                Pal p;
                p.kind = k, p.x = 24 + rng_(190), p.y = 92 + rng_(110);
                pals_.push_back(p);
            }
        if (b.tsugi >= 2) {
            Pal p;
            p.kind = Tsugi, p.x = 60 + rng_(120), p.y = 100 + rng_(90);
            pals_.push_back(p);
        }
        x_ = 112, y_ = 78, face_ = 0;
    }
    // A を おしたら そばの ものを かえす
    Spot update(const Input& in) {
        ++t_;
        int dx = 0, dy = 0;
        if (in.held(kLeft)) dx = -1, face_ = 2;
        else if (in.held(kRight)) dx = 1, face_ = 3;
        else if (in.held(kUp)) dy = -1, face_ = 1;
        else if (in.held(kDown)) dy = 1, face_ = 0;
        moving_ = dx || dy;
        x_ = std::clamp(x_ + dx * 2, 6, 218), y_ = std::clamp(y_ + dy * 2, 60, 210);
        for (size_t i = 0; i < pals_.size(); ++i) {
            Pal& p = pals_[i];
            if (p.wait > 0) { --p.wait; continue; }
            if (std::abs(p.x - x_) + std::abs(p.y - y_) < 26) continue;  // ちかくに きたら とまって こっちを みる
            if (t_ % 2) continue;
            p.x += DX[p.dir], p.y += DY[p.dir];
            if (--p.steps <= 0 || p.x < 10 || p.x > 214 || p.y < 84 || p.y > 206) {
                p.x = std::clamp(p.x, 10, 214), p.y = std::clamp(p.y, 84, 206);
                p.dir = rng_(4), p.steps = 10 + rng_(40), p.wait = rng_(90);
            }
        }
        const Spot s = near();
        return in.pressed(kA) ? s : None;
    }
    void draw(Screen& s, const Book& b, int t, bool guide = true) const {
        using namespace view;
        const int joy = std::min(16, b.rescued() * 16 / kNeeded);  // にぎやかさ
        const Color wall = mix(hex(0x4c4858), hex(0xf0d0a0), joy), wood = mix(hex(0x4a4048), hex(0xc08850), joy);
        s.fillRect(0, 0, 240, 236, wood);
        for (int y = 60; y < 236; y += 12) {
            s.hline(0, y, 240, mix(wood, ink, 4));
            for (int x = y / 12 % 2 * 24; x < 240; x += 48) s.vline(x, y, 12, mix(wood, ink, 4));
        }
        s.fillRect(0, 0, 240, 56, wall);
        s.fillRect(0, 52, 240, 5, mix(wall, ink, 6));
        for (int x = 6; x < 240; x += 12) s.vline(x, 0, 52, mix(wall, paper, 2));
        // まどの そとの デパート
        s.fillRect(150, 10, 44, 34, ink), s.gradientV(152, 12, 40, 30, b.ending ? hex(0x70b0f0) : hex(0x101848), b.ending ? hex(0xffe0b0) : hex(0x403070));
        if (!b.ending) {
            s.fillRect(160, 20, 22, 22, hex(0x302860));
            for (int i = 0; i < 9; ++i) s.fillRect(162 + i % 3 * 7, 22 + i / 3 * 7, 4, 4, grain(i, t / 90) % 3 ? gold : ink);
        }
        s.vline(172, 12, 30, ink);
        // とびら
        s.fillRect(102, 14, 36, 43, hex(0x5c3424)), s.fillRect(106, 18, 28, 39, hex(0x8c5434)), s.fillRect(110, 22, 20, 14, hex(0x283060)), s.fillRect(128, 40, 3, 3, gold);
        s.fillRect(100, 4, 40, 9, red), s.text(104, 5, b.ending ? "OPEN" : "なおしや", paper);
        // レジと ほんだな
        s.fillRect(10, 40, 52, 22, hex(0x7c4c30)), s.fillRect(8, 37, 56, 5, hex(0xb07848)), s.fillRect(18, 26, 20, 12, hex(0x506080)), s.fillRect(21, 29, 14, 4, mint);
        s.fillRect(202, 18, 32, 42, hex(0x6c4028));
        for (int i = 0; i < 18; ++i) s.fillRect(205 + i % 6 * 4 + i % 6 / 3 * 2, 22 + i / 6 * 12, 3, 9, i < 4 + b.rescued() ? (i % 3 ? i % 2 ? red : sky : gold) : ink);
        // おばあちゃんの しゃしんと ミシン
        s.fillRect(66, 12, 20, 24, hex(0x6c4028)), s.fillRect(68, 14, 16, 20, hex(0xe8dcc0)), s.blit(art::gran(), 68, 17);
        s.fillRect(74, 46, 22, 3, hex(0xb07848)), s.fillRect(76, 49, 2, 8, hex(0x7c4c30)), s.fillRect(92, 49, 2, 8, hex(0x7c4c30)), s.fillRect(78, 38, 14, 4, ink), s.fillRect(78, 42, 4, 4, ink), s.fillRect(90, 40, 3, 6, ink), s.fillRect(84, 35, 3, 3, red);
        // なかまが ふえると かざりも ふえる
        if (b.rescued() >= 2) s.fillRect(70, 128, 100, 52, hex(0xa84858)), s.rect(73, 131, 94, 46, gold);
        if (b.rescued() >= 4)
            for (int i = 0; i < 8; ++i) s.fillRect(8 + i * 31, 6 + i % 2 * 2, 4, 5, (i + t / 20) % 3 ? gold : red);
        if (b.rescued() >= 6)
            for (int x : {4, 222}) s.fillRect(x, 212, 14, 14, hex(0xb06840)), s.fillRect(x - 2, 198, 18, 15, hex(0x409050)), s.fillRect(x + 3, 192, 8, 8, hex(0x60b868));
        // せつび
        if (b.fac[AtBed]) s.fillRect(6, 66, 36, 20, hex(0x7c4c30)), s.fillRect(8, 64, 32, 18, b.fac[AtBed] > 2 ? hex(0xf0b0c8) : sky), s.fillRect(8, 64, 9, 14, paper);
        if (b.fac[AtCart]) s.rect(196, 70, 24 + b.fac[AtCart] * 3, 12, hex(0xb0b8c8)), s.fillRect(200, 83, 3, 3, ink), s.fillRect(216, 83, 3, 3, ink), s.vline(195, 64, 10, hex(0xb0b8c8));
        if (b.fac[AtTools]) s.fillRect(48, 222, 24, 12, red), s.fillRect(54, 218, 12, 4, ink), s.fillRect(48, 226, 24, 1, ink);
        if (b.fac[AtKitchen]) s.fillRect(150, 218, 44, 18, hex(0xc8d0d8)), s.fillRect(154, 214, 12, 5, hex(0x506080)), s.fillRect(174, 212 - t / 16 % 2, 10, 7, red);
        if (b.fac[AtLantern])
            for (int i = 0; i < b.fac[AtLantern]; ++i) s.vline(90 + i * 60 - 60, 0, 60, ink), s.fillRect(26 + i * 60, 60, 9, 11, t / 12 % 6 ? gold : paper), s.rect(26 + i * 60, 60, 9, 11, red);
        if (b.fac[AtBell]) s.fillRect(44, 32, 9, 5, gold), s.fillRect(47, 30, 3, 2, gold);
        // なかまたちと きみ
        std::vector<const Pal*> v;
        for (auto& p : pals_) v.push_back(&p);
        std::sort(v.begin(), v.end(), [](auto* a, auto* c) { return a->y < c->y; });
        bool drawn = false;
        auto me = [&] {
            drawn = true;
            s.blendRect(x_ + 3, y_ + 14, 10, 3, ink, 6);
            s.blit(art::hero(face_ == 0 ? 0 : face_ == 1 ? 1 : 2, moving_ ? t_ / 6 : 0), x_, y_, {face_ == 3, 1, kClear});
        };
        for (auto* p : v) {
            if (!drawn && p->y > y_) me();
            s.blendRect(p->x + 2, p->y + 14, 12, 3, ink, 6);
            if (p->kind == Tsugi) {
                s.blit(art::tsugi(), p->x - 1, p->y - 2 - (p->wait > 0 ? t / 16 % 2 : t / 4 % 3));
                continue;
            }
            if (b.heard[p->kind] < b.star[p->kind] && p->kind != Boss) s.text(p->x + 4, p->y - 11 - t / 12 % 2, "！", gold, ink);  // あたらしい おもいで
            const int hop = p->wait > 0 ? (t / 16 + p->kind) % 2 : t / 5 % 2;
            if (p->kind == Boss) s.blit(art::bossArt(), p->x - 8, p->y - 16 - hop);
            else s.blit(art::pal(p->kind, b.shiny >> p->kind & 1), p->x, p->y - hop);
        }
        if (!drawn) me();
        if (guest_ >= 0) s.blendRect(143, 90, 12, 3, ink, 6), s.blit(art::person(guest_), 141, 76);  // とびらから きた おきゃくさん
        for (int i = 0; i < kLost; ++i)  // もちぬしを まつ わすれもの → かえった しるし
            if (b.lost >> i & 1) s.fillRect(14 + i * 5, 50, 4, 5, b.back >> i & 1 ? gold : paper), s.pset(15 + i * 5, 51, red);
        for (int i = 0; i < kNushi && b.tsugi < 2; ++i)  // ぬしの かけら
            if (b.pieces >> i & 1) s.blit(art::piece(i), 66 + i * 12, 58);
        if (joy < 12 && !b.ending) s.blendRect(0, 0, 240, 236, night, (12 - joy) / 2);
        const Spot n = near();
        if (guide && n != None) {
            const int ax = n == Door ? 116 : n == Counter ? 32 : n == Shelves ? 214 : pals_[static_cast<size_t>(near_)].x + 4;
            const int ay = n == Door ? 6 : n == Counter ? 12 : n == Shelves ? 8 : pals_[static_cast<size_t>(near_)].y - 14;
            s.roundRect(ax - 2, ay - 2 - t / 14 % 2, 12, 12, ink, gold), s.text(ax, ay - t / 14 % 2, "A", gold);
        }
    }
    int friendKind() const { return pals_[static_cast<size_t>(near_)].kind; }
    Spot near() const {
        near_ = -1;
        if (y_ < 72 && x_ > 92 && x_ < 134) return Door;
        if (y_ < 80 && x_ < 72) return Counter;
        if (y_ < 76 && x_ > 186) return Shelves;
        int best = 30;
        for (size_t i = 0; i < pals_.size(); ++i) {
            const int d = std::abs(pals_[i].x - x_) + std::abs(pals_[i].y - y_);
            if (d < best) best = d, near_ = static_cast<int>(i);
        }
        return near_ >= 0 ? Friend : None;
    }

private:
    struct Pal { int kind = 0, x = 0, y = 0, dir = 0, steps = 0, wait = 0; };
    std::vector<Pal> pals_;
    mutable int near_ = -1;
    Rng rng_;
    int guest_ = -1;
    int x_ = 112, y_ = 90, face_ = 0, t_ = 0;
    bool moving_ = false;
};

}  // namespace uri::depart
