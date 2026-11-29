#include "viewer_iface.h"
#include <fstream>
#include "level.h"
#include <iostream>
#include "util.h"
#include <string>
#include <cstring>

using namespace std;

// Terminal UI and dashboard rendering using primitive parameters
const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] =
{
    {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
    {"Lounge", "Archive", "Lab", "Meeting Room"},
    {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
    {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
    {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
};

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    cout << "====================================================================" << endl;
    cout << "                         PLAYER DASHBOARD" << endl;
    cout << "====================================================================" << endl;

    cout << endl << "CURRENT POSITION" << endl;

    cout << endl << "Player Location : Floor " << playerFloor
         << " | Room " << playerRoom << endl;

    cout << "Room Name: " << roomNames[playerFloor - 1][playerRoom - 1] << endl;

    cout << endl;
    cout << "--------------------------------------------------------------------" << endl;

    cout << "\nPLAYER STATUS" << endl;

    cout << "Energy         : " << energy << " / 100" << endl;
    cout << "Time Remaining : " << time << endl;
    cout << "Score          : " << score << endl;

    cout << endl;
    cout << "--------------------------------------------------------------------" << endl;

    cout << "\nINVENTORY" << endl;

    if (inventoryCount == 0)
    {
        cout << "Inventory is empty." << endl;
    }
    else
    {
        for (int i = 0; i < inventoryCount; i++)
        {
            cout << inventory[i] << " = "
                 << getEntityName(inventory[i]) << endl;
        }
    }

    cout << endl;
    cout << "--------------------------------------------------------------------" << endl;

    cout << "\nEMERGENCY ACCESS" << endl;

    cout << "Emergency Lift Trips Remaining: " << emergencyTripsLeft << endl;
}

void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    ifstream file("./data/building.txt");

    if (!file.is_open())
    {
        cout << "Error: Cannot open building.txt" << endl;
        return;
    }

    string line;
    string roomLabel = "F" + to_string(playerFloor) +
                       "-R" + to_string(playerRoom);

    const string YELLOW = "\033[33m";
    const string RESET = "\033[0m";

    int lineNumber = 0;

    while (getline(file, line) && lineNumber < 17)
    {
        int position = (int)line.find(roomLabel);

        if (position >= 0)
        {
            line.replace(position, roomLabel.length(),
                         YELLOW + "[YOU]" + RESET);
        }

        cout << line << endl;
        lineNumber++;
    }

    file.close();
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    if (!validateStartingRoom(floor, room))
    {
        cout << "Invalid room location." << endl;
        return;
    }

    const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] =
    {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
    };

    cout << endl;
    cout << "====================================================================" << endl;
    cout << "                           ROOM DETAILS" << endl;
    cout << "====================================================================" << endl;

    cout << endl << "Floor: " << floor << endl;
    cout << "Room: " << room << endl;
    cout << "Room Name: " << roomNames[floor - 1][room - 1] << endl;

    cout << endl << "Items available:" << endl;

    for (int i = 0; i < entityCount; i++)
    {
        char itemSymbol = roomEntities[floor - 1][room - 1][i];

        cout << getEntityName(itemSymbol)
             << " (" << itemSymbol << ")" << endl;
    }

    if (entityCount == 0)
        cout << "No items available." << endl;

    cout << endl;
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    cout << "====================================================================" << endl;
    cout << "                       OBJECTIVES CHECKLIST" << endl;
    cout << "====================================================================" << endl;

    cout << endl << "MISSION OBJECTIVES" << endl;

    cout << "--------------------------------------------------------------------" << endl;

    cout << "[ " << (objectives[OBJ_MASTER_KEY] ? 'X' : ' ') << " ] Find the Master Key" << endl;

    cout << "[ " << (objectives[OBJ_CLUE_4] ? 'X' : ' ') << " ] Find Clue Digit 4" << endl;

    cout << "[ " << (objectives[OBJ_CLUE_2] ? 'X' : ' ') << " ] Find Clue Digit 2" << endl;

    cout << "[ " << (objectives[OBJ_CLUE_7] ? 'X' : ' ') << " ] Find Clue Digit 7" << endl;

    cout << "[ " << (objectives[OBJ_CABINET_UNLOCKED] ? 'X' : ' ') << " ] Unlock the Cabinet" << endl;

    cout << "[ " << (objectives[OBJ_TRAIN_KEY] ? 'X' : ' ') << " ] Obtain the Train Key" << endl;

    cout << "[ " << (objectives[OBJ_PASSENGER_RESCUED] ? 'X' : ' ') << " ] Rescue the Injured Passenger" << endl;

    cout << "[ " << (objectives[OBJ_CAT_SECURED] ? 'X' : ' ') << " ] Secure the Cat" << endl;

    cout << "[ " << (objectives[OBJ_FUSE_INSTALLED] ? 'X' : ' ') << " ] Install the Fuse" << endl;

    cout << "[ " << (objectives[OBJ_LIFT_PASS] ? 'X' : ' ') << " ] Obtain the Lift Pass" << endl;

    cout << "[ " << (objectives[OBJ_TRAIN_PREPARED] ? 'X' : ' ') << " ] Prepare and Board the Train" << endl;

    cout << endl;
    cout << "--------------------------------------------------------------------" << endl;

    cout << "====================================================================" << endl;
}