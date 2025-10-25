pieceScore = {"K": 200, "Q": 4.4, "R": 5.3, "N": 2.8, "B": 3.1, "P": 1, "C": 2.6}
from zobrist import generate_initial_hash
from zobrist import update_hash
class GameState():
    def __init__(self):
        global pieceScore
        self.dimension = 8
        self.h_dim = 9
        self.Board = [
            ["bR", "bN", "bB", "bQ", "bK", "bB", "bN", "bR"],
            ["bC", "__", "__", "__", "__", "__", "__", "bC"],
            ["bP"] * self.dimension,
            ["__"] * self.dimension,
            ["__"] * self.dimension,
            ["__"] * self.dimension,
            ["wP"] * self.dimension,
            ["wC", "__", "__", "__", "__", "__", "__", "wC"],
            ["wR", "wN", "wB", "wQ", "wK", "wB", "wN", "wR"],
        ]
        self.whiteMove = True
        self.moveLog = []
        self.whiteKingLocation = (7, 4)
        self.blackKingLocation = (0, 4)
        self.pieceStatus = {
            "wK":1, "wQ":1, "wR":2, "wB":2, "wN":2, "wC":2, "wP":8,
            "bK":1, "bQ":1, "bR":2, "bB":2, "bN":2, "bC":2, "bP":8,
        }
        self.materialScore = self.calcMaterialScore()
        self.zobristHash = generate_initial_hash(self.Board, self.whiteMove)

    def calcMaterialScore(self):
        score = 0
        for piece, count in self.pieceStatus.items():
            factor = 1 if piece[0] == 'w' else -1
            piece_type = piece[1]
            score += count * pieceScore[piece_type] * factor
        return score

    def makeMove(self, move, changeTurn=True):
        self.Board[move.startRow][move.startCol] = '__'
        if move.pieceCaptured != "__":
            captured_piece = move.pieceCaptured
            factor = -1 if captured_piece[0] == 'w' else 1
            self.materialScore += pieceScore[captured_piece[1]] * factor
            self.pieceStatus[captured_piece] -= 1
        if move.isPawnPromotion:
            promotedPiece = move.pieceMoved[0] + 'Q'  # 升為皇后
            self.Board[move.endRow][move.endCol] = promotedPiece
            self.pieceStatus[move.pieceMoved] -= 1
            self.pieceStatus[promotedPiece] += 1
            factor = 1 if promotedPiece[0] == 'w' else -1
            self.materialScore -= pieceScore['P'] * factor
            self.materialScore += pieceScore['Q'] * factor
            move.pieceMoved = promotedPiece
        else:
            self.Board[move.endRow][move.endCol] = move.pieceMoved

        self.moveLog.append(move)
        if changeTurn:
            self.whiteMove = not self.whiteMove
        self.zobristHash = update_hash(self.zobristHash, move)
        if move.pieceMoved == "wK":
            self.whiteKingLocation = (move.endRow, move.endCol)
        elif move.pieceMoved == "bK":
            self.blackKingLocation = (move.endRow, move.endCol)

    def undoMove(self, changeTurn=False):
        if self.moveLog:
            move = self.moveLog.pop()
            self.Board[move.startRow][move.startCol] = move.pieceMoved
            if move.isPawnPromotion:
                promotedPiece = move.pieceMoved[0] + 'Q'
                self.pieceStatus[promotedPiece] -= 1
                self.pieceStatus[move.pieceMoved] += 1
                factor = 1 if promotedPiece[0] == 'w' else -1
                self.materialScore -= pieceScore['Q'] * factor
                self.materialScore += pieceScore['P'] * factor
                move.pieceMoved = move.pieceMoved[0] + 'P'
            self.Board[move.endRow][move.endCol] = move.pieceCaptured
            if move.pieceCaptured != "__":
                captured_piece = move.pieceCaptured
                factor = 1 if captured_piece[0] == 'w' else -1
                self.materialScore += pieceScore[captured_piece[1]] * factor
                self.pieceStatus[captured_piece] += 1
            self.zobristHash = update_hash(self.zobristHash, move)
            if move.pieceMoved == "wK":
                self.whiteKingLocation = (move.startRow, move.startCol)
            elif move.pieceMoved == "bK":
                self.blackKingLocation = (move.startRow, move.startCol)
            if changeTurn:
                self.whiteMove = not self.whiteMove

    def getValidMoves(self, startSq=()):
        moves = self.getAllPossibleMoves(startSq)
        for i in range(len(moves)-1, -1, -1):
            self.makeMove(moves[i], changeTurn=False)
            if self.isCheck():
                moves.remove(moves[i])
            self.undoMove()
        return moves

    def isCheck(self):
        kingLoc = self.whiteKingLocation if self.whiteMove else self.blackKingLocation
        return self.squareUnderAttack(kingLoc)

    def squareUnderAttack(self, kingLocation):
        self.whiteMove = not self.whiteMove
        oppMoves = self.getAllPossibleMoves()
        self.whiteMove = not self.whiteMove
        return any(move.endRow == kingLocation[0] and move.endCol == kingLocation[1] for move in oppMoves)

    def getAllPossibleMoves(self, startSq=()):
        moves = []
        if startSq:
            r, c = startSq
            self.getPieceMoves(r, c, moves)
        else:
            for r in range(self.h_dim):
                for c in range(self.dimension):
                    self.getPieceMoves(r, c, moves)
        return moves

    def getPieceMoves(self, r, c, moves):
        piece = self.Board[r][c]
        if piece == '__' or (piece[0] == 'w') != self.whiteMove:
            return
        pieceType = piece[1]
        if pieceType == 'P':
            self.getPawnMoves(r, c, moves)
        elif pieceType =='R':
            self.getRookMoves(r, c, moves)
        elif pieceType =='Q':
            self.getQueenMoves(r, c, moves)
        elif pieceType == 'K':
            self.getKingMoves(r, c, moves)
        elif pieceType == 'N':
            self.getKnightMoves(r, c, moves)
        elif pieceType == 'B':
            self.getBishopMoves(r, c, moves)
        elif pieceType == 'C':
            self.getCannonMoves(r, c, moves)

    def getPawnMoves(self, r, c, moves):
        direction = -1 if self.whiteMove else 1
        startRow = 6 if self.whiteMove else 2
        enemyColor = 'b' if self.whiteMove else 'w'
        
        # Forward move
        if 0 <= r + direction < self.h_dim and self.Board[r + direction][c] == "__":
            moves.append(Move((r, c), (r + direction, c), self.Board))
            # Double move from start
            if r == startRow:
                for advance in [2,3]:
                    if self.Board[r + advance*direction][c] == "__":
                        moves.append(Move((r, c), (r + advance*direction, c), self.Board))
                    else:
                        break
        # Diagonal captures
        for dc in [-1, 1]:
            endCol = c + dc
            endRow = r + direction
            if 0 <= endRow < self.h_dim and 0 <= endCol < self.dimension:
                target = self.Board[endRow][endCol]
                if target != "__" and target[0] == enemyColor:
                    moves.append(Move((r, c), (endRow, endCol), self.Board))

    def getRookMoves(self, r, c, moves):
        directions = [(-1,0), (1,0), (0,-1), (0,1)]
        self.genCommonMoves(r, c, moves, directions, self.h_dim)  

    def getQueenMoves(self, r, c, moves):
        directions = [(-1,0), (1,0), (0,-1), (0,1),(-1,-1), (1,1), (-1,1), (1,-1)]
        self.genCommonMoves(r, c, moves, directions,3)    

    def getBishopMoves(self, r, c, moves):
        directions = [(-1,-1), (1,1), (-1,1), (1,-1)]
        self.genCommonMoves(r, c, moves, directions, self.dimension)

    def getKingMoves(self, r, c, moves):
        directions = [(-1,0), (1,0), (0,-1), (0,1), (-1,-1), (1,1), (-1,1), (1,-1)]
        self.genCommonMoves(r, c, moves, directions, 2)

    def getKnightMoves(self, r, c, moves):
        directions = [(1,2), (2,1), (-1,2), (-2,1), (-1,-2), (-2,-1), (1,-2), (2,-1)]
        self.genCommonMoves(r, c, moves, directions, 2)

    def getCannonMoves(self, r, c, moves):
        directions = [(-1,0), (1,0), (0,-1), (0,1)]
        enemyColor = 'b' if self.whiteMove else 'w'
        
        for d in directions:
            hasJumped = False
            for i in range(1, self.h_dim):
                endRow, endCol = r + d[0]*i, c + d[1]*i
                if not (0 <= endRow < self.h_dim and 0 <= endCol < self.dimension):
                    break
                if not hasJumped:
                    if self.Board[endRow][endCol] == "__":
                        moves.append(Move((r, c), (endRow, endCol), self.Board))
                    else:
                        hasJumped=True
                else:
                    target = self.Board[endRow][endCol]
                    if target != "__":
                        if target[0] == enemyColor:
                            moves.append(Move((r, c), (endRow, endCol), self.Board))
                        break

    def genCommonMoves(self, r, c, moves, directions, maxSteps):
        enemyColor = "b" if self.whiteMove else "w"
        for d in directions:
            for i in range(1, maxSteps):
                endRow, endCol = r + d[0]*i, c + d[1]*i
                if not (0 <= endRow < self.h_dim and 0 <= endCol < self.dimension):
                    break
                endPiece = self.Board[endRow][endCol]
                if endPiece == "__":
                    moves.append(Move((r, c), (endRow, endCol), self.Board))
                elif endPiece[0] == enemyColor:
                    moves.append(Move((r, c), (endRow, endCol), self.Board))
                    break
                else:
                    break

class Move():
    def __init__(self, startSq, endSq, board):
        self.startRow, self.startCol = startSq
        self.endRow, self.endCol = endSq
        self.pieceMoved = board[self.startRow][self.startCol]
        self.pieceCaptured = board[self.endRow][self.endCol]
        self.isPawnPromotion = ((self.pieceMoved == "wP" and self.endRow == 0) or 
                               (self.pieceMoved == "bP" and self.endRow == 8))
        self.moveID = 1000*self.startRow + 100*self.startCol + 10*self.endRow + self.endCol

    def __eq__(self, other):
        return isinstance(other, Move) and self.moveID == other.moveID