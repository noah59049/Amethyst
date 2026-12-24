#include "movegenerator.h"
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <algorithm>

move_t MoveGenerator::nextPseudolegalMove()  {
    if (stage == TT_MOVE) {
        stage = GOOD_TACTICALS;
        hasGenerated = false;
        if (board.isPseudolegal(ttMove))
            return ttMove;
    }

    if (stage == GOOD_TACTICALS) {
        if (!hasGenerated) {
            // We need to actually generate the good tacticals
            // 1. Generate moves
            board.getMoves(goodTacticals, TACTICAL_MOVES);
            // 2. Loop through moves, removing moves with bad SEE, the TT move, and scoring other moves
            for (int i = 0; i < goodTacticals.size; i++) {
                const ScoredMove scoredMove = goodTacticals.at(i);
                if (scoredMove.move == ttMove) {
                    goodTacticals.moveList[i] = goodTacticals.pop_back();
                    i--;
                }
                else if (!board.isGoodSEE(scoredMove.move)) {
                    goodTacticals.moveList[i] = goodTacticals.pop_back();
                    i--;
                    quietsBadTacticals.push_back(scoredMove);
                }
                else {
                    goodTacticals.moveList[i].addScore(getMVVLVAScore(scoredMove.move));
                } // end else
            } // end for loop over goodTacticals.size
            badTacticalsCount = quietsBadTacticals.size;
            std::sort(goodTacticals.begin(), goodTacticals.end(), std::greater<ScoredMove>());
            hasGenerated = true;
        } // end if nextMoveIndex == 0
        if (nextMoveIndex == goodTacticals.size) {
            stage = QUIETS;
            hasGenerated = false;
            nextMoveIndex = badTacticalsCount;
        } // end if we are out of good tactical moves
        else {
            return goodTacticals.at(nextMoveIndex++).move;
        }
    } // end if stage == GOOD_TACTICALS
    if (stage == QUIETS) {
        if (!hasGenerated) {
            const auto quietBegin = quietsBadTacticals.end();
            board.getMoves(quietsBadTacticals, QUIET_MOVES);
            for (unsigned int i = badTacticalsCount; i < quietsBadTacticals.size; i++) {
                move_t move = quietsBadTacticals.at(i).move;
                if (move == ttMove) {
                    quietsBadTacticals.moveList[i] = quietsBadTacticals.pop_back();
                }
                else {
                    const history_t butterflyHistoryScore = threadData.butterflyHistory[board.getSTM()][mvs::getFromTo(move)];
                    const history_t conthistScore = lastMove == 0 ? 0 : threadData.conthist[board.getSTM()][mvs::getFromTo(lastMove)][mvs::getFromTo(move)];
                    const history_t historyScore = std::clamp(butterflyHistoryScore + conthistScore, -512, 511);
                    quietsBadTacticals.moveList[i].addScore(historyScore);
                } // end else
            } // end for loop over i
            hasGenerated = true;
        } // end if !hasGenerated
        if (nextMoveIndex == quietsBadTacticals.size) {
            stage = BAD_TACTICALS;
            quietsBadTacticals.trimToSize(badTacticalsCount);
            nextMoveIndex = 0;
        }
        else {
            // Lazy selection sort :)
            ScoredMove bestScoredMove = ScoredMove::nullMove();
            size_t bestMoveIndex;
            for (size_t i = nextMoveIndex; i < quietsBadTacticals.size; i++) {
                ScoredMove scoredMove = quietsBadTacticals.at(i);
                if (scoredMove > bestScoredMove) {
                    bestScoredMove = scoredMove;
                    bestMoveIndex = i;
                } // end if move > bestMove
            } // end for loop
            quietsBadTacticals.moveList[bestMoveIndex] = quietsBadTacticals.moveList[nextMoveIndex];
            nextMoveIndex++;
            return bestScoredMove.move;
        } // end else
    } // end if stage == QUIETS
    if (stage == BAD_TACTICALS) {
        if (nextMoveIndex == badTacticalsCount)
            return 0;
        else
            return quietsBadTacticals.at(nextMoveIndex++).move;
        // Bad tacticals were already generated in the generation of good tacticals
    } // end if stage == BAD_TACTICALS
    exit(1); // We shouldn't ever reach here
} // end nextPseudolegalMove method

MoveGenerator::MoveGenerator(const sg::ThreadData &threadData, const ChessBoard &board1, move_t ttMove, move_t lastMove) : threadData(threadData), board(board1) {
    this->ttMove = ttMove;
    stage = TT_MOVE;
    nextMoveIndex = 0;
    badTacticalsCount = 0;
    this->lastMove = lastMove;
    hasGenerated = false;
}

move_t MoveGenerator::nextMove() {
    move_t move;
    do {
        move = nextPseudolegalMove();
    }
    while (move != 0 and !board.isLegal(move));
    return move;
}