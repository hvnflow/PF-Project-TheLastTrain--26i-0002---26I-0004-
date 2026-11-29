# The Last Train

## 1. Introduction

This game is written in C++. It comprises a main program and simulator. The main program reads in the building and initial state information and passes control to the simulator. This then allows the user to play the game.

## 2. Main Program (main_core.cpp)

The main program is used to run the software. It:

- Starts up the programme.
- Reads in information regarding the building.
- Reads in the initial state information.
- Checks that the above information is correct.
- Initialises the game.
- Starts the simualtor.

## 3. Simulator (simulator.cpp)

The simulator controls the game. It interprets user inputs, controls the flow of the game and oversees various aspects of the game. It also chooses if the game should continue or end.

The simulator:

- Displays the game and menus.
- Interprets user input.
- Controls user interaction.
- Controls aspects of the game.
- Monitors development towards goals.
- Ends the game.

## 4. Game Sub-systems

Level – controls the building, rooms, links and related features.

Movement and Resources – deals with movement and checks that it is allowed. This sub-system also alters user resources including energy, time and score.

Game State – contains details relating to where the user is, what they are carrying, their goals and items that they have gathered.

Game Features – facilitates users’ interaction with items, solving problems, operating switches, accessing restricted locations and working towards goals.

Save/Load – enables users to save and re-open games and also produces a summary of a completed game.

## 5. Files

### Input Files:

- `building.txt` – provides details of a building and how rooms within it are linked.
- `initial-state.txt` – has details of the initial settings for the game.

### Output Files:

- `savegame.txt` – contains saved game information.
- `game_summary.txt` – has a summary of and outcome for a completed game.

## 6. Programme Flow

Initially, the main function is executed. Appropriate files are then read in and checked. The game state is initialised and the simulator is started. The simulator then oversees the game, interprets user inputs and controls the sub-systems until the game ends.

By splitting the program into a main program and simulator, the program initialisation process can be separated from the core game control functionality.