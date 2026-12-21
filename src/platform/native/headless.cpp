// ヘッドレス実行: 画面を出さずに本体を動かし、指定フレームのスクリーンショットを PPM で保存する。
// 動作確認・CI 用。
//   ./uriboy_headless out_dir
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "../../carts/rpg/rpg_cart.h"
#include "../../core/console.h"

namespace {

void savePpm(const uri::Console& c, const std::string& path, int scale = 3) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    std::fprintf(f, "P6\n%d %d\n255\n", uri::kScreenW * scale, uri::kScreenH * scale);
    const uint8_t* px = c.rgba();
    for (int y = 0; y < uri::kScreenH * scale; ++y)
        for (int x = 0; x < uri::kScreenW * scale; ++x) {
            const uint8_t* p = px + ((y / scale) * uri::kScreenW + (x / scale)) * 4;
            std::fwrite(p, 1, 3, f);
        }
    std::fclose(f);
}

}  // namespace

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : "shots";
    std::filesystem::create_directories(out);

    int tones = 0;
    uri::Platform platform;
    platform.playTone = [&](const uri::Tone&) { ++tones; };
    platform.localTime = [] {
        std::tm tm{};
        tm.tm_year = 126; tm.tm_mon = 11; tm.tm_mday = 21; tm.tm_wday = 1; tm.tm_hour = 9; tm.tm_min = 41;
        return tm;
    };
    uri::Console console(platform);
    console.insertCartridge(uri::rpg::makeCartridge());

    struct Shot { int frame; const char* name; };
    struct Press { int frame; uint16_t buttons; };
    // 電源 ON から順に: 起動ロゴ → メニュー → 右 → 右(せってい) → A → 右(色変更) → B → 左左 → A(カセット)
    const std::vector<Shot> shots = {
        {0, "00_power_off"},  {60, "01_logo_scroll"}, {110, "02_logo_landed"},
        {150, "03_uribo_run"}, {300, "04_subtitle"},   {380, "05_menu"},
        {420, "06_menu_empty"}, {470, "07_menu_settings"}, {520, "08_settings"},
        {560, "09_settings_palette"}, {640, "10_menu_back"}, {700, "11_loading"},
        {790, "12_loaded"},   {900, "13_cart_title"},
    };
    const std::vector<Press> presses = {
        {400, uri::kRight}, {430, uri::kA}, {450, uri::kRight}, {480, uri::kA},
        {540, uri::kRight}, {580, uri::kB}, {650, uri::kLeft}, {660, uri::kLeft}, {670, uri::kA},
    };

    for (int f = 0; f <= 900; ++f) {
        if (f == 1) console.setPower(true);
        uint16_t held = 0;
        for (const auto& p : presses)
            if (f >= p.frame && f < p.frame + 3) held |= p.buttons;
        console.setButtons(held);
        console.step();
        for (const auto& s : shots)
            if (s.frame == f) savePpm(console, out + "/" + s.name + ".ppm");
    }
    std::printf("ok: %d tones played\n", tones);
    return tones > 0 ? 0 : 1;
}
