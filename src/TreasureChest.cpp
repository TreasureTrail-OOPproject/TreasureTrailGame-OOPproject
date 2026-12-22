#include "TreasureChest.h"

TreasureChest::TreasureChest(int tileIndex, const std::string& name, int coinReward)
    : m_tileIndex(tileIndex),
      m_name(name),
      m_coinReward(coinReward),
      m_isUnlocked(false) {
}

int TreasureChest::getTileIndex() const {
    return m_tileIndex;
}

const std::string& TreasureChest::getName() const {
    return m_name;
}

int TreasureChest::getCoinReward() const {
    return m_coinReward;
}

bool TreasureChest::isUnlocked() const {
    return m_isUnlocked;
}

bool TreasureChest::tryUnlock(Player& player, std::string& feedbackMessage) {
    if (m_isUnlocked) {
        feedbackMessage = m_name + " was already unlocked earlier.";
        return false;
    }

    if (player.getInventory().hasKey()) {
        player.getInventory().useKey();
        m_isUnlocked = true;
        player.addCoins(m_coinReward);
        player.incrementChestsOpened();
        player.getInventory().addItem(m_name + " Relic");

        feedbackMessage = player.getName() + " used a Key to unlock the " + m_name +
                          "! +" + std::to_string(m_coinReward) + " bonus coins!";
        return true;
    }

    feedbackMessage = "Found locked " + m_name + " (+" + std::to_string(m_coinReward) +
                      " coins) - collect a Key to unlock it!";
    return false;
}

void TreasureChest::reset() {
    m_isUnlocked = false;
}
