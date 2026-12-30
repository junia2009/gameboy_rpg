// りりく と とうちゃく: ほしから ほしへ うつる ときの えんしゅつ (うごきは t だけで きまる)
#pragma once
#include <algorithm>
#include <cmath>

#include "art.h"
#include "scenery.h"
#include "stage.h"

namespace uri::ray {

struct Voyage {
    // りりく: のりこむ → てんか → じょうしょう → ほしが とおざかる
    static constexpr int kIgnite = 86, kLift = 122, kSpace = 226, kGone = 296;
    // とうちゃく: ほしが ちかづく → たいきけん → おりていく → ちゃくりく → おりる
    static constexpr int kEntry = 74, kSky2 = 104, kDown = 208, kOut = 222, kEnd = 350;
    int from = -1, to = -1;
    bool echo = false;  // エコーも いっしょ
    int t = 0, sound = -1;

    int leaving() const { return from >= 0 && t < kGone ? t : -1; }
    int landing() const { return to < 0 || leaving() >= 0 ? -1 : t - (from >= 0 ? kGone : 0); }
    bool done() const { return t >= (from >= 0 ? kGone : 0) + (to >= 0 ? kEnd : 0); }
    void step() {
        ++t; sound = -1;
        if (const int l = leaving(); l >= 0) {
            if (l == 56) sound = SJump;
            if (l == 76) sound = SCheck;
            if (l == kIgnite || l == kLift || l == kSpace - 20) sound = SDash;
        }
        if (const int l = landing(); l >= 0) {
            if (l == kEntry - 14) sound = SDash;
            if (l == kDown) sound = SBump;
            if (l == kOut + 8) sound = SJump;
            if (l == kOut + 34) sound = SGoal;
        }
    }
};

inline float ease(float v) { v = std::clamp(v, 0.f, 1.f); return v * v * (3 - 2 * v); }

// レイの きたい。まんなかが (cx, cy)、angle は はなさきが うえで プラス、scale 1 = はば 104ドット。
// 絵は まわさず、いちばん ちかい おおきさ・かくどの 1まいを つかう (りんかくが くずれず、チカチカしない)
inline void craft(Screen& s, float cx, float cy, float angle, float scale, float fire, int t, bool flip = false) {
    static constexpr struct { int size; const char* name; } sizes[] = {{104, "ship104"}, {90, "ship90"}, {78, "ship78"}, {66, "ship66"}, {56, "ship56"}, {48, "ship48"}, {36, "ship36"}, {26, "ship26"}, {18, "ship18"}};
    static constexpr float angles[] = {-20, -10, 0, 10, 20, 35};
    int si = 0, ai = 0;
    const float want = scale * 104, deg = angle * 57.2958f;
    for (int i = 0; i < 9; ++i) if (std::fabs(static_cast<float>(sizes[i].size) - want) < std::fabs(static_cast<float>(sizes[si].size) - want)) si = i;
    for (int i = 0; i < 6; ++i) if (std::fabs(angles[i] - deg) < std::fabs(angles[ai] - deg)) ai = i;
    const int x = static_cast<int>(std::lround(cx)), y = static_cast<int>(std::lround(cy)), dir = flip ? -1 : 1;
    if (fire > 0) {  // ふんしゃの ひ: ゆっくり ゆれる 3しょくの しずく
        const float k = static_cast<float>(sizes[si].size) / 104, rad = angles[ai] / 57.2958f, ca = std::cos(rad), sa = std::sin(rad);
        const float len = (20 + 22 * fire + static_cast<float>(t / 5 % 2) * 4) * k;
        static constexpr Color col[] = {hex(0x4090FF), hex(0x80F0FF), kWhite};
        for (int layer = 0; layer < 3; ++layer) {
            const float l = len * (1 - static_cast<float>(layer) * .3f), r0 = (7.5f - static_cast<float>(layer) * 2.2f) * k;
            for (float d = l; d >= 0; d -= 1) {
                const float r = r0 * (1 - d / l), bx = (-(43 * k + d)) * ca + 9 * k * sa, by = (43 * k + d) * sa + 9 * k * ca;
                if (r < .3f) continue;
                disc(s, x + dir * static_cast<int>(std::lround(bx)), y + static_cast<int>(std::lround(by)), static_cast<int>(r), col[layer]);
            }
        }
    }
    const Sprite& sp = spr(sizes[si].name, ai);
    s.blit(sp, x - sp.w / 2, y - sp.h / 2, {.flipX = flip});
}

// ちじょう〜そら。alt = たかさ (ドット)、dark = うちゅうの くらさ 0〜16
inline void voyageSky(Screen& s, int world, float alt, int dark, int t) {
    if (dark >= 16) { starfield(s, alt * .2f, t); return; }
    background(s, world, 0, 40, -alt * 1.6f, t, 0, 288);
    for (int i = 0; i < 7; ++i) {  // すれちがう くも
        const float y = static_cast<float>(i) * 150 - 1130 + alt * 1.25f;
        if (y > -20 && y < 300) cloud(s, wrap(i * 97, 230), static_cast<int>(y), mix(kLooks[world].skyLow, kWhite, 9), mix(kLooks[world].skyLow, kWhite, 4));
    }
    if (dark > 0) {
        s.blendRect(0, 0, kScreenW, kScreenH, hex(0x140F38), dark);
        for (int i = 0; i < dark * 6; ++i) { const uint32_t h = hash2(i, 5); s.pset(static_cast<int>(h % 240), static_cast<int>((h >> 9) % 288), i % 3 ? hex(0x8088C8) : kWhite); }
    }
    const int gy = 232 + static_cast<int>(alt);
    if (gy < kScreenH) for (int x = 0; x < 15; ++x) for (int y = 0; gy + y * 16 < kScreenH; ++y) s.blit(tile(world, '#', y ? 0 : 1, static_cast<int>(hash2(x, y) & 3)), x * 16, gy + y * 16);
}
inline void dust(Screen& s, int world, int age, int gy) {
    if (age < 0 || age > 40) return;
    const Color c = mix(kLooks[world].dirtHi, kWhite, 9);
    for (int i = 0; i < 12; ++i) {
        const int dir = i % 2 ? 1 : -1, r = 7 - age / 6 + i % 3;
        if (r > 0) disc(s, 128 + dir * (20 + i * 4 + age * (2 + i % 3) / 2), gy - 3 - age * (i % 4) / 6, r, c);
    }
}

// のりおり: k = 0 (じめんの したく) 〜 1 (コックピットの なか)
inline void crew(Screen& s, float walk, float hop, bool echo, bool out, int t) {
    static constexpr int run[] = {2, 3, 4, 5};
    constexpr int gy = 233;
    const auto who = [&](float delay, int tint) {
        const float w = std::clamp(walk - delay, 0.f, 1.f), h = std::clamp(hop - delay, 0.f, 1.f);
        if (h >= 1) return;
        const float x0 = out ? (tint ? 16 : 44) : -30, x = x0 + (64 - x0) * w + h * 68;
        const float y = static_cast<float>(gy) - std::sin(h * 3.14159f * .8f) * 62;
        const bool moving = w > 0 && w < 1;
        stand(s, spr("ray", h > 0 ? 6 : moving ? run[t / 5 % 4] : t / 24 % 2, tint), static_cast<int>(x), static_cast<int>(y), out && (moving || h > 0));
    };
    if (echo) who(.22f, 1);
    who(0, 0);
    if (const float h = std::clamp(hop - .1f, 0.f, 1.f); h < 1) {
        const float x0 = out ? 20 : -56, w = std::clamp(walk, 0.f, 1.f), x = x0 + (36 - x0) * w + h * 94;
        stand(s, spr("paulo", t / 8 % 2), static_cast<int>(x), gy - (echo ? 40 : 26) - static_cast<int>(std::sin(h * 3.14159f) * 22) + static_cast<int>(std::sin(static_cast<float>(t) * .09f) * 3));
    }
}

inline void drawVoyage(Screen& s, const Voyage& v, int t) {
    constexpr float kRest = 206;  // じめんに とまっている ときの まんなか
    if (const int l = std::min(v.leaving(), Voyage::kGone - 1); l >= 0 || v.to < 0) {
        const int k = l >= 0 ? l : Voyage::kGone - 1;
        if (k < Voyage::kSpace) {
            const float up = static_cast<float>(std::max(0, k - Voyage::kLift)), hover = ease(static_cast<float>(k - Voyage::kIgnite) / 36.f) * 16;
            const float alt = up * up * .11f;
            const int dark = std::clamp((k - Voyage::kSpace + 46) * 16 / 40, 0, 16);
            voyageSky(s, v.from, alt, dark, t);
            const int shake = k > Voyage::kIgnite && k < Voyage::kLift ? t / 3 % 2 : 0;
            crew(s, static_cast<float>(k) / 50.f, static_cast<float>(k - 54) / 24.f, v.echo, false, t);
            if (k > Voyage::kIgnite) dust(s, v.from, (k - Voyage::kIgnite) % 41 * (k < Voyage::kLift + 14), 232 + static_cast<int>(alt));
            const float climb = ease(up / 60);
            craft(s, 132 - climb * 12 + static_cast<float>(shake), kRest - hover - climb * 50, climb * .62f, 1 - ease((up - 40) / 60) * .35f, k < Voyage::kIgnite ? 0 : k < Voyage::kLift ? .5f : 1.4f, t);
        } else {
            const float q = static_cast<float>(k - Voyage::kSpace) / static_cast<float>(Voyage::kGone - Voyage::kSpace);
            starfield(s, static_cast<float>(k) * 2 + q * q * 160, t);
            planet(s, v.from, 70 - static_cast<int>(q * 50), 226 + static_cast<int>(q * 30), 78 - static_cast<int>(ease(q) * 46), t);
            craft(s, 120 + q * q * 190, 140 - q * q * 130, .62f, .65f - q * .4f, 1.6f, t);
        }
        return;
    }
    const int l = v.landing();
    if (l < Voyage::kEntry) {  // ほしが ちかづく
        const float q = static_cast<float>(l) / Voyage::kEntry;
        starfield(s, static_cast<float>(l) * 2, t);
        planet(s, v.to, 134, 118, 34 + static_cast<int>(q * q * 52), t);
        craft(s, -30 + ease(q * 1.15f) * 160, 236 - ease(q * 1.15f) * 106, .35f - q * .35f, .8f - ease(q) * .62f, 1.2f, t);
    } else if (l < Voyage::kSky2) {  // たいきけん
        const int k = l - Voyage::kEntry;
        voyageSky(s, v.to, 900, 12 - k * 12 / 30, t);
        for (int i = 0; i < 26; ++i) { const int x = wrap(i * 47 + k * 13, 280) - 20, y = wrap(i * 71 - k * 17, 320) - 16; for (int j = 0; j < 16; ++j) s.pset(x + j, y - j, j < 8 ? hex(0xFFD080) : kWhite); }
        const float cx = 116, cy = 136;
        for (int i = 8; i >= 0; --i)  // はなさきから うしろへ ながれる ほのお
            disc(s, static_cast<int>(cx) + 36 - i * 13, static_cast<int>(cy) + 13 - i * 5 + (t / 2 + i) % 3 - 1, 13 - i + (t + i) % 3, i < 2 ? hex(0xFFF4C0) : i < 5 ? hex(0xFFB048) : hex(0xF06030));
        craft(s, cx, cy, -.35f, .6f, 0, t);
        if (k < 8) s.blendRect(0, 0, kScreenW, kScreenH, kWhite, 15 - k * 2);
    } else {
        const float q = std::clamp(static_cast<float>(l - Voyage::kSky2) / static_cast<float>(Voyage::kDown - Voyage::kSky2), 0.f, 1.f);
        const float rest = 1 - q, alt = rest * rest * 900;
        voyageSky(s, v.to, alt, 0, t);
        const int out = l - Voyage::kOut;
        if (out > 0) crew(s, 1 - static_cast<float>(out - 26) / 34.f, 1 - static_cast<float>(out) / 26.f, v.echo, true, t);
        const float bounce = l >= Voyage::kDown && l < Voyage::kDown + 10 ? std::sin(static_cast<float>(l - Voyage::kDown) * .314f) * 3 : 0;
        craft(s, 116 + ease(q) * 16, 136 + ease(q) * (kRest - 136) + bounce, -.35f + ease(q * 1.6f) * .35f + std::sin(q * 3.14159f) * .12f, .6f + ease(q) * .4f, l < Voyage::kDown ? .4f + rest * .5f : 0, t);
        dust(s, v.to, l - Voyage::kDown, 232);
        if (q > .75f && q < 1) dust(s, v.to, (l * 2) % 30, 232 + static_cast<int>(alt));
    }
}

}  // namespace uri::ray
