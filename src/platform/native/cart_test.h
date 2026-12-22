// ヘッドレスの どうさテスト (ネイティブ だけ)。
// カセットは src/carts/<id>/<id>_test.cpp に テストを かいて URI_CART_TEST で とうろくする。
// headless.cpp が 本体の テストの あと、とうろくされた テストを じゅんに よぶ。
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "../../core/console.h"

namespace uri::test {

// テストの とけい (じ)。かえると ほんたいの じかんが かわる
inline int g_hour = 9;

// {ボタン, おしている フレーム数, はなしてから まつ フレーム数, スクリーンショット名 (nullptr = とらない)}
struct Step {
    uint16_t buttons;
    int hold;
    int wait;
    const char* shot;
};

class Context {
public:
    Context(Console& console, std::string outDir, std::map<std::string, std::string>& storage)
        : console(console), storage(storage), outDir_(std::move(outDir)) {}

    Console& console;
    std::map<std::string, std::string>& storage;  // localStorage の かわり

    // スクリーンショットを outDir/<name>.ppm に
    void shot(const char* name) const;
    // ボタンを じゅんに おす
    void play(const std::vector<Step>& steps);
    // A を n かい
    static std::vector<Step> spamA(int n, int wait, const char* lastShot = nullptr);
    // でんげん ON → メニューで title の カセットを えらんで きどう (さいしょの シーンまで すすめる)
    bool bootCart(std::string_view title);

    // しっぱいを きろく (テストは つづく。さいごに まとめて しっぱい あつかい)
    void fail(const std::string& why);
    bool failed() const { return failed_; }
    const std::string& outDir() const { return outDir_; }

private:
    std::string outDir_;
    bool failed_ = false;
};

using TestFn = void (*)(Context&);
struct TestEntry {
    const char* id;  // カセットの id (スクリーンショットは outDir/<id>/ に はいる)
    TestFn fn;
};
std::vector<TestEntry>& registry();

struct Registrar {
    Registrar(const char* id, TestFn fn) { registry().push_back({id, fn}); }
};

}  // namespace uri::test

#define URI_TEST_CONCAT2(a, b) a##b
#define URI_TEST_CONCAT(a, b) URI_TEST_CONCAT2(a, b)
// 例: URI_CART_TEST("rpg", runRpgTest);
#define URI_CART_TEST(ID, FN) \
    static const ::uri::test::Registrar URI_TEST_CONCAT(uriCartTest_, __LINE__)(ID, FN)
