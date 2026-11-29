#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "config.h"
#include "state.h"
#include "util.h"
#include "viewer_iface.h"
#include "logger.h"
#include <iostream>
#include <string>
#include <limits>

// Modular simulation loop using primitive variables
using namespace std;

const char* SAVE_FILE    = "out/savegame.txt";
const char* SUMMARY_FILE = "out/game_summary.txt";

bool handleMoveCommand(int targetFloor, int targetRoom,
                      int& currentFloor, int& currentRoom,
                      int& energy, int& time,
                      const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                      const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                      int& emergencyTripsLeft, bool lift2Operational)
{
    char connectionType;

    // Check whether a direct connection exists
    if (!isDirectlyConnected(currentFloor, currentRoom,
                            targetFloor, targetRoom,
                            horizontalConn, connectionType))
    {
        return false;
    }

    // Check whether the connection can be traversed
    if (!canTraverse(targetFloor, targetRoom,
                    connectionType, inventory, inventoryCount,
                    emergencyTripsLeft, lift2Operational))
    {
        return false;
    }

    int energyCost = 0;
    int timeCost = 0;

    // Determine movement cost
    if (connectionType == 'D' || connectionType == 'S' || connectionType == 'L') //door, locked door, stairs
    {
        energyCost = 2;
        timeCost = 1;
    }
    else if (connectionType == 'W') // window
    {
        energyCost = 3;
        timeCost = 2;
    }
    else if (connectionType == '1') //lift 1
    {
        energyCost = 4;
        timeCost = 3;
    }
    else if (connectionType == '2') //lift 2
    {
        if (!lift2Operational)
            emergencyTripsLeft--;

        energyCost = 4;
        timeCost = 3;
    }

    // Apply movement costs
    applyResourceDelta(energy, time, -energyCost, -timeCost);

    // Update player's location
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                         int& energy, int& time,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int entityCount,
                         bool objectives[NUM_OBJECTIVES], int& score)
{
    // Validate the current location
    if (currentFloor < 1 || currentFloor > NUM_FLOORS)
        return false;

    if (currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    applyResourceDelta(energy, time, -1, -1);

    for (int entity = 0; entity < entityCount; entity++)
    {
        char currentEntity =
            roomEntities[currentFloor - 1][currentRoom - 1][entity];

        if (currentEntity == '4')
        {
            if (!objectives[OBJ_CLUE_4])
            {
                objectives[OBJ_CLUE_4] = true;
                score += 10;
            }
        }

        if (currentEntity == '2')
        {
            if (!objectives[OBJ_CLUE_2])
            {
                objectives[OBJ_CLUE_2] = true;
                score += 10;
            }
        }

        if (currentEntity == '7')
        {
            if (!objectives[OBJ_CLUE_7])
            {
                objectives[OBJ_CLUE_7] = true;
                score += 10;
            }
        }
    }

    return true;
}


bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                         int& energy, int& time, int& score,
                         char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         int& entityCount,
                         char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                         bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor < 1 || currentFloor > NUM_FLOORS)
        return false;

    if (currentRoom < 1 || currentRoom > ROOMS_PER_FLOOR)
        return false;

    int itemIndex = -1;

    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == itemSymbol)
        {
            itemIndex = i;
            break;
        }
    }

    if (itemIndex == -1)
        return false;

    // Clues, the cat, the passenger and the control panel cannot be picked up
    if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7 ||
        itemSymbol == ENT_CAT || itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CONTROL_PANEL)
        return false;

    // The train key stays locked inside the cabinet until it is opened
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])
        return false;

    // Handle resource items separately
    bool resourceItem = false;

    if (itemSymbol == ')' || itemSymbol == '\\' || itemSymbol == '&')
    {
        resourceItem = true;
    }

    // Ordinary items must be added to inventory
    if (!resourceItem)
    {
        if (!addItem(inventory, inventoryCount, itemSymbol))
            return false;
    }

    // Remove the item from the room
    for (int i = itemIndex; i < entityCount - 1; i++)
        roomEntities[currentFloor - 1][currentRoom - 1][i] =
            roomEntities[currentFloor - 1][currentRoom - 1][i + 1];
    roomEntities[currentFloor - 1][currentRoom - 1][entityCount - 1] = ENT_NONE;
    entityCount--;

    // Collection cost
    applyResourceDelta(energy, time, -1, -1);

    // Apply resource-item bonus
    if (itemSymbol == ')')
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
    }
    else if (itemSymbol == '\\')
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
    }
    else if (itemSymbol == '&')
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
    }

    // Update objectives and award collection score
    if (!resourceItem)
    {
        if (itemSymbol == '<' && !objectives[OBJ_MASTER_KEY])
        {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, 10);
        }
        else if (itemSymbol == '^' && !objectives[OBJ_TRAIN_KEY])
        {
            objectives[OBJ_TRAIN_KEY] = true;
            applyScoreDelta(score, 10);
        }
        else if (itemSymbol == '*' && !objectives[OBJ_FUSE_COLLECTED])
        {
            objectives[OBJ_FUSE_COLLECTED] = true;
        }
        else if (itemSymbol == '(' && !objectives[OBJ_LIFT_PASS])
        {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, 20);
        }
        else if (itemSymbol == '@' && !objectives[OBJ_CAT_CARRIER])
        {
            objectives[OBJ_CAT_CARRIER] = true;
        }
    }

    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (currentFloor == 3 && currentRoom == 4 &&
        itemSymbol == '*' &&
        hasItem(inventory, inventoryCount, '*'))
    {
    if (!objectives[OBJ_FUSE_INSTALLED])
    {
        objectives[OBJ_FUSE_INSTALLED] = true;
        removeItem(inventory, inventoryCount, '*');

        applyResourceDelta(energy, time, -1, -1);
        applyScoreDelta(score, 20);

        return true;
    }
    }
    if (currentFloor == 3 && currentRoom == 3 &&
    itemSymbol == '@' &&
    hasItem(inventory, inventoryCount, '@'))
    {
        if (!objectives[OBJ_CAT_SECURED])
        {
            objectives[OBJ_CAT_SECURED] = true;
            removeItem(inventory, inventoryCount, '@');
            applyResourceDelta(energy, time, -1, -1);
            applyScoreDelta(score, 100);
            return true;
        }
    }
    if (currentFloor == 4 && currentRoom == 1 &&
    itemSymbol == '%' &&
    hasItem(inventory, inventoryCount, '%'))
    {
        if (!objectives[OBJ_PASSENGER_RESCUED])
        {
            objectives[OBJ_PASSENGER_RESCUED] = true;
            removeItem(inventory, inventoryCount, '%');
            applyResourceDelta(energy, time, -1, -1);
            applyScoreDelta(score, 100);
            return true;
        }
    }
    return false;

}




bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    // Check location
    if (currentFloor != 5 || currentRoom != 1)
        return false;

    // Check if already unlocked
    if (objectives[OBJ_CABINET_UNLOCKED])
        return false;

    // Check if all clues have been discovered
    
    if (!objectives[OBJ_CLUE_4] ||!objectives[OBJ_CLUE_2] ||
        !objectives[OBJ_CLUE_7])
        return false;

    // Validate code
    char temp[3] = {'4','2','7'};

    for(int i = 0; i < 3; i++)
    {
        if(temp[i] != code[i])
            return false;
    }

    if(code[3] !='\0')
        return false;


    // The map already shows '^' in this room: just open the cabinet
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == ENT_CABINET_TRAIN_KEY)
        {
            objectives[OBJ_CABINET_UNLOCKED] = true;
            applyScoreDelta(score, SCORE_CABINET_UNLOCK);
            return true;
        }
    }

    // Find an empty slot for the Train Key
    for (int i = 0; i < MAX_ENTITIES_PER_ROOM; i++)
    {
        if (roomEntities[currentFloor - 1][currentRoom - 1][i] == CONN_NONE)
        {
            roomEntities[currentFloor - 1][currentRoom - 1][i] = '^';
            entityCount++;

            // Successfully unlocked
            objectives[OBJ_CABINET_UNLOCKED] = true;
            applyScoreDelta(score, 30);

            return true;
        }
    }

    // No room available for the key
    return false;
}


bool checkEndConditions(int energy, int time,
                     bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
        return true;

    if (energy <= 0 || time <= 0)
       {
            objectives[OBJ_MISSION_FAILED] = 1;
            return true;
       } 

    return false;
}
bool handlePrepareTrainCommand(int currentFloor, int currentRoom, int& score,
                              bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_TRAIN_PREPARED])
    {
        cout << "The train has already been prepared!" << endl;
        return false;
    }

    if (currentFloor != 5 || currentRoom != 2)
    {
        cout << "You must be at Floor 5, Room 2 to prepare the train!" << endl;
        return false;
    }

    if (!objectives[OBJ_TRAIN_KEY] || !objectives[OBJ_FUSE_INSTALLED] ||
        !objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED])
    {
        cout << "The train cannot be prepared yet!" << endl;
        cout << "You must:" << endl;
        cout << "- Obtain the Train Key" << endl;
        cout << "- Install the Fuse" << endl;
        cout << "- Rescue the Passenger" << endl;
        cout << "- Secure the Cat" << endl;
        return false;
    }

    cout << "You insert the Train Key into the control panel." << endl;
    cout << "You activate the train systems." << endl;
    cout << "The engine powers up and the train is ready!" << endl;

    objectives[OBJ_TRAIN_PREPARED] = true;
    applyScoreDelta(score, SCORE_PREPARE_TRAIN);

    cout << "You have successfully prepared the train!" << endl;
    cout << "Mission accomplished!" << endl;

    objectives[OBJ_MISSION_WON] = true;
    applyScoreDelta(score, SCORE_MISSION_VICTORY);

    return true;
}

void printQuickStatus(int energy, int time, int score)
{
    cout << "[Energy " << energy << " | Time " << time << " | Score " << score << "]\n";
}

void printHelp()
{
    cout << endl;
    cout << "====================================================================" << endl;
    cout << "                                HELP" << endl;
    cout << "====================================================================" << endl;

    cout << endl;
    cout << "COMMANDS" << endl;
    cout << "--------------------------------------------------------------------" << endl;

    cout << " 1  Move      : go to an adjacent room (door, window, stairs or lift)" << endl;
    cout << " 2  Inspect   : search the room (reveals clue digits)" << endl;
    cout << " 3  Collect   : pick up an item by its symbol" << endl;
    cout << " 4  Use       : use an item on the appropriate object or location" << endl;
    cout << " 5  Unlock    : enter the 3-digit cabinet code (needs all clues)" << endl;
    cout << " 6  Prepare   : prepare and board the train" << endl;
    cout << " 7  Objectives: show the mission objectives checklist" << endl;
    cout << " 8  Status    : player dashboard (position, resources, inventory)" << endl;
    cout << " 9  Map       : building map and current room details" << endl;
    cout << "10  Save      : save the game to out/savegame.txt" << endl;
    cout << "11  Load      : load the game from out/savegame.txt" << endl;
    cout << "12  Help      : show this help" << endl;
    cout << " 0  Quit      : exit the game" << endl;

    cout << endl;
    cout << "HOW TO COMPLETE THE MISSION" << endl;
    cout << "--------------------------------------------------------------------" << endl;
    cout << "1. Explore the building and collect useful items and clues." << endl;
    cout << "2. Find the Master Key and all three cabinet clue digits." << endl;
    cout << "3. Use the clues to unlock the cabinet and obtain the Train Key." << endl;
    cout << "4. Find and collect the Medical Kit and rescue the passenger." << endl;
    cout << "5. Find the Cat Carrier and secure the cat." << endl;
    cout << "6. Find the Fuse and install it in the Control Room." << endl;
    cout << "7. Obtain the Lift Pass to access the lifts." << endl;
    cout << "8. Complete all required objectives before energy or time runs out." << endl;
    cout << "9. Use Prepare to prepare and board the train." << endl;

    cout << endl;
    cout << "GAME COSTS" << endl;
    cout << "--------------------------------------------------------------------" << endl;
    cout << "Movement : Door/Stairs (2E/1T), Window (3E/2T), Lift (4E/3T)" << endl;
    cout << "Actions  : Other actions cost 1E/1T" << endl;

    cout << endl;
    cout << "====================================================================" << endl;
}
// Reads an integer; on bad input it clears the stream and returns -1.
// Returns false only when input is closed (EOF).
static bool readInt(int& value)
{
    if (cin >> value)
        return true;

    if (cin.eof())
        return false;

    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    value = -1;
    return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
                  int& energy, int& time, int& score,
                  char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                  bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                  char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                  char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                  int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    while (1)
    {
        bool lift2Operational = objectives[OBJ_FUSE_INSTALLED] &&
                                hasItem(inventory, inventoryCount, ENT_LIFT_PASS);

        if (checkEndConditions(energy, time, objectives))
            break;

        int command;

        cout << endl << "Enter command";
        cout << endl << "1. Move";
        cout << endl << "2. Inspect";
        cout << endl << "3. Collect";
        cout << endl << "4. Use";
        cout << endl << "5. Unlock Cabinet";
        cout << endl << "6. Prepare Train";
        cout << endl << "7. Objectives";
        cout << endl << "8. Status";
        cout << endl << "9. Map";
        cout << endl << "10. Save";
        cout << endl << "11. Load";
        cout << endl << "12. Help";
        cout << endl << "0. Quit";

        cout << endl << "--------------------------------------" << endl;
        cout << endl << "Choice: ";

        if (!readInt(command))
            break;

        if (command == 0)
            break;

        if (command < 0 || command > 12)
        {
            cout << "Enter the valid command" << endl;
            continue;
        }

        int colInd = playerFloor - 1;
        int rowInd = playerRoom - 1;

        // MOVE
        if (command == 1)
        {
            int targetFloor;
            int targetRoom;

            cout << endl << "Enter destination floor: " << endl;
            if (!readInt(targetFloor))
                break;

            cout << "Enter destination room: " << endl;
            if (!readInt(targetRoom))
                break;

            char connType;

            if (!isDirectlyConnected(playerFloor, playerRoom,
                                    targetFloor, targetRoom,
                                    horizontalConn, connType))
            {
                cout << "You cannot go directly from F"
                     << playerFloor << "-R" << playerRoom << " to F"
                     << targetFloor << "-R" << targetRoom << endl;
            }

            else if (!canTraverse(targetFloor, targetRoom, connType, inventory,
                                 inventoryCount, emergencyTripsLeft, lift2Operational))
            {
                if (connType == CONN_LOCKED_DOOR)
                    cout << "The door is locked. You need the Master Key." << endl;

                else if (connType == '2')
                    cout << "Lift 2 is unavailable: it needs the Lift Pass and a fuse in the "
                            "control panel, or an Emergency Access Card with trips left." << endl;

                else
                    cout << "You cannot pass through that connection." << endl;
            }

            else
            {
                bool usedEmergency = (connType == '2' && !lift2Operational);

                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                 energy, time, horizontalConn, inventory, inventoryCount,
                                 emergencyTripsLeft, lift2Operational);

                cout << "You moved to F" << playerFloor << "-R" << playerRoom << endl;

                if (usedEmergency)
                    cout << "Emergency trip is used. Trips Left : "
                         << emergencyTripsLeft << endl;

                renderDashboard(playerFloor, playerRoom, energy,
                               time, score, inventory, inventoryCount,
                               emergencyTripsLeft);

                printQuickStatus(energy, time, score);
            }
        }

        // INSPECT
        else if (command == 2)
        {
            bool temp_code[3] = { objectives[OBJ_CLUE_4],
                                  objectives[OBJ_CLUE_2],
                                  objectives[OBJ_CLUE_7] };

            if (handleInspectCommand(playerFloor, playerRoom, energy, time,
                                    roomEntities, entityCounts[colInd][rowInd],
                                    objectives, score))
            {
                cout << "You search the room carefully." << endl;

                if (!temp_code[0] && objectives[OBJ_CLUE_4])
                    cout << "Clue discovered: digit 4" << endl;

                if (!temp_code[1] && objectives[OBJ_CLUE_2])
                    cout << "Clue discovered: digit 2" << endl;

                if (!temp_code[2] && objectives[OBJ_CLUE_7])
                    cout << "Clue discovered: digit 7" << endl;

                renderRoomDetails(playerFloor, playerRoom, roomEntities,
                                 entityCounts[colInd][rowInd]);
            }
            else
            {
                cout << "Nothing to inspect here." << endl;
            }

            printQuickStatus(energy, time, score);
        }

        // COLLECT
        else if (command == 3)
        {
            bool alreadyHadCard = hasItem(inventory, inventoryCount, '$');

            char itemSymbol;

            cout << "\nEnter the item symbol to collect: ";
            cin >> itemSymbol;

            if (!cin)
                break;

            if (handleCollectCommand(itemSymbol, playerFloor, playerRoom,
                                    energy, time, score,
                                    roomEntities, entityCounts[playerFloor - 1][playerRoom - 1],
                                    inventory, inventoryCount, objectives))
            {
                cout << "Item collected successfully." << endl;

                if (!alreadyHadCard && hasItem(inventory, inventoryCount, '$'))
                {
                    emergencyTripsLeft = 3;

                    cout << "Emergency Access Card acquired! "
                         << "You now have 3 emergency lift trips." << endl;
                }
            }
            else
            {
                cout << "The item you attempted to collect could not be collected." << endl;
            }

            printQuickStatus(energy, time, score);
        }

        // USE
        else if (command == 4)
        {
            char symbol;

            cout << "\nEnter the item symbol to use: ";
            cin >> symbol;

            if (!cin)
                break;

            if (handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                                 inventory, inventoryCount, objectives))
            {
                if (symbol == ENT_FUSE)
                    cout << "Fuse installed. Lift 2 is now operational!" << endl;

                else if (symbol == ENT_CAT_CARRIER)
                    cout << "The cat is safely secured in the carrier." << endl;

                else if (symbol == ENT_MEDICAL_KIT)
                    cout << "The injured passenger has been treated and rescued." << endl;
            }
            else
            {
                cout << "You can't use '" << symbol
                     << "' here (or you don't have it)." << endl;
            }

            printQuickStatus(energy, time, score);
        }

        // UNLOCK CABINET
        else if (command == 5)
        {
            string temp_valid_code;

            cout << "Enter the cabinet code: " << endl;
            cin >> temp_valid_code;

            if (!cin)
                break;

            if (handleUnlockCabinetCommand(temp_valid_code.c_str(), playerFloor, playerRoom,
                                           objectives, score, roomEntities,
                                           entityCounts[colInd][rowInd]))
            {
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                cout << "Cabinet unlocked successfully!" << endl;
            }
            else
            {
                cout << "Cabinet unlocking failed." << endl;
            }

            printQuickStatus(energy, time, score);
        }

        // PREPARE TRAIN
        else if (command == 6)
        {
            if (handlePrepareTrainCommand(playerFloor, playerRoom, score, objectives))
            {
                cout << "You prepare the train and everyone boards. MISSION ACCOMPLISHED!" << endl;
            }

            printQuickStatus(energy, time, score);
        }

        // OBJECTIVES
        else if (command == 7)
        {
            cout << endl;
            renderObjectivesChecklist(objectives);
        }

        // STATUS
        else if (command == 8)
        {
            renderDashboard(playerFloor, playerRoom, energy, time, score,
                           inventory, inventoryCount, emergencyTripsLeft);
        }

        // MAP
        else if (command == 9)
        {
            renderAsciiBuilding(playerFloor, playerRoom);

            renderRoomDetails(playerFloor, playerRoom, roomEntities,
                             entityCounts[colInd][rowInd]);
        }

        // SAVE
        else if (command == 10)
        {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                    inventory, inventoryCount, objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts))
            {
                cout << "Game saved to " << SAVE_FILE << "." << endl;
            }
            else
            {
                cout << "Could not save the game." << endl;
            }
        }

        // LOAD
        else if (command == 11)
        {
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts))
            {
                cout << "Game loaded successfully from " << SAVE_FILE << "." << endl;

                renderDashboard(playerFloor, playerRoom, energy, time, score,
                               inventory, inventoryCount, emergencyTripsLeft);
            }
            else
            {
                cout << "Could not load the game." << endl;
            }
        }

        // HELP
        else if (command == 12)
        {
            printHelp();
        }
    }

    // ---- End of game: report and summary file ----
    bool victory = objectives[OBJ_MISSION_WON];

    cout << endl << "===========================================" << endl;
    if (victory)
        cout << " MISSION COMPLETE - YOU CAUGHT THE LAST TRAIN!" << endl;
    else if (objectives[OBJ_MISSION_FAILED])
        cout << " MISSION FAILED - YOU RAN OUT OF "
             << (energy <= 0 ? "ENERGY" : "TIME") << "." << endl;
    else
        cout << " GAME ENDED." << endl;
    cout << " Final score: " << score << endl;
    cout << "===========================================" << endl;

    writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory);
}