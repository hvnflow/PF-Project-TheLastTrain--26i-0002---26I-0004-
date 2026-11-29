#include "physics.h"
#include "util.h"
#include "config.h"
#include "level.h"
#include <iostream>
#include <cstdlib>
using namespace std;

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
    outConnType = CONN_NONE;

    if (fromF < 1 || fromF > NUM_FLOORS ||
        toF < 1 || toF > NUM_FLOORS ||
        fromR < 1 || fromR > ROOMS_PER_FLOOR ||
        toR < 1 || toR > ROOMS_PER_FLOOR)
    {
        return false;
    }

    // Horizontal connections
    if ((fromF == toF) && (abs(fromR - toR) == 1))
    {
        outConnType = horizontalConn[fromF - 1][(fromR < toR) ? fromR - 1 : toR - 1];

        if (outConnType == 'D' || outConnType == 'W' || outConnType == 'L')
            return true;
    }

    // Special Lift 1 functionality:
    // Connects Floor 1 and Floor 2 between Rooms 2 and 3
    // in any combination, in both directions.
    if ((fromF == 1 && toF == 2) || (fromF == 2 && toF == 1))
    {
        if ((fromR == 2 || fromR == 3) &&
            (toR == 2 || toR == 3))
        {
            outConnType = '1';
            return true;
        }
    }

    // Existing vertical connections
    for (int i = 0; i < NUM_VERTICAL_CONNECTIONS; i++)
    {
        if ((fromF == verticalFromFloor[i] &&
             fromR == verticalFromRoom[i] &&
             toF == verticalToFloor[i] &&
             toR == verticalToRoom[i]) ||

            (fromF == verticalToFloor[i] &&
             fromR == verticalToRoom[i] &&
             toF == verticalFromFloor[i] &&
             toR == verticalFromRoom[i]))
        {
            outConnType = verticalConn[i];
            return true;
        }
    }

    return false;
}
bool canTraverse(int targetFloor, int targetRoom, char connType,
            const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
            int emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor < 1 || targetFloor > NUM_FLOORS ||
        targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR)
    {
        return false;
    }

    // Doors and windows
    if (connType == 'D' || connType == 'W')
        return true;

    // Locked connection requiring Master Key
    if (connType == 'L')
    {
        for (int i = 0; i < inventoryCount; i++)
        {
            if (inventory[i] == '<')
                return true;
        }
    }

    // Stairs
    if (connType == 'S')
        return true;

    // Lift 1: unrestricted access
    if (connType == '1')
        return true;

    // Lift 2: operational access or emergency access
    if (connType == '2')
    {
        bool hasLiftPass = false;
        bool hasEmergencyCard = false;

        for (int i = 0; i < inventoryCount; i++)
        {
            if (inventory[i] == '(')
                hasLiftPass = true;
            else if (inventory[i] == '$')
                hasEmergencyCard = true;
        }

        return (lift2Operational && hasLiftPass) ||
               (hasEmergencyCard && emergencyTripsLeft > 0);
    }

    return false;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime)
{ 
    energy = clampInt(energy+deltaEnergy,0,100);
    time  = clampInt(time+deltaTime,0,100);        
}
void applyScoreDelta(int& score, int deltaScore)
{
    score = clampInt(score+deltaScore,0,520);
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    for(int i = 0; i<inventoryCount ;i++)
    {
        if(inventory[i]==itemSymbol)
            return true;
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY],
             int& inventoryCount, char itemSymbol)
{
    if (inventoryCount < MAX_INVENTORY_CAPACITY)
    {
        inventory[inventoryCount] = itemSymbol;
        inventoryCount++;

        return true;
    }

    return false;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            for (int j = i; j < inventoryCount - 1; j++)
            {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;
            return true;
        }
    }

    return false;
}

