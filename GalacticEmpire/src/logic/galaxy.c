#include <stdlib.h>
#include <string.h>
#include "../main.h"
#include "galaxy.h"


/*****************************************************************************/
/*                              Variables                                    */
/*****************************************************************************/


// Scenario variables.
#define MAX_PRODUCTION 10
#define HOME_PRODUCTION 10
#define HOME_SHIPS 200
#define PRODUCTION_BONUS 3
#define MAX_BONUS 100
#define FACTORY_PRODUCTION 18

// One turn of a circle in 32 steps.
static const signed char sine[32] = {
        0, 12, 24, 36, 45, 53, 59, 63, 64, 63, 59, 53, 45, 36, 24, 12,
        0, -12, -24, -36, -45, -53, -59, -63, -64, -63, -59, -53, -45, -36, -24, -12
};

static unsigned char occupied[400];
static unsigned char clusterX[8];
static unsigned char clusterY[8];
static unsigned char spiralRotation;
static unsigned char spiralMirrored;


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Calculates the distance between two worlds.
 *
 * @param worldA - Index of first world.
 * @param worldB - Index of second world.
 * @return - Returns the number of fields across and down.
 */
unsigned char calcDistance(unsigned char worldA, unsigned char worldB) {
    world *a = &galaxy[worldA];
    world *b = &galaxy[worldB];
    unsigned char x = a->x > b->x ? a->x - b->x : b->x - a->x;
    unsigned char y = a->y > b->y ? a->y - b->y : b->y - a->y;
    return x + y;
}

/**
 * Returns a random coordinate on the map.
 */
static unsigned char randomCoordinate() {
    return 1 + rand() % 18;
}

/**
 * Places a world on a random free location that fits the shape of the galaxy.
 *
 * @param index - Index of the world.
 * @param shape - Shape of the galaxy.
 */
static void placeWorld(unsigned char index, unsigned char shape) {
    unsigned char attempts = 0;
    unsigned char angle, i;
    int x, y, radius;
    unsigned location;

    do {
        // Fill up at any location if the shape is crowded.
        if (attempts < 100) {
            attempts++;
        } else {
            shape = SHAPE_SCATTERED;
        }

        if (shape == SHAPE_SCATTERED) {
            x = randomCoordinate();
            y = randomCoordinate();
        } else if (shape == SHAPE_CLUSTERS) {
            i = index % (numPlayers + 3);
            x = clusterX[i] + rand() % 5 - 2;
            y = clusterY[i] + rand() % 5 - 2;
        } else if (shape == SHAPE_RING) {
            angle = rand() & 31;
            radius = 6 + rand() % 3;
            x = 10 + radius * sine[angle] / 64 + rand() % 3 - 1;
            y = 10 + radius * sine[(angle + 8) & 31] / 64 + rand() % 3 - 1;
        } else {
            // Two arms that turn outwards, more worlds are placed on the outer part.
            i = rand() % 26;
            angle = rand() % 26;
            if (angle > i) {
                i = angle;
            }
            radius = 8 + i;
            angle = i + spiralRotation + ((rand() & 1) << 4);
            x = 9 + ((radius * sine[angle & 31] + 160) >> 8);
            y = 9 + ((radius * sine[(angle + 8) & 31] + 160) >> 8);
            if (spiralMirrored) {
                x = 19 - x;
            }
            if (attempts > 20) {
                x += rand() % 3 - 1;
                y += rand() % 3 - 1;
            }
        }
        location = y * 20 + x;

        // Keep a gap to the left and right as long as there is enough space.
    } while (x < 1 || x > 18 || y < 1 || y > 18 || occupied[location]
             || (attempts < 60 && (occupied[location - 1] || occupied[location + 1])));

    occupied[location] = 1;
    galaxy[index].x = x;
    galaxy[index].y = y;
}

/**
 * Places all worlds on random locations that fit the shape.
 *
 * @param shape - Shape of the galaxy.
 */
void placeWorlds(unsigned char shape) {
    unsigned char i;

    // Release locations of a previously generated galaxy.
    memset(occupied, 0, sizeof(occupied));

    for (i = 0; i < 8; i++) {
        clusterX[i] = 3 + rand() % 14;
        clusterY[i] = 3 + rand() % 14;
    }
    spiralRotation = rand() & 31;
    spiralMirrored = rand() & 1;
    for (i = 0; i < numWorlds; i++) {
        placeWorld(i, shape);
    }
}

/**
 * Finds the world that is farthest away from the first worlds.
 *
 * @param numHomes - Number of worlds to stay away from.
 * @return - Returns index of the world.
 */
static unsigned char findFarthest(unsigned char numHomes) {
    unsigned char i, j, distance, nearest;
    unsigned char farthest = 0;
    unsigned char result = numHomes;

    for (i = numHomes; i < numWorlds; i++) {
        nearest = 255;
        for (j = 0; j < numHomes; j++) {
            distance = calcDistance(i, j);
            if (distance < nearest) {
                nearest = distance;
            }
        }
        if (nearest > farthest) {
            farthest = nearest;
            result = i;
        }
    }
    return result;
}

/**
 * Swaps the locations of two worlds.
 */
static void swapLocations(unsigned char worldA, unsigned char worldB) {
    unsigned char x = galaxy[worldA].x;
    unsigned char y = galaxy[worldA].y;
    galaxy[worldA].x = galaxy[worldB].x;
    galaxy[worldA].y = galaxy[worldB].y;
    galaxy[worldB].x = x;
    galaxy[worldB].y = y;
}

/**
 * Generates a playable initial galaxy.
 */
void generateGalaxy() {
    unsigned char i, j, nearest, best;
    unsigned char shape = galaxyShape == SHAPE_SURPRISE ? 1 + rand() % 4 : galaxyShape;
    unsigned nearbyProduction[MAX_PLAYERS];
    unsigned mostProduction = 0;
    unsigned bonus;

    memset(galaxy, 0, sizeof(galaxy));
    memset(nearbyProduction, 0, sizeof(nearbyProduction));

    placeWorlds(shape);
    for (i = 0; i < numWorlds; i++) {
        galaxy[i].prod = rand() % MAX_PRODUCTION;
    }

    // Home planets are as far away from each other as possible.
    swapLocations(0, findFarthest(1));
    for (i = 1; i < numPlayers; i++) {
        swapLocations(i, findFarthest(i));
    }

    // Place special worlds.
    j = 2 + (numWorlds >= 20) + (numWorlds >= 30);
    for (i = 0; i < j; i++) {
        do {
            best = numPlayers + rand() % (numWorlds - numPlayers);
        } while (galaxy[best].special);
        galaxy[best].special = i < 3 ? i + 1 : 1 + rand() % 3;
        if (galaxy[best].special == FACTORY) {
            galaxy[best].prod = FACTORY_PRODUCTION;
        }
    }

    // Collect the production that is close to each home planet.
    for (i = numPlayers; i < numWorlds; i++) {
        galaxy[i].ships = galaxy[i].prod;
        nearest = 0;
        for (j = 1; j < numPlayers; j++) {
            if (calcDistance(i, j) < calcDistance(i, nearest)) {
                nearest = j;
            }
        }
        nearbyProduction[nearest] += galaxy[i].prod;
    }
    for (i = 0; i < numPlayers; i++) {
        if (nearbyProduction[i] > mostProduction) {
            mostProduction = nearbyProduction[i];
        }
    }

    // Players with a poor neighbourhood start with more ships.
    for (i = 0; i < numPlayers; i++) {
        bonus = (mostProduction - nearbyProduction[i]) * PRODUCTION_BONUS;
        galaxy[i].owner = i + 1;
        galaxy[i].prod = HOME_PRODUCTION;
        galaxy[i].ships = HOME_SHIPS + (bonus > MAX_BONUS ? MAX_BONUS : bonus);
    }
}
