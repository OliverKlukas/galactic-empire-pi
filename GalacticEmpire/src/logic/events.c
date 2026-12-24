#include <stddef.h>
#include <stdlib.h>
#include "../main.h"
#include "../graphics/box.h"
#include "../graphics/map.h"
#include "../graphics/table.h"
#include "../utils/sound.h"
#include "events.h"


/*****************************************************************************/
/*                              Variables                                    */
/*****************************************************************************/


#define EVENT_PROBABILITY 40
#define MAX_BOOM_PRODUCTION 25

#define ION_STORM 0
#define SHORTCUT 1
#define CREW 2
#define BOOM 3
#define PLAGUE 4
#define REBELLION 5
#define RAID 6
#define SUPERNOVA 7
#define SOLAR_STORM 8

// Frequent events are listed several times.
static const unsigned char eventTable[20] = {
        ION_STORM, ION_STORM, SHORTCUT, SHORTCUT, SHORTCUT, CREW, CREW, CREW, BOOM, BOOM, BOOM, BOOM,
        PLAGUE, PLAGUE, REBELLION, RAID, RAID, RAID, SUPERNOVA, SOLAR_STORM
};


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Selects a random fleet of the players.
 *
 * @return - Returns the fleet or NULL if there is none.
 */
static mission *findFleet() {
    unsigned i;
    unsigned index;
    if (numMissions == 0) {
        return NULL;
    }
    index = rand() % numMissions;
    for (i = 0; i < numMissions; i++) {
        if (IS_HUMAN(missions[index].player)) {
            return &missions[index];
        }
        index = index + 1 == numMissions ? 0 : index + 1;
    }
    return NULL;
}

/**
 * Selects a random world of the players.
 *
 * @param first - Index of the first world to choose from.
 * @return - Returns the index of the world or 255 if there is none.
 */
static unsigned char findWorld(unsigned char first) {
    unsigned char i;
    unsigned char index = first + rand() % (numWorlds - first);
    for (i = first; i < numWorlds; i++) {
        if (IS_HUMAN(galaxy[index].owner)) {
            return index;
        }
        index = index + 1 == numWorlds ? first : index + 1;
    }
    return 255;
}

/**
 * Changes a random fleet.
 *
 * @param event - Number of the event.
 * @return - Returns 0 if there is no fitting fleet.
 */
static unsigned char fleetEvent(unsigned char event) {
    char *name;
    mission *fleet = findFleet();

    if (fleet == NULL) {
        return 0;
    }
    name = playerNames[fleet->player];
    if (event == ION_STORM) {
        if (fleet->arrival >= totalYears) {
            return 0;
        }
        fleet->arrival++;
        showMessage("Ion storm! Fleet", "is a year late:", name, SOUND_ALERT);
    } else if (event == SHORTCUT) {
        if (fleet->arrival <= year + 1) {
            return 0;
        }
        fleet->arrival = year + 1;
        showMessage("Shortcut! Fleet", "arrives next year:", name, SOUND_ARRIVAL);
    } else if (rand() & 1) {
        fleet->ships += fleet->ships / 4 + 1;
        showMessage("Volunteers join a", "fleet of admiral", name, SOUND_ARRIVAL);
    } else {
        fleet->ships -= fleet->ships / 4;
        showMessage("Crews desert from", "a fleet of admiral", name, SOUND_ALERT);
    }
    return 1;
}

/**
 * Changes a random world of a player.
 *
 * @param event - Number of the event.
 */
static void worldEvent(unsigned char event) {
    unsigned char index = findWorld(event == REBELLION ? numPlayers : 0);
    world *target;

    // Without conquered worlds there is nobody to rebel.
    if (index == 255) {
        event = BOOM;
        index = findWorld(0);
        if (index == 255) {
            return;
        }
    }
    target = &galaxy[index];

    if (event == RAID) {
        showWorldMessage("Pirates raid ", index, "Defend yourself!", SOUND_ALERT);
        simulateFight(index, 0, 10 + rand() % (15 + year * 2));
    } else if (event == PLAGUE) {
        target->ships -= target->ships / 3;
        showWorldMessage("Plague on world ", index, "Third of crew lost", SOUND_ALERT);
    } else if (event == REBELLION) {
        showWorldMessage("Rebellion! World ", index, "is neutral now", SOUND_ALERT);
        target->owner = 0;
    } else {
        target->prod += 2;
        if (target->prod > MAX_BOOM_PRODUCTION) {
            target->prod = MAX_BOOM_PRODUCTION;
        }
        showWorldMessage("Boom on world ", index, "Builds more ships!", SOUND_ARRIVAL);
    }
}

/**
 * Lets a random event happen every few years.
 */
void triggerEvent() {
    unsigned char event, index;

    if (rand() % 100 >= EVENT_PROBABILITY) {
        return;
    }
    event = eventTable[rand() % 20];

    if (event == SUPERNOVA) {
        // Home planets are safe.
        index = numPlayers + rand() % (numWorlds - numPlayers);
        showWorldMessage("SUPERNOVA world: ", index, "Nothing is left!", SOUND_EXPLOSION);
        galaxy[index].ships = 0;
        galaxy[index].prod = 0;
    } else if (event == SOLAR_STORM) {
        launchBan = 1;
        showMessage("Solar storm!", "No fleet can start", "this year.", SOUND_ALERT);
    } else if (event > CREW || !fleetEvent(event)) {
        worldEvent(event > CREW ? event : BOOM);
    }
    updateTable();
    updateMap();
}

/**
 * Lets an arriving fleet meet a supernova in rare cases.
 *
 * @param player - Owner of the fleet.
 * @param dest - Destination of the fleet.
 * @param ships - Number of ships.
 * @return - Returns the number of ships that are left.
 */
unsigned passSupernova(unsigned char player, unsigned char dest, unsigned ships) {
    unsigned char chance = rand() % 100;

    if (chance > 3 || !IS_HUMAN(player)) {
        return ships;
    }
    ships = chance == 0 ? 0 : ships / 2;
    showWorldMessage("SUPERNOVA near ", dest, ships ? "Half fleet is lost" : "The fleet is lost!", SOUND_EXPLOSION);
    return ships;
}
