#include "audio.h"

#include <algorithm>

namespace uri {

void Audio::play(const Sfx& s) {
    if (s.empty()) return;
    playing_.push_back(Playing{s, 0, s[0].delayFrames});
}

void Audio::tick() {
    for (auto& p : playing_) {
        while (p.index < p.sfx.size() && p.wait <= 0) {
            if (enabled_ && sink_) sink_(p.sfx[p.index].tone);
            ++p.index;
            if (p.index < p.sfx.size()) p.wait = p.sfx[p.index].delayFrames;
        }
        --p.wait;
    }
    playing_.erase(std::remove_if(playing_.begin(), playing_.end(),
                                  [](const Playing& p) { return p.index >= p.sfx.size(); }),
                   playing_.end());
}

namespace sfx {

namespace {
// 音名 -> 周波数
constexpr float C5 = 523.25f, E5 = 659.25f, G5 = 783.99f, C6 = 1046.50f, E6 = 1318.51f,
                G6 = 1567.98f, C7 = 2093.00f;
}  // namespace

const Sfx& bootChime() {
    static const Sfx s = {
        {0, {0, C6, 0, 0.07f, 0.45f, Wave::Pulse50}},
        {5, {0, C7, 0, 1.10f, 0.50f, Wave::Pulse50}},
        {0, {1, C6 / 2, 0, 0.9f, 0.18f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& uriboCry() {
    static const Sfx s = {
        {0, {1, 520.f, 980.f, 0.07f, 0.35f, Wave::Pulse25}},
        {6, {1, 760.f, 1400.f, 0.06f, 0.35f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& step() {
    static const Sfx s = {{0, {2, 1800.f, 0, 0.025f, 0.18f, Wave::Noise}}};
    return s;
}

const Sfx& cursor() {
    static const Sfx s = {{0, {0, G6, 0, 0.035f, 0.30f, Wave::Pulse25}}};
    return s;
}

const Sfx& confirm() {
    static const Sfx s = {
        {0, {0, E6, 0, 0.05f, 0.35f, Wave::Pulse50}},
        {3, {0, C7, 0, 0.10f, 0.35f, Wave::Pulse50}},
    };
    return s;
}

const Sfx& cancel() {
    static const Sfx s = {
        {0, {0, G5, 0, 0.04f, 0.30f, Wave::Pulse25}},
        {3, {0, C5, 0, 0.08f, 0.30f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& buzz() {
    static const Sfx s = {
        {0, {0, 180.f, 0, 0.08f, 0.35f, Wave::Pulse12}},
        {6, {0, 180.f, 0, 0.12f, 0.35f, Wave::Pulse12}},
    };
    return s;
}

const Sfx& loadDone() {
    static const Sfx s = {
        {0, {0, C6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, E6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, G6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, C7, 0, 0.25f, 0.35f, Wave::Pulse50}},
        {0, {1, E5, 0, 0.25f, 0.15f, Wave::Pulse25}},
    };
    return s;
}

}  // namespace sfx

}  // namespace uri
