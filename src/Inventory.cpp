#include "Inventory.h"
#include <algorithm>

Inventory::Inventory()
    : m_keyCount(0) {
}

void Inventory::addKey(int amount) {
    if (amount <= 0) {
        return;
    }
    m_keyCount += amount;
    for (int i = 0; i < amount; ++i) {
        m_items.push_back("Treasure Key");
    }
}

bool Inventory::hasKey() const {
    return m_keyCount > 0;
}

bool Inventory::useKey() {
    if (m_keyCount <= 0) {
        return false;
    }
    --m_keyCount;

    // Remove one "Treasure Key" entry from the descriptive item list
    auto it = std::find(m_items.begin(), m_items.end(), "Treasure Key");
    if (it != m_items.end()) {
        m_items.erase(it);
    }
    return true;
}

int Inventory::getKeyCount() const {
    return m_keyCount;
}

void Inventory::addItem(const std::string& itemName) {
    if (!itemName.empty()) {
        m_items.push_back(itemName);
    }
}

const std::vector<std::string>& Inventory::getItems() const {
    return m_items;
}

int Inventory::getTotalItemCount() const {
    return static_cast<int>(m_items.size());
}

void Inventory::clear() {
    m_keyCount = 0;
    m_items.clear();
}
