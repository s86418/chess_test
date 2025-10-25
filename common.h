#pragma once

#include <iostream>
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <algorithm>
#include <random>
#include <memory>
#include <chrono>
#include <thread>
#include <future>
#include <functional>

using namespace std;

const int BOARD_WIDTH = 8;
const int BOARD_HEIGHT = 9;

enum PieceType {
    EMPTY = 0,
    BP = 1, BR = 2, BN = 3, BB = 4, BQ = 5, BK = 6, BC = 7,
    WP = 8, WR = 9, WN = 10, WB = 11, WQ = 12, WK = 13, WC = 14
};

const unordered_map<char, double> PIECE_SCORES = {
    {'K', 200.0}, {'Q', 4.4}, {'R', 5.3}, {'N', 2.8},
    {'B', 3.1}, {'P', 1.0}, {'C', 2.6}
};

const double MAX_SCORE = 100.0;
const int MAX_DEPTH = 6;

struct Position {
    int row, col;
    Position(int r = 0, int c = 0) : row(r), col(c) {}
    bool operator==(const Position& other) const {
        return row == other.row && col == other.col;
    }
};

enum class Color { WHITE, BLACK };

inline Color getOppositeColor(Color color) {
    return (color == Color::WHITE) ? Color::BLACK : Color::WHITE;
}

inline Color getPieceColor(int piece) {
    if (piece == EMPTY) return Color::WHITE;
    return (piece >= WP) ? Color::WHITE : Color::BLACK;
}

inline char getPieceType(int piece) {
    switch (piece) {
        case BP: case WP: return 'P';
        case BR: case WR: return 'R';
        case BN: case WN: return 'N';
        case BB: case WB: return 'B';
        case BQ: case WQ: return 'Q';
        case BK: case WK: return 'K';
        case BC: case WC: return 'C';
        default: return ' ';
    }
}

inline string pieceToString(int piece) {
    if (piece == EMPTY) return "__";
    char color = (piece >= WP) ? 'w' : 'b';
    char type = getPieceType(piece);
    return string(1, color) + string(1, type);
}

inline int stringToPiece(const string& str) {
    if (str == "__") return EMPTY;
    char color = str[0];
    char type = str[1];
    int base = (color == 'w') ? WP : BP;
    switch (type) {
        case 'P': return base + 0;
        case 'R': return base + 1;
        case 'N': return base + 2;
        case 'B': return base + 3;
        case 'Q': return base + 4;
        case 'K': return base + 5;
        case 'C': return base + 6;
        default: return EMPTY;
    }
}