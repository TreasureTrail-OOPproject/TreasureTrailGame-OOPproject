#include "GameManager.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
constexpr float PI = 3.14159265359f;
}

GameManager::GameManager(const std::string& historyFilePath)
    : m_dice(6),
      m_selectedPlayerCount(2),
      m_state(GameState::MainMenu),
      m_currentPlayerIndex(0),
      m_winnerIndex(-1),
      m_turnNumber(1),
      m_displayedDiceFace(1),
      m_finalDiceRoll(1),
      m_diceTimer(0.0f),
      m_diceTickTimer(0.0f),
      m_animPlayerIndex(0),
      m_animCurrentTile(0),
      m_animNextTile(0),
      m_animDestinationTile(0),
      m_stepProgress(0.0f),
      m_stepDuration(0.18f),
      m_transitionTimer(0.0f),
      m_bannerTitle("WELCOME TO TREASURE TRAIL"),
      m_bannerMessage("Land on Tile 50 with an exact roll to claim the island treasure!"),
      m_historyFilePath(historyFilePath) {

    // 6 distinct vibrant token colors for local players
    m_palette = {
        {220,  58,  62, "Crimson"},
        { 46, 134, 222, "Ocean"},
        { 39, 174,  96, "Emerald"},
        {241, 178,  20, "Gold"},
        {155,  89, 182, "Amethyst"},
        {230, 126,  34, "Coral"}
    };

    m_setupEntries = {
        {"Player 1", 0},
        {"Player 2", 1},
        {"Player 3", 2},
        {"Player 4", 3}
    };

    loadMatchHistory();
}

GameState GameManager::getState() const {
    return m_state;
}

void GameManager::openMainMenu() {
    m_state = GameState::MainMenu;
    loadMatchHistory();
}

void GameManager::openInstructions() {
    m_state = GameState::Instructions;
}

void GameManager::openPlayerSetup() {
    m_state = GameState::PlayerSetup;
}

int GameManager::getSelectedPlayerCount() const {
    return m_selectedPlayerCount;
}

void GameManager::setSelectedPlayerCount(int count) {
    m_selectedPlayerCount = std::clamp(count, 2, 4);
}

const std::vector<TokenColor>& GameManager::getColorPalette() const {
    return m_palette;
}

const std::vector<PlayerSetupEntry>& GameManager::getSetupEntries() const {
    return m_setupEntries;
}

void GameManager::setSetupPlayerName(int slotIndex, const std::string& name) {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(m_setupEntries.size())) {
        return;
    }
    m_setupEntries[static_cast<std::size_t>(slotIndex)].name = name;
}

void GameManager::setSetupPlayerColor(int slotIndex, int colorIndex) {
    if (slotIndex < 0 || slotIndex >= static_cast<int>(m_setupEntries.size())) {
        return;
    }
    if (colorIndex < 0 || colorIndex >= static_cast<int>(m_palette.size())) {
        return;
    }

    // If another active player already picked this color, swap colors cleanly
    int previousColor = m_setupEntries[static_cast<std::size_t>(slotIndex)].colorIndex;
    for (int i = 0; i < static_cast<int>(m_setupEntries.size()); ++i) {
        if (i != slotIndex && m_setupEntries[static_cast<std::size_t>(i)].colorIndex == colorIndex) {
            m_setupEntries[static_cast<std::size_t>(i)].colorIndex = previousColor;
            break;
        }
    }
    m_setupEntries[static_cast<std::size_t>(slotIndex)].colorIndex = colorIndex;
}

void GameManager::startNewMatch() {
    m_board.resetBoard();
    m_players.clear();

    for (int i = 0; i < m_selectedPlayerCount; ++i) {
        const auto& entry = m_setupEntries[static_cast<std::size_t>(i)];
        std::string cleanName = entry.name;
        if (cleanName.empty()) {
            cleanName = "Player " + std::to_string(i + 1);
        }
        m_players.emplace_back(cleanName, m_palette[static_cast<std::size_t>(entry.colorIndex)]);
    }

    m_currentPlayerIndex = 0;
    m_winnerIndex = -1;
    m_finishOrder.clear();
    m_turnNumber = 1;
    m_displayedDiceFace = 1;
    m_finalDiceRoll = 1;
    m_chestMessage.clear();
    m_state = GameState::Playing;

    m_bannerTitle = "TURN 1 - " + m_players[0].getName() + "'s Turn";
    m_bannerMessage = "Press SPACE or click Roll Dice! Land on Tile 50 with an exact roll to win.";
}

void GameManager::restartCurrentMatch() {
    m_board.resetBoard();
    for (auto& player : m_players) {
        player.resetForNewMatch();
    }

    m_currentPlayerIndex = 0;
    m_winnerIndex = -1;
    m_finishOrder.clear();
    m_turnNumber = 1;
    m_displayedDiceFace = 1;
    m_finalDiceRoll = 1;
    m_chestMessage.clear();
    m_state = GameState::Playing;

    if (!m_players.empty()) {
        m_bannerTitle = "TURN 1 - " + m_players[0].getName() + "'s Turn";
        m_bannerMessage = "Fresh match started! Roll the die to advance along the Treasure Trail.";
    }
}

bool GameManager::canRollDice() const {
    return m_state == GameState::Playing && !m_players.empty();
}

void GameManager::triggerDiceRoll() {
    if (!canRollDice()) {
        return;
    }

    m_finalDiceRoll = m_dice.roll();
    m_diceTimer = 0.0f;
    m_diceTickTimer = 0.0f;
    m_chestMessage.clear();
    m_state = GameState::RollingDice;

    const Player& active = getCurrentPlayer();
    m_bannerTitle = "TURN " + std::to_string(m_turnNumber) + " - " + active.getName();
    m_bannerMessage = active.getName() + " is rolling the die...";
}

void GameManager::beginStepAnimation(int playerIndex, int fromTile, int toTile, GameState moveState) {
    m_animPlayerIndex = playerIndex;
    m_animCurrentTile = fromTile;
    m_animDestinationTile = toTile;
    m_stepProgress = 0.0f;
    m_stepDuration = (moveState == GameState::MovingEffect) ? 0.16f : 0.19f;

    if (fromTile == toTile) {
        m_animNextTile = toTile;
    } else {
        m_animNextTile = (toTile > fromTile) ? (fromTile + 1) : (fromTile - 1);
    }
    m_state = moveState;
}

void GameManager::update(float dt) {
    // Clamp delta time so pausing or dragging the window never breaks animations
    dt = std::min(dt, 0.05f);

    if (m_state == GameState::RollingDice) {
        m_diceTimer += dt;
        m_diceTickTimer += dt;

        // Rapidly cycle visible die faces during the tumble animation
        if (m_diceTickTimer >= 0.07f) {
            m_diceTickTimer = 0.0f;
            m_displayedDiceFace = (m_displayedDiceFace % 6) + 1;
        }

        if (m_diceTimer >= 0.60f) {
            m_displayedDiceFace = m_finalDiceRoll;

            Player& active = m_players[static_cast<std::size_t>(m_currentPlayerIndex)];
            int startPos = active.getPosition();
            int lastTile = m_board.getLastTileIndex();
            int candidatePos = startPos + m_finalDiceRoll;

            // Classic Snakes & Ladders Exact-Roll Winning Rule:
            // To win, the player must land EXACTLY on Tile 50 (index 49).
            // If the roll overshoots Tile 50, the player stays on their current tile.
            if (candidatePos > lastTile) {
                int exactNeeded = lastTile - startPos;
                m_bannerTitle = active.getName() + " ROLLED A " + std::to_string(m_finalDiceRoll) + " (OVERSHOT!)";
                m_bannerMessage = "Exact roll required! Need a " + std::to_string(exactNeeded) +
                                  " to land on Tile 50 - staying on Tile " +
                                  std::to_string(startPos + 1) + ".";
                m_transitionTimer = 0.75f;
                m_state = GameState::TurnTransition;
            } else {
                active.setPosition(candidatePos, lastTile);

                m_bannerTitle = active.getName() + " ROLLED A " + std::to_string(m_finalDiceRoll) + "!";
                m_bannerMessage = "Moving from Tile " + std::to_string(startPos + 1) +
                                  " to Tile " + std::to_string(candidatePos + 1) + "...";

                beginStepAnimation(m_currentPlayerIndex, startPos, candidatePos, GameState::MovingToken);
            }
        }
        return;
    }

    if (m_state == GameState::MovingToken || m_state == GameState::MovingEffect) {
        if (m_animCurrentTile == m_animDestinationTile) {
            if (m_state == GameState::MovingToken) {
                resolveLandingTile();
            } else {
                // Finished secondary tile-effect movement (Boost / Trap / Mystery)
                Player& active = m_players[static_cast<std::size_t>(m_currentPlayerIndex)];
                if (active.getPosition() >= m_board.getLastTileIndex()) {
                    checkTreasureChestAtCurrentTile(active);
                    handlePlayerReachedGoal(m_currentPlayerIndex);
                } else {
                    checkTreasureChestAtCurrentTile(active);
                    m_transitionTimer = 0.55f;
                    m_state = GameState::TurnTransition;
                }
            }
            return;
        }

        m_stepProgress += dt / m_stepDuration;
        if (m_stepProgress >= 1.0f) {
            m_stepProgress = 0.0f;
            m_animCurrentTile = m_animNextTile;

            if (m_animCurrentTile != m_animDestinationTile) {
                m_animNextTile = (m_animDestinationTile > m_animCurrentTile)
                    ? (m_animCurrentTile + 1)
                    : (m_animCurrentTile - 1);
            }
        }
        return;
    }

    if (m_state == GameState::TurnTransition) {
        m_transitionTimer -= dt;
        if (m_transitionTimer <= 0.0f) {
            advanceToNextPlayer();
        }
    }
}

void GameManager::resolveLandingTile() {
    Player& active = m_players[static_cast<std::size_t>(m_currentPlayerIndex)];
    int landedPos = active.getPosition();

    // Check if player landed on Tile 50 (Goal)
    if (landedPos >= m_board.getLastTileIndex()) {
        checkTreasureChestAtCurrentTile(active);
        handlePlayerReachedGoal(m_currentPlayerIndex);
        return;
    }

    // ========================================================================
    // RUNTIME POLYMORPHISM IN ACTION:
    // Obtain base class reference (const Tile&) from Board and call virtual
    // applyEffect(). C++ dispatches dynamically to NormalTile, CoinTile,
    // KeyTile, TrapTile, BoostTile, MysteryTile, or SafeTile!
    // ========================================================================
    const Tile& landedTile = m_board.getTile(landedPos);
    TileEffectResult effect = landedTile.applyEffect(active, m_board.getTileCount());

    m_bannerTitle = landedTile.getTypeName() + " (Tile " + std::to_string(landedPos + 1) + ")";
    m_bannerMessage = effect.message;

    // If the tile moved the player forward or backward, animate the secondary hop
    if (effect.movementDelta != 0 && active.getPosition() != landedPos) {
        beginStepAnimation(m_currentPlayerIndex, landedPos, active.getPosition(), GameState::MovingEffect);
        return;
    }

    // Check whether this resting tile also hosts a TreasureChest
    checkTreasureChestAtCurrentTile(active);

    // Pause briefly so players can read the banner, then pass turn cleanly
    m_transitionTimer = 0.55f;
    m_state = GameState::TurnTransition;
}

void GameManager::checkTreasureChestAtCurrentTile(Player& player) {
    TreasureChest* chest = m_board.findChestAtTile(player.getPosition());
    if (chest != nullptr) {
        std::string msg;
        chest->tryUnlock(player, msg);
        m_chestMessage = msg;
    }
}

void GameManager::handlePlayerReachedGoal(int playerIndex) {
    if (!hasPlayerFinished(playerIndex)) {
        m_finishOrder.push_back(playerIndex);
    }

    int finishRank = static_cast<int>(m_finishOrder.size());
    if (finishRank == 1) {
        m_winnerIndex = playerIndex;
    }

    const Player& finisher = m_players[static_cast<std::size_t>(playerIndex)];
    const int totalPlayers = static_cast<int>(m_players.size());

    // Match ends once (totalPlayers - 1) explorers have reached Tile 50
    // (the last remaining explorer automatically takes the final rank).
    if (finishRank >= totalPlayers - 1) {
        m_state = GameState::GameOver;

        const Player& champion = m_players[static_cast<std::size_t>(m_winnerIndex)];
        m_bannerTitle = "MATCH COMPLETE! " + champion.getName() + " IS THE CHAMPION!";
        m_bannerMessage = finisher.getName() + " reached Tile 50 in #" +
                          std::to_string(finishRank) + " place! Final standings are ready.";

        saveMatchHistory();
        loadMatchHistory();
        return;
    }

    // Otherwise, celebrate this player's podium finish and keep playing for remaining ranks!
    std::string rankWord = (finishRank == 1) ? "1st" : ((finishRank == 2) ? "2nd" : "3rd");
    std::string nextWord = (finishRank == 1) ? "2nd" : "3rd";

    m_bannerTitle = "#" + std::to_string(finishRank) + " FINISH! " + finisher.getName() + " REACHED TILE 50!";
    m_bannerMessage = finisher.getName() + " claimed " + rankWord +
                      " place! Remaining explorers keep racing for " + nextWord + " place!";

    m_transitionTimer = 1.15f;
    m_state = GameState::TurnTransition;
}

void GameManager::advanceToNextPlayer() {
    int total = static_cast<int>(m_players.size());
    if (total == 0) {
        return;
    }

    int previous = m_currentPlayerIndex;
    for (int step = 0; step < total; ++step) {
        m_currentPlayerIndex = (m_currentPlayerIndex + 1) % total;
        if (m_currentPlayerIndex <= previous) {
            ++m_turnNumber;
            previous = -1; // Only increment turn counter once per wrap
        }
        if (!hasPlayerFinished(m_currentPlayerIndex)) {
            break;
        }
    }
    m_state = GameState::Playing;
}

const Board& GameManager::getBoard() const {
    return m_board;
}

const std::vector<Player>& GameManager::getPlayers() const {
    return m_players;
}

const Player& GameManager::getCurrentPlayer() const {
    return m_players[static_cast<std::size_t>(m_currentPlayerIndex)];
}

int GameManager::getCurrentPlayerIndex() const {
    return m_currentPlayerIndex;
}

int GameManager::getWinnerIndex() const {
    return m_winnerIndex;
}

bool GameManager::hasPlayerFinished(int playerIndex) const {
    return std::find(m_finishOrder.begin(), m_finishOrder.end(), playerIndex) != m_finishOrder.end();
}

int GameManager::getPlayerFinishRank(int playerIndex) const {
    for (std::size_t i = 0; i < m_finishOrder.size(); ++i) {
        if (m_finishOrder[i] == playerIndex) {
            return static_cast<int>(i) + 1;
        }
    }
    return 0;
}

int GameManager::getTurnNumber() const {
    return m_turnNumber;
}

int GameManager::getDisplayedDiceFace() const {
    return m_displayedDiceFace;
}

bool GameManager::isDiceRolling() const {
    return m_state == GameState::RollingDice;
}

int GameManager::getAnimCurrentTile() const {
    return m_animCurrentTile;
}

Point2D GameManager::getPlayerVisualPosition(int playerIndex) const {
    if (playerIndex < 0 || playerIndex >= static_cast<int>(m_players.size())) {
        return Point2D{0.0f, 0.0f};
    }

    // If this player is currently animating between tiles, interpolate with a hop arc
    bool isAnimatingThisPlayer =
        (m_state == GameState::MovingToken || m_state == GameState::MovingEffect) &&
        playerIndex == m_animPlayerIndex;

    if (isAnimatingThisPlayer) {
        Point2D p0 = m_board.getTilePosition(m_animCurrentTile);
        Point2D p1 = m_board.getTilePosition(m_animNextTile);
        float t = std::clamp(m_stepProgress, 0.0f, 1.0f);

        // Smooth ease-in-out + vertical hop arc
        float smoothT = t * t * (3.0f - 2.0f * t);
        float hopArc = std::sin(t * PI) * 18.0f;

        return Point2D{
            p0.x + (p1.x - p0.x) * smoothT,
            p0.y + (p1.y - p0.y) * smoothT - hopArc
        };
    }

    // Static player: compute a tidy offset when multiple players share one tile
    int tileIdx = m_players[static_cast<std::size_t>(playerIndex)].getPosition();
    Point2D base = m_board.getTilePosition(tileIdx);

    std::vector<int> occupants;
    for (int i = 0; i < static_cast<int>(m_players.size()); ++i) {
        bool otherAnimating =
            (m_state == GameState::MovingToken || m_state == GameState::MovingEffect) &&
            i == m_animPlayerIndex;
        if (!otherAnimating && m_players[static_cast<std::size_t>(i)].getPosition() == tileIdx) {
            occupants.push_back(i);
        }
    }

    if (occupants.size() <= 1) {
        return Point2D{base.x, base.y - 4.0f};
    }

    int slot = 0;
    for (std::size_t i = 0; i < occupants.size(); ++i) {
        if (occupants[i] == playerIndex) {
            slot = static_cast<int>(i);
            break;
        }
    }

    // Neat quadrant offsets around the tile center so all tokens remain visible
    static const Point2D offsets[4] = {
        {-11.0f, -10.0f},
        { 11.0f, -10.0f},
        {-11.0f,   8.0f},
        { 11.0f,   8.0f}
    };
    return Point2D{base.x + offsets[slot % 4].x, base.y + offsets[slot % 4].y};
}

const std::string& GameManager::getBannerTitle() const {
    return m_bannerTitle;
}

const std::string& GameManager::getBannerMessage() const {
    return m_bannerMessage;
}

const std::string& GameManager::getChestMessage() const {
    return m_chestMessage;
}

std::vector<int> GameManager::getRankedPlayerIndices() const {
    std::vector<int> indices;
    for (int i = 0; i < static_cast<int>(m_players.size()); ++i) {
        indices.push_back(i);
    }

    std::sort(indices.begin(), indices.end(), [this](int a, int b) {
        int rankA = getPlayerFinishRank(a);
        int rankB = getPlayerFinishRank(b);

        // Players who reached Tile 50 always rank in exact finish order (#1, #2, #3...)
        if (rankA > 0 && rankB > 0) {
            return rankA < rankB;
        }
        if (rankA > 0) return true;
        if (rankB > 0) return false;

        // Remaining unfinished player(s) rank by position, then score, then coins
        const Player& pa = m_players[static_cast<std::size_t>(a)];
        const Player& pb = m_players[static_cast<std::size_t>(b)];

        if (pa.getPosition() != pb.getPosition()) {
            return pa.getPosition() > pb.getPosition();
        }
        if (pa.getTotalScore() != pb.getTotalScore()) {
            return pa.getTotalScore() > pb.getTotalScore();
        }
        return pa.getCoins() > pb.getCoins();
    });

    return indices;
}

void GameManager::saveMatchHistory() {
    if (m_winnerIndex < 0 || m_winnerIndex >= static_cast<int>(m_players.size())) {
        return;
    }

    std::ofstream outFile(m_historyFilePath, std::ios::app);
    if (!outFile.is_open()) {
        return;
    }

    const Player& winner = m_players[static_cast<std::size_t>(m_winnerIndex)];

    // Format current date safely
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#if defined(_WIN32)
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif

    std::ostringstream dateStream;
    dateStream << std::put_time(&localTime, "%Y-%m-%d %H:%M");

    outFile << "[" << dateStream.str() << "] "
            << "Winner: " << winner.getName()
            << " | Coins: " << winner.getCoins()
            << " | Chests: " << winner.getChestsOpened()
            << " | Score: " << winner.getTotalScore()
            << " | Turns: " << m_turnNumber
            << " | Players: " << m_players.size() << "\n";
}

void GameManager::loadMatchHistory() {
    m_recentHistory.clear();
    std::ifstream inFile(m_historyFilePath);
    if (!inFile.is_open()) {
        return;
    }

    std::vector<std::string> allLines;
    std::string line;
    while (std::getline(inFile, line)) {
        if (!line.empty()) {
            allLines.push_back(line);
        }
    }

    // Keep the 5 most recent match records (newest first)
    int count = 0;
    for (auto it = allLines.rbegin(); it != allLines.rend() && count < 5; ++it, ++count) {
        m_recentHistory.push_back(*it);
    }
}

const std::vector<std::string>& GameManager::getMatchHistory() const {
    return m_recentHistory;
}
