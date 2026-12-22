# Treasure Trail -- The Ultimate Treasure Hunt

A 2D, turn-based local multiplayer board game developed in **C++17** using the **SFML** multimedia library. Players roll a six-sided die to navigate a winding 50-tile tropical island path, encounter special tiles, collect coins and keys, unlock bonus treasure chests, and race to reach the final treasure vault.

> **Project status:** Implemented game project  
> **Course:** Object-Oriented Programming  
> **Team size:** 3 members

---

## Table of Contents

- [About the Game](#about-the-game)
- [Gameplay](#gameplay)
- [Features](#features)
- [OOP Concepts](#object-oriented-design--architecture)
- [Class Structure](#class-structure)
- [Technology Stack](#technology-stack)
- [Getting Started](#getting-started)
- [Project Structure](#project-structure)
- [Team](#team)

## About the Game

## Project Structure

```text
TreasureTrail/
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── assets/
│   └── island_bg.jpg
├── include/
│   ├── Board.h
│   ├── Dice.h
│   ├── GameManager.h
│   ├── GameUI.h
│   ├── Inventory.h
│   ├── Player.h
│   ├── Tile.h
│   └── TreasureChest.h
└── src/
    ├── Board.cpp
    ├── Dice.cpp
    ├── GameManager.cpp
    ├── GameUI.cpp
    ├── Inventory.cpp
    ├── Player.cpp
    ├── Tile.cpp
    ├── TreasureChest.cpp
    └── main.cpp
```


Treasure Trail is a local multiplayer board game for **2–4 players on one computer**. Each player enters an explorer name and uses a uniquely coloured token. Players take turns rolling a six-sided die and moving along a winding 50-tile path across a tropical island.

During the expedition, players can collect gold coins and golden keys, encounter special tiles, and unlock milestone treasure chests. The game combines familiar dice-based board movement with a treasure-hunt theme, collectible items, tile effects, and a final scoring system.

The game includes a complete screen flow, from the main menu and expedition setup to the active board and winner podium.

## Gameplay

1. Start the game from the main menu.
2. Open the expedition setup and enter the explorers' names.
3. Choose the number of players (2–4) and their token colours.
4. Players take turns rolling the six-sided die by clicking **ROLL DICE** or pressing `Space`.
5. The active player's token moves along the island path, one tile at a time.
6. The effect of the tile where the player lands is applied.
7. Collect coins and keys, use keys to unlock treasure chests, and try to reach the final vault.
8. Completed match results are saved to the local match-history file.

### Tile Types

| Tile | Effect |
| --- | --- |
| **Normal Tile** | A standard trail stop with no special effect. |
| **Coin Tile** | Awards between 15 and 30 gold coins. |
| **Key Tile** | Adds a Golden Key to the player's inventory. |
| **Boost Tile** | Advances the player forward by 3 spaces. |
| **Trap Tile** | Moves the player backward by 2–3 spaces unless protected by a Safe Shield. |
| **Mystery Tile** | Triggers a random outcome: +25 bonus coins, +2 forward steps, or −2 backward steps. |
| **Safe Tile** | Grants a protection shield that blocks the next negative tile effect. |

### Treasure Chests

Five milestone treasure chests are placed along the path on **Tiles 11, 22, 34, 44, and 50**. When a player lands on a locked chest while holding a key, one key is consumed and the chest is unlocked. Each unlocked chest contributes **25 bonus points** to the player's final score.

### Winning and Scoring

- **Exact Roll:** A player must land exactly on Tile 50 to finish. For example, a player on Tile 49 must roll a 1. If a roll would move the player beyond Tile 50, the player remains on their current tile for that turn.
- **Podium Progression:** In a 3- or 4-player match, the game continues after the first player finishes. The remaining players continue competing for second and third place until only one player remains.
- **Bonus Score:** A player's total score includes collected coins, 25 points for every unlocked chest, and 10 points for each spare key.

### Controls

| Control | Action |
| --- | --- |
| Click **ROLL DICE** or press `Space` | Roll the die on the active player's turn. |
| `F11` | Toggle fullscreen mode. |
| `Esc` | Exit fullscreen mode or return from the setup/instructions screen. |
| Click **SFX: ON / OFF** or press `M` | Mute or unmute sound effects. |

## Features

- **Local multiplayer (2–4 players):** Custom explorer names and unique token colours on one screen.
- **50-tile winding island path:** An organic serpentine S-curve layout displayed over tropical island artwork, with procedural SFML fallback support.
- **Interactive turn flow:** Animated dice rolling and step-by-step pawn movement.
- **Visual and audio feedback:** Particle bursts and synthesized SFML sound effects, with an in-game mute toggle.
- **Seven tile types:** Normal, Coin, Key, Boost, Trap, Mystery and Safe tiles, each with its own behaviour.
- **Five unlockable treasure chests:** Milestone chests placed at Tiles 11, 22, 34, 44 and 50.
- **Complete screen flow:** Main Menu, Instructions, Expedition Setup, Active Game Board with live HUD and Chest Tracker, and Winner Podium Screen.
- **Persistent match history:** Completed match results are automatically saved to a local history file and recent records are displayed on the Main Menu.
- **Responsive windowing:** Resizable and maximizable game window with aspect-ratio scaling and an `F11` fullscreen toggle.

## Object-Oriented Design & Architecture

The project uses object-oriented programming to keep game data, rules, and graphical presentation organized into separate modules.

| OOP Principle | Module / Classes | Implementation Details |
| --- | --- | --- |
| **Encapsulation** | `Player`, `Inventory`, `Dice`, `Tile`, `TreasureChest` | Internal state such as player position, coin count, key count and chest status is kept private and accessed through public member functions. Examples include `Player::moveBy()` and `Inventory::useKey()`. |
| **Abstraction** | `Tile` | `Tile` is an abstract base class. It defines the common interface for tile behaviour through pure virtual functions such as `applyEffect()`, `getType()`, `getTypeName()` and `getShortCode()`. |
| **Inheritance** | Tile subclasses | `NormalTile`, `CoinTile`, `KeyTile`, `TrapTile`, `BoostTile`, `MysteryTile` and `SafeTile` publicly inherit from `Tile` and implement their own tile behaviour. |
| **Polymorphism** | `Board`, `GameManager::resolveLandingTile()` | The board stores tiles using `std::vector<std::unique_ptr<Tile>>`. The game manager works with a base-class `const Tile&` reference, allowing the correct subclass implementation to be called at runtime. |
| **Composition** | `GameManager`, `Player`, `Board` | Objects own the components that form part of their state. `GameManager` owns the board, dice and player instances; `Player` owns an `Inventory`; and `Board` owns its tile and treasure-chest objects. |
| **Association** | `Player`, `Tile`, `TreasureChest`, `GameUI` | Objects collaborate through references and pointers without transferring ownership. For example, `TreasureChest::tryUnlock(Player&)` checks a player's inventory, while `GameUI` displays information obtained from `GameManager`. |
| **Separation of Concerns** | Game logic and `GameUI` | Core game logic is kept separate from SFML rendering and audio. Graphics, window handling and sound effects are managed by `GameUI`. |
| **File Handling** | `GameManager::saveMatchHistory()`, `GameManager::loadMatchHistory()` | Standard file streams (`std::ofstream` and `std::ifstream`) save and load match summaries in `match_history.txt`. |

The project also uses C++ features such as constructors, destructors, STL containers, smart pointers and RAII to manage objects and resources.

## Class Structure

| Class | Responsibility |
| --- | --- |
| `GameManager` | Coordinates the game flow, player turns, tile effects, winning positions, scoring and match history. |
| `Board` | Creates and manages the 50-tile path, tile positions and treasure chests. |
| `Tile` | Abstract base class that defines the common interface for board tiles. |
| `NormalTile` | Represents a normal tile without a special effect. |
| `CoinTile` | Awards gold coins to the player. |
| `KeyTile` | Adds a key to the player's inventory. |
| `BoostTile` | Moves the player forward. |
| `TrapTile` | Moves the player backward unless shield protection applies. |
| `MysteryTile` | Selects and applies a random outcome. |
| `SafeTile` | Gives the player protection against the next negative tile effect. |
| `Player` | Stores a player's name, token colour, position, score-related state and inventory. |
| `Dice` | Generates a random value from one to six. |
| `Inventory` | Manages a player's collectible items, including keys and coins. |
| `TreasureChest` | Checks whether a player has a key, unlocks a chest and awards its reward. |
| `GameUI` | Handles screens, menus, board rendering, player information, animations, window events and sound effects. |

## Technology Stack

- **Programming language:** C++17
- **Graphics, window handling and audio:** SFML 2.6.2
- **IDE:** Microsoft Visual Studio Community
- **Build system:** CMake
- **Version control:** Git and GitHub
- **Data persistence:** C++ file handling with `<fstream>`

## Getting Started

### Prerequisites

Install or configure the following before building the project:

1. Microsoft Visual Studio with the **Desktop development with C++** workload.
2. A compatible x64 MSVC C++ compiler.
3. CMake support in Visual Studio.
4. SFML 2.6.2, if it is not supplied through the project's external dependency folder or fetched by CMake.
5. Git, if you want to clone the repository.

### Clone the Repository

```bash
git clone https://github.com/TreasureTrail-OOPproject/TreasureTrailGame-OOPproject.git
cd TreasureTrailGame-OOPproject
```

### Build and Run

#### Option 1: CMake in Visual Studio (Recommended)

1. Open **Microsoft Visual Studio**.
2. Select **Open a local folder**.
3. Choose the `TreasureTrail` project directory containing `CMakeLists.txt`.
4. Allow Visual Studio to configure the CMake project.
   - If the `external/SFML` folder is present, or SFML is installed at `C:\SFML`, the project can use that local copy.
   - Otherwise, the CMake configuration can fetch SFML 2.6.2 when an internet connection is available.
5. Select **x64 Release (MSVC)** or **x64 Debug (MSVC)** from the configuration dropdown.
6. Select `TreasureTrail.exe` as the startup target.
7. Press `Ctrl+F5` to run without debugging, or `F5` to run with debugging.

#### Option 2: Manual Visual Studio Empty C++ Project

1. Download the **SFML 2.6.x Visual C++ 64-bit** package from [the official SFML website](https://www.sfml-dev.org/) and extract it to `C:\SFML`.
2. Create an **Empty C++ Project** in Visual Studio and select the `x64` platform.
3. Add all `.h` files from `include/` and all `.cpp` files from `src/` to the project.
4. Set the C++ language standard to **ISO C++17 (`/std:c++17`)**.
5. Add `$(ProjectDir)include` and `C:\SFML\include` to **Additional Include Directories**.
6. Add `C:\SFML\lib` to **Additional Library Directories**.
7. Link `sfml-graphics.lib`, `sfml-window.lib`, `sfml-system.lib` and `sfml-audio.lib`. Use the corresponding `-d.lib` libraries for Debug configuration.
8. Copy the required runtime `.dll` files from `C:\SFML\bin` and the `assets/` folder next to the compiled executable.

> **Important:** Use the SFML version and compiler configuration expected by the project. SFML 2 and SFML 3 have API differences, so their libraries and code examples should not be mixed.

## Team

| Name | Roll Number |
| --- | --- |
| Alishba Suleman | BCSF25M553 |
| Iram Sarfraz | BCSF25M510 |
| Amina Mukhtar | BCSF25M547 |

---

**Note:** Keep the `assets/` folder and the required SFML runtime files available alongside the built application when running the game on another computer. The match-history file is created or updated locally by the game.
