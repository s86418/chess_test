#include "zobrist.h"
#include "Engine.h"
#include <random>

// Static member definitions
unordered_map<string, uint64_t> ZobristHash::zobristTable;
uint64_t ZobristHash::zobristWhiteMove = 0;
bool ZobristHash::initialized = false;

void ZobristHash::initialize() {
    if (initialized) return;

    random_device rd;
    mt19937_64 gen(rd());
    uniform_int_distribution<uint64_t> dis;

    // Initialize random values for each piece at each position
    vector<string> pieces = {"wP", "wR", "wN", "wB", "wQ", "wK", "wC",
                           "bP", "bR", "bN", "bB", "bQ", "bK", "bC"};

    for (int row = 0; row < BOARD_HEIGHT; row++) {
        for (int col = 0; col < BOARD_WIDTH; col++) {
            for (const string& piece : pieces) {
                string key = to_string(row) + "," + to_string(col) + "," + piece;
                zobristTable[key] = dis(gen);
            }
        }
    }

    zobristWhiteMove = dis(gen);
    initialized = true;
}

uint64_t ZobristHash::generateInitialHash(const vector<vector<int>>& board, bool whiteToMove) {
    initialize();

    uint64_t hashValue = 0;

    for (int r = 0; r < BOARD_HEIGHT; r++) {
        for (int c = 0; c < BOARD_WIDTH; c++) {
            int piece = board[r][c];
            if (piece != EMPTY) {
                string pieceStr = pieceToString(piece);
                string key = to_string(r) + "," + to_string(c) + "," + pieceStr;
                hashValue ^= zobristTable[key];
            }
        }
    }

    if (whiteToMove) {
        hashValue ^= zobristWhiteMove;
    }

    return hashValue;
}

uint64_t ZobristHash::updateHash(uint64_t currentHash, const Move& move) {
    initialize();

    uint64_t hashValue = currentHash;

    // Remove piece from start position
    string movedPieceStr = pieceToString(move.pieceMoved);
    string startKey = to_string(move.startRow) + "," + to_string(move.startCol) + "," + movedPieceStr;
    hashValue ^= zobristTable[startKey];

    // Add piece to end position
    string endKey = to_string(move.endRow) + "," + to_string(move.endCol) + "," + movedPieceStr;
    hashValue ^= zobristTable[endKey];

    // Remove captured piece if any
    if (move.pieceCaptured != EMPTY) {
        string capturedPieceStr = pieceToString(move.pieceCaptured);
        string capturedKey = to_string(move.endRow) + "," + to_string(move.endCol) + "," + capturedPieceStr;
        hashValue ^= zobristTable[capturedKey];
    }

    // Toggle turn
    hashValue ^= zobristWhiteMove;

    return hashValue;
}

// Global helper functions for Engine.cpp
uint64_t generateInitialHash(const vector<vector<int>>& board, bool whiteToMove) {
    return ZobristHash::generateInitialHash(board, whiteToMove);
}

uint64_t updateHash(uint64_t currentHash, const Move& move) {
    return ZobristHash::updateHash(currentHash, move);
}