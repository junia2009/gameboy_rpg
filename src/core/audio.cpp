#include "audio.h"

#include <algorithm>
#include <cmath>

namespace uri {

void Audio::play(const Sfx& s) {
    if (s.empty()) return;
    playing_.push_back(Playing{s, 0, s[0].delayFrames});
}

// ---------------------------------------------------------------- BGM
namespace {

constexpr int kTicksPerQuarter = 48;
constexpr double kFps = 59.7275;

// [ ... ]n を ひらく
std::string expandRepeats(const std::string& src, size_t& i) {
    std::string out;
    while (i < src.size()) {
        const char ch = src[i];
        if (ch == '[') {
            ++i;
            const std::string inner = expandRepeats(src, i);
            int n = 0;
            while (i < src.size() && src[i] >= '0' && src[i] <= '9') n = n * 10 + (src[i++] - '0');
            for (int k = 0; k < std::max(1, n); ++k) out += inner;
        } else if (ch == ']') {
            ++i;
            return out;
        } else {
            out += ch;
            ++i;
        }
    }
    return out;
}

}  // namespace

std::vector<MusicTrack> compileSong(const Song& song) {
    std::vector<MusicTrack> out;
    for (size_t t = 0; t < song.tracks.size(); ++t) {
        size_t i0 = 0;
        const std::string src = expandRepeats(song.tracks[t], i0);
        MusicTrack tr;
        const bool drums = t == 2;
        int octave = 4, defLen = kTicksPerQuarter / 2, vol = 12, gate = 7;
        Wave wave = t == 1 ? Wave::Triangle : (t == 2 ? Wave::Noise : Wave::Pulse25);
        const float base = t == 0 ? 0.30f : t == 1 ? 0.55f : 0.30f;  // ばんそうは がくふの v で ちいさくする
        int tick = 0;
        size_t i = 0;
        auto number = [&](int fallback) {
            if (i >= src.size() || src[i] < '0' || src[i] > '9') return fallback;
            int n = 0;
            while (i < src.size() && src[i] >= '0' && src[i] <= '9') n = n * 10 + (src[i++] - '0');
            return n;
        };
        auto length = [&]() {
            int n = number(0);
            int len = n > 0 ? kTicksPerQuarter * 4 / n : defLen;
            int add = len / 2;
            while (i < src.size() && src[i] == '.') {
                len += add;
                add /= 2;
                ++i;
            }
            return len;
        };
        while (i < src.size()) {
            const char ch = src[i++];
            switch (ch) {
                case 'o': octave = number(octave); break;
                case '<': --octave; break;
                case '>': ++octave; break;
                case 'l': defLen = kTicksPerQuarter * 4 / std::max(1, number(8)); break;
                case 'v': vol = std::clamp(number(vol), 0, 15); break;
                case 'q': gate = std::clamp(number(gate), 1, 8); break;
                case '@': wave = static_cast<Wave>(std::clamp(number(0), 0, 5)); break;
                case 'r': tick += length(); break;
                case '^': {  // タイ: まえの おとを のばす
                    const int len = length();
                    if (!tr.notes.empty()) tr.notes.back().len += len;
                    tick += len;
                    break;
                }
                case 'k': case 's': case 'h': {
                    MusicNote n;
                    n.tick = tick;
                    n.len = length();
                    n.wave = Wave::Noise;
                    n.freq = ch == 'k' ? 260.f : ch == 's' ? 1700.f : 7000.f;
                    n.fixedDur = ch == 'k' ? 0.09f : ch == 's' ? 0.11f : 0.035f;
                    n.volume = base * static_cast<float>(vol) / 15.f * (ch == 'k' ? 1.f : ch == 's' ? 0.8f : 0.45f);
                    tr.notes.push_back(n);
                    tick += n.len;
                    break;
                }
                case 'c': case 'd': case 'e': case 'f': case 'g': case 'a': case 'b': {
                    static const int semis[] = {9, 11, 0, 2, 4, 5, 7};  // a b c d e f g
                    int semi = semis[ch - 'a'];
                    while (i < src.size() && (src[i] == '+' || src[i] == '#' || src[i] == '-')) semi += src[i++] == '-' ? -1 : 1;
                    MusicNote n;
                    n.tick = tick;
                    n.len = length();
                    n.gate = gate;
                    n.wave = drums ? Wave::Noise : wave;
                    const int midi = (octave + 1) * 12 + semi;
                    n.freq = 440.f * std::pow(2.f, static_cast<float>(midi - 69) / 12.f);
                    n.volume = base * static_cast<float>(vol) / 15.f;
                    tr.notes.push_back(n);
                    tick += n.len;
                    break;
                }
                default: break;  // くうはく や | は むし
            }
        }
        tr.total = tick;
        out.push_back(std::move(tr));
    }
    return out;
}

void Audio::playMusic(const Song* song) {
    if (song == song_) return;
    stopMusic();
    if (!song) return;
    auto it = cache_.find(song);
    if (it == cache_.end()) it = cache_.emplace(song, compileSong(*song)).first;
    song_ = song;
    tracks_ = it->second;
    pos_.assign(tracks_.size(), TrackPos{});
    musicFrame_ = 0;
}

void Audio::tick() {
    // BGM
    if (song_) {
        const double framesPerTick = 60.0 / song_->bpm * kFps / kTicksPerQuarter;
        bool alive = false;
        for (size_t t = 0; t < tracks_.size(); ++t) {
            const MusicTrack& tr = tracks_[t];
            TrackPos& p = pos_[t];
            if (tr.notes.empty() || tr.total <= 0) continue;
            while (p.index < tr.notes.size() && (p.base + tr.notes[p.index].tick) * framesPerTick <= musicFrame_) {
                const MusicNote& n = tr.notes[p.index];
                if (n.freq > 0 && enabled_ && sink_ && musicLevel_ > 0) {
                    Tone tone;
                    tone.channel = 3 + static_cast<int>(t);
                    tone.freq = n.freq;
                    tone.duration = n.fixedDur > 0 ? n.fixedDur
                                                    : static_cast<float>(n.len * framesPerTick / kFps * n.gate / 8.0);
                    tone.volume = n.volume * musicLevel_;
                    tone.wave = n.wave;
                    sink_(tone);
                }
                ++p.index;
                if (p.index >= tr.notes.size() && song_->loop) {
                    p.index = 0;
                    p.base += tr.total;
                }
            }
            if (p.index < tr.notes.size()) alive = true;
        }
        musicFrame_ += 1.0;
        if (!alive) stopMusic();
    }


    for (auto& p : playing_) {
        while (p.index < p.sfx.size() && p.wait <= 0) {
            if (enabled_ && sink_ && sfxLevel_ > 0) {
                Tone tone = p.sfx[p.index].tone;
                tone.volume *= sfxLevel_;
                sink_(tone);
            }
            ++p.index;
            if (p.index < p.sfx.size()) p.wait = p.sfx[p.index].delayFrames;
        }
        --p.wait;
    }
    playing_.erase(std::remove_if(playing_.begin(), playing_.end(),
                                  [](const Playing& p) { return p.index >= p.sfx.size(); }),
                   playing_.end());
}

namespace sfx {

namespace {
// 音名 -> 周波数
constexpr float C5 = 523.25f, E5 = 659.25f, G5 = 783.99f, C6 = 1046.50f, E6 = 1318.51f,
                G6 = 1567.98f, C7 = 2093.00f;
}  // namespace

const Sfx& bootChime() {
    static const Sfx s = {
        {0, {0, C6, 0, 0.07f, 0.45f, Wave::Pulse50}},
        {5, {0, C7, 0, 1.10f, 0.50f, Wave::Pulse50}},
        {0, {1, C6 / 2, 0, 0.9f, 0.18f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& uriboCry() {
    static const Sfx s = {
        {0, {1, 520.f, 980.f, 0.07f, 0.35f, Wave::Pulse25}},
        {6, {1, 760.f, 1400.f, 0.06f, 0.35f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& step() {
    static const Sfx s = {{0, {2, 1800.f, 0, 0.025f, 0.18f, Wave::Noise}}};
    return s;
}

const Sfx& cursor() {
    static const Sfx s = {{0, {0, G6, 0, 0.035f, 0.30f, Wave::Pulse25}}};
    return s;
}

const Sfx& confirm() {
    static const Sfx s = {
        {0, {0, E6, 0, 0.05f, 0.35f, Wave::Pulse50}},
        {3, {0, C7, 0, 0.10f, 0.35f, Wave::Pulse50}},
    };
    return s;
}

const Sfx& cancel() {
    static const Sfx s = {
        {0, {0, G5, 0, 0.04f, 0.30f, Wave::Pulse25}},
        {3, {0, C5, 0, 0.08f, 0.30f, Wave::Pulse25}},
    };
    return s;
}

const Sfx& buzz() {
    static const Sfx s = {
        {0, {0, 180.f, 0, 0.08f, 0.35f, Wave::Pulse12}},
        {6, {0, 180.f, 0, 0.12f, 0.35f, Wave::Pulse12}},
    };
    return s;
}

const Sfx& loadDone() {
    static const Sfx s = {
        {0, {0, C6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, E6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, G6, 0, 0.06f, 0.35f, Wave::Pulse50}},
        {4, {0, C7, 0, 0.25f, 0.35f, Wave::Pulse50}},
        {0, {1, E5, 0, 0.25f, 0.15f, Wave::Pulse25}},
    };
    return s;
}

}  // namespace sfx

}  // namespace uri
