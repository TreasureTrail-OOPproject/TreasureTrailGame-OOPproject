//////////#include <SFML/Graphics.hpp>
//////////
//////////int main()
//////////{
//////////    sf::RenderWindow window(
//////////        sf::VideoMode(800, 600),
//////////        "Treasure Trail - Graphics Test"
//////////    );
//////////
//////////    sf::CircleShape player(40.f);
//////////    player.setFillColor(sf::Color::Red);
//////////    player.setPosition(100.f, 100.f);
//////////
//////////    sf::RectangleShape tile(
//////////        sf::Vector2f(100.f, 100.f)
//////////    );
//////////
//////////    tile.setFillColor(sf::Color::Yellow);
//////////    tile.setPosition(250.f, 100.f);
//////////
//////////    while (window.isOpen())
//////////    {
//////////        sf::Event event;
//////////
//////////        while (window.pollEvent(event))
//////////        {
//////////            if (event.type == sf::Event::Closed)
//////////                window.close();
//////////        }
//////////
//////////        window.clear(sf::Color(40, 120, 100));
//////////
//////////        window.draw(player);
//////////        window.draw(tile);
//////////
//////////        window.display();
//////////    }
//////////
//////////    return 0;
//////////}
// 
////////#include <iostream>
////////#include "Player.h"
////////#include "Dice.h"
////////
////////using namespace std;
////////
////////int main()
////////{
////////    // Create two players
////////    Player player1("Player 1", sf::Color::Red);
////////    Player player2("Player 2", sf::Color::Blue);
////////
////////    // Create dice
////////    Dice dice;
////////
////////    cout << "===== TREASURE TRAIL =====\n\n";
////////
////////    // Player 1's turn
////////    cout << player1.getName() << "'s turn!\n";
////////
////////    int diceNumber = dice.roll();
////////
////////    cout << "Dice rolled: " << diceNumber << endl;
////////
////////    player1.move(diceNumber);
////////
////////    cout << "Player 1 position: "
////////        << player1.getPosition() << endl;
////////
////////    // Player 2's turn
////////    cout << "\n" << player2.getName() << "'s turn!\n";
////////
////////    diceNumber = dice.roll();
////////
////////    cout << "Dice rolled: " << diceNumber << endl;
////////
////////    player2.move(diceNumber);
////////
////////    cout << "Player 2 position: "
////////        << player2.getPosition() << endl;
////////
////////    // Test coins and keys
////////    player1.addCoins(5);
////////    player1.addKeys(2);
////////
////////    cout << "\nPlayer 1 coins: " << player1.getCoins();
////////    cout << "\nPlayer 1 keys: " << player1.getKeys();
////////
////////    player1.useKey();
////////
////////    cout << "\nKeys after using one: "
////////        << player1.getKeys() << endl;
////////
////////    cout << "\nPart A testing completed!\n";
////////
////////    return 0;
////////}
//////
//////#include <iostream>
//////#include "Player.h"
//////#include "Dice.h"
//////#include "Board.h"
//////
//////using namespace std;
//////
//////int main()
//////{
//////    Player player("Player 1", sf::Color::Red);
//////
//////    Dice dice;
//////
//////    Board board;
//////
//////    cout << "===== TREASURE TRAIL =====\n\n";
//////
//////    cout << "Total board tiles: "
//////        << board.getSize() << endl;
//////
//////    // Test coin tile
//////    cout << "\nTesting Coin Tile:\n";
//////
//////    player.setPosition(3);
//////    board.activateTile(player);
//////
//////    cout << "Coins collected: "
//////        << player.getCoins() << endl;
//////
//////    // Test key tile
//////    cout << "\nTesting Key Tile:\n";
//////
//////    player.setPosition(6);
//////    board.activateTile(player);
//////
//////    cout << "Keys collected: "
//////        << player.getKeys() << endl;
//////
//////    // Test trap tile
//////    cout << "\nTesting Trap Tile:\n";
//////
//////    player.setPosition(9);
//////    board.activateTile(player);
//////
//////    cout << "Position after trap: "
//////        << player.getPosition() << endl;
//////
//////    // Test boost tile
//////    cout << "\nTesting Boost Tile:\n";
//////
//////    player.setPosition(15);
//////    board.activateTile(player);
//////
//////    cout << "Position after boost: "
//////        << player.getPosition() << endl;
//////
//////    // Test mystery tile
//////    cout << "\nTesting Mystery Tile:\n";
//////
//////    player.setPosition(18);
//////    board.activateTile(player);
//////
//////    cout << "Position: " << player.getPosition() << endl;
//////    cout << "Coins: " << player.getCoins() << endl;
//////
//////    cout << "\nPart B testing completed!\n";
//////
//////    return 0;
//////}
////
////#include <iostream>
////#include "GameManager.h"
////
////using namespace std;
////
////int main()
////{
////    // Create a game with 2 players
////    GameManager game(2);
////
////    cout << "===== TREASURE TRAIL =====\n";
////    cout << "Game Started!\n\n";
////
////    // Play 10 turns or stop if someone wins
////    for (int turn = 1; turn <= 10; turn++)
////    {
////        if (game.isGameOver())
////        {
////            break;
////        }
////
////        int currentIndex = game.getCurrentPlayerIndex();
////
////        cout << "Turn " << turn << endl;
////
////        cout << game.getPlayer(currentIndex).getName()
////            << "'s turn!\n";
////
////        int diceNumber = game.playTurn();
////
////        cout << "Dice rolled: " << diceNumber << endl;
////
////        cout << "Player position: "
////            << game.getPlayer(currentIndex).getPosition()
////            << endl;
////
////        cout << "Coins: "
////            << game.getPlayer(currentIndex).getCoins()
////            << endl;
////
////        cout << "Keys: "
////            << game.getPlayer(currentIndex).getKeys()
////            << endl;
////
////        cout << "-------------------------\n";
////    }
////
////    // Check winner
////    if (game.isGameOver())
////    {
////        cout << "\nGAME OVER!\n";
////
////        cout << game.getPlayer(game.getWinnerIndex()).getName()
////            << " is the WINNER!\n";
////    }
////    else
////    {
////        cout << "\n10 turns completed successfully!\n";
////    }
////
////    // Test restarting
////    game.resetGame();
////
////    cout << "\nGame restarted!\n";
////    cout << "Player 1 position: "
////        << game.getPlayer(0).getPosition() << endl;
////
////    return 0;
////}
//
//#include <iostream>
//
//#include "Player.h"
//#include "Inventory.h"
//#include "TreasureChest.h"
//#include "GameManager.h"
//
//using namespace std;
//
//int main()
//{
//    cout << "===== TREASURE TRAIL =====\n\n";
//
//    // Create player
//    Player player1("Player 1", sf::Color::Red);
//
//    // Create treasure chest
//    TreasureChest chest;
//
//    // Test inventory
//    cout << "Testing Inventory:\n";
//
//    player1.addCoins(10);
//    player1.addKeys(2);
//
//    cout << "Coins: " << player1.getCoins() << endl;
//    cout << "Keys: " << player1.getKeys() << endl;
//
//    // Test treasure chest
//    cout << "\nTesting Treasure Chest:\n";
//
//    bool result = chest.open(player1);
//
//    if (result)
//    {
//        cout << "Treasure chest opened successfully!\n";
//    }
//    else
//    {
//        cout << "Treasure chest could not be opened!\n";
//    }
//
//    cout << "Coins after reward: "
//        << player1.getCoins() << endl;
//
//    cout << "Keys remaining: "
//        << player1.getKeys() << endl;
//
//    // Try opening the chest again
//    cout << "\nTrying to open chest again:\n";
//
//    result = chest.open(player1);
//
//    if (result)
//    {
//        cout << "Chest opened!\n";
//    }
//    else
//    {
//        cout << "Chest is already opened!\n";
//    }
//
//    // Test GameManager
//    cout << "\nTesting GameManager:\n";
//
//    GameManager game(2);
//
//    cout << "Players created: "
//        << game.getPlayerCount() << endl;
//
//    cout << "Chest initially opened: "
//        << (game.isChestOpened() ? "Yes" : "No")
//        << endl;
//
//    game.resetGame();
//
//    cout << "Game restarted successfully!\n";
//
//    cout << "\nPart D testing completed!\n";
//
//    return 0;
//}

#include "GameUI.h"

int main()
{
    GameUI game(2);
    game.run();

    return 0;
}