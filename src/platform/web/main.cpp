// Web (Emscripten) 版のエントリポイント。
// JS 側 (web/shell.js) が毎フレーム uri_step() を呼び、uri_lcd_buffer() を canvas に転送する。
#include <emscripten.h>

#include <array>
#include <memory>
#include <string>

#include "../../core/cart_registry.h"
#include "../../core/console.h"

EM_JS_DEPS(uriboy, "$UTF8ToString,$lengthBytesUTF8,$stringToUTF8");

// --- JS 側の機能を呼ぶ ------------------------------------------------------
EM_JS(void, js_play_tone, (int ch, float freq, float freqEnd, float dur, float vol, int wave), {
    if (Module.uriTone) Module.uriTone(ch, freq, freqEnd, dur, vol, wave);
});

EM_JS(void, js_open_guide, (), {
    if (Module.uriOpenGuide) Module.uriOpenGuide();
});

EM_JS(void, js_save, (const char* key, const char* value), {
    try { localStorage.setItem('uriboy.' + UTF8ToString(key), UTF8ToString(value)); } catch (e) {}
});

EM_JS(int, js_load_len, (const char* key), {
    try {
        const v = localStorage.getItem('uriboy.' + UTF8ToString(key));
        return v === null ? -1 : lengthBytesUTF8(v);
    } catch (e) { return -1; }
});

EM_JS(void, js_load_copy, (const char* key, char* out, int cap), {
    try {
        const v = localStorage.getItem('uriboy.' + UTF8ToString(key)) || "";
        stringToUTF8(v, out, cap);
    } catch (e) {}
});

namespace {

// 液晶のドット感を出すため、1 ドットを kDot x kDot に拡大し、ドットの境目を少し明るくする
constexpr int kDot = 3;
constexpr int kLcdW = uri::kScreenW * kDot;
constexpr int kLcdH = uri::kScreenH * kDot;

std::unique_ptr<uri::Console> g_console;
std::array<uint8_t, kLcdW * kLcdH * 4> g_lcd{};

std::string loadValue(const std::string& key) {
    const int len = js_load_len(key.c_str());
    if (len < 0) return {};
    std::string s(static_cast<size_t>(len) + 1, '\0');
    js_load_copy(key.c_str(), s.data(), len + 1);
    s.resize(static_cast<size_t>(len));
    return s;
}

void renderLcd() {
    const uint8_t* src = g_console->rgba();
    const bool on = g_console->powered();
    for (int y = 0; y < kLcdH; ++y) {
        const int sy = y / kDot;
        const bool gapY = (y % kDot) == kDot - 1;
        for (int x = 0; x < kLcdW; ++x) {
            const int sx = x / kDot;
            const bool gapX = (x % kDot) == kDot - 1;
            const uint8_t* p = src + (sy * uri::kScreenW + sx) * 4;
            uint8_t* d = &g_lcd[static_cast<size_t>((y * kLcdW + x) * 4)];
            if (on && (gapX || gapY)) {
                // ドットの隙間: ほんの少し暗くして液晶の格子を見せる
                d[0] = static_cast<uint8_t>(p[0] * 13 / 16);
                d[1] = static_cast<uint8_t>(p[1] * 13 / 16);
                d[2] = static_cast<uint8_t>(p[2] * 13 / 16);
            } else {
                d[0] = p[0];
                d[1] = p[1];
                d[2] = p[2];
            }
            d[3] = 255;
        }
    }
}

}  // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE void uri_init() {
    uri::Platform platform;
    platform.playTone = [](const uri::Tone& t) {
        js_play_tone(t.channel, t.freq, t.freqEnd, t.duration, t.volume, static_cast<int>(t.wave));
    };
    platform.save = [](const std::string& k, const std::string& v) { js_save(k.c_str(), v.c_str()); };
    platform.load = loadValue;
    platform.openGuide = [] { js_open_guide(); };
    g_console = std::make_unique<uri::Console>(platform);
    uri::insertRegisteredCartridges(*g_console);  // src/carts/ の カセットが じぶんで とうろくしている
    renderLcd();
}

EMSCRIPTEN_KEEPALIVE void uri_set_power(int on) {
    g_console->setPower(on != 0);
    renderLcd();  // 電源 OFF ですぐ真っ暗にする
}
EMSCRIPTEN_KEEPALIVE int uri_is_powered() { return g_console->powered() ? 1 : 0; }
EMSCRIPTEN_KEEPALIVE void uri_set_buttons(int mask) { g_console->setButtons(static_cast<uint16_t>(mask)); }

// frames 分だけ進めて、最後の画面を液晶バッファに描く
EMSCRIPTEN_KEEPALIVE void uri_step(int frames) {
    for (int i = 0; i < frames; ++i) g_console->step();
    renderLcd();
}

// SP のライトボタン
EMSCRIPTEN_KEEPALIVE void uri_toggle_light() {
    g_console->toggleLight();
    renderLcd();
}
EMSCRIPTEN_KEEPALIVE int uri_light() { return g_console->settings().light ? 1 : 0; }

EMSCRIPTEN_KEEPALIVE uint8_t* uri_lcd_buffer() { return g_lcd.data(); }
EMSCRIPTEN_KEEPALIVE int uri_lcd_width() { return kLcdW; }
EMSCRIPTEN_KEEPALIVE int uri_lcd_height() { return kLcdH; }

}  // extern "C"
