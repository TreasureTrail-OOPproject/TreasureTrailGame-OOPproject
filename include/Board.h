#pragma once

#include "Tile.h"
#include "TreasureChest.h"
#include <memory>
#include <vector>

// ============================================================================
// Board Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Composition & Smart Pointers (RAII): Owns 50 polymorphic Tile objects via
//   std::vector<std::unique_ptr<Tile>> (zero raw new/delete leaks) as well as
//   bonus TreasureChest milestones placed along the trail.
// - Polymorphism: Exposes tiles through base Tile references/pointers so
//   GameManager invokes applyEffect() dynamically without knowing subclasses.
// ============================================================================
class Board {
public:
    static constexpr int TOTAL_TILES = 50;

private:
    std::vector<std::unique_ptr<Tile>> m_tiles;
    std::vector<TreasureChest> m_chests;

    // Computes organic winding S-curve coordinates for all 50 island tiles
    std::vector<Point2D> generateWindingPathCoordinates() const;

    // Populates the 50 tiles with balanced special tile subclasses
    void buildTiles();

    // Places locked TreasureChests at key milestones along the trail
    void buildTreasureChests();

public:
    Board();

    int getTileCount() const;
    int getLastTileIndex() const;

    // Access tiles polymorphically via base Tile reference
    const Tile& getTile(int index) const;
    Point2D getTilePosition(int index) const;

    // Treasure chest access & queries
    TreasureChest* findChestAtTile(int tileIndex);
    const TreasureChest* findChestAtTile(int tileIndex) const;
    const std::vector<TreasureChest>& getChests() const;

    // Reset all chests to locked for a brand-new match
    void resetBoard();
};
