#include "console.h"

#include <algorithm>
#include <cstdlib>

#include "palette.h"
#include "scenes/scenes.h"

namespace uri {

Console::Console(Platform platform) : platform_(std::move(platform)) {
    audio_.setSink([this](const Tone& t) {
        if (platform_.playTone) platform_.playTone(t);
    });
    loadSettings();
    present();
}

Console::~Console() = default;

void Console::loadSettings() {
    if (!platform_.load) return;
    const std::string pal = platform_.load("palette");
    if (!pal.empty()) {
        const int p = std::atoi(pal.c_str());
        if (p >= 0 && p < static_cast<int>(kPalettes.size())) settings_.palette = p;
    }
    const std::string snd = platform_.load("sound");
    if (!snd.empty()) settings_.sound = (snd != "0");
    audio_.setEnabled(settings_.sound);
}

void Console::saveSettings() {
    audio_.setEnabled(settings_.sound);
    if (!platform_.save) return;
    platform_.save("palette", std::to_string(settings_.palette));
    platform_.save("sound", settings_.sound ? "1" : "0");
}

std::tm Console::localTime() const {
    if (platform_.localTime) return platform_.localTime();
    const std::time_t t = std::time(nullptr);
    std::tm out{};
#if defined(_WIN32)
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
    return out;
}

void Console::setPower(bool on) {
    if (on == powered_) return;
    powered_ = on;
    frame_ = 0;
    fadeLevel_ = 0;
    fadeDir_ = 0;
    next_.reset();
    input_.reset();
    audio_.stopAll();
    // 電源を入れるたびに本体は最初から起動する
    scene_ = on ? scenes::makeBoot() : nullptr;
    if (scene_) scene_->enter(*this);
    present();
}

void Console::goTo(std::unique_ptr<Scene> next, int fadeStepFrames) {
    next_ = std::move(next);
    fadeStep_ = std::max(1, fadeStepFrames);
    fadeDir_ = +1;
    fadeTimer_ = 0;
}

void Console::goToMenu(int selected) { goTo(scenes::makeMenu(selected)); }

void Console::step() {
    if (!powered_) {
        present();
        return;
    }
    ++frame_;
    input_.latch(transitioning() ? 0 : buttons_);

    if (fadeDir_ != 0) {
        if (++fadeTimer_ >= fadeStep_) {
            fadeTimer_ = 0;
            fadeLevel_ += fadeDir_;
            if (fadeLevel_ >= 3 && fadeDir_ > 0) {
                fadeLevel_ = 3;
                scene_ = std::move(next_);
                if (scene_) scene_->enter(*this);
                fadeDir_ = -1;
            } else if (fadeLevel_ <= 0 && fadeDir_ < 0) {
                fadeLevel_ = 0;
                fadeDir_ = 0;
            }
        }
    }

    if (scene_ && fadeDir_ <= 0) scene_->update(*this);
    audio_.tick();

    screen_.clear(0);
    if (scene_) scene_->draw(*this, screen_);
    present();
}

void Console::present() {
    if (!powered_) {
        for (size_t i = 0; i < rgba_.size(); i += 4) {
            rgba_[i + 0] = (kLcdOff >> 16) & 0xFF;
            rgba_[i + 1] = (kLcdOff >> 8) & 0xFF;
            rgba_[i + 2] = kLcdOff & 0xFF;
            rgba_[i + 3] = 0xFF;
        }
        return;
    }
    const auto& pal = kPalettes[static_cast<size_t>(settings_.palette)].rgb;
    const Shade* src = screen_.data();
    for (int i = 0; i < kScreenW * kScreenH; ++i) {
        // フェード: 階調を明るい側へずらす (ゲームボーイの BGP レジスタ書き換えと同じ発想)
        const int s = std::max(0, static_cast<int>(src[i]) - fadeLevel_);
        const uint32_t c = pal[static_cast<size_t>(s)];
        rgba_[static_cast<size_t>(i) * 4 + 0] = (c >> 16) & 0xFF;
        rgba_[static_cast<size_t>(i) * 4 + 1] = (c >> 8) & 0xFF;
        rgba_[static_cast<size_t>(i) * 4 + 2] = c & 0xFF;
        rgba_[static_cast<size_t>(i) * 4 + 3] = 0xFF;
    }
}

}  // namespace uri
