#include "moveorder.h"

#include "flags.h"
#include "movelist.h"

#include <algorithm>
#include <cstdint>

history_t getMVVLVAScore(move_t move) {
    if (mvs::isPromotion(move)) {
        if (mvs::getPromotedPiece(move) != pcs::QUEEN)
            return 0;

        else if (mvs::isCapture(move)) {
            return 10 * mvs::getCapturedPiece(move) + 10 * pcs::QUEEN - pcs::PAWN;
        }
        else {
            return 10 * pcs::QUEEN - pcs::PAWN;
        }
    }
    return 10 * mvs::getCapturedPiece(move) + 10 - mvs::getPiece(move);
}

// We assume all the moves in here are captures
void scoreMovesByMVVLVA(MoveList<ScoredMove>& moves) {
    for (ScoredMove& scoredMove : moves)
        scoredMove.addScore(getMVVLVAScore(scoredMove.move));
    // Note that we add mvvlvaScore << 22 because that doesn't affect any of the information we have in a move
    // And using the high bits allows us to sort moves by raw value
}