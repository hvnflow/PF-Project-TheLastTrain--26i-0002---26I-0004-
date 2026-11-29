#include "logger.h"
#include "util.h"
#include <fstream>
#include <iostream>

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
    ofstream file(filename); //creating file
    if (!file.is_open())
        return false;

    file << "LAST_TRAIN_SAVE 1\n";
    file << playerFloor << ' ' << playerRoom << '\n';
    file << energy << ' ' << time << ' ' << score << ' ' << emergencyTripsLeft << '\n';

    file << inventoryCount; //counting amount of inventory in inventory array 
    for (int i = 0; i < inventoryCount; i++)
        file << ' ' << inventory[i];
    file << '\n';

    for (int i = 0; i < NUM_OBJECTIVES; i++)
        file << (objectives[i] ? 1 : 0) << ' '; //checking wether the objective is completed or not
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

    return file.good(); //return true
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

    // Validate save file header and version
    char header[32];
    int version;

    file >> header >> version;

    if (!file || version != 1)
        return false;

    // Read player state
    file >> playerFloor >> playerRoom >> energy >> time >> score >> emergencyTripsLeft;

    if (!file)
    return false;
    file >> inventoryCount;

    if (!file || inventoryCount < 0 || inventoryCount > MAX_INVENTORY_CAPACITY)
        return false;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
        inventory[i] = ENT_NONE;

    for (int i = 0; i < inventoryCount; i++)
        file >> inventory[i];

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        int v;
        file >> v;
        objectives[i] = (v != 0);
    }

    for (int f = 0; f < NUM_FLOORS; f++)
    {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
        {
            file >> entityCounts[f][r];

            if (!file || entityCounts[f][r] < 0 ||
                entityCounts[f][r] > MAX_ENTITIES_PER_ROOM)
                return false;

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
                roomEntities[f][r][k] = ENT_NONE;

            for (int k = 0; k < entityCounts[f][r]; k++)
                file >> roomEntities[f][r][k];
        }
    }

    if (!file)
        return false;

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