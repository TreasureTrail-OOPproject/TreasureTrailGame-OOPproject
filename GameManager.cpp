//#include "GameManager.h"
//#include <iostream>
//#include <algorithm>
//
//// Constructor
//GameManager::GameManager(int numberOfPlayers)
//{
//    // Allow between 2 and 4 players
//    numberOfPlayers = std::max(2, std::min(4, numberOfPlayers));
//
//    sf::Color playerColors[4] =
//    {
//        sf::Color::Red,
//        sf::Color::Blue,
//        sf::Color::Green,
//        sf::Color::Yellow
//    };
//
//    // Create players
//    for (int i = 0; i < numberOfPlayers; i++)
//    {
//        std::string playerName = "Player " + std::to_string(i + 1);
//
//        players.emplace_back(playerName, playerColors[i]);
//    }
//
//    currentPlayerIndex = 0;
//    winnerIndex = -1;
//    gameOver = false;
//}
//
//// Play one complete turn
//int GameManager::playTurn()
//{
//    if (gameOver)
//    {
//        return 0;
//    }
//
//    // Get current player
//    Player& currentPlayer = players[currentPlayerIndex];
//
//    // Roll dice
//    int diceNumber = dice.roll();
//
//    // Move player
//    currentPlayer.move(diceNumber);
//
//    // Activate landed tile
//    board.activateTile(currentPlayer);
//
//    // Check whether player reached the final tile
//    if (currentPlayer.getPosition() == board.getSize() - 1)
//    {
//        gameOver = true;
//        winnerIndex = currentPlayerIndex;
//    }
//    else
//    {
//        // Switch to next player
//        currentPlayerIndex++;
//
//        if (currentPlayerIndex >= static_cast<int>(players.size()))
//        {
//            currentPlayerIndex = 0;
//        }
//    }
//
//    return diceNumber;
//}
//
//// Restart game
//void GameManager::resetGame()
//{
//    for (int i = 0; i < static_cast<int>(players.size()); i++)
//    {
//        players[i].reset();
//    }
//
//    currentPlayerIndex = 0;
//    winnerIndex = -1;
//    gameOver = false;
//}
//
//// Get current player's index
//int GameManager::getCurrentPlayerIndex() const
//{
//    return currentPlayerIndex;
//}
//
//// Get total number of players
//int GameManager::getPlayerCount() const
//{
//    return static_cast<int>(players.size());
//}
//
//// Get a particular player
//const Player& GameManager::getPlayer(int index) const
//{
//    return players.at(index);
//}
//
//// Get board
//const Board& GameManager::getBoard() const
//{
//    return board;
//}
//
//// Check game status
//bool GameManager::isGameOver() const
//{
//    return gameOver;
//}
//
//// Get winner's index
//int GameManager::getWinnerIndex() const
//{
//    return winnerIndex;
//}

#include "GameManager.h"
#include <algorithm>
#include <string>

// Constructor
GameManager::GameManager(int numberOfPlayers)
{
    numberOfPlayers = std::max(2, std::min(4, numberOfPlayers));

    sf::Color playerColors[4] =
    {
        sf::Color::Red,
        sf::Color::Blue,
        sf::Color::Green,
        sf::Color::Yellow
    };

    for (int i = 0; i < numberOfPlayers; i++)
    {
        std::string playerName =
            "Player " + std::to_string(i + 1);

        players.emplace_back(playerName, playerColors[i]);
    }

    currentPlayerIndex = 0;
    winnerIndex = -1;
    gameOver = false;
}

// Play one complete turn
int GameManager::playTurn()
{
    if (gameOver)
    {
        return 0;
    }

    Player& currentPlayer = players[currentPlayerIndex];

    // Roll dice
    int diceNumber = dice.roll();

    // Move player
    currentPlayer.move(diceNumber);

    // Activate tile
    board.activateTile(currentPlayer);

    // Check treasure chest at position 35
    if (currentPlayer.getPosition() == 35)
    {
        chest.open(currentPlayer);
    }

    // Check winner
    if (currentPlayer.getPosition() == board.getSize() - 1)
    {
        gameOver = true;
        winnerIndex = currentPlayerIndex;
    }
    else
    {
        currentPlayerIndex++;

        if (currentPlayerIndex >= static_cast<int>(players.size()))
        {
            currentPlayerIndex = 0;
        }
    }

    return diceNumber;
}

// Restart game
void GameManager::resetGame()
{
    for (int i = 0; i < static_cast<int>(players.size()); i++)
    {
        players[i].reset();
    }

    chest.reset();

    currentPlayerIndex = 0;
    winnerIndex = -1;
    gameOver = false;
}

// Get current player index
int GameManager::getCurrentPlayerIndex() const
{
    return currentPlayerIndex;
}

// Get number of players
int GameManager::getPlayerCount() const
{
    return static_cast<int>(players.size());
}

// Get player
const Player& GameManager::getPlayer(int index) const
{
    return players.at(index);
}

// Get board
const Board& GameManager::getBoard() const
{
    return board;
}

// Check game over
bool GameManager::isGameOver() const
{
    return gameOver;
}

// Get winner index
int GameManager::getWinnerIndex() const
{
    return winnerIndex;
}

// Check chest status
bool GameManager::isChestOpened() const
{
    return chest.isOpened();
}