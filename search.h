#pragma once

#include "searchglobals.h"
#include "chessboard.h"

# include <memory>

eval_t negamax(sg::ThreadData& threadData, const ChessBoard& board, depth_t depth, depth_t ply, eval_t alpha, eval_t beta, move_t lastMove, bool cutnode);

std::shared_ptr<sg::ThreadData> rootSearch(ChessBoard board);