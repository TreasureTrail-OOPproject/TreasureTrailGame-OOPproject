#include "Dice.h"

Dice::Dice(int sides)
    : m_sides(sides < 2 ? 6 : sides),
      m_lastRoll(1),
      m_rng(std::random_device{}()) {
}

int Dice::roll() {
    std::uniform_int_distribution<int> dist(1, m_sides);
    m_lastRoll = dist(m_rng);
    return m_lastRoll;
}

int Dice::getLastRoll() const {
    return m_lastRoll;
}

int Dice::getSides() const {
    return m_sides;
}
