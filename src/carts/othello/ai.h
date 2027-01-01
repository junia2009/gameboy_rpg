// CPU の かんがえる ところ。
// 読みは すこしずつ すすめられる (run を 毎フレーム よぶ) ので、ふかく 読んでも 画面が とまらない。
#pragma once
#include <vector>
#include "board.h"

namespace uri::othello {

enum Level : int { Easy, Normal, Hard, Nushi, kLevels };

int evaluateHard(const Board& b, Side me);
int evaluateNushi(const Board& b, Side me);

// ミニマックス + アルファベータ。再帰の かわりに じぶんで スタックを もつ。
class Search {
public:
    void start(const Board& b, Side me, Level level);
    bool run(int nodes);  // nodes こまで しらべる。おわったら true
    int best() const { return best_; }
    long visited() const { return visited_; }

private:
    struct Node {
        Board board;
        Side side;
        int depth, alpha, beta, score;
        int move = -1;     // この 局面に した 手 (-1 = パス か 根)
        int count = 0, next = 0;
        bool opened = false;
        std::array<uint8_t, 34> moves{};
    };
    void push(const Board& b, Side side, int depth, int alpha, int beta, int move);
    bool open(Node& n);          // 手を ならべる。末端なら score を きめて true
    void close();                // いちばん 上を おえて、親に つたえる
    int evaluate(const Board& b) const;

    std::vector<Node> stack_;
    Side me_ = Dark;
    Level level_ = Hard;
    bool solving_ = false;       // さいごまで 読みきる
    int best_ = -1;
    long visited_ = 0;
};

// つよさ ごとの 手の えらびかたを まとめた もの
class Thinker {
public:
    void start(const Board& b, Side me, Level level, uint32_t random);
    bool run(int nodes) { return done_ || (done_ = search_.run(nodes)); }
    int move() const { return move_ >= 0 ? move_ : search_.best(); }

private:
    Search search_;
    int move_ = -1;
    bool done_ = true;
};

}  // namespace uri::othello
