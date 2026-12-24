#include <stdlib.h>
#include <string.h>
#include "../main.h"
#include "../graphics/box.h"
#include "../graphics/map.h"
#include "../graphics/table.h"
#include "../utils/sound.h"
#include "galaxy.h"
#include "warlord.h"


/*****************************************************************************/
/*                              Variables                                    */
/*****************************************************************************/


#define SLEEP_YEARS 5
#define PEACE_YEARS 5
#define WARLORD_PRODUCTION 10
#define WARLORD_SHIPS 100
#define RESERVE 10

// Missions that are kept free for the players.
#define PLAYER_MISSIONS 60

unsigned char warlordsActive = 0;
static unsigned char awake;
static unsigned char wakeYear;


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Sets the warlords up for a new game.
 *
 * @param active - 1 if they are turned on from the start.
 */
void initWarlords(unsigned char active) {
    warlordsActive = active;
    awake = 0;
    wakeYear = SLEEP_YEARS;
}

/**
 * Turns all warlords on or off.
 *
 * <p>Their worlds become neutral and their fleets leave when they are turned off.
 */
void toggleWarlords() {
    unsigned i;
    unsigned remaining = 0;

    if (numWarlords == 0) {
        showMessage("There are no", "warlords in this", "game!", SOUND_ERROR);
        return;
    }
    warlordsActive = !warlordsActive;
    awake = 0;
    if (warlordsActive) {
        wakeYear = year + SLEEP_YEARS;
    } else {
        for (i = 0; i < numWorlds; i++) {
            if (IS_WARLORD(galaxy[i].owner)) {
                galaxy[i].owner = 0;
                galaxy[i].known = 0;
            }
        }
        for (i = 0; i < numMissions; i++) {
            if (!IS_WARLORD(missions[i].player)) {
                missions[remaining] = missions[i];
                remaining++;
            }
        }
        numMissions = remaining;
    }
    updateYear();
    updateTable();
    updateMap();
    if (warlordsActive) {
        showMessage("Warlords are on!", "They wake up in", "5 years...", SOUND_REVEAL);
    } else {
        showMessage("Warlords are off!", "Their worlds are", "neutral now.", SOUND_ALERT);
    }
}

/**
 * Returns 1 if the warlords are turned on but still asleep.
 */
unsigned char warlordsAsleep() {
    return warlordsActive && !awake;
}

/**
 * Lets the warlords appear when their time has come.
 *
 * <p>Each one takes the neutral world that is farthest away from all empires.
 */
void wakeWarlords() {
    unsigned char i, j, k, distance, nearest, farthest;
    unsigned char home = 0;

    if (!warlordsAsleep() || year < wakeYear) {
        return;
    }
    awake = 1;
    for (k = 0; k < numWarlords; k++) {
        farthest = 0;
        for (i = 0; i < numWorlds; i++) {
            if (galaxy[i].owner != 0) {
                continue;
            }
            nearest = 255;
            for (j = 0; j < numWorlds; j++) {
                if (galaxy[j].owner != 0) {
                    distance = calcDistance(i, j);
                    if (distance < nearest) {
                        nearest = distance;
                    }
                }
            }
            if (nearest > farthest) {
                farthest = nearest;
                home = i;
            }
        }
        if (farthest == 0) {
            break;
        }
        galaxy[home].owner = FIRST_WARLORD + k;
        galaxy[home].ships += WARLORD_SHIPS;
        if (galaxy[home].prod < WARLORD_PRODUCTION) {
            galaxy[home].prod = WARLORD_PRODUCTION;
        }
    }
    showMessage("Somewhere in the", "dark, warlords", "are waking up...", SOUND_REVEAL);
}

/**
 * Finds the player with the most worlds.
 */
static unsigned char findLeader() {
    unsigned char i;
    unsigned char leader = 1;
    unsigned char count[NUM_OWNERS];

    memset(count, 0, sizeof(count));
    for (i = 0; i < numWorlds; i++) {
        count[galaxy[i].owner]++;
    }
    for (i = 2; i <= numPlayers; i++) {
        if (count[i] > count[leader]) {
            leader = i;
        }
    }
    return leader;
}

/**
 * Sends a fleet from a world if there is a target it can beat.
 *
 * @param origin - Index of the world.
 * @param targeted - Worlds that are already attacked.
 * @param favorite - Player that is attacked more likely or 0.
 */
static void attackFrom(unsigned char origin, unsigned char *targeted, unsigned char favorite) {
    unsigned char i, travelTime;
    unsigned char owner = galaxy[origin].owner;
    unsigned char target = 255;
    unsigned available = galaxy[origin].ships - RESERVE;
    unsigned needed, cost;
    unsigned lowestCost = 0xFFFF;
    unsigned ships = 0;
    world *candidate = galaxy;

    for (i = 0; i < numWorlds; i++, candidate++) {
        if (candidate->owner == owner || targeted[i] || candidate->ships >= available) {
            continue;
        }
        if (IS_HUMAN(candidate->owner) && year < wakeYear + PEACE_YEARS) {
            continue;
        }

        // Attackers need about twice the ships that will be there on arrival.
        travelTime = calcTravelTime(origin, i);
        needed = candidate->ships + candidate->prod * travelTime;
        needed += needed + 8;
        if (needed > available || year + travelTime > totalYears) {
            continue;
        }
        cost = needed + travelTime * 16 + (25 - candidate->prod) * 6;
        if (favorite && candidate->owner == favorite) {
            cost /= 3;
        }
        if (cost < lowestCost) {
            lowestCost = cost;
            target = i;
            ships = needed;
        }
    }
    if (target != 255) {
        targeted[target] = 1;
        addMission(owner, origin, target, ships);
    }
}

/**
 * Sends the fleets of all warlords.
 */
void playWarlords() {
    unsigned char i, owner, favorite;
    unsigned j;
    unsigned char targeted[MAX_WORLDS];

    if (!awake || !warlordsActive) {
        return;
    }
    for (owner = FIRST_WARLORD; owner < FIRST_WARLORD + numWarlords; owner++) {
        memset(targeted, 0, sizeof(targeted));
        for (j = 0; j < numMissions; j++) {
            if (missions[j].player == owner) {
                targeted[missions[j].dest] = 1;
            }
        }
        favorite = (rand() & 3) == 0 ? findLeader() : 0;
        for (i = 0; i < numWorlds; i++) {
            if (galaxy[i].owner == owner && galaxy[i].ships > RESERVE + 10 && (rand() & 1)
                && numMissions < MAX_MISSIONS - PLAYER_MISSIONS) {
                attackFrom(i, targeted, favorite);
            }
        }
    }
}
