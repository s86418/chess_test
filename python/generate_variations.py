import numpy as np
from concurrent.futures import ThreadPoolExecutor, as_completed
from Engine import GameState

def board_to_array(board):
    piece_map = {
        "__": 0,
        "bP": 1, "bR": 2, "bN": 3, "bB": 4, "bQ": 5, "bK": 6, "bC": 7,
        "wP": 8, "wR": 9, "wN": 10, "wB": 11, "wQ": 12, "wK": 13, "wC": 14
    }
    return np.array([[piece_map.get(cell, -1) for cell in row] for row in board], dtype=np.int8)

def generate_positions_from_path(move_sequence, depth):
    gs = GameState()
    for move in move_sequence:
        gs.makeMove(move)

    return generate_positions(gs, depth)

def generate_positions(gs, depth):
    positions = []
    if depth == 0:
        positions.append(board_to_array(gs.Board))
        return positions

    moves = gs.getValidMoves()
    for move in moves:
        gs.makeMove(move)
        positions.extend(generate_positions(gs, depth - 1))
        gs.undoMove()
    return positions

def get_move_sequences(gs, depth):
    if depth == 0:
        return [[]]

    sequences = []
    moves = gs.getValidMoves()
    for move in moves:
        gs.makeMove(move)
        for subseq in get_move_sequences(gs, depth - 1):
            sequences.append([move] + subseq)
        gs.undoMove()
    return sequences

def main():
    total_depth = 2       
    parallel_depth = 1    

    gs = GameState()
    move_sequences = get_move_sequences(gs, parallel_depth)
    print(f"Total parallel tasks: {len(move_sequences)}")

    positions = []

    with ThreadPoolExecutor() as executor:
        futures = [executor.submit(generate_positions_from_path, seq, total_depth - parallel_depth)
                   for seq in move_sequences]

        for future in as_completed(futures):
            positions.extend(future.result())

    positions_np = np.array(positions)
    print(f"Total positions generated: {len(positions_np)}")
    np.save("chess_positions.npy", positions_np)
    print("Saved as chess_positions.npy")

    # 測試載入前 5 個
    loaded = np.load("chess_positions.npy")
    for i, board in enumerate(loaded[:5]):
        print(f"\nBoard {i+1}:")
        print(board)

if __name__ == "__main__":
    main()
