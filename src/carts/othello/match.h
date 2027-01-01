// 1 きょくの 進行 (手番・パス・終局)。だれが うつか・どう みせるかは しらない。
#pragma once
#include "board.h"

namespace uri::othello {

enum class Event { Next, Pass, Over };  // あいての 番 / あいてが パス / 終局

struct Match {
    Board board = Board::initial();
    Side turn = Dark;
    bool over = false;
    int last = -1;  // さいごに うった マス

    Cells moves() const { return over ? 0 : board.moves(turn); }
    int score(Side s) const { return count(board.own(s)); }
    int lead(Side s) const { return score(s) - score(opponent(s)); }

    // cell は うてる マスで あること
    Event play(int cell) {
        board.place(turn, cell, board.flips(turn, cell));
        last = cell;
        if (board.moves(opponent(turn))) {
            turn = opponent(turn);
            return Event::Next;
        }
        if (board.moves(turn)) return Event::Pass;
        over = true;
        return Event::Over;
    }
};

}  // namespace uri::othello
