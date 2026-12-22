// ヘッドレス実行: 画面を出さずに本体を動かし、スクリーンショットを PPM で保存する。動作確認・CI 用。
//   ./uriboy_headless out_dir [カセットid ...]
//   1. 本体のテスト (起動ロゴ → メニュー → せってい → カセット起動)  → out_dir/core/
//   2. とうろくされた カセットの テスト (src/carts/<id>/<id>_test.cpp)  → out_dir/<id>/
//      カセットid を ならべると その テストだけ うごかす
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "../../core/cart_registry.h"
#include "../../core/console.h"
#include "cart_test.h"

namespace {

int g_tones = 0, g_musicTones = 0;

uri::Platform makePlatform(std::map<std::string, std::string>& storage) {
    uri::Platform platform;
    platform.playTone = [](const uri::Tone& t) {
        ++g_tones;
        if (t.channel >= 3) ++g_musicTones;
    };
    platform.save = [&storage](const std::string& k, const std::string& v) { storage[k] = v; };
    platform.load = [&storage](const std::string& k) {
        auto it = storage.find(k);
        return it == storage.end() ? std::string() : it->second;
    };
    platform.localTime = [] {
        std::tm tm{};
        tm.tm_year = 126; tm.tm_mon = 11; tm.tm_mday = 21; tm.tm_wday = 1; tm.tm_hour = uri::test::g_hour; tm.tm_min = 41;
        return tm;
    };
    return platform;
}

// 本体: 電源 ON → ロゴ → メニュー → せってい (いろを かえる) → もどって さいしょの カセットを きどう
void runCoreTest(uri::test::Context& ctx) {
    using uri::test::Step;
    const int carts = static_cast<int>(ctx.console.cartridges().size());
    if (carts == 0) ctx.fail("no cartridges registered");
    ctx.shot("00_power_off");
    ctx.console.setPower(true);
    ctx.play({{0, 0, 60, "01_logo_scroll"}, {0, 0, 50, "02_logo_landed"}, {0, 0, 40, "03_uribo_run"},
              {0, 0, 170, "04_subtitle"}, {0, 0, 60, "05_menu"}});
    // カセットの つぎは からの スロット、その つぎが せってい
    for (int i = 0; i < carts; ++i) ctx.play({{uri::kRight, 3, 20, i == carts - 1 ? "06_menu_guide" : nullptr}});
    ctx.play({{uri::kA, 3, 30, "06_menu_guide_native"}, {uri::kRight, 3, 20, "06_menu_empty"}});
    ctx.play({{uri::kRight, 3, 30, "07_menu_settings"}, {uri::kA, 3, 40, "08_settings"},
              {uri::kRight, 3, 40, "09_settings_palette"}, {uri::kB, 3, 60, "10_menu_back"}});
    for (int i = 0; i <= carts; ++i) ctx.play({{uri::kLeft, 3, 10, nullptr}});
    ctx.play({{uri::kA, 3, 30, "11_loading"}, {0, 0, 90, "12_loaded"}, {0, 0, 110, "13_cart_title"}});
}

}  // namespace

int main(int argc, char** argv) {
    const std::string out = argc > 1 ? argv[1] : "shots";
    std::vector<std::string> only(argv + std::min(argc, 2), argv + argc);
    bool ok = true;

    auto runOne = [&](const std::string& id, uri::test::TestFn fn) {
        const std::string dir = out + "/" + id;
        std::filesystem::create_directories(dir);
        std::map<std::string, std::string> storage;
        uri::Console console(makePlatform(storage));
        uri::insertRegisteredCartridges(console);
        uri::test::Context ctx(console, dir, storage);
        std::printf("[%s]\n", id.c_str());
        fn(ctx);
        std::printf("  %s\n", ctx.failed() ? "FAILED" : "ok");
        ok = ok && !ctx.failed();
    };

    if (only.empty() || std::find(only.begin(), only.end(), "core") != only.end()) runOne("core", runCoreTest);
    for (const auto& t : uri::test::registry()) {
        if (!only.empty() && std::find(only.begin(), only.end(), t.id) == only.end()) continue;
        runOne(t.id, t.fn);
    }

    std::printf("tones: %d (music %d)\n", g_tones, g_musicTones);
    if (g_tones == 0) ok = false;
    std::printf("%s\n", ok ? "ALL OK" : "SOME TESTS FAILED");
    return ok ? 0 : 1;
}
