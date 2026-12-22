#include "Tile.h"
#include <random>

// ============================================================================
// Base Tile Implementation
// ============================================================================
Tile::Tile(int index, Point2D position)
    : m_index(index), m_position(position) {
}

int Tile::getIndex() const {
    return m_index;
}

int Tile::getDisplayNumber() const {
    return m_index + 1;
}

Point2D Tile::getPosition() const {
    return m_position;
}

void Tile::setPosition(Point2D position) {
    m_position = position;
}

// ============================================================================
// NormalTile
// ============================================================================
NormalTile::NormalTile(int index, Point2D position)
    : Tile(index, position) {
}

TileEffectResult NormalTile::applyEffect(Player& player, int totalTiles) const {
    TileEffectResult result;
    if (getIndex() == totalTiles - 1) {
        result.message = player.getName() + " reached the Final Treasure Tile!";
    } else if (getIndex() == 0) {
        result.message = player.getName() + " is at the Starting Camp.";
    } else {
        result.message = player.getName() + " landed safely on Tile " +
                         std::to_string(getDisplayNumber()) + ".";
    }
    return result;
}

TileType NormalTile::getType() const {
    return TileType::Normal;
}

std::string NormalTile::getTypeName() const {
    return "Normal Tile";
}

std::string NormalTile::getShortCode() const {
    return "";
}

// ============================================================================
// CoinTile
// ============================================================================
CoinTile::CoinTile(int index, Point2D position, int coinAmount)
    : Tile(index, position), m_coinAmount(coinAmount) {
}

int CoinTile::getCoinAmount() const {
    return m_coinAmount;
}

TileEffectResult CoinTile::applyEffect(Player& player, int /*totalTiles*/) const {
    player.addCoins(m_coinAmount);

    TileEffectResult result;
    result.coinsAwarded = m_coinAmount;
    result.message = player.getName() + " found a Coin Stash! +" +
                     std::to_string(m_coinAmount) + " coins!";
    return result;
}

TileType CoinTile::getType() const {
    return TileType::Coin;
}

std::string CoinTile::getTypeName() const {
    return "Coin Tile";
}

std::string CoinTile::getShortCode() const {
    return "$";
}

// ============================================================================
// KeyTile
// ============================================================================
KeyTile::KeyTile(int index, Point2D position)
    : Tile(index, position) {
}

TileEffectResult KeyTile::applyEffect(Player& player, int /*totalTiles*/) const {
    player.getInventory().addKey(1);

    TileEffectResult result;
    result.keysAwarded = 1;
    result.message = player.getName() + " picked up a Golden Key! (Keys: " +
                     std::to_string(player.getKeyCount()) + ")";
    return result;
}

TileType KeyTile::getType() const {
    return TileType::Key;
}

std::string KeyTile::getTypeName() const {
    return "Key Tile";
}

std::string KeyTile::getShortCode() const {
    return "K";
}

// ============================================================================
// TrapTile
// ============================================================================
TrapTile::TrapTile(int index, Point2D position, int penaltySteps)
    : Tile(index, position), m_penaltySteps(penaltySteps) {
}

int TrapTile::getPenaltySteps() const {
    return m_penaltySteps;
}

TileEffectResult TrapTile::applyEffect(Player& player, int totalTiles) const {
    TileEffectResult result;

    // Check SafeTile shield protection first
    if (player.isProtected()) {
        player.setProtected(false);
        result.shieldBlockedTrap = true;
        result.message = player.getName() + "'s Safe Shield blocked the Trap on Tile " +
                         std::to_string(getDisplayNumber()) + "!";
        return result;
    }

    int actualDelta = player.moveBy(-m_penaltySteps, totalTiles - 1);
    result.movementDelta = actualDelta;
    result.message = "Oh no! " + player.getName() + " triggered a Trap! Moved back " +
                     std::to_string(-actualDelta) + " spaces to Tile " +
                     std::to_string(player.getPosition() + 1) + ".";
    return result;
}

TileType TrapTile::getType() const {
    return TileType::Trap;
}

std::string TrapTile::getTypeName() const {
    return "Trap Tile";
}

std::string TrapTile::getShortCode() const {
    return "!";
}

// ============================================================================
// BoostTile
// ============================================================================
BoostTile::BoostTile(int index, Point2D position, int boostSteps)
    : Tile(index, position), m_boostSteps(boostSteps) {
}

int BoostTile::getBoostSteps() const {
    return m_boostSteps;
}

TileEffectResult BoostTile::applyEffect(Player& player, int totalTiles) const {
    int actualDelta = player.moveBy(m_boostSteps, totalTiles - 1);

    TileEffectResult result;
    result.movementDelta = actualDelta;
    result.message = "Wind Boost! " + player.getName() + " zoomed forward +" +
                     std::to_string(actualDelta) + " spaces to Tile " +
                     std::to_string(player.getPosition() + 1) + "!";
    return result;
}

TileType BoostTile::getType() const {
    return TileType::Boost;
}

std::string BoostTile::getTypeName() const {
    return "Boost Tile";
}

std::string BoostTile::getShortCode() const {
    return ">>";
}

// ============================================================================
// MysteryTile
// ============================================================================
MysteryTile::MysteryTile(int index, Point2D position)
    : Tile(index, position) {
}

TileEffectResult MysteryTile::applyEffect(Player& player, int totalTiles) const {
    // Thread-local random engine so every MysteryTile trigger feels unpredictable
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> outcomeDist(0, 2);

    int outcome = outcomeDist(rng);
    TileEffectResult result;

    if (outcome == 0) {
        // Outcome 1: Bonus coins
        constexpr int bonusCoins = 25;
        player.addCoins(bonusCoins);
        result.coinsAwarded = bonusCoins;
        result.message = "Mystery Box! " + player.getName() + " discovered +" +
                         std::to_string(bonusCoins) + " bonus coins!";
    } else if (outcome == 1) {
        // Outcome 2: Extra forward move
        int actualDelta = player.moveBy(2, totalTiles - 1);
        result.movementDelta = actualDelta;
        result.message = "Mystery Shortcut! " + player.getName() + " jumped ahead +" +
                         std::to_string(actualDelta) + " spaces to Tile " +
                         std::to_string(player.getPosition() + 1) + "!";
    } else {
        // Outcome 3: Backward movement (respects SafeTile protection)
        if (player.isProtected()) {
            player.setProtected(false);
            result.shieldBlockedTrap = true;
            result.message = "Mystery Curse blocked! " + player.getName() +
                             "'s Safe Shield prevented moving backward!";
        } else {
            int actualDelta = player.moveBy(-2, totalTiles - 1);
            result.movementDelta = actualDelta;
            result.message = "Mystery Whirlwind! " + player.getName() + " pushed back " +
                             std::to_string(-actualDelta) + " spaces to Tile " +
                             std::to_string(player.getPosition() + 1) + ".";
        }
    }

    return result;
}

TileType MysteryTile::getType() const {
    return TileType::Mystery;
}

std::string MysteryTile::getTypeName() const {
    return "Mystery Tile";
}

std::string MysteryTile::getShortCode() const {
    return "?";
}

// ============================================================================
// SafeTile
// ============================================================================
SafeTile::SafeTile(int index, Point2D position)
    : Tile(index, position) {
}

TileEffectResult SafeTile::applyEffect(Player& player, int /*totalTiles*/) const {
    TileEffectResult result;
    bool alreadyProtected = player.isProtected();
    player.setProtected(true);
    result.shieldActivated = true;

    if (alreadyProtected) {
        result.message = "Safe Sanctuary! " + player.getName() +
                         "'s protection shield remains active.";
    } else {
        result.message = "Safe Sanctuary! " + player.getName() +
                         " is now protected from the next negative tile effect!";
    }
    return result;
}

TileType SafeTile::getType() const {
    return TileType::Safe;
}

std::string SafeTile::getTypeName() const {
    return "Safe Tile";
}

std::string SafeTile::getShortCode() const {
    return "S";
}
