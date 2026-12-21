#include "TreasureChest.h"

// Constructor
TreasureChest::TreasureChest()
{
    opened = false;
    reward = 20;
}

// Open treasure chest
bool TreasureChest::open(Player& player)
{
    // Chest can only be opened once
    if (opened)
    {
        return false;
    }

    // Player must have a key
    if (player.useKey())
    {
        player.addCoins(reward);
        opened = true;

        return true;
    }

    return false;
}

// Check chest status
bool TreasureChest::isOpened() const
{
    return opened;
}

// Reset chest
void TreasureChest::reset()
{
    opened = false;
}