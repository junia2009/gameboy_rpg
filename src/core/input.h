// ボタン入力 (GBA と同じ 10 ボタン)
#pragma once

#include <cstdint>

namespace uri {

enum Button : uint16_t {
    kRight = 1 << 0,
    kLeft = 1 << 1,
    kUp = 1 << 2,
    kDown = 1 << 3,
    kA = 1 << 4,
    kB = 1 << 5,
    kSelect = 1 << 6,
    kStart = 1 << 7,
    kR = 1 << 8,
    kL = 1 << 9,
};

class Input {
public:
    // 1 フレームに 1 回、最新のボタン状態を渡す
    void latch(uint16_t held) {
        prev_ = held_;
        held_ = held;
        constexpr uint16_t kDpad = kRight | kLeft | kUp | kDown;
        if ((held_ & kDpad) && (held_ & kDpad) == (prev_ & kDpad)) ++repeatTimer_;
        else repeatTimer_ = 0;
    }
    void reset() { held_ = prev_ = 0; repeatTimer_ = 0; }

    bool held(uint16_t b) const { return (held_ & b) != 0; }
    bool pressed(uint16_t b) const { return (held_ & b) && !(prev_ & b); }
    // 十字キー用: 押した瞬間 + 長押しでリピート
    bool repeat(uint16_t b) const {
        if (pressed(b)) return true;
        return held(b) && repeatTimer_ >= kRepeatDelay && (repeatTimer_ - kRepeatDelay) % kRepeatRate == 0;
    }

private:
    static constexpr int kRepeatDelay = 20;
    static constexpr int kRepeatRate = 6;
    uint16_t held_ = 0;
    uint16_t prev_ = 0;
    int repeatTimer_ = 0;
};

}  // namespace uri
