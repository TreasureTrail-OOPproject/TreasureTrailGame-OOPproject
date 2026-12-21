#include "Inventory.h"

// Constructor
Inventory::Inventory()
{
    coins = 0;
    keys = 0;
}

// Add coins
void Inventory::addCoins(int amount)
{
    if (amount > 0)
    {
        coins += amount;
    }
}

// Return coins
int Inventory::getCoins() const
{
    return coins;
}

// Add keys
void Inventory::addKeys(int amount)
{
    if (amount > 0)
    {
        keys += amount;
    }
}

// Return keys
int Inventory::getKeys() const
{
    return keys;
}

// Use one key
bool Inventory::useKey()
{
    if (keys > 0)
    {
        keys--;
        return true;
    }

    return false;
}

// Clear inventory
void Inventory::clear()
{
    coins = 0;
    keys = 0;
}