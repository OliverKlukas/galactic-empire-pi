#include <stdio.h>
#include <stdlib.h>
#include <cc65.h>
#include <conio.h>
#include <string.h>
#include <peekpoke.h>
#include "main.h"
#include "graphics/graphics.h"
#include "graphics/startscreen.h"
#include "graphics/box.h"
#include "graphics/map.h"
#include "graphics/questions.h"
#include "graphics/ranking.h"
#include "graphics/table.h"
#include "utils/array.h"


/*****************************************************************************/
/*                            Global variables                               */
/*****************************************************************************/


// Game specific variables.
unsigned numPlayers = 5;
unsigned numWorlds = 10;
unsigned year = 0;
unsigned totalYears = 0;
int defensiveShips = 1;
int events = 1;
char **playerNames;
world **galaxy;

// Fleets in transit. A fixed table, as one queue per year does not fit into C64 memory.
#define MAX_MISSIONS 200
typedef struct {
    unsigned char arrival;  // year of arrival
    unsigned char player;   // 1 - 5 players
    unsigned char dest;     // index of destination world
    unsigned ships;         // number of ships
} mission;
mission missions[MAX_MISSIONS];
unsigned numMissions = 0;

// Available planet locations.
int availableLocations[400];

// Available sphere divisions.
unsigned sphereDivisions[5][5][4] = {
        {
                {0, 0, 19, 19},             // 1 player
                {0,  0,  0,  0},
                {0,  0,  0,  0},
                {0,  0,  0,  0},
                {0,  0, 0,  0}
        },
        {
                {0, 0, 19, 9},              // 2 player
                {0,  10, 19, 19},
                {0,  0,  0,  0},
                {0,  0,  0,  0},
                {0,  0, 0,  0}
        },
        {
                {5, 0, 14, 9},              // 3 player
                {0,  10, 9,  19},
                {10, 10, 19, 19},
                {0,  0,  0,  0},
                {0,  0, 0,  0}
        },
        {
                {0, 0, 9,  9},              // 4 player
                {10, 0,  19, 9},
                {0,  10, 9,  19},
                {10, 10, 19, 19},
                {0,  0, 0,  0}
        },
        {
                {0, 0, 3,  19},             // 5 player
                {4,  0,  7,  19},
                {8,  0,  11, 19},
                {12, 0,  15, 19},
                {16, 0, 19, 19}
        }
};

// Scenario variables.
unsigned maxProduction = 10;
unsigned homePlanetProduction = 10;
unsigned homePlanetBorderDistance[5] = {2, 2, 2, 2, 1};
unsigned homePlanetInitialShips = 200;
unsigned excessProductionBonus = 7;
unsigned numWorldsPerSphere[5];
unsigned piratePlanetInitialShipsFactor = 1;
unsigned availableProduction[5];


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Checks if a planet location is not already taken and occupies it if possible.
 *
 * @return - Returns 0 if available and 1 if not.
 */
unsigned occupyLocation(unsigned x, unsigned y) {
    if (availableLocations[x + y * 20] != 0) {
        // Location is not available.
        return 1;
    } else {
        // Location is available, occupy it.
        availableLocations[x + y * 20] = 1;
        return 0;
    }
}

/**
 * Generates a playable initial galaxy.
 */
void generateGalaxy() {
    // Loop variables.
    int i, j;
    unsigned planetIndex = numPlayers;

    // Worlds that do not divide evenly go one each to the last players.
    unsigned remainingWorlds = numWorlds % numPlayers;

    // Further scenario vars.
    unsigned totalProductionCapacity = maxProduction * (numWorlds / 2);

    // Release locations of a previously generated galaxy.
    memset(availableLocations, 0, sizeof(availableLocations));

    // Divide galaxy into spheres depending on player number.
    for (i = 0; i < numPlayers; i++) {
        numWorldsPerSphere[i] = numWorlds / numPlayers;
        availableProduction[i] = totalProductionCapacity / numPlayers;
    }

    // Account for not fitting world numbers.
    for (i = 0; i < remainingWorlds; i++) {
        numWorldsPerSphere[numPlayers - 1 - i] += 1;
    }

    // Build all player spheres.
    for (i = 0; i < numPlayers; i++) {
        // Place home planet with border distance into sphere.
        do {
            galaxy[i]->x = rand()
                           % (sphereDivisions[numPlayers - 1][i][2]
                              - (2 * homePlanetBorderDistance[numPlayers - 1])
                              - sphereDivisions[numPlayers - 1][i][0]);
            galaxy[i]->x = galaxy[i]->x
                           + homePlanetBorderDistance[numPlayers - 1]
                           + sphereDivisions[numPlayers - 1][i][0];
            galaxy[i]->y = rand()
                           % (sphereDivisions[numPlayers - 1][i][3]
                              - (2 * homePlanetBorderDistance[numPlayers - 1])
                              - sphereDivisions[numPlayers - 1][i][1]);
            galaxy[i]->y = galaxy[i]->y
                           + homePlanetBorderDistance[numPlayers - 1]
                           + sphereDivisions[numPlayers - 1][i][1];
        } while (occupyLocation(galaxy[i]->x, galaxy[i]->y));

        // Set home planet production.
        galaxy[i]->prod = homePlanetProduction;

        // Set owner of home planet to current player.
        galaxy[i]->owner = i + 1;

        // Generate sphere of current player.
        for (j = 0; j < numWorldsPerSphere[i] - 1; j++) {
            // Set owner of planet to pirate.
            galaxy[planetIndex]->owner = 0;

            // Randomly place planet into sphere.
            do {
                galaxy[planetIndex]->x = rand() % (sphereDivisions[numPlayers - 1][i][2]
                                                   - sphereDivisions[numPlayers - 1][i][0]);
                galaxy[planetIndex]->x = galaxy[planetIndex]->x + sphereDivisions[numPlayers - 1][i][0];
                galaxy[planetIndex]->y = rand() % (sphereDivisions[numPlayers - 1][i][3]
                                                   - sphereDivisions[numPlayers - 1][i][1]);
                galaxy[planetIndex]->y = galaxy[planetIndex]->y + sphereDivisions[numPlayers - 1][i][1];
            } while (occupyLocation(galaxy[planetIndex]->x, galaxy[planetIndex]->y));

            // Assign placed planet random amount of production based on sphereLimit.
            galaxy[planetIndex]->prod = rand() % maxProduction;
            if (availableProduction[i] < galaxy[planetIndex]->prod) {
                galaxy[planetIndex]->prod = 0;
            } else {
                availableProduction[i] -= galaxy[planetIndex]->prod;
            }

            // Give every planet their production as start ships.
            galaxy[planetIndex]->ships = galaxy[planetIndex]->prod * piratePlanetInitialShipsFactor;

            // Increment planet index.
            planetIndex++;
        }
    }

    // Calculate initial ships of home planets based amount of production in their sphere.
    for (i = 0; i < numPlayers; i++) {
        galaxy[i]->ships = homePlanetInitialShips + (availableProduction[i] * excessProductionBonus);
    }
}

/**
 * Displays the final game stats and rankings.
 */
void awardCeremony() {
    // Loop variables.
    int i;

    // Winner ranking arrays.
    unsigned *galaxyProduction = calloc(numPlayers, sizeof(unsigned));
    unsigned *numberShips = calloc(numPlayers, sizeof(unsigned));
    unsigned *ranking = calloc(numPlayers, sizeof(unsigned));

    // Collect state of galaxy.
    for (i = 0; i < numWorlds; i++) {
        if (galaxy[i]->owner > 0) {
            // Total Production hold in galaxy.
            galaxyProduction[galaxy[i]->owner - 1] += galaxy[i]->prod;
            // Total number of ships per player and overall.
            numberShips[galaxy[i]->owner - 1] += galaxy[i]->ships;
        }
    }

    // Calculate achievements of players.
    for (i = 0; i < numPlayers; i++) {
        ranking[i] = galaxyProduction[i] + (numberShips[i] / maxProduction);
    }

    // Rank players.
    sortRanking(ranking, playerNames, galaxyProduction, numberShips, numPlayers);

    // Print out ranking of players.
    printCeremony(numPlayers, playerNames, galaxyProduction, numberShips);

    // Free allocated storage.
    free(galaxyProduction);
    free(numberShips);
    free(ranking);
}

/**
 * Initialises the game questions.
 */
void initGameInputs() {
    // Loop variables.
    int i;

    // Get number of players.
    numPlayers = getNumPlayers();

    // Get player names.
    playerNames = (char **) malloc((numPlayers + 1) * sizeof(char *));
    playerNames[0] = "me";
    for (i = 0; i < numPlayers; i++) {
        playerNames[i + 1] = getPlayerName(i);
    }

    // Get number of worlds.
    numWorlds = getNumWorlds();

    // Get number of totalYears.
    totalYears = getYears();

    // Get special events settings.
    defensiveShips = getDefensive();
    events = getEvents();
}

/**
 * Calculates the distance between two planets given by their indices in the galaxy struct.
 *
 * @param planetAIdx
 * @param planetBIdx
 * @return
 */
unsigned calcDistance(unsigned planetAIdx, unsigned planetBIdx) {
    int xDistance;
    int yDistance;
    unsigned absXDistance;
    unsigned absYDistance;
    xDistance = galaxy[planetAIdx]->x - galaxy[planetBIdx]->x;
    absXDistance = (xDistance >= 0 ? xDistance : -xDistance);
    yDistance = galaxy[planetAIdx]->y - galaxy[planetBIdx]->y;
    absYDistance = (yDistance >= 0 ? yDistance : -yDistance);
    return absXDistance + absYDistance;
}

/**
 * Iterates all players and retrieves mission inputs and adds them to mission table.
 */
void retrieveInputsFromAllPlayers() {
    int i;
    unsigned timeToArrival;
    unsigned spaceShipSpeed = 2;
    unsigned playerSequence[5];
    mission *newMission;

    // retrieved inputs from player: [playerIter, origin, destination, nShips].
    int *playerInputs;

    // Create randomized player sequence.
    for (i = 0; i < numPlayers; i++) {
        playerSequence[i] = i;
    }
    shuffle(playerSequence, numPlayers);

    // Retrieve missions of all players.
    for (i = 0; i < numPlayers; i++) {
        while (1) {
            playerInputs = retrieveInputs(playerSequence[i] + 1, playerNames[1 + playerSequence[i]], galaxy, numWorlds);

            // Player ended the turn.
            if (playerInputs[1] == -1) {
                break;
            }

            // Calculate arrival time, every trip takes at least one year.
            timeToArrival = calcDistance(playerInputs[1], playerInputs[2]) / spaceShipSpeed;
            if (timeToArrival < 1) {
                timeToArrival = 1;
            }

            // Reject orders that cannot be executed, the player can continue the turn.
            if (year + timeToArrival > totalYears) {
                displayRejectedOrder("Arrives too late!");
                continue;
            }
            if (numMissions == MAX_MISSIONS) {
                displayRejectedOrder("Too many fleets!");
                continue;
            }

            // Add to mission table and remove the ships from their origin.
            newMission = &missions[numMissions];
            newMission->arrival = year + timeToArrival;
            newMission->player = playerInputs[0];
            newMission->dest = playerInputs[2];
            newMission->ships = playerInputs[3];
            numMissions++;
            galaxy[playerInputs[1]]->ships -= playerInputs[3];
        }
    }
}

/**
 * Evaluates all missions arriving this year, triggers reinforcements and fights.
 *
 * <p>Missions still in transit are moved to the front of the table, which keeps the order they were given in.
 */
void evaluateMissions() {
    unsigned player, dest, nShips;
    unsigned i;
    unsigned numInTransit = 0;

    // Trigger supernova randomly with probability at x%.
    unsigned probSupernova = 5;

    for (i = 0; i < numMissions; i++) {
        // Keep missions that are still travelling.
        if (missions[i].arrival != year) {
            if (i != numInTransit) {
                missions[numInTransit] = missions[i];
            }
            numInTransit++;
            continue;
        }

        player = missions[i].player;
        dest = missions[i].dest;
        nShips = missions[i].ships;

        // Let supernova occur randomly.
        if (events == 1 && rand() % 100 < probSupernova) {
            supernova(dest, nShips, player, playerNames);
            continue;
        }

        // Either reinforcements or a fight occurs.
        if (galaxy[dest]->owner == player) {
            galaxy[dest]->ships += nShips;
            displayReinforcements(player, dest, nShips);
        } else {
            simulateFight(galaxy, playerNames, dest, player, nShips);
        }

        // Update table on what's happening.
        updateTable(galaxy, numWorlds);
        updateMap(galaxy, numWorlds);
    }
    numMissions = numInTransit;
}

/**
 * Updates the ships on all worlds in the galaxy array due to their production capabilities.
 */
void updateProduction() {
    // Loop variables.
    int i;

    // Let whole galaxy produce its ships.
    for (i = 0; i < numWorlds; i++) {
        if (defensiveShips || galaxy[i]->owner != 0) {
            galaxy[i]->ships += galaxy[i]->prod;
        }
    }
}

/**
 * Allocates memory for the galaxy.
 */
void allocateGalaxyMemory() {
    int i,j;
    galaxy = (world **) malloc(numWorlds * sizeof(world *));
    if (galaxy == NULL) {
        // Handle memory allocation error
        exit(1);
    }
    for (i = 0; i < numWorlds; i++) {
        galaxy[i] = (world *) calloc(1, sizeof(world));
        if (galaxy[i] == NULL) {
            // Handle memory allocation error
            for (j = 0; j < i; j++) {
                free(galaxy[j]);
            }
            free(galaxy);
            exit(1);
        }
    }
}

/**
 * Frees the memory of the galaxy.
 */
void freeGalaxyMemory() {
    int i;
    for (i = 0; i < numWorlds; i++) {
        free(galaxy[i]);
    }
    free(galaxy);
}

/**
 * Main galactic empire game logic.
 */
void game() {
    // Plot start screen.
    startScreen();

    // Handle initial questions.
    initGameInputs();

    // Seed with the timing of the key presses: free running CIA timer and jiffy clock.
    srand(PEEKW(0xDC04) ^ ((unsigned) PEEK(0xA2) << 8));

    // Initialize everything that shouldn't be changed on the map.
    initGameGraphics();

    // Generate galaxy and update until map acceptance.
    updateYear(year);
    do {
        allocateGalaxyMemory();
        clearMap();
        generateGalaxy();
        updateTable(galaxy, numWorlds);
        updateMap(galaxy, numWorlds);
        if(mapAcceptance()){
            break;
        }
        freeGalaxyMemory();
    } while (1);

    // Play the game until running out of years, fleets arriving in the last year still count.
    while (1) {
        // Fight & Updates Production mechanics of ships that should reach their destination in that year.
        evaluateMissions();

        // Update planets with their production.
        updateProduction();

        // Update map based on state, in the first round special treatment.
        updateTable(galaxy, numWorlds);
        updateMap(galaxy, numWorlds);

        if (year >= totalYears) {
            break;
        }

        // Retrieve inputs of all players.
        retrieveInputsFromAllPlayers();
        year++;
        updateYear(year);
        updateTable(galaxy, numWorlds); // TODO: also show ships in transit?
    }

    // Final screen and award ceremony.
    awardCeremony();
}


/*****************************************************************************/
/*                                Main                                       */
/*****************************************************************************/


/**
 * Saves C64 colors and starts the game.
 *
 * @return Returns SUCCESS in case of completed game or FAILURE in case or errors.
 */
int main() {
    // Loop variables.
    int i;

    // Save the previous color to reset later on.
    unsigned char prevBorder, prevTextColor, prevBackgroundColor;

    // Set the colors for the start screen.
    prevBorder = bordercolor(COLOR_GREEN);
    prevBackgroundColor = bgcolor(COLOR_GREEN);
    prevTextColor = textcolor(COLOR_WHITE);

    // Call main game function.
    game();

    // Free globally allocated variables, name 0 is a constant.
    for (i = 1; i < (numPlayers + 1); i++) {
        free(playerNames[i]);
    }
    free(playerNames);
    for (i = 0; i < numWorlds; i++) {
        free(galaxy[i]);
    }
    free(galaxy);

    // Reset the colors.
    bordercolor(prevBorder);
    bgcolor(prevBackgroundColor);
    textcolor(prevTextColor);

    // Clear screen and finish.
    clrscr();
    printf("done.\n");
    return EXIT_SUCCESS;
}
