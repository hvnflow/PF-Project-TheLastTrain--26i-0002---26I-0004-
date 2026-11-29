
#include "level.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <string>

using namespace std;


// Hardcodeed arrays and each index will be matched to check
// wether the rooms have vertical connection or not 

const int verticalFromFloor[NUM_VERTICAL_CONNECTIONS] =
    {1, 2, 4, 1, 1, 2, 4, 2};

const int verticalFromRoom[NUM_VERTICAL_CONNECTIONS] =
    {1, 1, 1, 2, 3, 4, 4, 4};

const int verticalToFloor[NUM_VERTICAL_CONNECTIONS] =
    {2, 3, 5, 2, 2, 4, 5, 5};

const int verticalToRoom[NUM_VERTICAL_CONNECTIONS] =
    {1, 1, 1, 2, 3, 4, 4, 4};

const char verticalConn[NUM_VERTICAL_CONNECTIONS] =
    {'S', 'S', 'S', '1', '1', '2', '2', '2'};


// Load initial game state

bool loadInitialState(
    const char* filename,int& playerFloor,int& playerRoom,int& energy, int& time,
    int& score, char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount, bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft)
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cerr << "Cannot open the file" << endl;
        return false;
    }

    string key;
    string textValue;

    // Firat two lines of file doesnt have info about map 

    file >> key >> textValue;
    file >> key >> textValue;

    if (energy < 0 || energy > 100)
    {
        cerr << "Invalid initial energy." << endl;
        return false;
    }

    if (time < 0 || time > 100)
    {
        cerr << "Invalid initial time." << endl;
        return false;
    }

    if (score < 0 || score > 520)
    {
        cerr << "Invalid initial score." << endl;
        return false;
    }

    //Setting inital states 

    playerFloor = 1;
    playerRoom = 1;

    inventoryCount = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i] = ENT_NONE;
    }

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        objectives[i] = false;
    }

    emergencyTripsLeft = 0;

    file.close();
    return true;
}



bool loadBuildingMap(
    const char* filename,
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream file(filename);

    if (!file.is_open())
    {
        cerr << "Cannot open building file!" << endl;
        return false;
    }

    // Initialize arrays and set to null

    for (int i = 0; i < NUM_FLOORS; i++)
    {
        for (int j = 0; j < ROOMS_PER_FLOOR - 1; j++)
        {
            horizontalConn[i][j] = CONN_NONE;
        }

        for (int j = 0; j < ROOMS_PER_FLOOR; j++)
        {
            entityCounts[i][j] = 0;

            for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++)
            {
                roomEntities[i][j][k] = ENT_NONE;
            }
        }
    }

    // Read building file

    const int MAX_LINES = 50; 
    string buildingLines[MAX_LINES];

    int lineCount = 0;
    string line;

    while (getline(file, line)) // reading the whitespaces too
    {
        if (lineCount >= MAX_LINES)
        {
            cerr << "Too many lines in building file!" << endl;
            file.close();
            return false;
        }

        buildingLines[lineCount] = line;
        lineCount++;
    }

    file.close();

   //Finding the horizontal conection along the static ascii map at fix 
   //indexes 

    int connIndex = 4; // the reverse storing of connections in room as the top lines have 5 floor and bottom line have floor 1

    for (int p = 0; p < lineCount; p++)
    {
        line = buildingLines[p];

        if (line.length() > 44 && line[13] == 'R')
        {
            if (connIndex < 0)
                return false;

            int n = 20;

            for (int j = 0; j < ROOMS_PER_FLOOR - 1; j++)
            {
                if (line[n] == '1') // bcz 'L1' is representing the lift one and 1 is coming on the index of other connections
                    horizontalConn[connIndex][j] = CONN_NONE;
                else
                    horizontalConn[connIndex][j] = line[n];

                n += 12; // 12 is the room width 
            }

            connIndex--;
        }
    }

    if (connIndex != -1)
        return false;

    //Obtaining each room entity 

    int floor = 4;
    int entityLineInd = 3;

    for (int row = 0; row < NUM_FLOORS; row++)
    {
        if (entityLineInd >= lineCount)
            return false;

        string entityLine = buildingLines[entityLineInd];

        int roomStart = 9; //roomstart at the fifth space

        for (int room = 0; room < ROOMS_PER_FLOOR; room++)
        {
            int entityIndex = 0;
            int roomEnd = roomStart + 12;  // Every room is has fixed 12 spaces 
            
            int building_width = 9 + ROOMS_PER_FLOOR * 12;  //There are 4 rooms and each room with width 12 and 9 spaces is the start of first room 
        
            for (int j = roomStart ;j < roomEnd && j < building_width;j++)  
            
            {
                if (entityLine[j] != ' ' && entityLine[j] != '|') //skipping white spaces and "|" and extracting onnly entities
                {
                    if (entityIndex >= MAX_ENTITIES_PER_ROOM)
                        return false;

                    roomEntities[floor][room][entityIndex] =
                        entityLine[j];

                    entityIndex++;
                }
            }

            entityCounts[floor][room] = entityIndex;

            roomStart = roomEnd; //jumping to the next room
        }

        entityLineInd += 3;
        floor--;
    }

    return true;
}


// Validate starting room

bool validateStartingRoom(int& startFloor, int& startRoom)
{
    if (startFloor < 1 || startFloor > NUM_FLOORS)
        return false;

    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
        return false;

    return true;
}


// Get entity name

const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
        case '<':
            return "Master Key";

        case ')':
            return "Energy Pack";

        case '\\':
            return "Emergency Toolkit";

        case '4':
            return "Clue Digit 4";

        case '*':
            return "Fuse";

        case '~':
            return "Cat";

        case ';':
            return "Control Panel";

        case '(':
            return "Lift Pass";

        case '!':
            return "Injured Passenger";

        case '%':
            return "Medical Kit";

        case '$':
            return "Emergency Access Card";

        case '2':
            return "Clue Digit 2";

        case '7':
            return "Clue Digit 7";

        case '^':
            return "Cabinet / Train Key";

        case '@':
            return "Cat Carrier";

        case '&':
            return "Observation Token";

        case ENT_NONE:
            return "Empty Room";

        default:
            return "Unknown Entity";
    }
}
