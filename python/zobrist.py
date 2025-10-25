import random

PIECES = ['wP', 'wR', 'wN', 'wB', 'wQ', 'wK','wC',
          'bP', 'bR', 'bN', 'bB', 'bQ', 'bK','bC']

ZOBRIST_TABLE = {}
ZOBRIST_WHITE_MOVE = random.getrandbits(64)

for row in range(9):
    for col in range(8):
        for piece in PIECES:
            ZOBRIST_TABLE[(row, col, piece)] = random.getrandbits(64)

def generate_initial_hash(board, whiteMove):
    hash_value = 0
    for r in range(9):
        for c in range(8):
            piece = board[r][c]
            if piece != "__":
                hash_value ^= ZOBRIST_TABLE[(r, c, piece)]
    if whiteMove:
        hash_value ^= ZOBRIST_WHITE_MOVE
    return hash_value

def update_hash(hash_value, move):
    r1, c1 = move.startRow, move.startCol
    r2, c2 = move.endRow, move.endCol
    moved_piece = move.pieceMoved
    captured_piece = move.pieceCaptured
    hash_value ^= ZOBRIST_TABLE[(r1, c1, moved_piece)]
    hash_value ^= ZOBRIST_TABLE[(r2, c2, moved_piece)]
    if captured_piece != "__":
        hash_value ^= ZOBRIST_TABLE[(r2, c2, captured_piece)]
    hash_value ^= ZOBRIST_WHITE_MOVE
    return hash_value