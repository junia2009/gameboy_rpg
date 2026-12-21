// ヘッドレス実行: 画面を出さずに本体を動かし、指定フレームのスクリーンショットを PPM で保存する。
// 動作確認・CI 用。
//   ./uriboy_headless out_dir
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "../../carts/rpg/rpg_cart.h"
#include "../../carts/rpg/music.h"
#include "../../carts/rpg/scenes.h"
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

    int tones = 0, musicTones = 0;
    uri::Platform platform;
    platform.playTone = [&](const uri::Tone& t) {
        ++tones;
        if (t.channel >= 3) ++musicTones;
    };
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
        {D, 16, 10, nullptr},                                                     // (8,4) へ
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
    auto play = [&](const std::vector<Step>& steps) {
        for (const auto& st : steps) {
            for (int i = 0; i < st.hold + st.wait; ++i, ++frame) {
                console.setButtons(i < st.hold ? st.buttons : 0);
                console.step();
            }
            if (st.shot) savePpm(console, out + "/" + st.shot + ".ppm");
        }
    };
    auto spamA = [](int n, int wait, const char* lastShot = nullptr) {
        std::vector<Step> v;
        for (int i = 0; i < n; ++i) v.push_back({kA, 2, wait, i == n - 1 ? lastShot : nullptr});
        return v;
    };

    // --- いえの ふとんで ねる -------------------------------------------------
    {
        rpg::GameState g;
        g.name = "ウリ";
        g.flags = 0;  // おばばに あう まえでも ねられること
        g.map = rpg::MapId::Home;
        g.x = 8;
        g.y = 3;
        g.dir = rpg::Dir::Up;
        console.goTo(rpg::makeField(g, false), 1);
        play({{0, 0, 60, "30_home_futon"}});
        play({{kA, 2, 60, "31_futon_a"}, {kA, 2, 60, "32_futon_ask"}, {kA, 2, 140, "33_slept"}});
        play(spamA(2, 60, "34_morning"));
    }

    // --- ぎしきの ひ: やしろで おばばに はなしかける -----------------------------
    {
        rpg::GameState g;
        g.name = "ウリ";
        g.flags = rpg::kFlagTalkedMom | rpg::kFlagMetObaba | rpg::kFlagDay2;
        g.map = rpg::MapId::Shrine;
        g.x = 4;
        g.y = 3;
        g.dir = rpg::Dir::Up;
        console.goTo(rpg::makeField(g, false), 1);
        play({{0, 0, 60, "40_shrine_day2"}});
        play(spamA(5, 70, "41_choose"));
        play({{R, 2, 20, "42_choose_right"}, {A, 2, 70, "43_confirm"}, {A, 2, 80, "44_got_starter"}});
        play(spamA(4, 80, "45_rival_lines"));
        play({{0, 0, 100, "46_battle_intro"}});
        play(spamA(4, 80, "47_battle_command"));
        play({{A, 2, 20, "48_moves"}});
        // あとは A を おしつづけて しょうぶを すすめる
        for (int i = 0; i < 40; ++i) play({{A, 2, 60, i == 3 ? "49_battle_mid" : nullptr}});
        play({{0, 0, 60, "50_after_rival"}});
        play(spamA(16, 80, "51_after_rival_end"));
        play({{S, 2, 20, nullptr}, {A, 2, 30, "52_party"}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
    }
    // --- こみちの くさむらで やせいの ちびがみ ----------------------------------
    {
        rpg::GameState g;
        g.name = "ウリ";
        g.flags = rpg::kFlagTalkedMom | rpg::kFlagMetObaba | rpg::kFlagDay2 | rpg::kFlagGotStarter;
        g.party = {rpg::makeChibi(rpg::SpeciesId::Mebuki, 6)};
        g.map = rpg::MapId::Route1;
        g.x = 4;
        g.y = 16;
        g.dir = rpg::Dir::Down;
        console.goTo(rpg::makeField(g, true), 1);
        play({{0, 0, 60, "60_route"}});
        // くさむらを いったり きたり して であうまで
        bool met = false;
        for (int i = 0; i < 40 && !met; ++i) {
            play({{(i % 2) ? U : D, 18, 4, nullptr}});
            // バトル画面 (上が空色) に なったか 画素で しらべる
            const uint8_t* px = console.rgba();
            met = px[2] > 200 && px[1] > 180 && px[0] < 200;
        }
        std::printf("wild encounter: %s\n", met ? "yes" : "no");
        play({{0, 0, 90, "61_wild_intro"}});
        play(spamA(2, 80, "62_wild_command"));
        for (int i = 0; i < 30; ++i) play({{A, 2, 60, i == 2 ? "63_wild_mid" : nullptr}});
        play({{0, 0, 60, "64_after_wild"}});
    }

    // --- どうぐ: いれかえ → おだんごを さしだして なかまに する ---------------------
    {
        rpg::GameState g;
        g.name = "ウリ";
        g.flags = rpg::kFlagTalkedMom | rpg::kFlagMetObaba | rpg::kFlagDay2 | rpg::kFlagGotStarter;
        g.party = {rpg::makeChibi(rpg::SpeciesId::Mebuki, 12), rpg::makeChibi(rpg::SpeciesId::Honoko, 9)};
        g.item(rpg::ItemId::Dango) = 8;
        g.item(rpg::ItemId::Yakusou) = 2;
        g.party[0].hp -= 9;
        g.map = rpg::MapId::Route1;
        g.x = 4;
        g.y = 16;
        g.playFrames = 777;
        console.goTo(rpg::makeField(g, false), 1);
        play({{0, 0, 40, nullptr}, {S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "70_field_bag"}});
        play({{D, 2, 10, nullptr}, {A, 2, 30, "71_field_yakusou"}, {A, 2, 30, "72_field_healed"}});
        play({{kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}, {kB, 2, 20, nullptr}});
        bool met = false;
        for (int i = 0; i < 60 && !met; ++i) {
            play({{(i % 2) ? U : D, 18, 4, nullptr}});
            const uint8_t* px = console.rgba();
            met = px[2] > 200 && px[1] > 180 && px[0] < 200;
        }
        std::printf("wild encounter 2: %s\n", met ? "yes" : "no");
        play({{0, 0, 90, nullptr}});
        play(spamA(2, 80, "73_command"));
        // なかま → ほのこに いれかえ
        play({{R, 2, 20, nullptr}, {A, 2, 30, "74_switch"}, {D, 2, 10, nullptr}, {A, 2, 120, "75_switching"}});
        play({{0, 0, 400, "76_switched"}});
        // どうぐ → おだんご を なんども さしだす
        play({{D, 2, 10, nullptr}, {L, 2, 10, nullptr}, {A, 2, 30, "77_battle_bag"}});
        for (int i = 0; i < 8; ++i) {
            if (i > 0) play({{A, 2, 30, nullptr}});
            play({{A, 2, 0, nullptr}});
            static const char* const film[] = {"78a", "78b", "78c", "78d", "78e", "78f", "78g", "78h", "78i", "78j",
                                               "78k", "78l", "78m", "78n", "78o", "78p", "78q", "78r", "78s", "78t"};
            for (int k = 0; k < 20; ++k) play({{0, 0, 26, i == 0 ? film[k] : nullptr}});
            const uint8_t* px = console.rgba();
            const bool inBattle = px[2] > 200 && px[1] > 180 && px[0] < 200;
            if (!inBattle) {
                std::printf("caught after %d offers\n", i + 1);
                break;
            }
        }
        play({{0, 0, 120, "80_after_catch"}, {S, 2, 20, nullptr}, {A, 2, 30, "81_party"}});
    }

    // --- だんごやで かいもの → こみちで ケンタに みつかる ----------------------------
    {
        rpg::GameState g;
        g.name = "ウリ";
        g.flags = rpg::kFlagTalkedMom | rpg::kFlagMetObaba | rpg::kFlagDay2 | rpg::kFlagGotStarter;
        g.party = {rpg::makeChibi(rpg::SpeciesId::Mebuki, 12)};
        g.map = rpg::MapId::Town;
        g.x = 10;
        g.y = 6;
        g.dir = rpg::Dir::Up;
        console.goTo(rpg::makeField(g, false), 1);
        play({{0, 0, 40, "82_stall"}, {U, 4, 30, nullptr}, {A, 2, 60, "83_merchant"}, {A, 2, 30, "84_shop"}});
        play({{A, 2, 20, nullptr}, {U, 2, 10, nullptr}, {U, 2, 10, "85_qty"}, {A, 2, 20, "86_bought"}});
        play({{kB, 2, 30, nullptr}, {A, 2, 30, nullptr}, {A, 2, 30, nullptr}});
        play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "87_card"}});
        play({{kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});

        rpg::GameState r = g;
        r.map = rpg::MapId::Route1;
        r.x = 9;
        r.y = 10;
        console.goTo(rpg::makeField(r, false), 1);
        play({{0, 0, 40, nullptr}, {U, 50, 0, nullptr}, {0, 0, 20, "88_spotted"}, {0, 0, 50, "89_approach"}});
        play(spamA(3, 60, "90_trainer_talk"));
        play({{0, 0, 120, "91_trainer_battle"}});
        static const char* const bfilm[] = {"95a", "95b", "95c", "95d", "95e", "95f", "95g", "95h", "95i", "95j",
                                            "95k", "95l", "95m", "95n", "95o", "95p", "95q", "95r", "95s", "95t",
                                            "95u", "95v", "95w", "95x", "95y"};
        for (int i = 0; i < 50; ++i) play({{A, 2, 50, (i % 2) ? bfilm[i / 2] : nullptr}});
        play({{0, 0, 80, "92_after_trainer"}, {L, 2, 20, nullptr}, {A, 2, 80, "93_talk_again"}, {A, 2, 40, nullptr}, {A, 2, 40, nullptr}});
        play({{S, 2, 20, nullptr}, {D, 2, 10, nullptr}, {D, 2, 10, nullptr}, {A, 2, 30, "94_card_after"}});
        play({{kB, 2, 10, nullptr}, {kB, 2, 10, nullptr}});
    }

    const std::string save = storage.count("yaoyorozu.save") ? storage["yaoyorozu.save"] : "";
    std::printf("save: %s\n", save.c_str());
    // BGM: メロディ・ベース・ドラムの ながさが そろっているか
    bool musicOk = true;
    for (const uri::Song* song : uri::rpg::music::all()) {
        const auto tracks = uri::compileSong(*song);
        for (const auto& t : tracks) {
            if (t.total != tracks[0].total || t.total % 192 != 0) {
                std::printf("music length mismatch: bpm %d, tracks", song->bpm);
                for (const auto& u : tracks) std::printf(" %d", u.total);
                std::printf("\n");
                musicOk = false;
                break;
            }
        }
    }
    std::printf("music tones: %d\n", musicTones);
    if (!musicOk || musicTones == 0) return 1;
    std::printf("ok: %d tones played\n", tones);
    return (tones > 0 && !save.empty()) ? 0 : 1;
}
