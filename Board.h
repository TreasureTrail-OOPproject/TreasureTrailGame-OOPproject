#ifndef BOARD_H
#define BOARD_H

#include <vector>
#include <memory>
#include "Tile.h"

class Board
{
private:
    std::vector<std::unique_ptr<Tile>> tiles;

public:
    Board();

    int getSize() const;

    const Tile& getTile(int position) const;

    void activateTile(Player& player);
};

#endif