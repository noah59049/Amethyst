#pragma once
#include <array>
#include <cassert>
#include "typedefs.h"
#include "scoredmove.h"

template<typename MoveType>
struct MoveList {
    std::array<MoveType,256> moveList;
    unsigned int size = 0;
    MoveList()=default;
    inline void push_back(MoveType move) {
        assert(size < 256);
        moveList[size] = move;
        size++;
    }

    inline MoveType pop_back() {
        assert(size > 0);
        size--;
        return moveList[size];
    }

    inline void trimToSize(const unsigned int newSize) {
        if (size > newSize)
            size = newSize;
    }

    [[nodiscard]] inline MoveType at (const unsigned int index) const {
        return moveList[index];
    }

    inline typename std::array<MoveType,256>::iterator begin() {
        return moveList.begin();
    }
    inline typename std::array<MoveType,256>::iterator end() {
        return moveList.begin() + size;
    }
};