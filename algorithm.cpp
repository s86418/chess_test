#include "algorithm.h"
#include <random>

// Initialize static transposition table
unordered_map<uint64_t, TranspositionEntry> ChessAI::transpositionTable;

double ChessAI::scoreMaterial(const GameState& gs) {
    return gs.getMaterialScore();
}

vector<Move> ChessAI::moveOrdering(vector<Move> moves) {
    // MVV-LVA (Most Valuable Victim - Least Valuable Attacker) ordering
    sort(moves.begin(), moves.end(), [](const Move& a, const Move& b) {
        auto mvvLvaScore = [](const Move& move) -> double {
            if (move.pieceCaptured != EMPTY) {
                char victimType = getPieceType(move.pieceCaptured);
                char attackerType = getPieceType(move.pieceMoved);
                double victimValue = PIECE_SCORES.at(victimType);
                double attackerValue = PIECE_SCORES.at(attackerType);
                return victimValue * 1.01 - attackerValue;
            }
            return 0.0;
        };
        return mvvLvaScore(a) > mvvLvaScore(b);
    });
    return moves;
}

pair<Move, double> ChessAI::findBestMoveAlphaBeta(GameState& gs, vector<Move>& validMoves, int depth) {
    transpositionTable.clear();

    double alpha = -MAX_SCORE;
    double beta = MAX_SCORE;
    bool maximizingPlayer = gs.isWhiteToMove();
    Move bestMove;
    double bestScore = maximizingPlayer ? -MAX_SCORE : MAX_SCORE;

    validMoves = moveOrdering(validMoves);

    for (Move& move : validMoves) {
        gs.makeMove(move);
        double score = alphaBeta(gs, depth - 1, alpha, beta, !maximizingPlayer);
        gs.undoMove(true);

        if (maximizingPlayer) {
            if (score > bestScore) {
                bestScore = score;
                bestMove = move;
            }
            alpha = max(alpha, bestScore);
        } else {
            if (score < bestScore) {
                bestScore = score;
                bestMove = move;
            }
            beta = min(beta, bestScore);
        }

        if (beta <= alpha) {
            break;
        }
    }

    return make_pair(bestMove, bestScore);
}

double ChessAI::alphaBeta(GameState& gs, int depth, double alpha, double beta, bool maximizingPlayer) {
    uint64_t key = gs.getZobristHash();

    // Check transposition table
    auto it = transpositionTable.find(key);
    if (it != transpositionTable.end() && it->second.depth >= depth) {
        return it->second.score;
    }

    // Base case: maximum depth reached
    if (depth == 0) {
        double score = scoreMaterial(gs);
        transpositionTable[key] = {score, depth};
        return score;
    }

    vector<Move> validMoves = gs.getValidMoves();

    // Game over check
    if (validMoves.empty()) {
        double score = -MAX_SCORE;
        transpositionTable[key] = {score, depth};
        return score;
    }

    validMoves = moveOrdering(validMoves);
    double stepScore = validMoves.size() * 0.01;

    if (maximizingPlayer) {
        double maxEval = -MAX_SCORE;
        for (Move& move : validMoves) {
            gs.makeMove(move);
            double eval = alphaBeta(gs, depth - 1, alpha, beta, false) + stepScore;
            gs.undoMove(true);

            maxEval = max(maxEval, eval);
            alpha = max(alpha, eval);

            if (beta <= alpha) {
                break; // Alpha-beta pruning
            }
        }
        transpositionTable[key] = {maxEval, depth};
        return maxEval;
    } else {
        double minEval = MAX_SCORE;
        for (Move& move : validMoves) {
            gs.makeMove(move);
            double eval = alphaBeta(gs, depth - 1, alpha, beta, true) - stepScore;
            gs.undoMove(true);

            minEval = min(minEval, eval);
            beta = min(beta, eval);

            if (beta <= alpha) {
                break; // Alpha-beta pruning
            }
        }
        transpositionTable[key] = {minEval, depth};
        return minEval;
    }
}