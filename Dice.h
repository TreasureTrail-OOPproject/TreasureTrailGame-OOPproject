#ifndef DICE_H
#define DICE_H

#include <random>

class Dice
{
private:
    std::mt19937 generator;
    std::uniform_int_distribution<int> distribution;

public:
    Dice();

    int roll();
};

#endif