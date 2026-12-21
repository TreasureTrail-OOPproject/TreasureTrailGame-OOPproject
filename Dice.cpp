#include "Dice.h"
#include <random>

Dice::Dice()
    : generator(std::random_device{}()),
    distribution(1, 6)
{
}

int Dice::roll()
{
    return distribution(generator);
}