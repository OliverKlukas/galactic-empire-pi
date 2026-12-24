#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include "graphics.h"
#include "../main.h"
#include "map.h"


/*****************************************************************************/
/*                              Functions                                    */
/*****************************************************************************/


/**
 * Returns the owner of a world as far as the players know.
 *
 * @param index - Index of the world.
 * @return - Returns the owner, undiscovered warlords look neutral.
 */
unsigned char visibleOwner(unsigned char index) {
    unsigned char owner = galaxy[index].owner;
    return (IS_WARLORD(owner) && !galaxy[index].known) ? 0 : owner;
}

/**
 * Updates the map with the current galaxy state.
 */
void updateMap() {
    unsigned char i;
    for (i = 0; i < numWorlds; i++) {
        placeChar(galaxy[i].x, galaxy[i].y, CHAR_WORLD + i, playerColors[visibleOwner(i)]);
    }
}

/**
 * Clears the map completely of entries.
 */
void clearMap() {
    unsigned char i;
    unsigned offset = 41;

    for (i = 1; i < MAP_SIZE - 1; i++) {
        memset(SCREEN + offset, CHAR_SPACE, MAP_SIZE - 2);
        memset(COLORS + offset, COLOR_GRAY1, MAP_SIZE - 2);
        offset += 40;
    }
    for (i = 0; i < 24; i++) {
        placeChar(1 + rand() % (MAP_SIZE - 2), 1 + rand() % (MAP_SIZE - 2), CHAR_STAR + (i & 1), COLOR_GRAY1);
    }
}
