//#ifndef GAMEMANAGER_H
//#define GAMEMANAGER_H
//
//#include <vector>
//#include <SFML/Graphics.hpp>
//
//#include "Player.h"
//#include "Dice.h"
//#include "Board.h"
//
//class GameManager
//{
//private:
//    std::vector<Player> players;
//    Dice dice;
//    Board board;
//
//    int currentPlayerIndex;
//    int winnerIndex;
//    bool gameOver;
//
//public:
//    // Constructor
//    GameManager(int numberOfPlayers = 2);
//
//    // Main game functions
//    int playTurn();
//    void resetGame();
//
//    // Getters
//    int getCurrentPlayerIndex() const;
//    int getPlayerCount() const;
//
//    const Player& getPlayer(int index) const;
//    const Board& getBoard() const;
//
//    bool isGameOver() const;
//    int getWinnerIndex() const;
//};
//
//#endif

#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

#include <vector>
#include <SFML/Graphics.hpp>

#include "Player.h"
#include "Dice.h"
#include "Board.h"
#include "TreasureChest.h"

class GameManager
{
private:
    std::vector<Player> players;

    Dice dice;
    Board board;
    TreasureChest chest;

    int currentPlayerIndex;
    int winnerIndex;
    bool gameOver;

public:
    GameManager(int numberOfPlayers = 2);

    int playTurn();
    void resetGame();

    int getCurrentPlayerIndex() const;
    int getPlayerCount() const;

    const Player& getPlayer(int index) const;
    const Board& getBoard() const;

    bool isGameOver() const;
    int getWinnerIndex() const;

    bool isChestOpened() const;
};

#endif