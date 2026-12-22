#include "Player.h"
#include <algorithm>

Player::Player(const std::string& name, const TokenColor& color)
    : m_name(name.empty() ? "Explorer" : name),
      m_color(color),
      m_position(0),
      m_coins(0),
      m_chestsOpened(0),
      m_protectedFromNegative(false) {
}

const std::string& Player::getName() const {
    return m_name;
}

void Player::setName(const std::string& name) {
    if (!name.empty()) {
        m_name = name;
    }
}

const TokenColor& Player::getColor() const {
    return m_color;
}

void Player::setColor(const TokenColor& color) {
    m_color = color;
}

int Player::getPosition() const {
    return m_position;
}

void Player::setPosition(int newPos, int maxTileIndex) {
    m_position = std::clamp(newPos, 0, maxTileIndex);
}

int Player::moveBy(int delta, int maxTileIndex) {
    int previous = m_position;
    m_position = std::clamp(m_position + delta, 0, maxTileIndex);
    return m_position - previous;
}

int Player::getCoins() const {
    return m_coins;
}

void Player::addCoins(int amount) {
    m_coins = std::max(0, m_coins + amount);
}

int Player::getChestsOpened() const {
    return m_chestsOpened;
}

void Player::incrementChestsOpened() {
    ++m_chestsOpened;
}

bool Player::isProtected() const {
    return m_protectedFromNegative;
}

void Player::setProtected(bool isSafe) {
    m_protectedFromNegative = isSafe;
}

Inventory& Player::getInventory() {
    return m_inventory;
}

const Inventory& Player::getInventory() const {
    return m_inventory;
}

int Player::getKeyCount() const {
    return m_inventory.getKeyCount();
}

int Player::getTotalScore() const {
    // Coins + bonus valuation for unlocked chests & spare keys
    return m_coins + (m_chestsOpened * 25) + (m_inventory.getKeyCount() * 10);
}

void Player::resetForNewMatch() {
    m_position = 0;
    m_coins = 0;
    m_chestsOpened = 0;
    m_protectedFromNegative = false;
    m_inventory.clear();
}
