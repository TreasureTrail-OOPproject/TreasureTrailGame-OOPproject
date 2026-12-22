#pragma once

#include <string>
#include <vector>

// ============================================================================
// Inventory Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Encapsulation: Private item list and key count accessed only through
//   validated public member functions.
// - Composition: Each Player owns an Inventory object to store collected items.
// ============================================================================
class Inventory {
private:
    int m_keyCount;
    std::vector<std::string> m_items;

public:
    Inventory();

    // Key management for unlocking TreasureChests
    void addKey(int amount = 1);
    bool hasKey() const;
    bool useKey();
    int getKeyCount() const;

    // General item tracking (e.g., keys, trophies, chest relics)
    void addItem(const std::string& itemName);
    const std::vector<std::string>& getItems() const;
    int getTotalItemCount() const;

    // Reset inventory when starting a new match
    void clear();
};
