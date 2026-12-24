#ifndef GALACTIC_EMPIRE_GCC_TESTS_MAIN_H
#define GALACTIC_EMPIRE_GCC_TESTS_MAIN_H

#define MAX_WORLDS 40
#define MAX_PLAYERS 5
#define MAX_WARLORDS 3
#define MAX_MISSIONS 200

// Owners: 0 is neutral, 1 - 5 are players and 6 - 8 are warlords.
#define FIRST_WARLORD 6
#define NUM_OWNERS 9
#define IS_HUMAN(owner) ((owner) > 0 && (owner) < FIRST_WARLORD)
#define IS_WARLORD(owner) ((owner) >= FIRST_WARLORD)

// Special worlds.
#define FACTORY 1
#define FORTRESS 2
#define WORMHOLE 3

typedef struct {
    unsigned char x;        // 1-18 x axis position on map
    unsigned char y;        // 1-18 y axis position on map
    unsigned char owner;    // 0 is neutral, 1 - 5 players, 6 - 8 warlords
    unsigned char prod;     // 0 - x production
    unsigned ships;         // 0 - x number of ships
    unsigned char special;  // 0 or type of special world
    unsigned char known;    // 1 if players discovered the warlord on it
} world;

typedef struct {
    unsigned char arrival;  // year of arrival
    unsigned char player;   // owner of the fleet
    unsigned char dest;     // index of destination world
    unsigned ships;         // number of ships
} mission;

extern unsigned numPlayers;
extern unsigned numWorlds;
extern unsigned numWarlords;
extern unsigned year;
extern unsigned totalYears;
extern unsigned galaxyShape;
extern unsigned char events;
extern unsigned char launchBan;
extern char *playerNames[NUM_OWNERS];
extern world galaxy[MAX_WORLDS];
extern mission missions[MAX_MISSIONS];
extern unsigned numMissions;

/**
 * Calculates the years a fleet needs between two worlds.
 */
unsigned calcTravelTime(unsigned worldA, unsigned worldB);

/**
 * Sends a fleet and removes its ships from the origin.
 */
void addMission(unsigned player, unsigned origin, unsigned dest, unsigned ships);

#endif
