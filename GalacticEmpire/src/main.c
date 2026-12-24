#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <peekpoke.h>
#include "main.h"
#include "graphics/graphics.h"
#include "graphics/startscreen.h"
#include "graphics/box.h"
#include "graphics/map.h"
#include "graphics/questions.h"
#include "graphics/ranking.h"
#include "graphics/table.h"
#include "logic/events.h"
#include "logic/galaxy.h"
#include "logic/warlord.h"
#include "utils/array.h"
#include "utils/input.h"
#include "utils/sound.h"


/*****************************************************************************/
/*                            Global variables                               */
/*****************************************************************************/


// Game specific variables.
unsigned numPlayers;
unsigned numWorlds;
unsigned numWarlords;
unsigned year;
unsigned totalYears;
unsigned galaxyShape;
unsigned char defensiveShips;
unsigned char events;
unsigned char launchBan;
char *playerNames[NUM_OWNERS] = {"Pirates", "", "", "", "", "", "Zog", "Vex", "Kra"};
world galaxy[MAX_WORLDS];

// Fleets in transit.
mission missions[MAX_MISSIONS];
unsigned numMissions;

static char nameStorage[MAX_PLAYERS][4];

// Players that were already told that they lost.
static unsigned char defeated[NUM_OWNERS];

// 1 as soon as at least two empires compete.
static unsigned char contested;


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Displays the final game stats and rankings.
 *
 * @return - Returns 1 if another game should be played.
 */
unsigned char awardCeremony() {
    unsigned char i, owner;
    unsigned numEmpires = 0;

    // Winner ranking arrays.
    unsigned galaxyProduction[NUM_OWNERS];
    unsigned numberShips[NUM_OWNERS];
    unsigned ranking[NUM_OWNERS];
    unsigned owners[NUM_OWNERS];

    memset(galaxyProduction, 0, sizeof(galaxyProduction));
    memset(numberShips, 0, sizeof(numberShips));

    // Collect state of galaxy.
    for (i = 0; i < numWorlds; i++) {
        owner = galaxy[i].owner;
        galaxyProduction[owner] += galaxy[i].prod;
        numberShips[owner] += galaxy[i].ships;
    }

    // Calculate achievements of players and surviving warlords.
    for (i = 1; i < NUM_OWNERS; i++) {
        if (i <= numPlayers || (IS_WARLORD(i) && galaxyProduction[i] + numberShips[i] > 0)) {
            owners[numEmpires] = i;
            galaxyProduction[numEmpires] = galaxyProduction[i];
            numberShips[numEmpires] = numberShips[i];
            ranking[numEmpires] = galaxyProduction[i] + numberShips[i] / 10;
            numEmpires++;
        }
    }

    // Rank empires and print them out.
    sortRanking(ranking, owners, galaxyProduction, numberShips, numEmpires);
    return printCeremony(numEmpires, owners, galaxyProduction, numberShips);
}

/**
 * Initialises the game questions.
 */
void initGameInputs() {
    unsigned char i;

    numPlayers = askNumber("How many players [1-5]? ", 1, 5, "");
    for (i = 0; i < numPlayers; i++) {
        getPlayerName(i, nameStorage[i]);
        playerNames[i + 1] = nameStorage[i];
    }
    numWorlds = askNumber("How many worlds [10-40]? ", 10, 40, "");
    galaxyShape = askNumber("Which galaxy shape [1-5]? ", 1, 5,
                            "1 spiral\r\n2 clusters\r\n3 ring\r\n4 scattered\r\n5 surprise me");
    totalYears = askNumber("How many years in the game [10-99]? ", 10, 99, "");
    defensiveShips = askYesNo("Do neutral worlds have defense [y/n]? ");
    events = askYesNo("Should special events occur [y/n]? ");

    // Small galaxies have less space for warlords.
    if (numWorlds < 20) {
        numWarlords = askNumber("How many warlords [0-1]? ", 0, 1, "");
    } else if (numWorlds < 30) {
        numWarlords = askNumber("How many warlords [0-2]? ", 0, 2, "");
    } else {
        numWarlords = askNumber("How many warlords [0-3]? ", 0, 3, "");
    }
    initWarlords(numWarlords > 0 && askYesNo("Are they active from the start [y/n]? "));
}

/**
 * Calculates the years a fleet needs between two worlds.
 *
 * <p>Only fleets that start at a wormhole are faster.
 *
 * @param origin - Index of the origin.
 * @param dest - Index of the destination.
 * @return - Returns at least one year.
 */
unsigned calcTravelTime(unsigned origin, unsigned dest) {
    unsigned spaceShipSpeed = 2;
    unsigned travelTime;

    if (galaxy[origin].special == WORMHOLE) {
        spaceShipSpeed = 4;
    }
    travelTime = calcDistance(origin, dest) / spaceShipSpeed;
    return travelTime < 1 ? 1 : travelTime;
}

/**
 * Sends a fleet and removes its ships from the origin.
 *
 * @param player - Owner of the fleet.
 * @param origin - Index of the origin.
 * @param dest - Index of the destination.
 * @param ships - Number of ships.
 */
void addMission(unsigned player, unsigned origin, unsigned dest, unsigned ships) {
    mission *newMission = &missions[numMissions];
    newMission->arrival = year + calcTravelTime(origin, dest);
    newMission->player = player;
    newMission->dest = dest;
    newMission->ships = ships;
    numMissions++;
    galaxy[origin].ships -= ships;
}

/**
 * Checks if an empire still has worlds or fleets.
 *
 * @param owner - Player or warlord.
 * @return - Returns 1 if it does.
 */
unsigned char isAlive(unsigned char owner) {
    unsigned i;
    for (i = 0; i < numWorlds; i++) {
        if (galaxy[i].owner == owner) {
            return 1;
        }
    }
    for (i = 0; i < numMissions; i++) {
        if (missions[i].player == owner) {
            return 1;
        }
    }
    return 0;
}

/**
 * Says goodbye to defeated players and checks if the war is decided.
 *
 * @return - Returns 1 if there is nobody left to fight.
 */
unsigned char isDecided() {
    unsigned char i;
    unsigned char numHumans = 0;
    unsigned char numEmpires = 0;

    for (i = 1; i < (warlordsActive ? NUM_OWNERS : FIRST_WARLORD); i++) {
        if (isAlive(i)) {
            numEmpires++;
            numHumans += IS_HUMAN(i);
        } else if (i <= numPlayers && !defeated[i]) {
            defeated[i] = 1;
            showMessage("Farewell, admiral", playerNames[i], "You are defeated!", SOUND_EXPLOSION);
        }
    }
    if (numEmpires > 1) {
        contested = 1;
    }
    return numHumans == 0 || (contested && numEmpires == 1 && !warlordsAsleep());
}

/**
 * Iterates all players and retrieves mission inputs and adds them to mission table.
 */
void retrieveInputsFromAllPlayers() {
    unsigned char i, player;
    unsigned playerSequence[MAX_PLAYERS];
    unsigned char wasActive = warlordsActive;

    // retrieved inputs from player: [origin, destination, nShips].
    int *playerInputs;

    // Create randomized player sequence.
    for (i = 0; i < numPlayers; i++) {
        playerSequence[i] = i + 1;
    }
    shuffle(playerSequence, numPlayers);

    // Retrieve missions of all players.
    for (i = 0; i < numPlayers; i++) {
        player = playerSequence[i];
        while (!defeated[player]) {
            playerInputs = retrieveInputs(player);

            // Player ended the turn.
            if (playerInputs[0] == -1) {
                break;
            }

            // Reject orders that cannot be executed, the player can continue the turn.
            if (year + calcTravelTime(playerInputs[0], playerInputs[1]) > totalYears) {
                showMessage("Order rejected!", "Arrives too late!", "", SOUND_ERROR);
            } else if (numMissions == MAX_MISSIONS) {
                showMessage("Order rejected!", "Too many fleets!", "", SOUND_ERROR);
            } else {
                addMission(player, playerInputs[0], playerInputs[1], playerInputs[2]);
                updateTable();
            }
        }
    }

    // A single player continues without enemies when the warlords are turned off.
    if (wasActive && !warlordsActive) {
        contested = 0;
    }
}

/**
 * Evaluates all missions arriving this year, triggers reinforcements and fights.
 *
 * <p>Missions still in transit are moved to the front of the table, which keeps the order they were given in.
 */
void evaluateMissions() {
    unsigned char player, dest;
    unsigned nShips;
    unsigned i;
    unsigned numInTransit = 0;

    for (i = 0; i < numMissions; i++) {
        // Keep missions that are still travelling.
        if (missions[i].arrival != year) {
            missions[numInTransit] = missions[i];
            numInTransit++;
            continue;
        }

        player = missions[i].player;
        dest = missions[i].dest;
        nShips = missions[i].ships;

        // Fleets of warlords that are turned off are lost.
        if (IS_WARLORD(player) && !warlordsActive) {
            continue;
        }

        // Let supernova occur randomly.
        if (events) {
            nShips = passSupernova(player, dest, nShips);
            if (nShips == 0) {
                continue;
            }
        }

        // Either reinforcements or a fight occurs.
        if (galaxy[dest].owner == player) {
            galaxy[dest].ships += nShips;
            if (IS_HUMAN(player)) {
                displayReinforcements(player, dest, nShips);
            }
        } else {
            simulateFight(dest, player, nShips);
        }

        // Update table on what's happening.
        updateTable();
        updateMap();
    }
    numMissions = numInTransit;
}

/**
 * Updates the ships on all worlds in the galaxy array due to their production capabilities.
 */
void updateProduction() {
    unsigned char i;
    for (i = 0; i < numWorlds; i++) {
        if (defensiveShips || galaxy[i].owner != 0) {
            galaxy[i].ships += galaxy[i].prod;
        }
    }
}

/**
 * Main galactic empire game logic.
 *
 * @return - Returns 1 if another game should be played.
 */
unsigned char game() {
    year = 0;
    numMissions = 0;
    contested = 0;
    memset(defeated, 0, sizeof(defeated));

    // Plot start screen and explain the game.
    startScreen();
    showRules();

    // Handle initial questions.
    initGameInputs();
    stopMusic();

    // Seed with the timing of the key presses: free running CIA timer and jiffy clock.
    srand(PEEKW(0xDC04) ^ ((unsigned) PEEK(0xA2) << 8));

    // Initialize everything that shouldn't be changed on the map.
    initGameGraphics();

    // Generate galaxy and update until map acceptance.
    updateYear();
    do {
        generateGalaxy();
        createWorldCharacters();
        clearMap();
        clearTable();
        updateTable();
        updateMap();
    } while (!mapAcceptance());

    // Play the game until running out of years, fleets arriving in the last year still count.
    while (1) {
        launchBan = 0;
        wakeWarlords();

        // Fight & Updates Production mechanics of ships that should reach their destination in that year.
        evaluateMissions();
        if (events && year > 0) {
            triggerEvent();
        }

        // Update planets with their production.
        updateProduction();
        updateTable();
        updateMap();

        if (isDecided() || year >= totalYears) {
            break;
        }

        // Retrieve inputs of all players.
        if (!launchBan) {
            retrieveInputsFromAllPlayers();
            playWarlords();
        }
        year++;
        updateYear();
    }

    // Final screen and award ceremony.
    return awardCeremony();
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
    // Save the previous color to reset later on.
    unsigned char prevBorder, prevTextColor, prevBackgroundColor;

    // Set the colors for the start screen.
    prevBorder = bordercolor(backgroundColor);
    prevBackgroundColor = bgcolor(backgroundColor);
    prevTextColor = textcolor(textColor);
    initCharset();
    initSound();

    // Call main game function.
    while (game());

    // Reset the colors.
    bordercolor(prevBorder);
    bgcolor(prevBackgroundColor);
    textcolor(prevTextColor);

    // Clear screen and finish.
    resetCharset();
    cputs("done.");
    return EXIT_SUCCESS;
}
