#pragma once

#include "common.h"
#include "Engine.h"

struct TranspositionEntry {
    double score;
    int depth;
};

class ChessAI {
private:
    static unordered_map<uint64_t, TranspositionEntry> transpositionTable;

public:
    static double scoreMaterial(const GameState& gs);
    static vector<Move> moveOrdering(vector<Move> moves);
    static pair<Move, double> findBestMoveAlphaBeta(GameState& gs, vector<Move>& validMoves, int depth = 3);
    static double alphaBeta(GameState& gs, int depth, double alpha, double beta, bool maximizingPlayer);
};