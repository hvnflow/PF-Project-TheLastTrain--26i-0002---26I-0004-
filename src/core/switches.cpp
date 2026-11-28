#include "switches.h"
#include "level.h"
#include "physics.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures
bool canUseLift1(int fromFloor, int toFloor)
{
    return (fromFloor == 1 && toFloor == 2) ||
           (fromFloor == 2 && toFloor == 1);
}

bool canUseLift2(int fromFloor, int toFloor,
                 bool lift2Operational, int emergencyTripsLeft)
{
    bool validFromFloor = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool validToFloor = (toFloor == 2 || toFloor == 4 || toFloor == 5);

    if (!validFromFloor || !validToFloor || fromFloor == toFloor)
    {
        return false;
    }

    if (lift2Operational || emergencyTripsLeft > 0)
    {
        return true;
    }

    return false;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    return hasItem(inventory,inventoryCount,'<');
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
    bool objectives[NUM_OBJECTIVES], int& score)
{
    if (!hasItem(inventory, inventoryCount, '*'))
        return false;

    if (!removeItem(inventory, inventoryCount, '*'))
        return false;

    objectives[OBJ_FUSE_INSTALLED] = true;

    applyScoreDelta(score, 20);

    return true;
}

bool verifyCabinetCode(const char* enteredCode,
                       const bool objectives[NUM_OBJECTIVES])
{
    if (!objectives[OBJ_CLUE_4] ||
        !objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7])
    {
        return false;
    }

    return stringEquals(enteredCode, "427");
}