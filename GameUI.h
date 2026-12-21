#ifndef GAMEUI_H
#define GAMEUI_H

#include <SFML/Graphics.hpp>
#include <string>
#include "GameManager.h"

class GameUI
{
private:
    sf::RenderWindow window;
    GameManager game;

    sf::Font font;
    bool fontLoaded;

    int lastDice;
    int lastPlayerIndex;

    sf::RectangleShape rollButton;
    sf::RectangleShape restartButton;

    void handleEvents();
    void drawBoard();
    void drawPlayers();
    void drawPanel();
    void drawText(const std::string& message,
        int x, int y, int size,
        sf::Color color);

    sf::Vector2f getTilePosition(int tileIndex);

public:
    GameUI(int numberOfPlayers = 2);
    void run();
};

#endif