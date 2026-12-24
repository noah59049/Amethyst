#include "typedefs.h"
#include <utility>

struct ScoredMove {
    move_t move;
    int16_t score;

    bool operator == (const ScoredMove& other) const {
        return move == other.move;
    }

    bool operator > (const ScoredMove& other) const {
        return score > other.score;
    }

    bool operator < (const ScoredMove& other) const {
        return score < other.score;
    }
};