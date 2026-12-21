#ifndef TREASURECHEST_H
#define TREASURECHEST_H

#include "Player.h"

class TreasureChest
{
private:
    bool opened;
    int reward;

public:
    TreasureChest();

    bool open(Player& player);

    bool isOpened() const;

    void reset();
};

#endif