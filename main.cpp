#include <SFML/Graphics.hpp>
#include <optional>
#include <vector>
#include <queue>
#include <cstdlib>
#include <ctime>
#include <algorithm>

using namespace std;

const int ROWS = 20;
const int COLS = 20;
const int CELL_SIZE = 30;

int playerRow = 0;
int playerCol = 0;

int enemyRow = ROWS - 1;
int enemyCol = COLS - 1;

vector<vector<bool>> walls(ROWS, vector<bool>(COLS, false));
vector<vector<bool>> swamps(ROWS, vector<bool>(COLS, false));

bool isSlowed = false;
sf::Clock slowClock;

// Directions for 8-direction movement
vector<pair<int, int>> directions = {
    {-1, 0}, {1, 0}, {0, -1}, {0, 1},   // up down left right
    {-1, -1}, {-1, 1}, {1, -1}, {1, 1}  // diagonals
};

bool isValid(int r, int c) {
    return r >= 0 && r < ROWS && c >= 0 && c < COLS && !walls[r][c];
}

void generateMap() {
    srand(time(0));

    // Clear map
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            walls[i][j] = false;
            swamps[i][j] = false;
        }
    }

    // -------------------------
    // Generate Walls (10%)
    // -------------------------
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if ((i == playerRow && j == playerCol) || (i == enemyRow && j == enemyCol))
                continue;

            if (rand() % 100 < 10) {
                walls[i][j] = true;
            }
        }
    }

    // -------------------------
    // Generate Swamp Patches
    // -------------------------
    int swampPatches = 5;

    for (int s = 0; s < swampPatches; s++) {
        int centerRow = rand() % ROWS;
        int centerCol = rand() % COLS;

        for (int i = -1; i <= 1; i++) {
            for (int j = -1; j <= 1; j++) {
                int r = centerRow + i;
                int c = centerCol + j;

                if (r >= 0 && r < ROWS && c >= 0 && c < COLS) {
                    if ((r == playerRow && c == playerCol) || (r == enemyRow && c == enemyCol))
                        continue;

                    if (!walls[r][c]) {
                        if (rand() % 100 < 70) {
                            swamps[r][c] = true;
                        }
                    }
                }
            }
        }
    }
}

// BFS pathfinding function
vector<pair<int, int>> bfs(int startRow, int startCol, int targetRow, int targetCol) {
    queue<pair<int, int>> q;
    vector<vector<bool>> visited(ROWS, vector<bool>(COLS, false));
    vector<vector<pair<int, int>>> parent(ROWS, vector<pair<int, int>>(COLS, {-1, -1}));

    q.push({startRow, startCol});
    visited[startRow][startCol] = true;

    while (!q.empty()) {
        auto [r, c] = q.front();
        q.pop();

        if (r == targetRow && c == targetCol) {
            break;
        }

        for (auto [dr, dc] : directions) {
            int nr = r + dr;
            int nc = c + dc;

            if (isValid(nr, nc) && !visited[nr][nc]) {
                visited[nr][nc] = true;
                parent[nr][nc] = {r, c};
                q.push({nr, nc});
            }
        }
    }

    vector<pair<int, int>> path;

    // If target not reachable
    if (!visited[targetRow][targetCol]) {
        return path;
    }

    // Reconstruct path
    int r = targetRow;
    int c = targetCol;

    while (!(r == startRow && c == startCol)) {
        path.push_back({r, c});
        auto [pr, pc] = parent[r][c];
        r = pr;
        c = pc;
    }

    reverse(path.begin(), path.end());
    return path;
}

int main() {
    sf::RenderWindow window(sf::VideoMode({COLS * CELL_SIZE, ROWS * CELL_SIZE}), "AI Enemy Chase Game");
    window.setFramerateLimit(60);

    sf::Clock moveClock;
    generateMap();

    while (window.isOpen()) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        int playerCooldown = isSlowed ? 500 : 120;

        // Remove slow effect after 30 sec
        if (isSlowed && slowClock.getElapsedTime().asSeconds() >= 30) {
            isSlowed = false;
        }

        // Press R to regenerate map
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R)) {
            playerRow = 0;
            playerCol = 0;
            enemyRow = ROWS - 1;
            enemyCol = COLS - 1;
            isSlowed = false;
            generateMap();
            sf::sleep(sf::milliseconds(200));
        }

        if (moveClock.getElapsedTime().asMilliseconds() > playerCooldown) {
            int dRow = 0;
            int dCol = 0;

            // Player movement (supports diagonal combos)
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
                dRow = -1;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
                dRow = 1;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
                dCol = -1;
            if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
                dCol = 1;

            int newPlayerRow = playerRow + dRow;
            int newPlayerCol = playerCol + dCol;

            // Move player only if inside grid and not wall
            if ((dRow != 0 || dCol != 0) &&
                isValid(newPlayerRow, newPlayerCol)) {

                playerRow = newPlayerRow;
                playerCol = newPlayerCol;

                // Swamp effect
                if (swamps[playerRow][playerCol]) {
                    isSlowed = true;
                    slowClock.restart();
                    sf::sleep(sf::milliseconds(100));
                }

                // -----------------------------
                // Intelligent Enemy using BFS
                // -----------------------------
                vector<pair<int, int>> path = bfs(enemyRow, enemyCol, playerRow, playerCol);

                if (!path.empty()) {
                    enemyRow = path[0].first;
                    enemyCol = path[0].second;
                }
  
                // Game Over
                if (playerRow == enemyRow && playerCol == enemyCol) {
                    window.close();
                }

                moveClock.restart();
            }
        }

        // --- Drawing ---
        window.clear(sf::Color::White);

        for (int i = 0; i < ROWS; i++) {
            for (int j = 0; j < COLS; j++) {
                sf::RectangleShape cell(sf::Vector2f(CELL_SIZE - 1, CELL_SIZE - 1));
                cell.setPosition({float(j * CELL_SIZE), float(i * CELL_SIZE)});

                // Default floor
                cell.setFillColor(sf::Color(220, 220, 220));

                // Swamp
                if (swamps[i][j])
                    cell.setFillColor(sf::Color(85, 107, 47));

                // Wall
                if (walls[i][j])
                    cell.setFillColor(sf::Color::Black);

                // Player
                if (i == playerRow && j == playerCol) {
                    if (isSlowed)
                        cell.setFillColor(sf::Color(154, 205, 50));
                    else
                        cell.setFillColor(sf::Color::Green);
                }

                // Enemy
                if (i == enemyRow && j == enemyCol)
                    cell.setFillColor(sf::Color::Red);

                window.draw(cell);
            }
        }

        window.display();
    }

    return 0;
}