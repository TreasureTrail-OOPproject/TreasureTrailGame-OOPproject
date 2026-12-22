#pragma once

#include "Inventory.h"
#include <cstdint>
#include <string>

// Lightweight RGB struct so game logic stays decoupled from SFML rendering.
struct TokenColor {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::string label;
};

// ============================================================================
// Player Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Encapsulation: Name, token color, board position, coins, shield status,
//   and inventory are private with controlled public getters and mutators.
// - Composition: Each Player owns an Inventory instance.
// - Association: Players interact with Board tiles and TreasureChests.
// ============================================================================
class Player {
private:
    std::string m_name;
    TokenColor m_color;
    int m_position;              // 0-based tile index (0..49 represents Tiles 1..50)
    int m_coins;
    int m_chestsOpened;
    bool m_protectedFromNegative; // Activated by SafeTile
    Inventory m_inventory;

public:
    Player(const std::string& name, const TokenColor& color);

    // Identity & appearance
    const std::string& getName() const;
    void setName(const std::string& name);
    const TokenColor& getColor() const;
    void setColor(const TokenColor& color);

    // Board movement
    int getPosition() const;
    void setPosition(int newPos, int maxTileIndex);
    int moveBy(int delta, int maxTileIndex);

    // Coins & treasure score
    int getCoins() const;
    void addCoins(int amount);
    int getChestsOpened() const;
    void incrementChestsOpened();

    // SafeTile protection status
    bool isProtected() const;
    void setProtected(bool isSafe);

    // Inventory access
    Inventory& getInventory();
    const Inventory& getInventory() const;
    int getKeyCount() const;

    // Combined bonus score (used for standings & tie-breakers)
    int getTotalScore() const;

    // Reset player stats for a fresh match
    void resetForNewMatch();
};
