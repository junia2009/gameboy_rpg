// ゲームボーイ風の音源。実際の波形生成はプラットフォーム側 (Web なら WebAudio) が行い、
// コアは「どのチャンネルで・何Hzの音を・どれだけ鳴らすか」というイベントだけを出す。
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace uri {

enum class Wave : int {
    Pulse12 = 0,  // デューティ 12.5%
    Pulse25 = 1,
    Pulse50 = 2,
    Pulse75 = 3,
    Noise = 4,
    Triangle = 5,  // BGM の ベース用
};

struct Tone {
    int channel = 0;        // 0,1 = 矩形波, 2 = ノイズ / 3〜6 = BGM (メロディ・ベース・ドラム・ばんそう)
                            // (同じチャンネルは後から鳴った音で上書き。BGM は 効果音に じゃまされない)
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

// BGM。tracks は MML (かんたんな がくふ の もじれつ)。0=メロディ 1=ベース 2=ドラム 3=ばんそう (なくても よい)
//   c d e f g a b  … おと (+ や # で ♯、- で ♭)。うしろの すうじは ながさ (4 = 4ぶおんぷ、. で ふてん)
//   ^8             … まえの おとに ながさを たす (タイ)
//   r              … やすみ
//   o4 < >         … オクターブ (o4 の a = 440Hz)、< で ひくく、> で たかく
//   l8 v12 q6 @1   … きほんの ながさ・おとの おおきさ(0-15)・おとを のばす わりあい(1-8)・はけい
//   [ ... ]4       … くりかえし
//   k s h          … ドラム (バスドラ・スネア・ハイハット)。ドラムの トラック よう
//   | や くうはく   … みやすさ のため。むしされる
struct Song {
    int bpm = 120;
    bool loop = true;
    std::vector<const char*> tracks;
};

// MML を よみとった あとの おと
struct MusicNote {
    int tick = 0;   // はじまり (4ぶおんぷ = 48)
    int len = 0;    // ながさ
    int gate = 7;   // ならす わりあい (8ぶんの)
    float freq = 0; // 0 = やすみ
    float volume = 0;
    Wave wave = Wave::Pulse50;
    float fixedDur = 0;  // ドラムは きまった みじかさ
};
struct MusicTrack {
    std::vector<MusicNote> notes;
    int total = 0;  // ぜんぶの ながさ (tick)
};
std::vector<MusicTrack> compileSong(const Song& s);

// 効果音シーケンサ。フレーム単位で進み、鳴らすタイミングでシンクに Tone を渡す。
class Audio {
public:
    using Sink = std::function<void(const Tone&)>;

    void setSink(Sink s) { sink_ = std::move(s); }
    // ゲームの なかの おとの おおきさ (0〜1)。カセットを ぬくと もとに もどる
    void setLevels(float music, float sfx) { musicLevel_ = music; sfxLevel_ = sfx; }
    void setEnabled(bool e) { enabled_ = e; }
    bool enabled() const { return enabled_; }

    void play(const Sfx& sfx);
    void tick();
    void stopAll() {
        playing_.clear();
        stopMusic();
    }

    // BGM: おなじ きょくなら さいしょから に もどさない
    void playMusic(const Song* song);
    void stopMusic() {
        song_ = nullptr;
        tracks_.clear();
    }
    const Song* music() const { return song_; }

private:
    struct Playing {
        Sfx sfx;
        size_t index = 0;
        int wait = 0;
    };
    Sink sink_;
    float musicLevel_ = 1.f, sfxLevel_ = 1.f;
    bool enabled_ = true;
    std::vector<Playing> playing_;

    struct TrackPos {
        size_t index = 0;
        long base = 0;  // くりかえした ぶんの tick
    };
    const Song* song_ = nullptr;
    std::vector<MusicTrack> tracks_;
    std::vector<TrackPos> pos_;
    double musicFrame_ = 0;
    std::map<const Song*, std::vector<MusicTrack>> cache_;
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
