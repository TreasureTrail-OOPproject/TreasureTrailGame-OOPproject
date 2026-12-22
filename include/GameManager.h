#pragma once

#include "Board.h"
#include "Dice.h"
#include "Player.h"
#include <string>
#include <vector>

// High-level screens and turn phases managed by GameManager
enum class GameState {
    MainMenu,
    Instructions,
    PlayerSetup,
    Playing,       // Waiting for active player to roll the die
    RollingDice,   // Animated dice tumble before movement starts
    MovingToken,   // Step-by-step runner animation from dice roll
    MovingEffect,  // Secondary step-by-step animation from Boost/Trap/Mystery
    TurnTransition,// Brief moment to display outcome before advancing turn
    GameOver
};

// Editable player configuration used on the Player Setup screen
struct PlayerSetupEntry {
    std::string name;
    int colorIndex;
};

// ============================================================================
// GameManager Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Composition: Owns core game components (Board, Dice, and Player list).
// - Association: Coordinates interactions between Players, Board Tiles, and
//   TreasureChests.
// - Polymorphism: Calls Tile::applyEffect() through a base Tile reference.
// - File Handling: Persists match results & reads recent history from disk.
// ============================================================================
class GameManager {
private:
    Board m_board;
    Dice m_dice;
    std::vector<Player> m_players;
    std::vector<TokenColor> m_palette;
    std::vector<PlayerSetupEntry> m_setupEntries;
    int m_selectedPlayerCount;

    GameState m_state;
    int m_currentPlayerIndex;
    int m_winnerIndex;
    std::vector<int> m_finishOrder; // Player indices in exact order they reached Tile 50
    int m_turnNumber;

    // Dice animation state
    int m_displayedDiceFace;
    int m_finalDiceRoll;
    float m_diceTimer;
    float m_diceTickTimer;

    // Smooth step-by-step token movement animation state
    int m_animPlayerIndex;
    int m_animCurrentTile;
    int m_animNextTile;
    int m_animDestinationTile;
    float m_stepProgress;
    float m_stepDuration;
    float m_transitionTimer;

    // Event / Quest feedback banner & history
    std::string m_bannerTitle;
    std::string m_bannerMessage;
    std::string m_chestMessage;
    std::vector<std::string> m_recentHistory;
    std::string m_historyFilePath;

    // Internal turn & animation helpers
    void beginStepAnimation(int playerIndex, int fromTile, int toTile, GameState moveState);
    void resolveLandingTile();
    void checkTreasureChestAtCurrentTile(Player& player);
    void handlePlayerReachedGoal(int playerIndex);
    void advanceToNextPlayer();

public:
    explicit GameManager(const std::string& historyFilePath = "match_history.txt");

    // Screen navigation
    GameState getState() const;
    void openMainMenu();
    void openInstructions();
    void openPlayerSetup();

    // Player setup helpers (2 to 4 local players)
    int getSelectedPlayerCount() const;
    void setSelectedPlayerCount(int count);
    const std::vector<TokenColor>& getColorPalette() const;
    const std::vector<PlayerSetupEntry>& getSetupEntries() const;
    void setSetupPlayerName(int slotIndex, const std::string& name);
    void setSetupPlayerColor(int slotIndex, int colorIndex);

    // Match lifecycle
    void startNewMatch();
    void restartCurrentMatch();

    // Active turn input & per-frame update
    bool canRollDice() const;
    void triggerDiceRoll();
    void update(float dt);

    // Read-only accessors for GameUI rendering
    const Board& getBoard() const;
    const std::vector<Player>& getPlayers() const;
    const Player& getCurrentPlayer() const;
    int getCurrentPlayerIndex() const;
    int getWinnerIndex() const;
    bool hasPlayerFinished(int playerIndex) const;
    int getPlayerFinishRank(int playerIndex) const; // 1, 2, 3... or 0 if still racing
    int getTurnNumber() const;
    int getDisplayedDiceFace() const;
    bool isDiceRolling() const;
    int getAnimCurrentTile() const;

    // Visual token coordinates (with smooth hop interpolation & multi-player offsets)
    Point2D getPlayerVisualPosition(int playerIndex) const;

    // Feedback banner & standings
    const std::string& getBannerTitle() const;
    const std::string& getBannerMessage() const;
    const std::string& getChestMessage() const;
    std::vector<int> getRankedPlayerIndices() const;

    // File handling: match history persistence
    void saveMatchHistory();
    void loadMatchHistory();
    const std::vector<std::string>& getMatchHistory() const;
};
