#include "chessboard.h"
#include "logarithm.h"
#include "attacks.h"
#include "hcetuner.h"
#include "bitmasks.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <bit>
#include <cstdlib>
#include <string>
#include <vector>

// "Baking in" the book name is not ideal, but it is somewhat difficult to pass in strings to a dylib in python.
const std::string bookFilename = "Noah.epd";

std::string getBookPath(const std::string stem) {
    std::string path = stem;

    // Step 1: Try in the same directory as this is being executed
    std::ifstream file(path);
    if (file.peek() == EOF) {
        // This might be running in tuner/
        // But the book of fens is in build/release/
        path = "../build/release/" + stem;
        file = std::ifstream(path);
    }
    else {
        // We found it
        return path;
    }

    // Step 2: Try in ../build/release/
    if (file.peek() == EOF) { 
        // We tried both locations, and neither have the file
        std::cout << "Error in getBookFilename: could not find non-empty file" << std::endl;
        exit(1);
    }
    else {
        // We found it
        return path;
    }
}

std::vector<ChessBoard> readBook(const int length) {
    // Step 1: Initialize stuff
    std::vector<ChessBoard> book;
    std::ifstream file(getBookPath(bookFilename));
    std::string line;

    // Step 2: Read in one position for each line in the file
    for (int i = 0; i < length; i++) {
        if (file.peek() == EOF) {
            std::cout << "Error in readBook: reached end of file before book length limit was reached" << std::endl;
            exit(1);
        }
        getline(file, line);
        book.push_back(ChessBoard::fromFEN(line));
    }

    // Step 3: Close the file and return
    file.close();
    return book;
}

void getKingSquares_(const int side, int arr[], const int length) {
    std::vector<ChessBoard> boards = readBook(length);

    for (int i = 0; i < length; i++) {
        // Step 1: Get the square
        const ChessBoard board = boards.at(i);
        const bitboard_t kingBB = board.getSideBB(side) & board.getPieceBB(pcs::KING);
        square_t square = log2ll(kingBB);

        // Step 2: Annoying processing with the square
        // We have to flip the square vertically if the side is black
        square ^= side * 7;
        // We also have to switch from a8=7 to h1=7
        // This is done for PST interpretability and compatibility with python-chess
        const square_t file = squares::getFile(square);
        const square_t rank = squares::getRank(square);
        square = squares::squareFromFileRank(rank, file); // Yes this is supposed to pass in arguments "backwards"

        // Step 3: Put the square in the array
        arr[i] = square;
    }
}

void getMobility_(const int side, int arr[], const int length) {
    // NOTE: The array is implicitly 2D
    // So it is length*6
    // So arr[] is length 600 if length is 100
    std::vector<ChessBoard> boards = readBook(length);
    for (int i = 0; i < length; i++) {
        const ChessBoard board = boards.at(i);
        const bitboard_t allPieces = board.getSideBB(sides::WHITE) | board.getSideBB(sides::BLACK);
        const bitboard_t notFriendlyPieces = ~board.getSideBB(side);
        for (piece_t piece = pcs::PAWN; piece <= pcs::KING; piece++) {
            const int index = i * 6 + piece;
            bitboard_t remainingPieces = board.getPieceBB(piece) & board.getSideBB(side);
            bitboard_t squareBB;
            square_t square;
            while (remainingPieces) {
                squareBB = remainingPieces & -remainingPieces;
                remainingPieces -= squareBB;
                square = log2ll(squareBB);
                const bitboard_t attacks = getAttackedSquares(square, piece, allPieces, side);
                arr[index] += std::popcount(attacks & notFriendlyPieces);
            } // end while remainingPieces
        } // end for loop over piece
    } // end for loop over i
} // end getMobility_

bitboard_t getPawnAttackedSquares(const bitboard_t pawnSquares, const side_t side) {
    if (side == sides::WHITE) {
        const bitboard_t  left_attacks = (pawnSquares & masks::NOT_A_FILE) >> 7;
        const bitboard_t right_attacks = (pawnSquares & masks::NOT_H_FILE) << 9;
        return left_attacks & right_attacks;
    }
    else if (side == sides::BLACK) {
        const bitboard_t  left_attacks = (pawnSquares & masks::NOT_A_FILE) >> 9;
        const bitboard_t right_attacks = (pawnSquares & masks::NOT_H_FILE) << 7;
        return left_attacks & right_attacks;
    }
    else {
        std::cout << "Error in pawnAttackedSquares: side is not legal" << std::endl;
        exit(1);
    }
}

void getPawnThreats_(const int side, int arr[], const int length) {
    // Like getMobility_, this is a 2D array, so the first 6 entries refer to the first fen
    std::vector<ChessBoard> boards = readBook(length);
    for (int i = 0; i < length; i++) {
        const ChessBoard board = boards.at(i);
        const bitboard_t pawnSquares = board.getPieceBB(pcs::PAWN) & board.getSideBB(side);
        const bitboard_t attackedSquares = getPawnAttackedSquares(pawnSquares, side);
        const bitboard_t enemyPieces = board.getSideBB(side ^ 1);
        for (piece_t piece = pcs::PAWN; piece <= pcs::KING; piece++) {
            const int index = i * 6 + piece;
            const bitboard_t pawnThreats = attackedSquares & board.getPieceBB(piece) & enemyPieces;
            arr[index] = std::popcount(pawnThreats);
        } // end for loop over piece
    } // end for loop over i
} // end getPawnThreats_

void getPSTs_(const int side, const int piece, const int maxPieces, int arr[], const int length) {
    std::vector<ChessBoard> boards = readBook(length);
    for (int i = 0; i < length; i++) {
        const ChessBoard board = boards.at(i);
        bitboard_t remainingPieces = board.getPieceBB(piece) & board.getSideBB(side);
        bitboard_t squareBB;
        square_t square;
        int index = i * maxPieces;
        while (remainingPieces) {
            // Step 1: Find the square
            squareBB = remainingPieces & -remainingPieces;
            remainingPieces -= squareBB;
            square = log2ll(squareBB);

            // Step 2: Annoying processing with the square
            // We have to flip the square vertically if the side is black
            square ^= side * 7;
            // We also have to switch from a8=7 to h1=7
            // This is done for PST interpretability and compatibility with python-chess
            const square_t file = squares::getFile(square);
            const square_t rank = squares::getRank(square);
            square = squares::squareFromFileRank(rank, file); // Yes this is supposed to pass in arguments "backwards"

            // Step 3: Write the square to the array
            arr[index++] = square;
        } // end while remainingPieces

        while (index < maxPieces * (i + 1)) {
            arr[index++] = 64; // 64 is the code for "this piece is not on the board"
        }
    } // end for loop over i
}

int get_phase(const std::string& fen) {
    // This function is taken from Gedas's texel tuner
    // https://github.com/GediminasMasaitis/texel-tuner/tree/main
    // and lightly modified

    int phase = 0;
    bool stop = false;
    for (const char ch : fen) {
        if (stop) {
            break;
        }

        switch (ch) {
            case 'n':
            case 'N':
                phase += 1;
                break;
            case 'b':
            case 'B':
                phase += 1;
                break;
            case 'r':
            case 'R':
                phase += 2;
                break;
            case 'q':
            case 'Q':
                phase += 4;
                break;
            case 'p':
            case '/':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
                break;
            case ' ':
                stop = true;
                break;
            default:
                break;
        } // end switch
    } // end for loop over characters in fen
    return std::min(phase, 24);
} // end get_phase method

void getPhases_(int arr[], const int length) {
    // Step 1: Initialize stuff
    std::ifstream file(getBookPath(bookFilename));
    std::string line;

    // Step 2: Read in one position and compute phase for each line in the file
    // NOTE: We are computing phases from the fens directly, without parsing to a ChessBoard
    for (int i = 0; i < length; i++) {
        if (file.peek() == EOF) {
            if (i == 0)
                std::cout << "Error in getPhases: file is empty";
            else
                std::cout << "Error in getPhases: reached end of file before book length limit was reached" << std::endl;
            exit(1);
        }
        getline(file, line);
        arr[i] = get_phase(line);
    }

    // Step 3: Close the file
    file.close();
}

void getResults_(float arr[], const int length) {
    // Step 1: Initialize stuff
    std::ifstream file(getBookPath(bookFilename));
    std::string line;

    // Step 2: Read in each line
    for (int i = 0; i < length; i++) {
        if (file.peek() == EOF) {
            if (i == 0)
                std::cout << "Error in getPhases: file is empty";
            else
                std::cout << "Error in getPhases: reached end of file before book length limit was reached" << std::endl;
            exit(1);
        }
        getline(file, line);
        std::stringstream ss(line);
        getline(ss,line,'[');
        float result = -100; // If it stays -100 we know we did something wrong
        ss >> result;
        arr[i] = result;
    }

    // Step 3: Close the file
    file.close();
}