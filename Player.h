//#ifndef PLAYER_H
//#define PLAYER_H
//
//#include <string>
//#include <SFML/Graphics.hpp>
//
//class Player
//{
//private:
//    std::string name;
//    sf::Color color;
//    int position;
//    int coins;
//    int keys;
//
//public:
//    Player(std::string playerName = "Player",
//        sf::Color playerColor = sf::Color::Blue);
//
//    // Getters
//    std::string getName() const;
//    sf::Color getColor() const;
//    int getPosition() const;
//    int getCoins() const;
//    int getKeys() const;
//
//    // Player movement
//    void move(int steps, int lastTileIndex = 39);
//    void setPosition(int newPosition);
//
//    // Coins and keys
//    void addCoins(int amount);
//    void addKeys(int amount);
//    bool useKey();
//
//    // Reset player
//    void reset();
//};
//
//#endif

#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <SFML/Graphics.hpp>
#include "Inventory.h"

class Player
{
private:
    std::string name;
    sf::Color color;
    int position;

    Inventory inventory;

public:
    Player(std::string playerName = "Player",
        sf::Color playerColor = sf::Color::Blue);

    // Getters
    std::string getName() const;
    sf::Color getColor() const;
    int getPosition() const;

    int getCoins() const;
    int getKeys() const;

    // Movement
    void move(int steps, int lastTileIndex = 39);
    void setPosition(int newPosition);

    // Inventory functions
    void addCoins(int amount);
    void addKeys(int amount);
    bool useKey();

    // Reset
    void reset();
};

#endif