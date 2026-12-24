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

// Worlds that return to the warlords when they are turned on again.
unsigned char formerOwner[MAX_WORLDS];

static unsigned char numAwake;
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
    numAwake = 0;
    wakeYear = active ? SLEEP_YEARS : 0;
    memset(formerOwner, 0, sizeof(formerOwner));
}

/**
 * Hides the worlds of the warlords or gives the unconquered ones back.
 *
 * @return - Returns number of worlds and fleets the warlords have.
 */
static unsigned switchWorlds() {
    unsigned i;
    unsigned count = 0;
    world *current = galaxy;

    for (i = 0; i < numWorlds; i++, current++) {
        if (!warlordsActive) {
            formerOwner[i] = IS_WARLORD(current->owner) ? current->owner : 0;
            if (formerOwner[i]) {
                current->owner = 0;
            }
        } else if (formerOwner[i]) {
            current->owner = formerOwner[i];
            count++;
        }
    }
    for (i = 0; i < numMissions; i++) {
        count += IS_WARLORD(missions[i].player);
    }
    return count;
}

/**
 * Turns all warlords on or off.
 *
 * <p>Their worlds are neutral and their fleets do not arrive while they are turned off.
 */
void toggleWarlords() {
    unsigned count;

    if (numWarlords == 0) {
        showMessage("There are no", "warlords in this", "game!", SOUND_ERROR);
        return;
    }
    warlordsActive = !warlordsActive;
    count = switchWorlds();
    if (warlordsActive && count == 0) {
        // Nothing is left of them, so they start again.
        numAwake = 0;
        if (wakeYear <= year) {
            wakeYear = year + SLEEP_YEARS;
        }
    }
    updateYear();
    updateTable();
    updateMap();
    if (!warlordsActive) {
        showMessage("Warlords are off!", "F1 turns them", "on again.", SOUND_ALERT);
    } else if (count > 0) {
        showMessage("Warlords are on!", "They are back", "in the galaxy...", SOUND_REVEAL);
    } else {
        showMessage("Warlords are on!", "They are still", "asleep...", SOUND_REVEAL);
    }
}

/**
 * Checks if there are warlords that still wait for a world.
 *
 * @return - Returns 1 if some are turned on, asleep and have a free world left.
 */
unsigned char warlordsAsleep() {
    unsigned char i;
    if (warlordsActive && numAwake < numWarlords) {
        for (i = 0; i < numWorlds; i++) {
            if (galaxy[i].owner == 0) {
                return 1;
            }
        }
    }
    return 0;
}

/**
 * Lets the warlords appear when their time has come.
 *
 * <p>Each one takes the neutral world that is farthest away from all empires or waits until one is free.
 */
void wakeWarlords() {
    unsigned char i, j, distance, nearest, farthest;
    unsigned char home = 0;

    if (year < wakeYear || !warlordsAsleep()) {
        return;
    }
    while (numAwake < numWarlords) {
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
        galaxy[home].owner = FIRST_WARLORD + numAwake;
        galaxy[home].ships += WARLORD_SHIPS;
        if (galaxy[home].prod < WARLORD_PRODUCTION) {
            galaxy[home].prod = WARLORD_PRODUCTION;
        }
        numAwake++;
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

    if (!warlordsActive) {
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
