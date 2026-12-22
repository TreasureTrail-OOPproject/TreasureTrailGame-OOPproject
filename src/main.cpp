#include "GameManager.h"
#include "GameUI.h"

// ============================================================================
// Treasure Trail — The Ultimate Treasure Hunt
// Entry Point (src/main.cpp)
// ============================================================================
// Demonstrates clean separation between Game Logic (GameManager) and
// SFML Presentation (GameUI).
// ============================================================================
int main() {
    GameManager gameManager("match_history.txt");
    GameUI gameUI(gameManager);
    gameUI.run();
    return 0;
}
