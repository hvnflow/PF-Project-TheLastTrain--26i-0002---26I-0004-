#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>

using namespace std;

int main()
{
    // Player State
    int playerFloor = 1;
    int playerRoom = 1;

    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;

    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity and Entity Arrays
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    const char* mapFile = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";

    // Load building map
    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts))
    {
        cerr << "Error: Could not load building map." << endl;
        return 1;
    }

    // Title Screen
    cout << endl;
    cout << "====================================================================" << endl;
    cout << "                         THE LAST TRAIN" << endl;
    cout << "====================================================================" << endl;
    cout << "                    A SURVIVAL SIMULATION" << endl;
    cout << "====================================================================" << endl;

    char choice;

    cout << endl;
    cout << "Load a saved game? (Y/N): ";
    cin >> choice;

    // Load saved game
    bool loadedGame = false;

    if (choice == 'Y' || choice == 'y')
    {
        cout << endl;
        cout << "Loading saved game..." << endl;

        if (!loadGameStateFromFile("out/savegame.txt",
                                   playerFloor, playerRoom,
                                   energy, time, score,
                                   inventory, inventoryCount,
                                   objectives, emergencyTripsLeft,
                                   roomEntities, entityCounts))
        {
            cerr << "Saved-game loading failed (missing or invalid out/savegame.txt)." << endl;
            return 1;
        }

        cout << "Saved game loaded." << endl;
        loadedGame = true;
    }

    // Start a new game
    if (loadedGame)
    {
        // state already restored from the save file
    }
    else if (choice == 'N' || choice == 'n')
    {
        if (!loadInitialState(initStateFile,
                             playerFloor, playerRoom,
                             energy, time, score,
                             inventory, inventoryCount,
                             objectives, emergencyTripsLeft))
        {
            cerr << "Error: Could not load initial state." << endl;
            return 1;
        }

        cout << endl;
        cout << "====================================================================" << endl;
        cout << "                            BUILDING MAP" << endl;
        cout << "====================================================================" << endl;

        renderAsciiBuilding(playerFloor, playerRoom);

        cout << endl;
        cout << "Select your starting location." << endl;

        cout << "Floor (1-" << NUM_FLOORS << "): ";
        cin >> playerFloor;

        cout << "Room (1-" << ROOMS_PER_FLOOR << "): ";
        cin >> playerRoom;

        if (!validateStartingRoom(playerFloor, playerRoom))
        {
            cerr << endl;
            cerr << "Invalid starting position." << endl;
            return 1;
        }
    }
    else
    {
        cerr << "Invalid choice. Please enter Y or N." << endl;
        return 1;
    }

    // Display current room and status
    cout << endl;
    cout << "====================================================================" << endl;
    cout << "                           GAME STARTED" << endl;
    cout << "====================================================================" << endl;

    renderRoomDetails(playerFloor, playerRoom,
                     roomEntities,
                     entityCounts[playerFloor - 1][playerRoom - 1]);

    renderDashboard(playerFloor, playerRoom,
                   energy, time, score,
                   inventory, inventoryCount,
                   emergencyTripsLeft);

    cout << endl;

    renderObjectivesChecklist(objectives);

    // Start simulation
    runSimulation(playerFloor, playerRoom,
                  energy, time, score,
                  inventory, inventoryCount,
                  objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}