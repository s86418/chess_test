import pygame as p
import Engine
import algorithm

WIDTH, HEIGHT = 480, 540
SQ_SIZE = 60
MAX_FPS = 15
IMAGES = {}

def loadImages():
    pieces = ['wP','wQ','wK','wB','wN','wR','wC','bP','bQ','bK','bB','bN','bR','bC']
    for piece in pieces:
        IMAGES[piece] = p.transform.scale(p.image.load(f"images/{piece}.png"), (SQ_SIZE, SQ_SIZE))

def main():
    p.init()
    screen = p.display.set_mode((WIDTH, HEIGHT))
    clock = p.time.Clock()
    gs = Engine.GameState()
    loadImages()
    
    sqSelected = playerClicks = []
    running = True
    
    while running:
        humanTurn = (gs.whiteMove and True) or (not gs.whiteMove and False)
        
        # AI move
        if not humanTurn:
            validMoves = gs.getValidMoves()
            if validMoves:
                move, score = algorithm.findBestMoveAlphaBeta(gs, validMoves, depth=4)
                gs.makeMove(move)
            else:
                print("Checkmate!")
                break
        
        # Handle events
        for e in p.event.get():
            if e.type == p.QUIT:
                running = False
            elif e.type == p.MOUSEBUTTONDOWN and humanTurn:
                location = p.mouse.get_pos()
                col, row = location[0]//SQ_SIZE, location[1]//SQ_SIZE
                
                if sqSelected == (row, col):
                    sqSelected = playerClicks = []
                else:
                    sqSelected = (row, col)
                    playerClicks.append(sqSelected)
                
                if len(playerClicks) == 2:
                    move = Engine.Move(playerClicks[0], playerClicks[1], gs.Board)
                    validMoves = gs.getValidMoves(playerClicks[0])
                    if move in validMoves:
                        gs.makeMove(move)
                        sqSelected = playerClicks = []
                    else:
                        playerClicks = [sqSelected]
        
        drawGameState(screen, gs, clock)

def drawGameState(screen, gs, clock):
    # Draw board
    colors = [p.Color("white"), p.Color("gray")]
    for r in range(9):
        for c in range(8):
            color = colors[(r+c)%2]
            p.draw.rect(screen, color, p.Rect(c*SQ_SIZE, r*SQ_SIZE, SQ_SIZE, SQ_SIZE))
    
    # Draw pieces
    for r in range(9):
        for c in range(8):
            piece = gs.Board[r][c]
            if piece != '__':
                screen.blit(IMAGES[piece], p.Rect(c*SQ_SIZE, r*SQ_SIZE, SQ_SIZE, SQ_SIZE))
    
    clock.tick(MAX_FPS)
    p.display.flip()

if __name__ == "__main__":
    main()
