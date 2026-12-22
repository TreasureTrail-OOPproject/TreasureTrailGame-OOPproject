#include "Board.h"
#include <cmath>
#include <stdexcept>

namespace {
constexpr float PI = 3.14159265359f;
}

Board::Board() {
    buildTiles();
    buildTreasureChests();
}

std::vector<Point2D> Board::generateWindingPathCoordinates() const {
    // Winding 5-row serpentine S-curve path across the island canvas:
    // Board area spans roughly x: [95..845], y: [145..645].
    // Smooth sine waves and curved U-turn offsets avoid rigid straight grid lines.
    std::vector<Point2D> coords;
    coords.reserve(TOTAL_TILES);

    constexpr int rows = 5;
    constexpr int colsPerRow = 10;
    constexpr float leftX = 122.0f;
    constexpr float rightX = 828.0f;
    constexpr float bottomY = 634.0f;
    constexpr float rowStepY = 119.0f;

    for (int i = 0; i < TOTAL_TILES; ++i) {
        int row = i / colsPerRow;       // 0 (bottom) -> 4 (top)
        int colInRow = i % colsPerRow;  // 0 -> 9

        // Alternate left-to-right and right-to-left for a continuous winding trail
        bool leftToRight = (row % 2 == 0);
        float t = static_cast<float>(colInRow) / static_cast<float>(colsPerRow - 1);
        float x = leftToRight
            ? leftX + t * (rightX - leftX)
            : rightX - t * (rightX - leftX);

        float baseY = bottomY - static_cast<float>(row) * rowStepY;

        // Gentle organic S-wave along each segment
        float waveY = std::sin(t * PI * 2.0f + static_cast<float>(row) * 0.9f) * 18.0f;

        // Round the U-turn bends smoothly at the row entry and exit tiles
        float turnCurveY = 0.0f;
        float turnCurveX = 0.0f;
        if (colInRow == 0 && row > 0) {
            turnCurveY = 14.0f;
            turnCurveX = leftToRight ? -10.0f : 10.0f;
        } else if (colInRow == colsPerRow - 1 && row < rows - 1) {
            turnCurveY = -14.0f;
            turnCurveX = leftToRight ? 10.0f : -10.0f;
        }

        // Slight inward curve on the final treasure peak for visual prominence
        if (i == TOTAL_TILES - 1) {
            turnCurveY = -6.0f;
        }

        coords.push_back(Point2D{x + turnCurveX, baseY + waveY + turnCurveY});
    }

    return coords;
}

void Board::buildTiles() {
    m_tiles.clear();
    m_tiles.reserve(TOTAL_TILES);

    std::vector<Point2D> coords = generateWindingPathCoordinates();

    // Hand-balanced layout for 50 tiles (indices 0..49) ensuring every special
    // tile type appears early and frequently, with zero Boost<->Trap loops.
    for (int i = 0; i < TOTAL_TILES; ++i) {
        Point2D pos = coords[static_cast<std::size_t>(i)];

        switch (i) {
            // Coin Tiles (10 total)
            case 1:  m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 15)); break;
            case 6:  m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 20)); break;
            case 11: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 20)); break;
            case 19: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 25)); break;
            case 25: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 20)); break;
            case 31: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 25)); break;
            case 35: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 20)); break;
            case 41: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 30)); break;
            case 47: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 30)); break;
            case 13: m_tiles.push_back(std::make_unique<CoinTile>(i, pos, 15)); break;

            // Key Tiles (6 total)
            case 3:
            case 12:
            case 20:
            case 29:
            case 37:
            case 45:
                m_tiles.push_back(std::make_unique<KeyTile>(i, pos));
                break;

            // Boost Tiles (5 total)
            case 4:  m_tiles.push_back(std::make_unique<BoostTile>(i, pos, 3)); break;
            case 15: m_tiles.push_back(std::make_unique<BoostTile>(i, pos, 3)); break;
            case 24: m_tiles.push_back(std::make_unique<BoostTile>(i, pos, 3)); break;
            case 32: m_tiles.push_back(std::make_unique<BoostTile>(i, pos, 3)); break;
            case 40: m_tiles.push_back(std::make_unique<BoostTile>(i, pos, 3)); break;

            // Trap Tiles (7 total)
            case 8:  m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 2)); break;
            case 14: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 3)); break;
            case 22: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 3)); break;
            case 30: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 3)); break;
            case 38: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 3)); break;
            case 44: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 3)); break;
            case 48: m_tiles.push_back(std::make_unique<TrapTile>(i, pos, 2)); break;

            // Mystery Tiles (5 total)
            case 9:
            case 17:
            case 28:
            case 36:
            case 46:
                m_tiles.push_back(std::make_unique<MysteryTile>(i, pos));
                break;

            // Safe Tiles (5 total)
            case 7:
            case 16:
            case 26:
            case 34:
            case 42:
                m_tiles.push_back(std::make_unique<SafeTile>(i, pos));
                break;

            // Normal Tiles (Start, Finish, Chest stops, and calm trail segments)
            default:
                m_tiles.push_back(std::make_unique<NormalTile>(i, pos));
                break;
        }
    }
}

void Board::buildTreasureChests() {
    m_chests.clear();
    // Bonus TreasureChests placed on milestone tiles (0-based indices)
    m_chests.emplace_back(10, "Sunken Chest", 40);
    m_chests.emplace_back(21, "Coral Cove Chest", 50);
    m_chests.emplace_back(33, "Jungle Relic Chest", 60);
    m_chests.emplace_back(43, "Volcano Gold Chest", 75);
    m_chests.emplace_back(49, "Grand Treasure Vault", 100);
}

int Board::getTileCount() const {
    return static_cast<int>(m_tiles.size());
}

int Board::getLastTileIndex() const {
    return static_cast<int>(m_tiles.size()) - 1;
}

const Tile& Board::getTile(int index) const {
    if (index < 0 || index >= static_cast<int>(m_tiles.size())) {
        throw std::out_of_range("Board::getTile index out of range");
    }
    return *m_tiles[static_cast<std::size_t>(index)];
}

Point2D Board::getTilePosition(int index) const {
    return getTile(index).getPosition();
}

TreasureChest* Board::findChestAtTile(int tileIndex) {
    for (auto& chest : m_chests) {
        if (chest.getTileIndex() == tileIndex) {
            return &chest;
        }
    }
    return nullptr;
}

const TreasureChest* Board::findChestAtTile(int tileIndex) const {
    for (const auto& chest : m_chests) {
        if (chest.getTileIndex() == tileIndex) {
            return &chest;
        }
    }
    return nullptr;
}

const std::vector<TreasureChest>& Board::getChests() const {
    return m_chests;
}

void Board::resetBoard() {
    for (auto& chest : m_chests) {
        chest.reset();
    }
}
