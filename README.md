# Treasure Trail -- The Ultimate Treasure Hunt

A 2D, turn-based multiplayer board game developed in **C++** using
**SFML**. Two to four players take turns rolling a six-sided die, moving
along a winding treasure-island path, collecting coins and keys, and
dealing with special tiles. The first player to reach the final treasure
tile wins.

> **Project status:** In development\
> **Course:** Object-Oriented Programming\
> **Team size:** 3 members

------------------------------------------------------------------------

## Table of Contents

-   [About the Game](#about-the-game)
-   [Gameplay](#gameplay)
-   [Features](#features)
-   [OOP Concepts](#oop-concepts)
-   [Planned Class Structure](#planned-class-structure)
-   [Technology Stack](#technology-stack)
-   [Getting Started](#getting-started)
-   [Project Structure](#project-structure)
-   [Team](#team)
-   [Development Plan](#development-plan)
-   [Future Improvements](#future-improvements)

## About the Game

Treasure Trail is a local multiplayer board game for **2--4 players on
one computer**. Each player chooses a name and token colour, then takes
turns rolling a die and travelling along a numbered path. During the
journey, players may collect coins and keys, land on special spaces, and
unlock bonus treasure chests.

The game combines familiar dice-board movement with a treasure-hunt
theme and a small amount of strategy through collectible items and tile
effects.

## Gameplay

1.  Start a new game and enter the players' names.
2.  Choose a token colour for each player.
3.  Players take turns rolling a six-sided die.
4.  Move the active player's token along the board path.
5.  Apply the effect of the tile where the token lands.
6.  Collect coins and keys. A key can be used to unlock a bonus treasure
    chest.
7.  The first player to reach the final treasure tile wins.

The final-tile rule (whether players may reach or pass the tile) will be
defined consistently in the implemented game.

### Tile Types

  -----------------------------------------------------------------------
  Tile                                Effect
  ----------------------------------- -----------------------------------
  `Normal Tile`                         No special effect.

  `Coin Tile`                           Adds coins to the player's total.

  `Key Tile`                            Gives the player a key for a bonus
                                      chest.

  `Trap Tile`                           Moves the player backwards by a
                                      fixed number of spaces.

  `Boost Tile`                          Moves the player forwards by a
                                      fixed number of spaces.

  `Mystery Tile`                        Triggers a random outcome, such as
                                      bonus coins, an extra move, or
                                      backward movement.

   `Safe Tile`                           Protects the player from negative
                                 
tile effects for the current turn.
  -----------------------------------------------------------------------

## Features

-   Local multiplayer for 2--4 players.
-   Player name and token-colour selection.
-   A winding board with approximately 40--50 connected spaces.
-   Six-sided dice and turn-based token movement.
-   Special tiles with different effects.
-   Coin and key collection.
-   Bonus treasure chests.
-   Main menu, instructions screen, turn indicator, player status and
    winner screen.
-   Option to play again or return to the main menu.

Features may be adjusted during development to keep the core game stable
and achievable within the project timeline.

## OOP Concepts

The project is intended to demonstrate the following concepts through
practical implementation:

-   **Encapsulation:** Keep player data, inventory contents and tile
    properties private, and access them through public member functions.
-   **Abstraction:** Define common tile behaviour through a base `Tile`
    interface.
-   **Inheritance:** Create specialized tile classes from the base
    `Tile` class.
-   **Polymorphism:** Call an overridden tile-effect function through a
    base-class pointer or reference.
-   **Composition:** Let the `GameManager` coordinate core components
    such as the board and dice.
-   **Association:** Players interact with the board and the tiles on
    which they land.
-   **File handling:** Optionally save high scores or match history.

Constructors, destructors and STL containers (for example,
`std::vector`) will also be used where appropriate.

## Planned Class Structure

  -----------------------------------------------------------------------
  Class                               Responsibility
  ----------------------------------- -----------------------------------
  `GameManager`                       Controls game flow, turns, player
                                      order and the end condition.

  `Board`                             Stores the ordered path of tiles
                                      and their display positions.

  `Tile`                              Base class defining the common
                                      interface for tile effects.

  `CoinTile` / `KeyTile`              Award coins or keys to a player.

  `TrapTile` / `BoostTile`            Apply backward or forward movement.

  `MysteryTile` / `SafeTile`          Handle random outcomes or
                                      protection from negative effects.

  `Player`                            Stores player name, token colour,
                                      position and game status.

  `Dice`                              Generates a value from one to six.

  `Inventory`                         Manages collectible items such as
                                      keys (and coins if the team chooses
                                      to manage both here).

  `TreasureChest`                     Checks whether a player has the
                                      required key and awards the chest
                                      reward.

  `GameUI`                            Displays menus, board information,
                                      player status and messages.
  -----------------------------------------------------------------------

The final class responsibilities may be refined during implementation to
avoid storing the same data in multiple classes.

## Technology Stack

-   **Language:** C++
-   **Graphics and window handling:** SFML
-   **IDE:** Visual Studio Community 2022 (recommended) or Visual Studio
    Code
-   **Build system:** CMake (if adopted by the team)
-   **Version control:** Git and GitHub

All team members should use a compatible compiler and the same SFML
major version and project configuration.

## Getting Started

### Prerequisites

Install the following before building the project:

1.  A C++ compiler.
2.  SFML (use the same major version configured by the project).
3.  CMake, if the repository uses CMake.
4.  Git.
5.  Visual Studio Community with the **Desktop development with C++**
    workload, or Visual Studio Code with the required C++ and CMake
    tools.

### Clone the Repository

Replace the placeholder below with the actual GitHub repository URL:

``` bash
git clone https://github.com/YOUR-USERNAME/Treasure-Trail.git
cd Treasure-Trail
```

### Build and Run

**If the project uses CMake**, and a `CMakeLists.txt` file is present in
the repository root:

``` bash
cmake -S . -B build
cmake --build build
```

Run the generated executable from the build directory appropriate to
your operating system and build configuration.

**If the project does not use CMake**, follow the project-specific SFML
setup instructions and configure the SFML include paths, libraries and
runtime files for your compiler.

> Build instructions will be updated once the final SFML version,
> compiler and project configuration have been selected. SFML 2 and SFML
> 3 have API differences, so use the version specified by the project
> rather than mixing tutorials or libraries from different versions.

## Project Structure

The planned folder structure is:

``` text
Treasure-Trail/
├── include/             # Header files (.h / .hpp)
├── src/                 # C++ source files (.cpp)
├── assets/
│   ├── images/          # Board, tokens and item images
│   ├── fonts/           # Fonts used by the game
│   └── sounds/          # Optional sound effects
├── docs/                # Proposal and project documentation
├── CMakeLists.txt       # Build configuration (if using CMake)
└── README.md
```

The actual structure may change as the project develops. Asset paths
should be relative to the project so that the game can run on other team
members' computers.

## Team

-   **Amina Mukhtar** --- Roll No. BCSF25M547
-   **Alishba Suleman** --- Roll No. BCSF25M553
-   **Iram Sarfraz** --- Roll No. BCSF25M510

## Development Plan

  -----------------------------------------------------------------------
  Timeline                            Planned Work
  ----------------------------------- -----------------------------------
  Days 1--2                           Confirm rules, design the board and
                                      finalize class responsibilities.

  Days 3--5                           Implement player setup, dice,
                                      turns, board path and basic
                                      movement.

  Days 6--8                           Implement tile inheritance and
                                      effects, coins, keys and treasure
                                      chests; achieve a playable version.

  Days 9--10                          Build the graphical interface and
                                      add movement feedback.

  Days 11--12                         Integrate modules and test turns,
                                      tile effects and winning
                                      conditions.

  Days 13--14                         Fix bugs, prepare instructions and
                                      complete the demonstration.
  -----------------------------------------------------------------------

## Future Improvements

Possible improvements, only if the core game is complete, include
additional board themes, more tile effects, sound effects and a saved
match-history or high-score feature.

------------------------------------------------------------------------

**Note:** This is a student OOP project. The README describes the
planned game; screenshots, confirmed build instructions and completed
features should be added as development progresses.

