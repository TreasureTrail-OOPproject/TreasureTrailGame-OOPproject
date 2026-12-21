#ifndef INVENTORY_H
#define INVENTORY_H

class Inventory
{
private:
    int coins;
    int keys;

public:
    Inventory();

    // Coin functions
    void addCoins(int amount);
    int getCoins() const;

    // Key functions
    void addKeys(int amount);
    int getKeys() const;
    bool useKey();

    // Reset inventory
    void clear();
};

#endif