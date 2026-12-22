#include "console.h"

#include <algorithm>
#include <cstdlib>

#include "theme.h"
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
    const std::string theme = platform_.load("theme");
    if (!theme.empty()) {
        const int t = std::atoi(theme.c_str());
        if (t >= 0 && t < static_cast<int>(kThemes.size())) settings_.theme = t;
    }
    const std::string light = platform_.load("light");
    if (!light.empty()) settings_.light = (light != "0");
    const std::string snd = platform_.load("sound");
    if (!snd.empty()) settings_.sound = (snd != "0");
    audio_.setEnabled(settings_.sound);
}

void Console::saveSettings() {
    audio_.setEnabled(settings_.sound);
    if (!platform_.save) return;
    platform_.save("theme", std::to_string(settings_.theme));
    platform_.save("light", settings_.light ? "1" : "0");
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
    audio_.setLevels(1.f, 1.f);
    // 電源を入れるたびに本体は最初から起動する
    scene_ = on ? scenes::makeBoot() : nullptr;
    if (scene_) scene_->enter(*this);
    present();
}

void Console::toggleLight() {
    settings_.light = !settings_.light;
    saveSettings();
    present();
}

void Console::goTo(std::unique_ptr<Scene> next, int fadeStepFrames) {
    next_ = std::move(next);
    fadeStep_ = std::max(1, fadeStepFrames);
    fadeDir_ = +1;
    fadeTimer_ = 0;
}

void Console::goToMenu(int selected) {
    audio_.setLevels(1.f, 1.f);
    audio_.stopMusic();
    goTo(scenes::makeMenu(selected));
}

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
            fadeLevel_ += fadeDir_ * 2;
            if (fadeLevel_ >= 16 && fadeDir_ > 0) {
                fadeLevel_ = 16;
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

    screen_.clear(kWhite);
    if (scene_) scene_->draw(*this, screen_);
    present();
}

void Console::present() {
    if (!powered_) {
        // 電源 OFF: 液晶は真っ暗
        for (size_t i = 0; i < rgba_.size(); i += 4) {
            rgba_[i + 0] = 6;
            rgba_[i + 1] = 7;
            rgba_[i + 2] = 9;
            rgba_[i + 3] = 0xFF;
        }
        return;
    }
    const Color* src = screen_.data();
    const bool light = settings_.light;
    for (int i = 0; i < kScreenW * kScreenH; ++i) {
        Color c = src[i];
        // フェード: 白に寄せる (GBA の輝度変更 BLDY と同じ発想)
        if (fadeLevel_ > 0) c = mix(c, kWhite, fadeLevel_);
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        if (!light) {
            // ライト OFF: 初代 GBA のように暗く、少しくすんだ液晶
            const int gray = (r + g + b) / 3;
            r = (r * 5 + gray * 3) * 9 / 128;
            g = (g * 5 + gray * 3) * 9 / 128;
            b = (b * 5 + gray * 3) * 9 / 128;
        }
        const size_t o = static_cast<size_t>(i) * 4;
        rgba_[o + 0] = static_cast<uint8_t>((r << 3) | (r >> 2));
        rgba_[o + 1] = static_cast<uint8_t>((g << 3) | (g >> 2));
        rgba_[o + 2] = static_cast<uint8_t>((b << 3) | (b >> 2));
        rgba_[o + 3] = 0xFF;
    }
}

}  // namespace uri
