#pragma once

#include "Player.h"
#include <string>

// Simple 2D coordinate struct to keep Tile and Board decoupled from SFML
struct Point2D {
    float x;
    float y;
};

// Enum identifying each tile category for rendering and inspection
enum class TileType {
    Normal,
    Coin,
    Key,
    Trap,
    Boost,
    Mystery,
    Safe
};

// Result returned by Tile::applyEffect so GameManager & GameUI can animate
// secondary movement and display clear quest feedback banners.
struct TileEffectResult {
    std::string message;
    int movementDelta = 0;   // Non-zero when Trap, Boost, or Mystery moves player
    int coinsAwarded = 0;
    int keysAwarded = 0;
    bool shieldActivated = false;
    bool shieldBlockedTrap = false;
};

// ============================================================================
// Tile (Abstract Base Class) & Specialized Tile Subclasses
// ============================================================================
// OOP Concepts Demonstrated:
// - Abstraction: Tile defines a pure virtual interface (applyEffect, getType,
//   getTypeName) that every board space must implement.
// - Encapsulation: Tile index and screen coordinates are private/protected.
// - Inheritance: NormalTile, CoinTile, KeyTile, TrapTile, BoostTile,
//   MysteryTile, and SafeTile all inherit publicly from Tile.
// - Polymorphism: GameManager invokes applyEffect() through a base Tile
//   reference/pointer, dynamically dispatching to the concrete tile's behavior.
// ============================================================================
class Tile {
private:
    int m_index;          // 0-based index (0..49)
    Point2D m_position;   // Display position on the island board

public:
    Tile(int index, Point2D position);
    virtual ~Tile() = default;

    // Pure virtual polymorphic interface
    virtual TileEffectResult applyEffect(Player& player, int totalTiles) const = 0;
    virtual TileType getType() const = 0;
    virtual std::string getTypeName() const = 0;
    virtual std::string getShortCode() const = 0;

    // Common tile getters
    int getIndex() const;
    int getDisplayNumber() const; // 1-based tile number shown to players (1..50)
    Point2D getPosition() const;
    void setPosition(Point2D position);
};

// 1. NormalTile: Standard path tile with no special effect.
class NormalTile : public Tile {
public:
    NormalTile(int index, Point2D position);

    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 2. CoinTile: Awards gold coins to the player's total.
class CoinTile : public Tile {
private:
    int m_coinAmount;

public:
    CoinTile(int index, Point2D position, int coinAmount = 20);

    int getCoinAmount() const;
    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 3. KeyTile: Gives the player a key in their Inventory for TreasureChests.
class KeyTile : public Tile {
public:
    KeyTile(int index, Point2D position);

    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 4. TrapTile: Moves the player backward by a fixed number of spaces
//    unless protected by a SafeTile shield.
class TrapTile : public Tile {
private:
    int m_penaltySteps;

public:
    TrapTile(int index, Point2D position, int penaltySteps = 3);

    int getPenaltySteps() const;
    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 5. BoostTile: Moves the player forward by a fixed number of spaces.
class BoostTile : public Tile {
private:
    int m_boostSteps;

public:
    BoostTile(int index, Point2D position, int boostSteps = 3);

    int getBoostSteps() const;
    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 6. MysteryTile: Triggers a random outcome (bonus coins, extra forward move,
//    or backward movement — respecting SafeTile protection).
class MysteryTile : public Tile {
public:
    MysteryTile(int index, Point2D position);

    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};

// 7. SafeTile: Protects the player from negative tile effects.
class SafeTile : public Tile {
public:
    SafeTile(int index, Point2D position);

    TileEffectResult applyEffect(Player& player, int totalTiles) const override;
    TileType getType() const override;
    std::string getTypeName() const override;
    std::string getShortCode() const override;
};
