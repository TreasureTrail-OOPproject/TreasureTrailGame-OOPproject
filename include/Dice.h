#pragma once

#include <random>

// ============================================================================
// Dice Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Encapsulation: Random engine and face range are kept private; callers
//   simply invoke roll() or getLastRoll().
// - Composition: Owned by GameManager to drive turn-based player movement.
// ============================================================================
class Dice {
private:
    int m_sides;
    int m_lastRoll;
    std::mt19937 m_rng;

public:
    explicit Dice(int sides = 6);

    // Generates and stores a random value from 1 to m_sides (default 1..6)
    int roll();

    // Returns the most recent rolled value
    int getLastRoll() const;

    // Returns the number of sides on this die
    int getSides() const;
};
