// ヘッドレス実行: 画面を出さずに本体を動かし、指定フレームのスクリーンショットを PPM で保存する。
// 動作確認・CI 用。
//   ./uriboy_headless out_dir
#include <cstdio>
#include <filesystem>
#include <map>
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
    std::map<std::string, std::string> storage;  // localStorage の代わり
    platform.save = [&](const std::string& k, const std::string& v) { storage[k] = v; };
    platform.load = [&](const std::string& k) { auto it = storage.find(k); return it == storage.end() ? std::string() : it->second; };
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
        {150, "03_uribo_run"}, {320, "04_subtitle"},   {380, "05_menu"},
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
    // --- やおよろず を あそぶ -------------------------------------------------
    // {ボタン, おしている フレーム数, はなしてから まつ フレーム数, スクリーンショット名}
    struct Step { uint16_t buttons; int hold; int wait; const char* shot; };
    using namespace uri;
    const uint16_t A = kA, U = kUp, D = kDown, L = kLeft, R = kRight, S = kStart;
    std::vector<Step> script = {
        {S, 2, 30, "20_title_menu"},
        {A, 2, 80, "21_intro"},
        {A, 2, 90, nullptr}, {A, 2, 90, "22_intro_spirit"}, {A, 2, 90, nullptr}, {A, 2, 90, nullptr},
        {A, 2, 30, "23_name_entry"},
        {R, 2, 8, nullptr}, {R, 2, 8, nullptr}, {A, 2, 8, nullptr},              // ウ
        {D, 2, 8, nullptr}, {D, 2, 8, nullptr}, {D, 2, 8, nullptr}, {D, 2, 8, nullptr},
        {L, 2, 8, nullptr}, {A, 2, 20, "24_name_typed"},                          // リ
        {S, 2, 8, nullptr}, {A, 2, 90, "25_name_done"},
        {A, 2, 90, nullptr}, {A, 2, 120, "26_home"},
        {D, 33, 10, nullptr},                                                     // (8,4) へ
        {L, 23, 10, "27_near_mom"},                                               // (7,4) へ
        {A, 2, 80, "28_talk_mom"}, {A, 2, 80, nullptr}, {A, 2, 80, nullptr}, {A, 2, 20, nullptr},
        {D, 23, 10, nullptr},                                                     // (7,5)
        {L, 55, 10, "29_on_mat"},                                                 // (4,5)
        {D, 10, 60, "30_town"},
        {D, 33, 0, nullptr}, {D, 12, 0, "31_jump"}, {0, 0, 30, nullptr},          // だんさを とびおりる
        {L, 87, 10, nullptr},                                                     // (13,11)
        {U, 152, 10, "32_gate_exclaim"},
        {0, 0, 40, nullptr}, {A, 2, 60, "33_gate_talk"}, {A, 2, 80, nullptr}, {A, 2, 80, nullptr},
        {A, 2, 40, "34_pushed_back"},
        {S, 2, 20, "35_menu"},
        {U, 2, 8, nullptr}, {U, 2, 8, nullptr}, {U, 2, 8, nullptr}, {U, 2, 8, nullptr},  // じぶんの なまえ
        {A, 2, 20, "36_card"}, {kB, 2, 10, nullptr},
        {D, 2, 8, nullptr}, {A, 2, 60, "37_report_ask"},
        {A, 2, 80, "38_report_done"}, {A, 2, 30, nullptr},
    };
    int frame = 901;
    for (const auto& st : script) {
        for (int i = 0; i < st.hold + st.wait; ++i, ++frame) {
            console.setButtons(i < st.hold ? st.buttons : 0);
            console.step();
        }
        if (st.shot) savePpm(console, out + "/" + st.shot + ".ppm");
    }
    const std::string save = storage.count("yaoyorozu.save") ? storage["yaoyorozu.save"] : "";
    std::printf("save: %s\n", save.c_str());
    std::printf("ok: %d tones played\n", tones);
    return (tones > 0 && !save.empty()) ? 0 : 1;
}
