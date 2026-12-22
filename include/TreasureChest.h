#pragma once

#include "Player.h"
#include <string>

// ============================================================================
// TreasureChest Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Encapsulation: Chest location, coin reward, and lock state are private.
// - Association: Interacts with a Player's Inventory to verify and consume
//   a key in exchange for a bonus coin reward.
// ============================================================================
class TreasureChest {
private:
    int m_tileIndex;       // 0-based board tile index where this chest sits
    std::string m_name;
    int m_coinReward;
    bool m_isUnlocked;

public:
    TreasureChest(int tileIndex, const std::string& name, int coinReward);

    int getTileIndex() const;
    const std::string& getName() const;
    int getCoinReward() const;
    bool isUnlocked() const;

    // Checks if player has a key in Inventory; if so, unlocks and awards coins.
    // Populates feedbackMessage with what occurred.
    bool tryUnlock(Player& player, std::string& feedbackMessage);

    // Resets lock state when starting a new game
    void reset();
};
