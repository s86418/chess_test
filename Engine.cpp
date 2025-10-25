#include "Engine.h"

// Move class implementation
Move::Move() : startRow(0), startCol(0), endRow(0), endCol(0),
               pieceMoved(EMPTY), pieceCaptured(EMPTY), isPawnPromotion(false), moveID(0) {}

Move::Move(Position start, Position end, const vector<vector<int>>& board)
    : startRow(start.row), startCol(start.col), endRow(end.row), endCol(end.col) {
    pieceMoved = board[startRow][startCol];
    pieceCaptured = board[endRow][endCol];
    isPawnPromotion = ((pieceMoved == WP && endRow == 0) || (pieceMoved == BP && endRow == 8));
    moveID = 1000 * startRow + 100 * startCol + 10 * endRow + endCol;
}

bool Move::operator==(const Move& other) const {
    return moveID == other.moveID;
}

void Move::initializeMaps() {
    // Maps are already initialized as static members
}

// GameState class implementation
GameState::GameState() {
    initializeBoard();
    whiteToMove = true;
    whiteKingLocation = Position(8, 4);
    blackKingLocation = Position(0, 4);
    initializePieceStatus();
    materialScore = calcMaterialScore();
    zobristHash = generateInitialHash(board, whiteToMove);
}

void GameState::initializeBoard() {
    board = {
        {BR, BN, BB, BQ, BK, BB, BN, BR},
        {BC, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, BC},
        {BP, BP, BP, BP, BP, BP, BP, BP},
        {EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY},
        {EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY},
        {EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY},
        {WP, WP, WP, WP, WP, WP, WP, WP},
        {WC, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, EMPTY, WC},
        {WR, WN, WB, WQ, WK, WB, WN, WR}
    };
}

void GameState::initializePieceStatus() {
    pieceStatus = {
        {WK, 1}, {WQ, 1}, {WR, 2}, {WB, 2}, {WN, 2}, {WC, 2}, {WP, 8},
        {BK, 1}, {BQ, 1}, {BR, 2}, {BB, 2}, {BN, 2}, {BC, 2}, {BP, 8}
    };
}

double GameState::calcMaterialScore() {
    double score = 0.0;
    for (const auto& [piece, count] : pieceStatus) {
        double factor = (piece >= WP) ? 1.0 : -1.0;
        char pieceType = getPieceType(piece);
        score += count * PIECE_SCORES.at(pieceType) * factor;
    }
    return score;
}

void GameState::makeMove(const Move& move, bool changeTurn) {
    board[move.startRow][move.startCol] = EMPTY;

    if (move.pieceCaptured != EMPTY) {
        double factor = (move.pieceCaptured >= WP) ? -1.0 : 1.0;
        char capturedType = getPieceType(move.pieceCaptured);
        materialScore += PIECE_SCORES.at(capturedType) * factor;
        pieceStatus[move.pieceCaptured]--;
    }

    if (move.isPawnPromotion) {
        int promotedPiece = (move.pieceMoved == WP) ? WQ : BQ;
        board[move.endRow][move.endCol] = promotedPiece;
        pieceStatus[move.pieceMoved]--;
        pieceStatus[promotedPiece]++;

        double factor = (promotedPiece >= WP) ? 1.0 : -1.0;
        materialScore -= PIECE_SCORES.at('P') * factor;
        materialScore += PIECE_SCORES.at('Q') * factor;
    } else {
        board[move.endRow][move.endCol] = move.pieceMoved;
    }

    moveLog.push_back(move);

    if (changeTurn) {
        whiteToMove = !whiteToMove;
    }

    zobristHash = updateHash(zobristHash, move);

    if (move.pieceMoved == WK) {
        whiteKingLocation = Position(move.endRow, move.endCol);
    } else if (move.pieceMoved == BK) {
        blackKingLocation = Position(move.endRow, move.endCol);
    }
}

void GameState::undoMove(bool changeTurn) {
    if (!moveLog.empty()) {
        Move move = moveLog.back();
        moveLog.pop_back();

        board[move.startRow][move.startCol] = move.pieceMoved;

        if (move.isPawnPromotion) {
            int promotedPiece = (move.pieceMoved == WP) ? WQ : BQ;
            pieceStatus[promotedPiece]--;
            pieceStatus[move.pieceMoved]++;

            double factor = (promotedPiece >= WP) ? 1.0 : -1.0;
            materialScore -= PIECE_SCORES.at('Q') * factor;
            materialScore += PIECE_SCORES.at('P') * factor;
        }

        board[move.endRow][move.endCol] = move.pieceCaptured;

        if (move.pieceCaptured != EMPTY) {
            double factor = (move.pieceCaptured >= WP) ? 1.0 : -1.0;
            char capturedType = getPieceType(move.pieceCaptured);
            materialScore += PIECE_SCORES.at(capturedType) * factor;
            pieceStatus[move.pieceCaptured]++;
        }

        zobristHash = updateHash(zobristHash, move);

        if (move.pieceMoved == WK) {
            whiteKingLocation = Position(move.startRow, move.startCol);
        } else if (move.pieceMoved == BK) {
            blackKingLocation = Position(move.startRow, move.startCol);
        }

        if (changeTurn) {
            whiteToMove = !whiteToMove;
        }
    }
}

vector<Move> GameState::getValidMoves(Position startSq) {
    vector<Move> moves = getAllPossibleMoves(startSq);

    for (int i = moves.size() - 1; i >= 0; i--) {
        makeMove(moves[i], false);
        if (isCheck()) {
            moves.erase(moves.begin() + i);
        }
        undoMove();
    }

    return moves;
}

bool GameState::isCheck() {
    Position kingLoc = whiteToMove ? whiteKingLocation : blackKingLocation;
    return squareUnderAttack(kingLoc);
}

bool GameState::squareUnderAttack(Position location) {
    whiteToMove = !whiteToMove;
    vector<Move> oppMoves = getAllPossibleMoves();
    whiteToMove = !whiteToMove;

    for (const Move& move : oppMoves) {
        if (move.endRow == location.row && move.endCol == location.col) {
            return true;
        }
    }
    return false;
}

vector<Move> GameState::getAllPossibleMoves(Position startSq) {
    vector<Move> moves;

    if (startSq.row != -1 && startSq.col != -1) {
        getPieceMoves(startSq.row, startSq.col, moves);
    } else {
        for (int r = 0; r < BOARD_HEIGHT; r++) {
            for (int c = 0; c < BOARD_WIDTH; c++) {
                getPieceMoves(r, c, moves);
            }
        }
    }

    return moves;
}

void GameState::getPieceMoves(int row, int col, vector<Move>& moves) {
    int piece = board[row][col];
    if (piece == EMPTY || (piece >= WP) != whiteToMove) {
        return;
    }

    char pieceType = getPieceType(piece);
    switch (pieceType) {
        case 'P': getPawnMoves(row, col, moves); break;
        case 'R': getRookMoves(row, col, moves); break;
        case 'Q': getQueenMoves(row, col, moves); break;
        case 'K': getKingMoves(row, col, moves); break;
        case 'N': getKnightMoves(row, col, moves); break;
        case 'B': getBishopMoves(row, col, moves); break;
        case 'C': getCannonMoves(row, col, moves); break;
    }
}

void GameState::getPawnMoves(int row, int col, vector<Move>& moves) {
    int direction = whiteToMove ? -1 : 1;
    int startRow = whiteToMove ? 6 : 2;
    Color enemyColor = whiteToMove ? Color::BLACK : Color::WHITE;

    // Forward move
    if (row + direction >= 0 && row + direction < BOARD_HEIGHT && board[row + direction][col] == EMPTY) {
        moves.push_back(Move(Position(row, col), Position(row + direction, col), board));

        // Double move from start
        if (row == startRow) {
            for (int advance = 2; advance <= 3; advance++) {
                if (row + advance * direction >= 0 && row + advance * direction < BOARD_HEIGHT &&
                    board[row + advance * direction][col] == EMPTY) {
                    moves.push_back(Move(Position(row, col), Position(row + advance * direction, col), board));
                } else {
                    break;
                }
            }
        }
    }

    // Diagonal captures
    for (int dc : {-1, 1}) {
        int endCol = col + dc;
        int endRow = row + direction;
        if (endRow >= 0 && endRow < BOARD_HEIGHT && endCol >= 0 && endCol < BOARD_WIDTH) {
            int target = board[endRow][endCol];
            if (target != EMPTY && getPieceColor(target) == enemyColor) {
                moves.push_back(Move(Position(row, col), Position(endRow, endCol), board));
            }
        }
    }
}

void GameState::getRookMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    genCommonMoves(row, col, moves, directions, BOARD_HEIGHT);
}

void GameState::getQueenMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1},
                                       {-1, -1}, {1, 1}, {-1, 1}, {1, -1}};
    genCommonMoves(row, col, moves, directions, 3);
}

void GameState::getBishopMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{-1, -1}, {1, 1}, {-1, 1}, {1, -1}};
    genCommonMoves(row, col, moves, directions, BOARD_WIDTH);
}

void GameState::getKingMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1},
                                       {-1, -1}, {1, 1}, {-1, 1}, {1, -1}};
    genCommonMoves(row, col, moves, directions, 2);
}

void GameState::getKnightMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{1, 2}, {2, 1}, {-1, 2}, {-2, 1},
                                       {-1, -2}, {-2, -1}, {1, -2}, {2, -1}};
    genCommonMoves(row, col, moves, directions, 2);
}

void GameState::getCannonMoves(int row, int col, vector<Move>& moves) {
    vector<pair<int, int>> directions = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    Color enemyColor = whiteToMove ? Color::BLACK : Color::WHITE;

    for (const auto& d : directions) {
        bool hasJumped = false;
        for (int i = 1; i < BOARD_HEIGHT; i++) {
            int endRow = row + d.first * i;
            int endCol = col + d.second * i;

            if (endRow < 0 || endRow >= BOARD_HEIGHT || endCol < 0 || endCol >= BOARD_WIDTH) {
                break;
            }

            if (!hasJumped) {
                if (board[endRow][endCol] == EMPTY) {
                    moves.push_back(Move(Position(row, col), Position(endRow, endCol), board));
                } else {
                    hasJumped = true;
                }
            } else {
                int target = board[endRow][endCol];
                if (target != EMPTY) {
                    if (getPieceColor(target) == enemyColor) {
                        moves.push_back(Move(Position(row, col), Position(endRow, endCol), board));
                    }
                    break;
                }
            }
        }
    }
}

void GameState::genCommonMoves(int row, int col, vector<Move>& moves,
                              const vector<pair<int, int>>& directions, int maxSteps) {
    Color enemyColor = whiteToMove ? Color::BLACK : Color::WHITE;

    for (const auto& d : directions) {
        for (int i = 1; i < maxSteps; i++) {
            int endRow = row + d.first * i;
            int endCol = col + d.second * i;

            if (endRow < 0 || endRow >= BOARD_HEIGHT || endCol < 0 || endCol >= BOARD_WIDTH) {
                break;
            }

            int endPiece = board[endRow][endCol];
            if (endPiece == EMPTY) {
                moves.push_back(Move(Position(row, col), Position(endRow, endCol), board));
            } else if (getPieceColor(endPiece) == enemyColor) {
                moves.push_back(Move(Position(row, col), Position(endRow, endCol), board));
                break;
            } else {
                break;
            }
        }
    }
}