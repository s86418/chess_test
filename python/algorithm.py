import random
from Engine import pieceScore
maxScore = 100
transposition_table = {}  # 轉置表快取

def scoreMaterial(gs):
    return gs.materialScore

def moveOrdering(moves):
    def mvv_lva_score(move):
        if move.pieceCaptured != "__":
            victim_value = pieceScore[move.pieceCaptured[1]]
            attacker_value = pieceScore[move.pieceMoved[1]]
            return victim_value * 1.01 - attacker_value
        else:
            return 0
    return sorted(moves, key=mvv_lva_score, reverse=True)

def findBestMoveAlphaBeta(gs, validMoves, depth=3):
    global transposition_table
    transposition_table = {}  # 清空轉置表
    alpha = -maxScore
    beta = maxScore 
    maximizingPlayer = gs.whiteMove  
    bestMove = None
    bestScore = -maxScore if maximizingPlayer else maxScore
    validMoves = moveOrdering(validMoves)
    for move in validMoves:
        gs.makeMove(move)
        score = alphaBeta(gs, depth - 1, alpha, beta, not maximizingPlayer)
        gs.undoMove(changeTurn=True)
        if maximizingPlayer:
            if score > bestScore:
                bestScore = score
                bestMove = move
            alpha = max(alpha, bestScore)
        else:
            if score < bestScore:
                bestScore = score
                bestMove = move
            beta = min(beta, bestScore)
        if beta <= alpha:
            break
    return bestMove, bestScore

def alphaBeta(gs, depth, alpha, beta, maximizingPlayer):
    key = gs.zobristHash
    if key in transposition_table:
        entry = transposition_table[key]
        if entry["depth"] >= depth:
            return entry["score"]
    if depth == 0:
        score = scoreMaterial(gs)
        transposition_table[key] = {"score": score, "depth": depth}
        return score
    validMoves = gs.getValidMoves()
    if not validMoves:
        return -maxScore
    validMoves = moveOrdering(validMoves)
    step_score = len(validMoves) * 0.01
    if maximizingPlayer:
        maxEval = -maxScore
        for move in validMoves:
            gs.makeMove(move)
            eval = alphaBeta(gs, depth - 1, alpha, beta, False) + step_score
            gs.undoMove(changeTurn=True)
            maxEval = max(maxEval, eval)
            alpha = max(alpha, eval)
            if beta <= alpha:
                break
        transposition_table[key] = {"score": maxEval, "depth": depth}
        return maxEval
    else:  # 黑方
        minEval = maxScore
        for move in validMoves:
            gs.makeMove(move)
            eval = alphaBeta(gs, depth - 1, alpha, beta, True) - step_score
            gs.undoMove(changeTurn=True)
            minEval = min(minEval, eval)
            beta = min(beta, eval)
            if beta <= alpha:
                break
        transposition_table[key] = {"score": minEval, "depth": depth}
        return minEval
    