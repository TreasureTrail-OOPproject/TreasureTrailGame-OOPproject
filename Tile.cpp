#include "Tile.h"
#include <random>

// NORMAL TILE
void NormalTile::activate(Player& player)
{
    // No special effect
}

std::string NormalTile::getLabel() const
{
    return "NORMAL";
}

sf::Color NormalTile::getColor() const
{
    return sf::Color(180, 180, 180);
}


// COIN TILE
void CoinTile::activate(Player& player)
{
    player.addCoins(5);
}

std::string CoinTile::getLabel() const
{
    return "COIN";
}

sf::Color CoinTile::getColor() const
{
    return sf::Color::Yellow;
}


// KEY TILE
void KeyTile::activate(Player& player)
{
    player.addKeys(1);
}

std::string KeyTile::getLabel() const
{
    return "KEY";
}

sf::Color KeyTile::getColor() const
{
    return sf::Color(255, 165, 0);
}


// TRAP TILE
void TrapTile::activate(Player& player)
{
    player.move(-3);
}

std::string TrapTile::getLabel() const
{
    return "TRAP";
}

sf::Color TrapTile::getColor() const
{
    return sf::Color::Red;
}


// BOOST TILE
void BoostTile::activate(Player& player)
{
    player.move(3);
}

std::string BoostTile::getLabel() const
{
    return "BOOST";
}

sf::Color BoostTile::getColor() const
{
    return sf::Color::Green;
}


// MYSTERY TILE
void MysteryTile::activate(Player& player)
{
    static std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> reward(1, 2);

    int result = reward(generator);

    if (result == 1)
    {
        player.addCoins(10);
    }
    else
    {
        player.move(-2);
    }
}

std::string MysteryTile::getLabel() const
{
    return "MYSTERY";
}

sf::Color MysteryTile::getColor() const
{
    return sf::Color::Magenta;
}


// SAFE TILE
void SafeTile::activate(Player& player)
{
    // No negative or positive effect
}

std::string SafeTile::getLabel() const
{
    return "SAFE";
}

sf::Color SafeTile::getColor() const
{
    return sf::Color::Cyan;
}