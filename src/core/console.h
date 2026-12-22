// うりぼーい本体。電源・画面・入力・音・シーン遷移をまとめる。
// プラットフォーム (Web / ネイティブ) に依存しない純粋な C++。
#pragma once

#include <array>
#include <cstdint>
#include <ctime>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "audio.h"
#include "input.h"
#include "scene.h"
#include "screen.h"

namespace uri {

// プラットフォームが提供する機能 (未設定でも動く)
struct Platform {
    std::function<void(const Tone&)> playTone;
    std::function<void(const std::string& key, const std::string& value)> save;
    std::function<std::string(const std::string& key)> load;
    std::function<std::tm()> localTime;
    std::function<void()> openGuide;  // こうりゃくぼんを ひらく (Web だけ。ないときは nullptr)
};

struct Settings {
    int theme = 0;      // メニューのテーマカラー
    bool sound = true;
    bool light = true;  // 画面のライト (SP のライトボタン)
};

class Console {
public:
    static constexpr double kFps = 59.7275;  // GBA 実機と同じフレームレート

    explicit Console(Platform platform = {});
    ~Console();

    // --- プラットフォームから呼ぶ -----------------------------------------
    void setPower(bool on);
    bool powered() const { return powered_; }
    void setButtons(uint16_t held) { buttons_ = held; }
    void toggleLight();
    void step();  // 1 フレーム進める
    const uint8_t* rgba() const { return rgba_.data(); }  // 240x288 RGBA
    void insertCartridge(std::unique_ptr<Cartridge> cart) { carts_.push_back(std::move(cart)); }

    // --- シーンから使う ---------------------------------------------------
    Input& input() { return input_; }
    Audio& audio() { return audio_; }
    Settings& settings() { return settings_; }
    void saveSettings();
    // カセットのセーブデータ (Web なら localStorage)。key はカセットごとに重ならない名前にする
    void saveData(const std::string& key, const std::string& value) {
        if (platform_.save) platform_.save(key, value);
    }
    std::string loadData(const std::string& key) const {
        return platform_.load ? platform_.load(key) : std::string();
    }
    const std::vector<std::unique_ptr<Cartridge>>& cartridges() const { return carts_; }
    std::tm localTime() const;
    bool canOpenGuide() const { return static_cast<bool>(platform_.openGuide); }
    void openGuide() {
        if (platform_.openGuide) platform_.openGuide();
    }
    uint32_t frame() const { return frame_; }

    // 白くフェードアウト → シーン切り替え → フェードイン
    void goTo(std::unique_ptr<Scene> next, int fadeStepFrames = 1);
    void goToMenu(int selected = 0);
    bool transitioning() const { return fadeDir_ != 0; }

private:
    void loadSettings();
    void present();

    Platform platform_;
    Settings settings_;
    Screen screen_;
    Input input_;
    Audio audio_;
    std::array<uint8_t, kScreenW * kScreenH * 4> rgba_{};
    std::vector<std::unique_ptr<Cartridge>> carts_;

    bool powered_ = false;
    uint16_t buttons_ = 0;
    uint32_t frame_ = 0;

    std::unique_ptr<Scene> scene_;
    std::unique_ptr<Scene> next_;
    int fadeLevel_ = 0;   // 0 = 通常, 16 = 真っ白
    int fadeDir_ = 0;     // +1 = フェードアウト中, -1 = フェードイン中
    int fadeStep_ = 4;
    int fadeTimer_ = 0;
};

}  // namespace uri
