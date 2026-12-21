#include "Board.h"
#include <stdexcept>

Board::Board()
{
    // Create 40 tiles
    for (int i = 0; i < 40; i++)
    {
        tiles.push_back(std::make_unique<NormalTile>());
    }

    // Add special tiles at different positions
    tiles[3] = std::make_unique<CoinTile>();
    tiles[6] = std::make_unique<KeyTile>();
    tiles[9] = std::make_unique<TrapTile>();
    tiles[12] = std::make_unique<CoinTile>();
    tiles[15] = std::make_unique<BoostTile>();
    tiles[18] = std::make_unique<MysteryTile>();
    tiles[21] = std::make_unique<KeyTile>();
    tiles[24] = std::make_unique<TrapTile>();
    tiles[27] = std::make_unique<CoinTile>();
    tiles[30] = std::make_unique<SafeTile>();
    tiles[33] = std::make_unique<BoostTile>();
    tiles[36] = std::make_unique<MysteryTile>();
}

// Return total number of tiles
int Board::getSize() const
{
    return static_cast<int>(tiles.size());
}

// Return a tile at a given position
const Tile& Board::getTile(int position) const
{
    if (position < 0 || position >= getSize())
    {
        throw std::out_of_range("Invalid tile position!");
    }

    return *tiles[position];
}

// Activate the tile where the player lands
void Board::activateTile(Player& player)
{
    int position = player.getPosition();

    if (position >= 0 && position < getSize())
    {
        tiles[position]->activate(player);
    }
}