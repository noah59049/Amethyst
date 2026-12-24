#pragma once
#include "movelist.h"
#include <cstdint>

history_t getMVVLVAScore(move_t move);

void scoreMovesByMVVLVA(MoveList<ScoredMove>& moves);