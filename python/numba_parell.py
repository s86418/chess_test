import numpy as np
from numba import njit

EMPTY = 0
wP, wR, wN, wB, wQ, wK, wC = 8, 9, 10, 11, 12, 13, 14
bP, bR, bN, bB, bQ, bK, bC = 1, 2, 3, 4, 5, 6, 7
pieceScore = {"K": 200, "Q": 4.4, "R": 5.3, "N": 2.8, "B": 3.1, "P": 1, "C": 2.6}
maxScore = 100

BOARD_HEIGHT = 9
BOARD_WIDTH = 8

def init_board():
    board = np.zeros((BOARD_HEIGHT, BOARD_WIDTH), dtype=np.int8)
    board[0] = [bR, bN, bB, bQ, bK, bB, bN, bR]
    board[1][0] = bC
    board[1][7] = bC
    board[2] = bP
    board[6] = wP
    board[7][0] = wC
    board[7][7] = wC
    board[8] = [wR, wN, wB, wQ, wK, wB, wN, wR]
    return board

@njit
def get_moves(board, row, col, white_to_move, directions, max_step, cannon=False):
    moves = []
    enemy_range = range(1, 8) if white_to_move else range(8, 15)
    for dr, dc in directions:
        jumped = False
        for i in range(1, max_step):
            r = row + dr * i
            c = col + dc * i
            if not (0 <= r < BOARD_HEIGHT and 0 <= c < BOARD_WIDTH):
                break
            target = board[r][c]
            if cannon:
                if jumped:
                    if target:
                        if target in enemy_range:
                            moves.append((row, col, r, c))
                        break
                else:
                    if target:
                        jumped = True
                    else:
                        moves.append((row, col, r, c))
            else:
                if target == EMPTY:
                    moves.append((row, col, r, c))
                elif target in enemy_range:
                    moves.append((row, col, r, c))
                    break
                else:
                    break
    return moves

@njit
def get_pawn_moves(board, row, col, white_to_move):
    moves = []
    direction = -1 if white_to_move else 1
    start_row = 6 if white_to_move else 2
    enemy_range = range(1, 8) if white_to_move else range(8, 15)
    new_row = row + direction
    if 0 <= new_row < BOARD_HEIGHT and board[new_row][col] == EMPTY:
        moves.append((row, col, new_row, col))
        if row == start_row:
            for advance in [2, 3]:
                target_row = row + direction * advance
                if 0 <= target_row < BOARD_HEIGHT and board[target_row][col] == EMPTY:
                    moves.append((row, col, target_row, col))
                else:
                    break
    for dc in [-1, 1]:
        new_col = col + dc
        if 0 <= new_col < BOARD_WIDTH and 0 <= new_row < BOARD_HEIGHT:
            target = board[new_row][new_col]
            if target in enemy_range:
                moves.append((row, col, new_row, new_col))
    return moves


@njit
def get_all_moves(board, white_to_move):
    ROOK_DIR=[(-1, 0), (1, 0), (0, -1), (0, 1)]
    BISHOP_DIR=[(-1, -1), (1, 1), (1, -1), (-1, 1)]
    QWEEN_DIR=ROOK_DIR+BISHOP_DIR
    KNIGHT_DIR=[(1, 2), (2, 1), (-1, 2), (-2, 1), (-1, -2), (-2, -1), (1, -2), (2, -1)]
    moves = []
    for r in range(BOARD_HEIGHT):
        for c in range(BOARD_WIDTH):
            piece = board[r][c]
            if piece == EMPTY:
                continue
            if (piece>7 and not white_to_move) or (piece<8 and white_to_move):
                continue
            if piece in [wP,bP]:
                moves.extend(get_pawn_moves(board, r, c, white_to_move))
            elif piece in [wR, bR]:
                moves.extend(get_moves(board, r, c, white_to_move, ROOK_DIR, BOARD_HEIGHT))
            elif piece in [wB, bB]:
                moves.extend(get_moves(board, r, c, white_to_move, BISHOP_DIR, BOARD_HEIGHT))
            elif piece in [wQ, bQ]:
                moves.extend(get_moves(board, r, c, white_to_move, QWEEN_DIR, 3))
            elif piece in [wK, bK]:
                moves.extend(get_moves(board, r, c, white_to_move, QWEEN_DIR, 2))
            elif piece in [wN, bN]:
                moves.extend(get_moves(board, r, c, white_to_move, KNIGHT_DIR, 2))
            elif piece in [wC, bC]:
                moves.extend(get_moves(board, r, c, white_to_move, ROOK_DIR, BOARD_HEIGHT, cannon=True))
    return moves

@njit
def apply_move(board, move):
    new_board = board.copy()
    sr, sc, er, ec = move
    new_board[er][ec] = board[sr][sc]
    new_board[sr][sc] = EMPTY
    return new_board

def evaluate_board(board):
    score = 0
    for r in range(BOARD_HEIGHT):
        for c in range(BOARD_WIDTH):
            piece = board[r][c]
            if piece == EMPTY:
                continue
            color = "w" if piece >= 8 else "b"
            piece_type = {
                wP: "P", wR: "R", wN: "N", wB: "B", wQ: "Q", wK: "K", wC: "C",
                bP: "P", bR: "R", bN: "N", bB: "B", bQ: "Q", bK: "K", bC: "C"
            }.get(piece, None)
            if piece_type:
                factor = 1 if color == "w" else -1
                score += pieceScore[piece_type] * factor
    return score

def alpha_beta_search(board, depth, white_to_move):
    best_score = -maxScore if white_to_move else maxScore
    best_move = None
    moves = get_all_moves(board, white_to_move)
    for move in moves:
        new_board = apply_move(board, move)
        score = alpha_beta_recursive(new_board, depth - 1, -maxScore, maxScore, not white_to_move)
        if white_to_move and score > best_score:
            best_score = score
            best_move = move
        elif not white_to_move and score < best_score:
            best_score = score
            best_move = move
    return best_move, best_score

def alpha_beta_recursive(board, depth, alpha, beta, white_to_move):
    if depth == 0:
        return evaluate_board(board)
    moves = get_all_moves(board, white_to_move)
    if not moves:
        return -maxScore if white_to_move else maxScore
    if white_to_move:
        max_eval = -maxScore
        for move in moves:
            new_board = apply_move(board, move)
            eval = alpha_beta_recursive(new_board, depth - 1, alpha, beta, False)
            max_eval = max(max_eval, eval)
            alpha = max(alpha, eval)
            if beta <= alpha:
                break
        return max_eval
    else:
        min_eval = maxScore
        for move in moves:
            new_board = apply_move(board, move)
            eval = alpha_beta_recursive(new_board, depth - 1, alpha, beta, True)
            min_eval = min(min_eval, eval)
            beta = min(beta, eval)
            if beta <= alpha:
                break
        return min_eval

def main():
    board = init_board()
    print("Generating positions, please wait...")
    best_move, score = alpha_beta_search(board, 4, True)  # 白方，深度3
    print(f"Best move: {best_move}, Score: {score}")
    if best_move:
        new_board = apply_move(board, best_move)
        print("\nBoard after best move:")
        print(new_board)

if __name__ == "__main__":
    main()
