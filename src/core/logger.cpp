#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ofstream file(filename);
    if (!file.is_open())
        return false;

    file << "LAST_TRAIN_SAVE 1\n";
    file << playerFloor << ' ' << playerRoom << '\n';
    file << energy << ' ' << time << ' ' << score << ' ' << emergencyTripsLeft << '\n';

    file << inventoryCount;
    for (int i = 0; i < inventoryCount; i++)
        file << ' ' << inventory[i];
    file << '\n';

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        file << (objectives[i] ? 1 : 0) << ' ';
    file << '\n';

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            file << entityCounts[f][r];
            for (int k = 0; k < entityCounts[f][r]; k++)
                file << ' ' << roomEntities[f][r][k];
            file << '\n';
        }
    }

    return file.good();
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);
    if (!file.is_open())
        return false;

    // Read everything into temporaries first so a bad file never corrupts the live game
    string header;
    int version;
    int tFloor, tRoom, tEnergy, tTime, tScore, tTrips, tInvCount;
    char tInv[MAX_INVENTORY_CAPACITY];
    bool tObj[NUM_OBJECTIVES];
    char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    file >> header >> version;
    if (!file || header != "LAST_TRAIN_SAVE" || version != 1)
        return false;

    file >> tFloor >> tRoom >> tEnergy >> tTime >> tScore >> tTrips;
    if (!file ||
        tFloor < 1 || tFloor > NUM_FLOORS || tRoom < 1 || tRoom > ROOMS_PER_FLOOR ||
        tEnergy < 0 || tEnergy > MAX_ENERGY || tTime < 0 || tTime > 100 ||
        tScore < 0 || tTrips < 0)
        return false;

    file >> tInvCount;
    if (!file || tInvCount < 0 || tInvCount > MAX_INVENTORY_CAPACITY)
        return false;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        tInv[i] = ENT_NONE;
    for (int i = 0; i < tInvCount; i++)
        file >> tInv[i];

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int v;
        file >> v;
        tObj[i] = (v != 0);
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            file >> tCounts[f][r];
            if (!file || tCounts[f][r] < 0 || tCounts[f][r] > MAX_ENTITIES_PER_ROOM)
                return false;

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
                tEnt[f][r][k] = ENT_NONE;
            for (int k = 0; k < tCounts[f][r]; k++)
                file >> tEnt[f][r][k];
        }
    }

    if (!file)
        return false;

    // Commit
    playerFloor = tFloor;
    playerRoom = tRoom;
    energy = tEnergy;
    time = tTime;
    score = tScore;
    emergencyTripsLeft = tTrips;
    inventoryCount = tInvCount;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = tInv[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++)
        objectives[i] = tObj[i];
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r] = tCounts[f][r];
            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
                roomEntities[f][r][k] = tEnt[f][r][k];
        }

    return true;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream file(filename);
    if (!file.is_open())
    {
        cerr << "Could not write summary report to " << filename << endl;
        return;
    }

    file << "THE LAST TRAIN - GAME SUMMARY\n";
    file << "=============================\n";
    file << "Result           : " << (victory ? "VICTORY" : "DEFEAT / INCOMPLETE") << '\n';
    file << "Final score      : " << score << " / 520\n";
    file << "Energy remaining : " << remainingEnergy << '\n';
    file << "Time remaining   : " << remainingTime << "\n\n";

    file << "Objectives\n";
    file << "----------\n";
    file << "[" << (objectives[OBJ_MASTER_KEY] ? 'X' : ' ') << "] Master Key\n";
    file << "[" << (objectives[OBJ_CLUE_4] ? 'X' : ' ') << "] Clue digit 4\n";
    file << "[" << (objectives[OBJ_CLUE_2] ? 'X' : ' ') << "] Clue digit 2\n";
    file << "[" << (objectives[OBJ_CLUE_7] ? 'X' : ' ') << "] Clue digit 7\n";
    file << "[" << (objectives[OBJ_CABINET_UNLOCKED] ? 'X' : ' ') << "] Cabinet unlocked\n";
    file << "[" << (objectives[OBJ_TRAIN_KEY] ? 'X' : ' ') << "] Train key\n";
    file << "[" << (objectives[OBJ_PASSENGER_RESCUED] ? 'X' : ' ') << "] Passenger rescued\n";
    file << "[" << (objectives[OBJ_CAT_SECURED] ? 'X' : ' ') << "] Cat secured\n";
    file << "[" << (objectives[OBJ_FUSE_INSTALLED] ? 'X' : ' ') << "] Fuse installed\n";
    file << "[" << (objectives[OBJ_LIFT_PASS] ? 'X' : ' ') << "] Lift pass\n";
    file << "[" << (objectives[OBJ_TRAIN_PREPARED] ? 'X' : ' ') << "] Train prepared\n";
}