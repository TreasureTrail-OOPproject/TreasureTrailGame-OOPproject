//#include "Player.h"
//#include <algorithm>
//
//// Constructor
//Player::Player(std::string playerName, sf::Color playerColor)
//{
//    name = playerName;
//    color = playerColor;
//    position = 0;
//    coins = 0;
//    keys = 0;
//}
//
//// Getters
//std::string Player::getName() const
//{
//    return name;
//}
//
//sf::Color Player::getColor() const
//{
//    return color;
//}
//
//int Player::getPosition() const
//{
//    return position;
//}
//
//int Player::getCoins() const
//{
//    return coins;
//}
//
//int Player::getKeys() const
//{
//    return keys;
//}
//
//// Move player forward
//void Player::move(int steps, int lastTileIndex)
//{
//    position += steps;
//
//    if (position > lastTileIndex)
//    {
//        position = lastTileIndex;
//    }
//
//    if (position < 0)
//    {
//        position = 0;
//    }
//}
//
//// Set player position
//void Player::setPosition(int newPosition)
//{
//    if (newPosition >= 0)
//    {
//        position = newPosition;
//    }
//}
//
//// Add coins
//void Player::addCoins(int amount)
//{
//    if (amount > 0)
//    {
//        coins += amount;
//    }
//}
//
//// Add keys
//void Player::addKeys(int amount)
//{
//    if (amount > 0)
//    {
//        keys += amount;
//    }
//}
//
//// Use one key
//bool Player::useKey()
//{
//    if (keys > 0)
//    {
//        keys--;
//        return true;
//    }
//
//    return false;
//}
//
//// Reset player information
//void Player::reset()
//{
//    position = 0;
//    coins = 0;
//    keys = 0;
//}

#include "Player.h"

// Constructor
Player::Player(std::string playerName, sf::Color playerColor)
{
    name = playerName;
    color = playerColor;
    position = 0;
}

// Getters
std::string Player::getName() const
{
    return name;
}

sf::Color Player::getColor() const
{
    return color;
}

int Player::getPosition() const
{
    return position;
}

int Player::getCoins() const
{
    return inventory.getCoins();
}

int Player::getKeys() const
{
    return inventory.getKeys();
}

// Movement
void Player::move(int steps, int lastTileIndex)
{
    position += steps;

    if (position > lastTileIndex)
    {
        position = lastTileIndex;
    }

    if (position < 0)
    {
        position = 0;
    }
}

void Player::setPosition(int newPosition)
{
    if (newPosition >= 0 && newPosition <= 39)
    {
        position = newPosition;
    }
}

// Inventory functions
void Player::addCoins(int amount)
{
    inventory.addCoins(amount);
}

void Player::addKeys(int amount)
{
    inventory.addKeys(amount);
}

bool Player::useKey()
{
    return inventory.useKey();
}

// Reset player
void Player::reset()
{
    position = 0;
    inventory.clear();
}