#pragma once

#include "common.h"

class Move;

class ZobristHash {
private:
    static unordered_map<string, uint64_t> zobristTable;
    static uint64_t zobristWhiteMove;
    static bool initialized;

public:
    static void initialize();
    static uint64_t generateInitialHash(const vector<vector<int>>& board, bool whiteToMove);
    static uint64_t updateHash(uint64_t currentHash, const Move& move);
};

// Global helper functions
uint64_t generateInitialHash(const vector<vector<int>>& board, bool whiteToMove);
uint64_t updateHash(uint64_t currentHash, const Move& move);