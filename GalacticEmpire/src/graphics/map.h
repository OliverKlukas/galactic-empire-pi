#ifndef GALACTIC_EMPIRE_PI_MAP_H
#define GALACTIC_EMPIRE_PI_MAP_H

/**
 * Returns the owner of a world as far as the players know.
 */
unsigned char visibleOwner(unsigned char index);

/**
 * Updates the map with the current galaxy state.
 */
void updateMap();

/**
 * Shows a small example of each galaxy shape.
 */
void showShapes();

/**
 * Clears the map completely of entries.
 */
void clearMap();

#endif
