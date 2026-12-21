#include "cart_test.h"

#include <cstdio>

namespace uri::test {

std::vector<TestEntry>& registry() {
    static std::vector<TestEntry> r;
    return r;
}

void Context::shot(const char* name) const {
    const std::string path = outDir_ + "/" + name + ".ppm";
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    const int scale = 3;
    std::fprintf(f, "P6\n%d %d\n255\n", kScreenW * scale, kScreenH * scale);
    const uint8_t* px = console.rgba();
    for (int y = 0; y < kScreenH * scale; ++y)
        for (int x = 0; x < kScreenW * scale; ++x) {
            const uint8_t* p = px + ((y / scale) * kScreenW + (x / scale)) * 4;
            std::fwrite(p, 1, 3, f);
        }
    std::fclose(f);
}

void Context::play(const std::vector<Step>& steps) {
    for (const auto& st : steps) {
        for (int i = 0; i < st.hold + st.wait; ++i) {
            console.setButtons(i < st.hold ? st.buttons : 0);
            console.step();
        }
        if (st.shot) shot(st.shot);
    }
}

std::vector<Step> Context::spamA(int n, int wait, const char* lastShot) {
    std::vector<Step> v;
    for (int i = 0; i < n; ++i) v.push_back({kA, 2, wait, i == n - 1 ? lastShot : nullptr});
    return v;
}

bool Context::bootCart(std::string_view title) {
    int index = -1;
    const auto& carts = console.cartridges();
    for (size_t i = 0; i < carts.size(); ++i)
        if (carts[i]->title() == title) index = static_cast<int>(i);
    if (index < 0) {
        fail("cartridge not found: " + std::string(title));
        return false;
    }
    console.setPower(true);
    play({{0, 0, 400, nullptr}});  // きどうロゴ → メニュー
    for (int i = 0; i < index; ++i) play({{kRight, 2, 20, nullptr}});
    play({{kA, 2, 280, nullptr}});  // よみこみ → カセットの さいしょの シーン
    return true;
}

void Context::fail(const std::string& why) {
    std::printf("  FAIL: %s\n", why.c_str());
    failed_ = true;
}

}  // namespace uri::test
