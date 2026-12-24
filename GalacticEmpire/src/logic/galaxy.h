#ifndef GALACTIC_EMPIRE_PI_GALAXY_H
#define GALACTIC_EMPIRE_PI_GALAXY_H

#define SHAPE_SPIRAL 1
#define SHAPE_CLUSTERS 2
#define SHAPE_RING 3
#define SHAPE_SCATTERED 4
#define SHAPE_SURPRISE 5

/**
 * Calculates the distance between two worlds.
 */
unsigned char calcDistance(unsigned char worldA, unsigned char worldB);

/**
 * Places all worlds on random locations that fit the shape.
 */
void placeWorlds(unsigned char shape);

/**
 * Generates a playable initial galaxy.
 */
void generateGalaxy();

#endif
