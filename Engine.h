#pragma once

#include "common.h"
#include "zobrist.h"

class Move {
public:
    int startRow, startCol, endRow, endCol;
    int pieceMoved, pieceCaptured;
    bool isPawnPromotion;
    int moveID;

    Move();
    Move(Position start, Position end, const vector<vector<int>>& board);

    bool operator==(const Move& other) const;

    static void initializeMaps();
};

class GameState {
private:
    vector<vector<int>> board;
    bool whiteToMove;
    vector<Move> moveLog;
    Position whiteKingLocation;
    Position blackKingLocation;
    unordered_map<int, int> pieceStatus;
    double materialScore;
    uint64_t zobristHash;

    void initializeBoard();
    void initializePieceStatus();
    double calcMaterialScore();

public:
    GameState();

    // Getters
    const vector<vector<int>>& getBoard() const { return board; }
    bool isWhiteToMove() const { return whiteToMove; }
    const vector<Move>& getMoveLog() const { return moveLog; }
    double getMaterialScore() const { return materialScore; }
    uint64_t getZobristHash() const { return zobristHash; }

    // Game operations
    void makeMove(const Move& move, bool changeTurn = true);
    void undoMove(bool changeTurn = false);

    // Move generation
    vector<Move> getValidMoves(Position startSq = Position(-1, -1));
    bool isCheck();
    bool squareUnderAttack(Position location);
    vector<Move> getAllPossibleMoves(Position startSq = Position(-1, -1));
    void getPieceMoves(int row, int col, vector<Move>& moves);

    // Individual piece move generation
    void getPawnMoves(int row, int col, vector<Move>& moves);
    void getRookMoves(int row, int col, vector<Move>& moves);
    void getQueenMoves(int row, int col, vector<Move>& moves);
    void getBishopMoves(int row, int col, vector<Move>& moves);
    void getKingMoves(int row, int col, vector<Move>& moves);
    void getKnightMoves(int row, int col, vector<Move>& moves);
    void getCannonMoves(int row, int col, vector<Move>& moves);

    // Helper method
    void genCommonMoves(int row, int col, vector<Move>& moves,
                      const vector<pair<int, int>>& directions, int maxSteps);
};