#ifndef TILE_H
#define TILE_H

#include <string>
#include <SFML/Graphics.hpp>
#include "Player.h"

// Abstract base class
class Tile
{
public:
    virtual void activate(Player& player) = 0;

    virtual std::string getLabel() const = 0;

    virtual sf::Color getColor() const = 0;

    virtual ~Tile() {}
};

// Normal tile
class NormalTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Coin tile
class CoinTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Key tile
class KeyTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Trap tile
class TrapTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Boost tile
class BoostTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Mystery tile
class MysteryTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

// Safe tile
class SafeTile : public Tile
{
public:
    void activate(Player& player) override;
    std::string getLabel() const override;
    sf::Color getColor() const override;
};

#endif