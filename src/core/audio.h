// ゲームボーイ風の音源。実際の波形生成はプラットフォーム側 (Web なら WebAudio) が行い、
// コアは「どのチャンネルで・何Hzの音を・どれだけ鳴らすか」というイベントだけを出す。
#pragma once

#include <functional>
#include <vector>

namespace uri {

enum class Wave : int {
    Pulse12 = 0,  // デューティ 12.5%
    Pulse25 = 1,
    Pulse50 = 2,
    Pulse75 = 3,
    Noise = 4,
};

struct Tone {
    int channel = 0;        // 0,1 = 矩形波, 2 = ノイズ  (同じチャンネルは後から鳴った音で上書き)
    float freq = 440.f;     // 開始周波数
    float freqEnd = 0.f;    // >0 ならこの周波数までスライド
    float duration = 0.1f;  // 秒
    float volume = 0.5f;    // 0..1 (減衰エンベロープはプラットフォーム側で付ける)
    Wave wave = Wave::Pulse50;
};

struct SfxStep {
    int delayFrames;  // 前のステップからの待ちフレーム数
    Tone tone;
};
using Sfx = std::vector<SfxStep>;

// 効果音シーケンサ。フレーム単位で進み、鳴らすタイミングでシンクに Tone を渡す。
class Audio {
public:
    using Sink = std::function<void(const Tone&)>;

    void setSink(Sink s) { sink_ = std::move(s); }
    void setEnabled(bool e) { enabled_ = e; }
    bool enabled() const { return enabled_; }

    void play(const Sfx& sfx);
    void tick();
    void stopAll() { playing_.clear(); }

private:
    struct Playing {
        Sfx sfx;
        size_t index = 0;
        int wait = 0;
    };
    Sink sink_;
    bool enabled_ = true;
    std::vector<Playing> playing_;
};

// 本体の効果音
namespace sfx {
const Sfx& bootChime();   // 起動音「ピコーン」
const Sfx& uriboCry();    // ウリボーの鳴き声「ぷぎっ」
const Sfx& step();        // 足音
const Sfx& cursor();      // カーソル移動
const Sfx& confirm();     // 決定
const Sfx& cancel();      // キャンセル
const Sfx& buzz();        // ブブー (選べない)
const Sfx& loadDone();    // 読み込み完了
}  // namespace sfx

}  // namespace uri
