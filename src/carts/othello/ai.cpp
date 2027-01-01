#include "ai.h"

#include <algorithm>
#include <limits>

namespace uri::othello {
namespace {

constexpr int kInf = std::numeric_limits<int>::max();
constexpr int kHardDepth = 4;
constexpr int kNushiDepth = 6;
constexpr int kNushiSolveEmpties = 10;  // あきが これ以下なら さいごまで 読みきる
constexpr int kWin = 100000;            // 終局した ときの 石 1こぶん

constexpr std::array<int, kCells> kWeights = {
    120, -20,  20,   5,   5,  20, -20, 120,
    -20, -40,  -5,  -5,  -5,  -5, -40, -20,
     20,  -5,  15,   3,   3,  15,  -5,  20,
      5,  -5,   3,   3,   3,   3,  -5,   5,
      5,  -5,   3,   3,   3,   3,  -5,   5,
     20,  -5,  15,   3,   3,  15,  -5,  20,
    -20, -40,  -5,  -5,  -5,  -5, -40, -20,
    120, -20,  20,   5,   5,  20, -20, 120,
};
constexpr Cells kCorners = bit(0) | bit(7) | bit(56) | bit(63);

// おなじ 重みの マスを まとめて かぞえる
struct Weighted { int weight; Cells cells; };
constexpr auto kWeightGroups = [] {
    std::array<Weighted, 8> groups{{{120,0}, {-20,0}, {-40,0}, {20,0}, {15,0}, {5,0}, {-5,0}, {3,0}}};
    for (int i = 0; i < kCells; ++i)
        for (auto& g : groups)
            if (g.weight == kWeights[i]) g.cells |= bit(i);
    return groups;
}();

int positional(Cells mine, Cells yours) {
    int score = 0;
    for (const auto& g : kWeightGroups) score += g.weight * (count(mine & g.cells) - count(yours & g.cells));
    return score;
}
int mobility(const Board& b, Side me) { return count(b.moves(me)) - count(b.moves(opponent(me))); }

}  // namespace

int evaluateHard(const Board& b, Side me) {
    const Cells mine = b.own(me), yours = b.own(opponent(me));
    int score = positional(mine, yours) + 5 * mobility(b, me);
    if (count(mine | yours) >= 60) score += 20 * (count(mine) - count(yours));
    return score;
}

int evaluateNushi(const Board& b, Side me) {
    const Cells mine = b.own(me), yours = b.own(opponent(me));
    Cells nearEmpty = 0;  // あきマスに ふれている 石は うらがえされやすい
    for (const Dir d : kDirs) nearEmpty |= shift(b.empty(), d);
    int score = positional(mine, yours) + 10 * mobility(b, me);
    score -= 8 * (count(mine & nearEmpty) - count(yours & nearEmpty));
    score += 35 * (count(mine & kCorners) - count(yours & kCorners));
    if (count(mine | yours) >= 56) score += 25 * (count(mine) - count(yours));
    return score;
}

int Search::evaluate(const Board& b) const {
    return level_ == Nushi ? evaluateNushi(b, me_) : evaluateHard(b, me_);
}

void Search::start(const Board& b, Side me, Level level) {
    me_ = me;
    level_ = level;
    best_ = -1;
    visited_ = 0;
    const int empties = count(b.empty());
    solving_ = level == Nushi && empties <= kNushiSolveEmpties;
    stack_.clear();
    push(b, me, solving_ ? empties : level == Nushi ? kNushiDepth : kHardDepth, -kInf, kInf, -1);
}

void Search::push(const Board& b, Side side, int depth, int alpha, int beta, int move) {
    Node n;
    n.board = b;
    n.side = side;
    n.depth = depth;
    n.alpha = alpha;
    n.beta = beta;
    n.score = side == me_ ? -kInf : kInf;
    n.move = move;
    stack_.push_back(n);
    ++visited_;
}

bool Search::open(Node& n) {
    n.opened = true;
    Cells moves = n.board.moves(n.side);
    if (!moves && !n.board.moves(opponent(n.side))) {  // 終局
        n.score = kWin * (count(n.board.own(me_)) - count(n.board.own(opponent(me_))));
        return true;
    }
    if (moves && n.depth <= 0) {
        n.score = evaluate(n.board);
        return true;
    }
    while (moves) n.moves[n.count++] = static_cast<uint8_t>(takeLowest(moves));
    // 「ぬし」は よさそうな マスから しらべて 枝を へらす
    if (level_ == Nushi)
        std::stable_sort(n.moves.begin(), n.moves.begin() + n.count,
                         [](int a, int b) { return kWeights[a] > kWeights[b]; });
    return false;
}

void Search::close() {
    for (;;) {
        const int score = stack_.back().score, move = stack_.back().move;
        stack_.pop_back();
        if (stack_.empty()) return;
        Node& parent = stack_.back();
        if (!parent.count) {  // パスだった 局面は 子の 点が そのまま 点に なる
            parent.score = score;
            continue;
        }
        const bool mine = parent.side == me_;
        if (mine ? score > parent.score : score < parent.score) {
            parent.score = score;
            if (stack_.size() == 1) best_ = move;
        }
        if (mine) parent.alpha = std::max(parent.alpha, score);
        else parent.beta = std::min(parent.beta, score);
        if (parent.beta > parent.alpha && parent.next < parent.count) return;
    }
}

bool Search::run(int nodes) {
    while (!stack_.empty() && nodes > 0) {
        Node& n = stack_.back();
        if (!n.opened && open(n)) {
            close();
            --nodes;
            continue;
        }
        if (n.count == 0) {  // パス。手を すすめていないので ふかさは へらさない
            push(n.board, opponent(n.side), n.depth, n.alpha, n.beta, -1);
        } else {
            const int cell = n.moves[n.next++];
            Board b = n.board;
            b.place(n.side, cell, b.flips(n.side, cell));
            push(b, opponent(n.side), n.depth - 1, n.alpha, n.beta, cell);
        }
        --nodes;
    }
    return stack_.empty();
}

void Thinker::start(const Board& b, Side me, Level level, uint32_t random) {
    Cells moves = b.moves(me);
    move_ = -1;
    done_ = true;
    if (!moves) return;
    if (level == Easy) {  // てきとうに うつ
        for (uint32_t skip = random % static_cast<uint32_t>(count(moves)); skip; --skip) takeLowest(moves);
        move_ = takeLowest(moves);
    } else if (level == Normal) {  // いちばん たくさん とれる 手
        int most = 0;
        while (moves) {
            const int cell = takeLowest(moves), n = count(b.flips(me, cell));
            if (n > most) { most = n; move_ = cell; }
        }
    } else {
        search_.start(b, me, level);
        done_ = false;
    }
}

}  // namespace uri::othello
