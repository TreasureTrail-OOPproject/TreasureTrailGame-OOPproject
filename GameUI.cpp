#include "GameUI.h"
#include <sstream>

GameUI::GameUI(int numberOfPlayers)
    : window(sf::VideoMode(1100, 650), "Treasure Trail"),
    game(numberOfPlayers),
    fontLoaded(false),
    lastDice(0),
    lastPlayerIndex(-1)
{
    // Load a font available on Windows.
    fontLoaded = font.loadFromFile("C:/Windows/Fonts/arial.ttf");

    rollButton.setSize(sf::Vector2f(200, 50));
    rollButton.setPosition(800, 350);
    rollButton.setFillColor(sf::Color(40, 150, 80));

    restartButton.setSize(sf::Vector2f(200, 50));
    restartButton.setPosition(800, 420);
    restartButton.setFillColor(sf::Color(50, 100, 180));
}

void GameUI::drawText(const std::string& message,
    int x, int y, int size,
    sf::Color color)
{
    if (!fontLoaded)
        return;

    sf::Text text;
    text.setFont(font);
    text.setString(message);
    text.setCharacterSize(size);
    text.setFillColor(color);
    text.setPosition(static_cast<float>(x),
        static_cast<float>(y));

    window.draw(text);
}

sf::Vector2f GameUI::getTilePosition(int tileIndex)
{
    const float tileSize = 65.0f;
    const float gap = 5.0f;
    const float startX = 30.0f;
    const float startY = 110.0f;

    int row = tileIndex / 10;
    int column = tileIndex % 10;

    // Every second row runs in the opposite direction.
    if (row % 2 == 1)
        column = 9 - column;

    float x = startX + column * (tileSize + gap);
    float y = startY + row * (tileSize + gap);

    return sf::Vector2f(x, y);
}

//void GameUI::drawBoard()
//{
//    const float tileSize = 65.0f;
//
//    for (int i = 0; i < game.getBoard().getSize(); i++)
//    {
//        sf::RectangleShape tile;
//        tile.setSize(sf::Vector2f(tileSize, tileSize));
//        tile.setPosition(getTilePosition(i));
//        tile.setFillColor(game.getBoard().getTile(i).getColor());
//        tile.setOutlineThickness(2);
//        tile.setOutlineColor(sf::Color(50, 50, 50));
//
//        window.draw(tile);
//
//        std::stringstream number;
//        number << i;
//
//        drawText(number.str(),
//            static_cast<int>(getTilePosition(i).x + 4),
//            static_cast<int>(getTilePosition(i).y + 3),
//            13, sf::Color::Black);
//
//        drawText(game.getBoard().getTile(i).getLabel(),
//            static_cast<int>(getTilePosition(i).x + 3),
//            static_cast<int>(getTilePosition(i).y + 43),
//            9, sf::Color::Black);
//    }
//}

void GameUI::drawBoard()
{
    const float tileSize = 65.0f;

    for (int i = 0; i < game.getBoard().getSize(); i++)
    {
        sf::Vector2f tilePosition = getTilePosition(i);

        // Draw the tile.
        sf::RectangleShape tile;
        tile.setSize(sf::Vector2f(tileSize, tileSize));
        tile.setPosition(tilePosition);
        tile.setFillColor(game.getBoard().getTile(i).getColor());
        tile.setOutlineThickness(2);
        tile.setOutlineColor(sf::Color(60, 60, 60));

        window.draw(tile);

        // Draw tile number.
        drawText(std::to_string(i),
            static_cast<int>(tilePosition.x + 4),
            static_cast<int>(tilePosition.y + 3),
            13, sf::Color::Black);

        // Special labels for important tiles.
        if (i == 0)
        {
            drawText("START",
                static_cast<int>(tilePosition.x + 5),
                static_cast<int>(tilePosition.y + 43),
                12, sf::Color::Black);
        }
        else if (i == 39)
        {
            drawText("FINISH",
                static_cast<int>(tilePosition.x + 3),
                static_cast<int>(tilePosition.y + 43),
                11, sf::Color::Black);
        }
        else if (i == 35)
        {
            // Draw the treasure chest body.
            sf::RectangleShape chestBody;
            chestBody.setSize(sf::Vector2f(32, 20));
            chestBody.setPosition(tilePosition.x + 17,
                tilePosition.y + 23);
            chestBody.setFillColor(sf::Color(130, 65, 20));
            chestBody.setOutlineThickness(2);
            chestBody.setOutlineColor(sf::Color(70, 35, 10));

            window.draw(chestBody);

            // Draw the chest lid.
            sf::RectangleShape chestLid;
            chestLid.setSize(sf::Vector2f(34, 8));
            chestLid.setPosition(tilePosition.x + 16,
                tilePosition.y + 17);
            chestLid.setFillColor(sf::Color(190, 120, 35));
            chestLid.setOutlineThickness(1);
            chestLid.setOutlineColor(sf::Color(70, 35, 10));

            window.draw(chestLid);

            // Draw the chest lock.
            sf::RectangleShape chestLock;
            chestLock.setSize(sf::Vector2f(7, 9));
            chestLock.setPosition(tilePosition.x + 29,
                tilePosition.y + 29);
            chestLock.setFillColor(sf::Color::Yellow);

            window.draw(chestLock);

            drawText("CHEST",
                static_cast<int>(tilePosition.x + 13),
                static_cast<int>(tilePosition.y + 51),
                10, sf::Color::Black);
        }
        else
        {
            drawText(game.getBoard().getTile(i).getLabel(),
                static_cast<int>(tilePosition.x + 3),
                static_cast<int>(tilePosition.y + 43),
                9, sf::Color::Black);
        }
    }
    // Board legend
    drawText("BOARD LEGEND", 40, 490, 18,
        sf::Color::White);

    drawText("COIN: +5 Coins", 40, 525, 13,
        sf::Color(255, 215, 0));

    drawText("KEY: Collect a key", 220, 525, 13,
        sf::Color(255, 165, 0));

    drawText("TRAP: Move back 3", 420, 525, 13,
        sf::Color(255, 100, 100));

    drawText("BOOST: Move forward 3", 40, 555, 13,
        sf::Color(100, 255, 100));

    drawText("MYSTERY: Random effect", 280, 555, 13,
        sf::Color(255, 100, 255));

    drawText("SAFE: No effect", 540, 555, 13,
        sf::Color::Cyan);
}

void GameUI::drawPlayers()
{
    for (int i = 0; i < game.getPlayerCount(); i++)
    {
        const Player& player = game.getPlayer(i);

        sf::CircleShape token(12);
        token.setFillColor(player.getColor());
        token.setOutlineThickness(2);
        token.setOutlineColor(sf::Color::White);

        sf::Vector2f tilePosition =
            getTilePosition(player.getPosition());

        // Small offsets help show players sharing one tile.
        float offsetX = (i % 2) * 22.0f;
        float offsetY = (i / 2) * 22.0f;

        token.setPosition(tilePosition.x + 18 + offsetX,
            tilePosition.y + 15 + offsetY);

        window.draw(token);
    }
}



void GameUI::drawPanel()
{
    drawText("TREASURE TRAIL", 800, 35, 27,
        sf::Color(255, 215, 0));

    drawText("PLAYER INFORMATION", 800, 100, 20,
        sf::Color::White);

    for (int i = 0; i < game.getPlayerCount(); i++)
    {
        const Player& player = game.getPlayer(i);

        int y = 145 + i * 75;

        // Highlight the player whose turn is next.
        if (!game.isGameOver() &&
            i == game.getCurrentPlayerIndex())
        {
            sf::RectangleShape highlight;
            highlight.setSize(sf::Vector2f(260, 65));
            highlight.setPosition(790, static_cast<float>(y - 5));
            highlight.setFillColor(sf::Color(255, 255, 255, 35));
            highlight.setOutlineThickness(2);
            highlight.setOutlineColor(player.getColor());

            window.draw(highlight);
        }

        drawText(player.getName(), 800, y, 18,
            player.getColor());

        drawText("Position: " + std::to_string(player.getPosition()),
            800, y + 23, 14, sf::Color::White);

        drawText("Coins: " + std::to_string(player.getCoins()) +
            "   Keys: " + std::to_string(player.getKeys()),
            800, y + 42, 14, sf::Color::White);
    }

    drawText("Last dice: " + std::to_string(lastDice),
        800, 315, 18, sf::Color::White);

    if (game.isChestOpened())
    {
        drawText("TREASURE CHEST: OPENED",
            800, 285, 13, sf::Color::Green);
    }
    else
    {
        drawText("TREASURE CHEST: LOCKED",
            800, 285, 13, sf::Color::Yellow);
    }

    window.draw(rollButton);
    drawText("ROLL DICE", 850, 362, 18, sf::Color::White);

    window.draw(restartButton);
    drawText("RESTART GAME", 835, 432, 18, sf::Color::White);

    if (game.isGameOver())
    {
        const Player& winner =
            game.getPlayer(game.getWinnerIndex());

        drawText("GAME OVER!", 800, 495, 20,
            sf::Color::Yellow);

        drawText(winner.getName() + " WINS!",
            800, 525, 23, sf::Color::Green);
    }
    else
    {
        drawText("CURRENT TURN:", 800, 495, 15,
            sf::Color::White);

        drawText(game.getPlayer(game.getCurrentPlayerIndex()).getName(),
            800, 520, 20,
            game.getPlayer(game.getCurrentPlayerIndex()).getColor());
    }
    drawText("KEYBOARD CONTROLS", 800, 560, 14,
        sf::Color(255,215,0));
    drawText("SPACE / ENTER = ROLL", 800, 580, 12,
        sf::Color::White);
    drawText("R = RESTART   ESC = EXIT", 800, 595, 12,
        sf::Color::White);
}

//void GameUI::handleEvents()
//{
//    sf::Event event;
//
//    while (window.pollEvent(event))
//    {
//        if (event.type == sf::Event::Closed)
//            window.close();
//
//        if (event.type == sf::Event::MouseButtonPressed &&
//            event.mouseButton.button == sf::Mouse::Left)
//        {
//            sf::Vector2f mousePosition =
//                window.mapPixelToCoords(
//                    sf::Vector2i(event.mouseButton.x,
//                        event.mouseButton.y));
//
//            if (rollButton.getGlobalBounds().contains(mousePosition)
//                && !game.isGameOver())
//            {
//                lastPlayerIndex = game.getCurrentPlayerIndex();
//                lastDice = game.playTurn();
//            }
//
//            if (restartButton.getGlobalBounds().contains(mousePosition))
//            {
//                game.resetGame();
//                lastDice = 0;
//                lastPlayerIndex = -1;
//            }
//        }
//    }
//}

void GameUI::handleEvents()
{
    sf::Event event;

    while (window.pollEvent(event))
    {
        if (event.type == sf::Event::Closed)
        {
            window.close();
        }

        if (event.type == sf::Event::KeyPressed)
        {
            // Escape closes the game.
            if (event.key.code == sf::Keyboard::Escape)
            {
                window.close();
            }

            // Space or Enter rolls the dice.
            if ((event.key.code == sf::Keyboard::Space ||
                event.key.code == sf::Keyboard::Enter)
                && !game.isGameOver())
            {
                lastPlayerIndex = game.getCurrentPlayerIndex();
                lastDice = game.playTurn();
            }

            // R restarts the game.
            if (event.key.code == sf::Keyboard::R)
            {
                game.resetGame();
                lastDice = 0;
                lastPlayerIndex = -1;
            }
        }

        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            sf::Vector2f mousePosition =
                window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x,
                        event.mouseButton.y));

            if (rollButton.getGlobalBounds().contains(mousePosition)
                && !game.isGameOver())
            {
                lastPlayerIndex = game.getCurrentPlayerIndex();
                lastDice = game.playTurn();
            }

            if (restartButton.getGlobalBounds().contains(mousePosition))
            {
                game.resetGame();
                lastDice = 0;
                lastPlayerIndex = -1;
            }
        }
    }
}

void GameUI::run()
{
    while (window.isOpen())
    {
        handleEvents();

        window.clear(sf::Color(35, 40, 55));

        drawBoard();
        drawPlayers();
        drawPanel();

        window.display();
    }
}