// ほしから ほしへの たび: HOVER DODGE の つづき。はばたいて いんせきを よける
#pragma once
#include <cmath>
#include <vector>

#include "../../core/input.h"

namespace uri::ray {

struct Flight {
    struct Thing { float x, y; int kind; int r; bool dead = false; };  // 0=いんせき 1=たね
    static constexpr int kLength = 1560;
    float y = 120, vy = 0;
    int t = 0, inv = 0, pulse = 0, cool = 0, seeds = 0, hits = 0, broken = 0, shake = 0;
    std::vector<Thing> things;
    uint32_t rng = 7;
    int sound = -1;  // 0=はばたき 1=パルス 2=たね 3=ぶつかった 4=こわした
    float lastGap = 120;

    int rnd(int n) { rng = rng * 1664525u + 1013904223u; return static_cast<int>((rng >> 12) % static_cast<uint32_t>(n)); }
    bool done() const { return t >= kLength; }
    void step(uint16_t pressed) {
        ++t; sound = -1;
        if (inv > 0) --inv;
        if (pulse > 0) --pulse;
        if (cool > 0) --cool;
        if (shake > 0) --shake;
        if (pressed & kA) { vy = -2.9f; sound = 0; }
        vy = std::min(3.4f, vy + .145f);
        y += vy;
        if (y < 14) { y = 14; vy = 0; }
        if (y > 238) { y = 238; vy = -2.4f; }
        if ((pressed & kB) && cool == 0) { pulse = 14; cool = 44; sound = 1; }
        if (t > 60 && t < kLength - 260 && t % 84 == 0) {
            const float gap = std::clamp(lastGap + static_cast<float>(rnd(130) - 65), 56.f, 200.f);
            lastGap = gap;
            const float half = 47.f - static_cast<float>(t) * .006f;
            for (float q = 4; q < 256; q += 25) if (std::fabs(q - gap) > half) things.push_back({262.f + static_cast<float>(rnd(12)), q, 0, 9 + rnd(4)});
            for (int i = 0; i < 3; ++i) things.push_back({250.f + static_cast<float>(i) * 17, gap, 1, 6});
        } else if (t > 100 && t < kLength - 260 && t % 84 == 42 && rnd(2)) things.push_back({262, static_cast<float>(30 + rnd(196)), 0, 10});
        for (auto& o : things) {
            o.x -= 2.1f;
            const float dx = o.x - 56, dy = o.y - y;
            if (o.kind == 0 && pulse > 0 && dx * dx + dy * dy < 58.f * 58.f) { o.dead = true; ++broken; sound = 4; }
            else if (o.kind == 0 && inv == 0 && std::fabs(dx) < 15 + static_cast<float>(o.r) && std::fabs(dy) < 5 + static_cast<float>(o.r) - 2) { inv = 80; ++hits; shake = 12; sound = 3; }
            else if (o.kind == 1 && std::fabs(dx) < 24 && std::fabs(dy) < 15) { o.dead = true; ++seeds; sound = 2; }
            if (o.x < -20) o.dead = true;
        }
        std::erase_if(things, [](const Thing& o) { return o.dead; });
    }
};

}  // namespace uri::ray
