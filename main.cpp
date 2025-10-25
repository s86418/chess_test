#include <SFML/Graphics.hpp>
#include "Engine.h"
#include "algorithm.h"

const int WIDTH = 640;
const int HEIGHT = 720;
const int SQ_SIZE = 80;
const int MAX_FPS = 15;

class ChessGame {
private:
    sf::RenderWindow window;
    GameState gs;
    unordered_map<string, sf::Texture> pieceTextures;
    vector<sf::Sprite> pieceSprites;
    Position sqSelected;
    vector<Position> playerClicks;
    bool running;

public:
    ChessGame() : window(sf::VideoMode(WIDTH, HEIGHT), "Chess Game"),
                  sqSelected(-1, -1), running(true) {
        window.setFramerateLimit(MAX_FPS);
        loadImages();
    }

    void loadImages() {
        vector<string> pieces = {"wP", "wQ", "wK", "wB", "wN", "wR", "wC",
                                "bP", "bQ", "bK", "bB", "bN", "bR", "bC"};

        for (const string& piece : pieces) {
            sf::Texture texture;
            if (texture.loadFromFile("images/" + piece + ".png")) {
                pieceTextures[piece] = texture;
            }
        }
    }

    void run() {
        while (running && window.isOpen()) {
            handleEvents();
            drawGameState();

            bool humanTurn = (gs.isWhiteToMove() && true) || (!gs.isWhiteToMove() && false);

            // AI move
            if (!humanTurn) {
                vector<Move> validMoves = gs.getValidMoves();
                if (!validMoves.empty()) {
                    auto [move, score] = ChessAI::findBestMoveAlphaBeta(gs, validMoves, 4);
                    gs.makeMove(move);
                } else {
                    cout << "Checkmate!" << endl;
                    running = false;
                }
            }

        }
    }

private:
    void handleEvents() {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
                running = false;
            } else if (event.type == sf::Event::MouseButtonPressed) {
                bool humanTurn = (gs.isWhiteToMove() && true) || (!gs.isWhiteToMove() && false);
                if (humanTurn) {
                    handleMouseClick(event.mouseButton.x, event.mouseButton.y);
                }
            }
        }
    }

    void handleMouseClick(int x, int y) {
        int col = x / SQ_SIZE;
        int row = y / SQ_SIZE;

        if (row < 0 || row >= BOARD_HEIGHT || col < 0 || col >= BOARD_WIDTH) {
            return;
        }

        Position clickedPos(row, col);

        if (sqSelected == clickedPos) {
            sqSelected = Position(-1, -1);
            playerClicks.clear();
        } else {
            sqSelected = clickedPos;
            playerClicks.push_back(sqSelected);
        }

        if (playerClicks.size() == 2) {
            Move move(playerClicks[0], playerClicks[1], gs.getBoard());
            vector<Move> validMoves = gs.getValidMoves(playerClicks[0]);

            bool validMove = false;
            for (const Move& vm : validMoves) {
                if (vm == move) {
                    validMove = true;
                    break;
                }
            }

            if (validMove) {
                gs.makeMove(move);
                sqSelected = Position(-1, -1);
                playerClicks.clear();
            } else {
                playerClicks = {sqSelected};
            }
        }
    }

    void drawGameState() {
        window.clear();
        drawBoard();
        drawPieces();
        window.display();
    }

    void drawBoard() {
        sf::Color colors[2] = {sf::Color::White, sf::Color(128, 128, 128)};

        for (int r = 0; r < BOARD_HEIGHT; ++r) {
            for (int c = 0; c < BOARD_WIDTH; ++c) {
                sf::Color color = colors[(r + c) % 2];
                sf::RectangleShape square(sf::Vector2f(SQ_SIZE, SQ_SIZE));
                square.setPosition(c * SQ_SIZE, r * SQ_SIZE);
                square.setFillColor(color);
                window.draw(square);
            }
        }
    }

    void drawPieces() {
        const vector<vector<int>>& board = gs.getBoard();

        for (int r = 0; r < BOARD_HEIGHT; ++r) {
            for (int c = 0; c < BOARD_WIDTH; ++c) {
                int piece = board[r][c];
                if (piece != EMPTY) {
                    string pieceStr = pieceToString(piece);

                    if (pieceTextures.find(pieceStr) != pieceTextures.end()) {
                        sf::Sprite sprite;
                        sprite.setTexture(pieceTextures[pieceStr]);
                        sprite.setPosition(c * SQ_SIZE, r * SQ_SIZE);

                        // Scale to fit square size
                        sf::Vector2u textureSize = pieceTextures[pieceStr].getSize();
                        sprite.setScale(
                            (float)SQ_SIZE / textureSize.x,
                            (float)SQ_SIZE / textureSize.y
                        );

                        window.draw(sprite);
                    }
                }
            }
        }
    }
};

int main() {
    ChessGame game;
    game.run();
    return 0;
}
