# Treasure Trail — The Ultimate Treasure Hunt

A 2D turn-based local multiplayer board game developed in **C++17** using the **SFML** multimedia library. Players roll a six-sided die to navigate a winding 50-tile tropical island path, encountering special tiles, collecting coins and keys, unlocking bonus treasure chests, and racing to reach the final treasure vault.

## Team Members

| Name | Roll Number |
| --- | --- |
| Alishba Suleman | BCSF25M553 |
| Iram Sarfraz | BCSF25M510 |
| Amina Mukhtar | BCSF25M547 |

---

## Features

- **Local Multiplayer (2–4 Players):** Customizable explorer names and unique token colors on a single screen.
- **50-Tile Winding Island Path:** Organic serpentine S-curve layout rendered over custom 2D island artwork with procedural SFML fallback support.
- **Interactive Turn Flow:** Animated dice rolling, step-by-step hopping pawn movement, particle bursts, and synthesized SFML sound effects (with in-game mute toggle).
- **Special Tiles & Treasure Chests:** Seven polymorphic tile types (`Normal`, `Coin`, `Key`, `Boost`, `Trap`, `Mystery`, `Safe`) plus five unlockable milestone treasure chests.
- **Complete Screen Flow:** Main Menu, Instructions, Expedition Setup, Active Game Board with live HUD & Chest Tracker, and Winner Podium Screen.
- **Persistent Match History:** Automatically records completed match results to a local history file and displays recent records on the Main Menu.
- **Responsive Windowing:** Resizable/maximizable window with aspect-ratio scaling and `F11` fullscreen toggle.

---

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

---

## Gameplay Rules & Controls

- **Controls:**
  - Click **ROLL DICE** or press **`Space`** to roll on your turn.
  - Press **`F11`** to toggle fullscreen mode (`Esc` exits fullscreen or returns from setup/instructions).
  - Click **`SFX: ON / OFF`** or press **`M`** to mute/unmute sound effects.
- **Tile Effects:**
  - **Normal Tile:** Standard trail stop with no special effect.
  - **Coin Tile:** Awards `+15` to `+30` gold coins.
  - **Key Tile:** Adds a Golden Key to the player's `Inventory`.
  - **Boost Tile:** Advances the player forward `+3` spaces.
  - **Trap Tile:** Moves the player backward `2–3` spaces unless protected by a Safe Shield.
  - **Mystery Tile:** Triggers a random outcome (`+25` bonus coins, `+2` forward steps, or `-2` backward steps).
  - **Safe Tile:** Grants a protection shield that blocks the next negative tile effect.
- **Treasure Chests:** Located on Tiles `11`, `22`, `34`, `44`, and `50`. Landing on a locked chest while holding a Key consumes one Key and awards bonus coins.
- **Winning Condition:**
  - **Exact Roll:** Players must land **exactly** on Tile 50 to finish (for example, rolling a `1` from Tile 49; overshooting keeps the player on their current tile for that turn).
  - **Podium Progression:** In 3- and 4-player matches, gameplay continues after `#1` finishes so the remaining players compete to reach Tile 50 for `#2` and `#3` until one player remains.
  - **Bonus Score:** Coins, unlocked chests (`+25` each), and spare keys (`+10` each) contribute to each player's total score.

---

## Build & Run (Microsoft Visual Studio)

### Option 1: CMake in Visual Studio (Recommended)
1. Open **Microsoft Visual Studio** and select **Open a local folder**.
2. Choose the `TreasureTrail` directory. Visual Studio automatically loads `CMakeLists.txt` and `CMakePresets.json`.
   - If the `external/SFML` folder is present (or SFML is installed at `C:\SFML`), the project builds completely offline.
   - Otherwise, CMake automatically fetches SFML 2.6.2 when online.
3. Select **`x64 Release (MSVC)`** or **`x64 Debug (MSVC)`** in the configuration dropdown.
4. Choose `TreasureTrail.exe` as the startup target and press **Ctrl+F5** (or **F5**).

### Option 2: Manual Visual Studio Empty C++ Project
1. Download **SFML 2.6.x or 3.0.x** (Visual C++ 64-bit) from [sfml-dev.org](https://www.sfml-dev.org/download.php) and extract it to `C:\SFML`.
2. Create a new **Empty C++ Project** (`x64`) and add all files from `include/` and `src/`.
3. Set **C++ Language Standard** to **ISO C++17 (`/std:c++17`)**.
4. Add `$(ProjectDir)include` and `C:\SFML\include` to **Additional Include Directories**, and `C:\SFML\lib` to **Additional Library Directories**.
5. Link `sfml-graphics.lib`, `sfml-window.lib`, `sfml-system.lib`, and `sfml-audio.lib` (use `-d.lib` variants for Debug).
6. Copy the runtime `.dll` files from `C:\SFML\bin` and the `assets/` folder next to the compiled executable.

---

## Object-Oriented Design & Architecture

| OOP Principle | Module / Classes | Implementation Details |
| --- | --- | --- |
| **Encapsulation** | `Player`, `Inventory`, `Dice`, `Tile`, `TreasureChest` | Internal state (`m_position`, `m_coins`, `m_keyCount`, `m_isUnlocked`, etc.) is kept `private` and accessed through validated public member functions such as `Player::moveBy()` and `Inventory::useKey()`. |
| **Abstraction** | `Tile` (`include/Tile.h`) | Abstract base class defining a pure virtual interface (`applyEffect()`, `getType()`, `getTypeName()`, `getShortCode()`) that establishes a consistent contract for every board space. |
| **Inheritance** | `NormalTile`, `CoinTile`, `KeyTile`, `TrapTile`, `BoostTile`, `MysteryTile`, `SafeTile` | Seven specialized subclasses inherit publicly from `Tile`, reusing common tile index and coordinate management while implementing distinct gameplay behaviors. |
| **Polymorphism** | `Board` & `GameManager::resolveLandingTile()` | `Board` stores tiles as `std::vector<std::unique_ptr<Tile>>`. `GameManager` resolves tile effects through a base `const Tile&` reference, dynamically dispatching to each concrete tile subclass at runtime. |
| **Composition** | `GameManager`, `Board`, `Player` | Strong ownership modeled with value members and RAII smart pointers (`GameManager` owns `Board`, `Dice`, and `Player` instances; `Player` owns `Inventory`; `Board` owns `Tile` and `TreasureChest` objects). |
| **Association** | `Player`, `Tile`, `TreasureChest`, `GameUI` | Collaborating objects interact via references and pointers without taking ownership (e.g., `TreasureChest::tryUnlock(Player&)` inspects a player's inventory; `GameUI` renders state from `GameManager`). |
| **Separation of Concerns** | Logic Layer vs. `GameUI` | Core game logic classes are completely decoupled from SFML rendering and audio headers; all graphics, windowing, and sound effects reside in `GameUI`. |
| **File Handling** | `GameManager::saveMatchHistory()` & `loadMatchHistory()` | Uses standard `<fstream>` streams (`std::ofstream` and `std::ifstream`) to persist and retrieve match summaries from `match_history.txt`. |
