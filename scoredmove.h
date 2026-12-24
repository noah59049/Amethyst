#include "typedefs.h"
#include <utility>

struct ScoredMove {
    move_t move;
    history_t score;

    inline ScoredMove(const move_t move, const history_t score) {
        this->move = move;
        this->score = score;
    }

    inline ScoredMove(const move_t move) {
        this->move = move;
        this->score = 0;
    }

    inline ScoredMove() {

    }

    inline bool operator == (const ScoredMove& other) const {
        return move == other.move && score == other.score;
    }

    inline bool operator > (const ScoredMove& other) const {
        return score > other.score || (score == other.score && move > other.move);
    }

    inline bool operator < (const ScoredMove& other) const {
        return score < other.score || (score == other.score && move < other.move);
    }

    inline bool operator >= (const ScoredMove& other) const {
        return !(*this < other);
    }

    inline bool operator <= (const ScoredMove& other) const {
        return !(*this > other);
    }

    inline void addScore(const history_t score) {
        this->score += score;
    }

    inline static ScoredMove nullMove() {
        return ScoredMove(0, INT16_MIN);
    }
};